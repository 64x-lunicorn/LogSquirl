/*
 * Copyright (C) 2009, 2010, 2011, 2013, 2014 Nicolas Bonnefon and other contributors
 *
 * This file is part of glogg.
 *
 * glogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * glogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with glogg.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Copyright (C) 2016 -- 2019 Anton Filimonov and other contributors
 *
 * This file is part of logsquirl.
 *
 * logsquirl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * logsquirl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with logsquirl.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QHash>
#include <QMainWindow>
#include <QMenu>
#include <QPair>
#include <QPointer>
#include <QProgressDialog>
#include <QStatusBar>
#include <QSystemTrayIcon>
#include <QTemporaryDir>

#include <QDockWidget>
#include <QTabWidget>
#include <QToolButton>
#include <QTranslator>
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <vector>

#include "applicationplugins.h"
#include "commandsource.h"
#include "configuration.h"
#include "crawlerwidget.h"
#include "downloader.h"
#include "filterspanel.h"
#include "fronttabbinding.h"
#include "iconloader.h"
#include "logfileprovenance.h"
#include "openstep.h"
#include "pathline.h"
#include "pluginuiadapter.h"
#include "quickfindmux.h"
#include "quickfindwidget.h"
#include "session.h"
#include "sessionfile.h"
#include "tabbedcrawlerwidget.h"
#include "tabbedscratchpad.h"
#include "tabgroupmanagerdialog.h"
#include "welcomedashboard.h"

class CommandPalette;
class QAction;
class QActionGroup;
class Session;
class RecentFiles;
class RegexLabWindow;
class SidebarDock;
struct RegexLabAccess;
struct RegexLabSampleSource;
namespace logsquirl::teamfolder {
struct PublishOutcome;
}

class HighlightersMenu;
class ValueNamesMenu;

// Main window of the application, creates menus, toolbar and
// the CrawlerWidget
class MainWindow : public QMainWindow, public SessionWindow {
    Q_OBJECT

public:
    // Every window of the application uses the same Application Plugins
    // (#303); the first window shown has them loaded.
    MainWindow( WindowSession session,
                std::shared_ptr<logsquirl::plugins::ApplicationPlugins> plugins );
    ~MainWindow() override;

    MainWindow( const MainWindow& ) = delete;
    MainWindow& operator=( const MainWindow& ) = delete;

    // Re-install the geometry stored in config file
    // (should be done before 'Widget::show()')
    void reloadGeometry();
    // Re-load the files from the previous session
    void reloadSession();

    // Writes this window's Session to the Session File at `path` (#576):
    // its Log Files in tab order with their view states, the tab in front,
    // and their tab names and groups. Says why when it cannot be written, and
    // returns whether it was.
    bool saveSessionFile( const QString& path );
    // Reads the Session File at `path` and asks for a new window to open it
    // in with sessionFileOpened(). A Log File that is missing, or open in any
    // window already, is left out, and the new window names it. When the file
    // cannot be read, or none of its Log Files can be opened, it says so here
    // and no window is asked for.
    void openSessionFile( const QString& path );
    // Opens what openSessionFile() read in this window, a new one, as a
    // restored Session opens: the tab in front loads first, a Log File from
    // an archive is decompressed again. Its tab names and groups are merged
    // into the stored ones first.
    void restoreSessionFile( const SessionFileRead& read );
    // Loads the initial file (parameter passed or from config file)
    void loadInitialFile( QString fileName, bool followFile );

    // What a start does about the file associations, once this window shows
    // (#723): asks which file types LogSquirl opens, on the first start and
    // after Later, where the platform can associate and something is left to
    // ask. Not when mayAsk is false, as when the start opens a file. The
    // question does not block: the window stays usable behind it. Otherwise
    // it compares the types the user chose with what the system says, and
    // names those no longer LogSquirl's in a hint in the status bar (#725).
    void checkFileAssociationsAtStart( bool mayAsk );

    // Opens what arrives on standard input as a Log File that is followed. The
    // window keeps reading until the writing end closes or it is destroyed.
    // A window reads it once.
    void openStandardInput();

    // Opens, in a followed tab named `displayName` -- `stdin` when empty --
    // the spool file a secondary instance writes what arrives on its standard
    // input to, and brings the window to the front (#623). The tab owns the
    // file, tells the secondary instance so (see spoolAdoptionMarker()) and
    // removes it as it closes -- when the file is a spool of standard input
    // in the temporary folder; any other file is only opened. Each hand-over
    // is a tab of its own.
    void openHandedOverStandardInput( const QString& spoolPath, const QString& displayName = {} );

    // Runs the command line through the user's shell and opens its output as
    // a Transient Log File that is followed, titled by the command line
    // (#575). A working folder that does not exist, a spool file that cannot
    // be created or a shell that does not start is reported, and no tab
    // opens; returns whether one does. Closing the tab stops the command.
    bool openCommandOutput( const RecentCommand& command );

    // Opens a Log File in a new tab, as its provenance says (#643): every
    // open comes here. The window keeps what the tab is -- its opening title
    // and tooltip, its archive member, its Command Source -- by the path
    // until the tab closes, and the Session where it came from. A Transient
    // Log File is not saved with the Session (#570), nor added to the recent
    // files (#597). A Log File a converter plugin handles is opened as what
    // the converter wrote, a Transient Log File (#605), once the Conversion
    // running in the background is done (#795).
    //
    // A Log File asked for before the plugins have loaded opens once they
    // have (#303), one a converter plugin may claim by its content once it
    // was asked (#861), and one being converted once that is done; the call
    // then returns true at once, and the provenance's whenOpened is called
    // after -- without a tab while the Conversion is still under way. An open
    // that fails keeps nothing of the tab, and returns false.
    bool openLogFile( const QString& fileName, LogFileProvenance provenance,
                      bool followFile = false );

    // Asks which of the files an archive was extracted into `directory` to
    // open; empty when the user cancels. A QFileDialog unless a test hands its
    // own: Qt's file dialog starts a thread that ThreadSanitizer sees race
    // with the dialog itself (#634).
    using ArchiveMemberChooser
        = std::function<QStringList( QWidget* parent, const QString& directory )>;
    void setArchiveMemberChooser( ArchiveMemberChooser chooser );

    void reTranslateUI();

    static int installLanguage( QString lang );

    // One action of the window's menus and toolbar (#950): the member that
    // holds it, its text and status tip as the translation sources of
    // mainwindowtext.cpp (context `logsquirl::mainwindow::action`), and the
    // id of its shortcut. A status tip or shortcut id the action has none of
    // is null.
    struct ActionEntry {
        QAction* MainWindow::* action = nullptr;
        const char* text = nullptr;
        const char* statusTip = nullptr;
        const char* shortcutId = nullptr;
    };
    // Every action the window names: created, translated again on a language
    // change and given its shortcuts from this one table.
    static std::span<const ActionEntry> actionTable();

    // The Session tells every window of a settings change, whichever window
    // it was made in, once it has re-derived the Policies (#245): the window
    // takes its QuickFind Policy, its shortcuts and its chrome again.
    void applySettingsChange() override;

    // The Session asks every window for the tab showing a Log File opened
    // again, in whichever window it was opened (#642).
    bool showView( const ViewInterface* view ) override;

    // The Naming Groups or their checks changed: Tools -> Value Names shows
    // them again (#647, #997).
    void applyValueNamesChange() override;

    // A Highlighter Set changed, or which are active: the Highlighters menu
    // is built again (#942).
    void applyHighlighterSetChange() override;

    // The Predefined Filters changed: the Filters panel lists them again
    // (#942).
    void applyPredefinedFiltersChange() override;

    // The Team Filter Groups changed: the Filters panel lists them again
    // (#943).
    void applyTeamFilterGroupsChange() override;

public Q_SLOTS:
    // Load a file in a new tab (non-interactive)
    // (for use from e.g. IPC)
    void loadFileNonInteractive( const QString& file_name );

protected:
    void closeEvent( QCloseEvent* event ) override;
    void changeEvent( QEvent* event ) override;

    // Drag and drop support
    void dragEnterEvent( QDragEnterEvent* event ) override;
    void dropEvent( QDropEvent* event ) override;

    bool event( QEvent* event ) override;
    bool eventFilter( QObject* watched, QEvent* event ) override;

private:
    // Connects the window to the tab in front and shows its state in the
    // window's actions (#946).
    friend class FrontTabBinding;

    enum class ActionInitiator { User, App };

    // Hand the QuickFind bar and the mux the QuickFind Policy this window's
    // session holds now. Neither of them reads a setting of its own, and
    // neither belongs to a Log File, so the Policy is the same whichever tab
    // or Filtered View is in front: a tab switch leaves it alone. The window
    // takes it once when it is built and again on every settings change.
    void applyQuickFindPolicy();

private Q_SLOTS:
    void open();
    void openFileFromRecent( QAction* action );
    void openFileFromFavorites( QAction* action );
    void switchToOpenedFile( QAction* action );
    void closeTab( ActionInitiator initiator );
    void closeAll( ActionInitiator initiator );
    void selectAll();
    void copy();
    // Copy the selection as the view shows it, with its Value Names.
    void copyAsShown();
    void find();
    void clearLog();
    void copyFullPath();
    void openContainingFolder();
    void openInEditor();
    void openClipboard();
    void openUrl();
    // Asks for a command to run for its output (#575).
    void openCommandOutputDialog();
    void editHighlighters();
    // Opens the dialog turning the text selected in the Log Line into a
    // Highlighter, which Highlight this... of the tab in front asked for; OK
    // recolors every open Log File (#896).
    void highlightThis( const QString& selectedText, const QString& logLine );
    void editPredefinedFilters();
    // Opens the dialog turning the text selected in a Log Line into a
    // Predefined Filter, which Add as Predefined Filter... of the tab in
    // front asked for; OK lists it in the Filters panel and, with apply now,
    // runs the Search of that tab with it (#897).
    void addAsPredefinedFilter( const QString& selectedText );
    // The same for the Search Line's pattern, read as its buttons,
    // searchLineFlags, say: a regex is taken as it is (#982), and the dialog
    // tells which buttons the filter does not keep (#983).
    void addSearchAsPredefinedFilter( const QString& pattern,
                                      const SearchLine::Flags& searchLineFlags );
    // Opens the Value Names dialog (#647).
    void editValueNames();
    // Opens the dialog naming the value in the range of the Log Line, which
    // Name this value... of the tab in front asked for; OK shows Value Names
    // in that tab (#883).
    void nameValue( const QString& logLine, qsizetype start, qsizetype length );
    // Opens the Regex Lab, or brings it to the front, tied to the tab in
    // front (#659).
    void openRegexLab();
    void options();
    void about();
    void aboutQt();
    void documentation();
    void showScratchPad();
    void showFiltersPanel();
    void clearIndexCache();
    void manageTabGroups();
    void showCommandPalette();
    void openMergedFiles( QStringList filePaths, bool dedup );
    void toggleSidebar();
    void showSidebar( int tabIndex );
    void importChipmunkFilters();
    void sendToScratchpad( QString );
    void replaceDataInScratchpad( QString );
    void showPluginDialog();
    void startPluginDataSource( const QString& pluginId );
    void handleDataSourceStarted( const QString& pluginId, const QString& displayName,
                                  const QString& filePath );
    // List the data source plugins the catalog knows in Plugins > Data Sources.
    void updateSourcesMenu();
    // Make this window the one plugins open files in and ask for the active file.
    void servePluginCallbacks();
    void encodingChanged( QAction* action );
    void addToFavorites();
    void removeFromFavorites();
    void selectOpenedFile();
    void generateDump();

    // Change the view settings
    void toggleOverviewVisibility( bool isVisible );
    void toggleMainLineNumbersVisibility( bool isVisible );
    void toggleFilteredLineNumbersVisibility( bool isVisible );

    // Mirrors in the follow action whether the current Log File is followed,
    // as its View Set, the owner of follow, holds it (#558).
    void changeFollowMode( bool follow );
    // Mirrors in the Matches Only action whether the current Log File's
    // Table View shows Matches Only, as it holds it (#798).
    void changeMatchesOnly( bool on );

    // Update the selection information displayed in the status bar.
    // Must be passed as the internal (starts at 0) line number.
    void lineNumberHandler( LineNumber startLine, LinesCount nLines, LineColumn startCol,
                            LineLength nSymbols );

    // Instructs the widget to update the loading progress gauge
    void updateLoadingProgress( int progress );
    // Shows the Log File in front loading, as far as progress, whatever the
    // progress is.
    void showLoadingProgress( int progress );
    // Instructs the widget to display the 'normal' status bar,
    // without the progress gauge and with file info
    // or an error recovery when loading is finished: a failed load closes
    // its tab, and a Failed one is offered to be reported.
    void handleLoadingFinished( LoadingStatus status, const QString& failure );

    void showStatusMessage( QString message );

    // Close the tab with the passed index
    void closeTab( int index, ActionInitiator initiator );
    // The one path that closes tabs, one or many, whoever asks (#536). The
    // tabs that hold no Log File are left alone.
    void closeTabs( const QList<int>& indices, ActionInitiator initiator );
    // Setup the tab with current index for view
    void currentTabChanged( int index );

    // Instructs the widget to change the pattern in the QuickFind widget
    // and confirm it.
    void changeQFPattern( const QString& newPattern );

Q_SIGNALS:
    // The user turned the follow action on or off: asks the current Log
    // File's View Set, which says back what it holds.
    void followSet( bool checked );
    // Is emitted when the 'text wrap' option is enabled/disabled
    void textWrapSet( bool checked );
    // Is emitted when Show Value Names is switched for the tab in front.
    void valueNamesShownSet( bool shown );
    // The user switched the Matches Only action: asks the current Log
    // File's Table View, which says back what it holds (#798).
    void matchesOnlySet( bool on );
    // Is emitted before the QuickFind box is activated,
    // to allow crawlers to get search in the right view.
    void enteringQuickFind();
    // Emitted when the quickfind bar is closed.
    void exitingQuickFind();

    void newWindow();
    // A Session File was read, to be opened in a new window (#576).
    void sessionFileOpened( const SessionFileRead& read );
    void windowActivated();
    void windowClosed();
    void exitRequested();

private:
    // Stores the checks of the Filters panel in the tab in front: those of
    // filters gone are dropped once every filter is known, those of a Plugin
    // group or Team group yet to come are kept (#985).
    void storeShownFilterChecks();
    // The tab in front as the Regex Lab's sample source; none without a tab.
    RegexLabSampleSource tabInFrontAsRegexLabSample();
    // What the editors open the Regex Lab with (#660).
    RegexLabAccess regexLabAccess();
    // The Add as Predefined Filter dialog for the pattern: a selection's,
    // without searchLineFlags, or the Search Line's, with its buttons.
    void openAddPredefinedFilter( const QString& pattern,
                                  const std::optional<SearchLine::Flags>& searchLineFlags );

    void createActions();
    // Gives every action of actionTable() its text and status tip in the
    // language installed now.
    void translateActions();
    void loadIcons();
    void createMenus();
    void createToolBars();
    void createTrayIcon();
    void readSettings();
    void writeSettings();
    // Opens an Ordinary Log File the user asked for (see openLogFile()).
    bool loadFile( const QString& fileName, bool followFile = false );
    // Says that the file is no regular file, such as a named pipe, and so
    // cannot be a Log File (#1086).
    void warnNotSeekable( const QString& fileName );
    // What becomes of an open: whether the Log File is open, or on its way.
    using OpenDone = std::function<void( bool isOpen )>;
    // Opens a Log File now that the plugins have loaded: shows its tab if it
    // is open already, converts it, decompresses it or builds its tab, in the
    // order nextOpenStep() gives (#949). When a converter plugin is to be
    // asked whether it claims the file by its content, that is done on a
    // worker thread, and the open goes on once it answered (#861). Calls done
    // once, at once or once the converters have answered; returns what it
    // will be called with, true while the converters are asked.
    bool openNow( const QString& fileName, bool followFile, const LogFileOrigin& origin,
                  const OpenDone& done );
    // Asks the converter plugins whether one claims `fileName` by its content
    // (#861), and goes on with the step nextOpenStep() gives once they
    // answered. False when no converter plugin checks content: then nothing
    // is asked.
    bool checkContentAndOpen( const QString& fileName, bool followFile, const LogFileOrigin& origin,
                              const OpenFacts& known, const OpenDone& done );
    // Looks whether the Log File is compressed, then decompresses it or
    // builds its tab, as nextOpenStep() says from what is `known` of it.
    bool loadNow( const QString& fileName, bool followFile, const LogFileOrigin& origin,
                  OpenFacts known );
    // Starts the Conversion of `fileName` by the converter plugin
    // `converterId` on a worker thread of the Plugin Host's, shows its
    // progress beside the window, which stays in use, with Cancel, and opens
    // the Transient Log File it wrote once it is done (#795). A failed
    // Conversion is reported; no tab opens then, nor when it was cancelled.
    void convertAndOpen( const QString& converterId, const QString& fileName, bool followFile,
                         const LogFileOrigin& origin );
    // Cancels the Conversions and content checks this window started: none of
    // them opens a tab.
    void cancelConversions();
    // Forgets what was kept of the tab of a Log File whose open failed.
    void forgetOpening( const QString& fileName );
    // Stops the Command Source of the tab of `fileName`, if it has one.
    void stopCommandSource( const QString& fileName );
    bool extractAndLoadFile( const QString& fileName );
    // Opens the Log Files of `window` as a restore does, and reloadSession()
    // does with the window stored in the Session (#576). Returns the paths of
    // those whose tabs it added; the ones from an archive come later.
    std::vector<QString> restoreWindow( const WindowSnapshot& window );
    // The views of the window's Log File tabs in tab order, each with its
    // view state, as the Session saves them.
    std::vector<SaveFileInfo> tabViewStates() const;
    // The File menu's "Save Session As..." and "Open Session..." (#576).
    void saveSessionAs();
    void openSession();
    // Adds the tab of a restored Log File whose archive decompressed after
    // the restore, `fileName`, where it stood among the tabs (#610).
    void openRestoredFromArchive( int deferredId, const ArchiveMember& member,
                                  const QString& fileName );
    // Shows the progress of the archive decompressing for a restore, or
    // closes it once none is.
    void showArchiveRestoreProgress( const QString& archive );
    void closeArchiveRestoreProgress();
    // A busy progress dialog for work in the background, beside the window,
    // which stays in use: non-modal, shown only once the work has taken the
    // usual minimum duration, and left to its owner to label and close.
    QProgressDialog* newBackgroundProgressDialog();
    // Raises the window and gives it the focus, as a hand-over from another
    // instance does.
    void bringToFront();
    void openRemoteFile( const QUrl& url );
    // Opens the spool file of a Command Source in a followed tab and keeps
    // the source with it until the tab closes; the title and tooltip are the
    // tab's. Returns whether the tab opens.
    bool openCommandSource( std::unique_ptr<CommandSource> source, const QString& title,
                            const QString& toolTip );
    // The tooltip of a command's tab: its whole command line, its working
    // folder and its spool file.
    static QString commandToolTip( const CommandSource& source );
    // The tooltip of a standard input's tab: what it is, and its spool file.
    static QString standardInputToolTip( const QString& spoolPath );
    // Opens the local files of a drop, on the window or on the Dashboard:
    // two or more files, while the setting offers it, open the Merge dialog
    // for the drop (#1021); one file, or any drop while it does not, opens
    // each file in its own tab. A folder is opened as it always was.
    void openDroppedFiles( const QStringList& paths );
    // The kind of source of the Transient Log File at `path`, as the Merge
    // dialog shows it below the file's name (#1021).
    QString sourceKindOf( const QString& path ) const;
    // Shows how the Command Source of the tab of `spoolPath` ended.
    void showCommandSourceEnded( const QString& spoolPath, const CommandEnd& end );
    // Reads the tab of `spoolPath` in the Encoding its Command Source decided
    // for the command's output (#655), once both are there, unless an
    // Encoding is chosen for it already.
    void applyCommandOutputEncoding( const QString& spoolPath );
    void updateTitleBar( const QString& fileName );
    void addRecentFile( const QString& fileName );
    void updateRecentFileActions();
    void clearRecentFileActions();
    void updateFavoritesMenu();
    void updateOpenedFilesMenu();
    void updateHighlightersMenu();
    QString strippedName( const QString& fullFileName ) const;
    CrawlerWidget* currentCrawlerWidget() const;
    // The tabs showing the Log File at path, in the order of the tabs; none
    // when no tab shows it (#803, #866).
    std::vector<CrawlerWidget*> tabsOfLogFile( const QString& path ) const;
    // Tells the plugins whenever the tab's Log File, added under fileName,
    // is read in another Encoding (#803) or its Log Lines change, and lets
    // them read its Log Lines by that name until the tab closes (#858).
    void tellPluginsOfLogFile( CrawlerWidget* crawler, const QString& fileName );
    // The tab is closing: plugins find its Log File no more (#858).
    void hideLogFileFromPlugins( const CrawlerWidget* crawler );
    void displayQuickFindBar( QuickFindMux::QFDirection direction );
    void updateInfoLine();
    void showInfoLabels( bool show );
    void logScreenInfo( QScreen* screen );
    void removeFromFavorites( const QString& pathToRemove );
    void removeFromRecent( const QString& pathToRemove );
    void tryOpenClipboard( int tryTimes );
    void updateShortcuts();
    void showDashboardOrTabs();
    // Shows the Team Folder's Team groups and state in this window.
    void connectTeamFolder();
    // Shows the hint that the chosen types of lost are no longer LogSquirl's,
    // or point at where a moved portable LogSquirl was (#725).
    void showLostFileAssociations( const QStringList& lost, const QString& movedFrom );
    void updateTeamFolderIndicator();
    // Asks what to do with a Team group somebody else changed while the user
    // was changing it too: keep mine, take theirs, or save mine as a copy.
    void askAboutPublishConflicts( const logsquirl::teamfolder::PublishOutcome& outcome );
    // Asks about the conflicts waiting, when this window can: it has the focus
    // and no dialog is open on it. Else it looks again shortly.
    void askAboutPendingConflicts();

    /// Build the full list of commands for the command palette by
    /// collecting menu actions, plugin actions, recent files, and
    /// favorites.
    std::vector<struct CommandEntry> collectCommands();

    WindowSession session_;
    QString loadingFileName;
    // While the Session's tabs are added: each becomes current in turn, and
    // none of them is to start loading for that (#300).
    bool restoringSession_ = false;
    // Whether the Team groups are there: no Team Folder, or its first sync
    // has finished (#985).
    bool teamGroupsKnown_ = true;
    // The window's ties to the Log File in front, and to it alone (#635).
    FrontTabBinding frontTab_{ *this };

    std::array<QAction*, MAX_RECENT_FILES> recentFileActions;
    QActionGroup* recentFilesGroup;

    QMenu* fileMenu;
    QMenu* recentFilesMenu;
    QMenu* editMenu;
    QMenu* viewMenu;
    QMenu* toolsMenu;
    QMenu* favoritesMenu;
    HighlightersMenu* highlightersMenu;
    // Tools -> Value Names (#997).
    ValueNamesMenu* valueNamesMenu;
    QMenu* openedFilesMenu;
    QMenu* pluginsMenu;
    QMenu* sourcesMenu;
    QMenu* helpMenu;
    QMenu* encodingMenu = nullptr;

    PathLine* infoLine;
    // The Team Folder's state, quietly: shown only while there is a Team
    // Folder, it says synced, not synced or error, tells Git's message in its
    // tooltip and syncs when clicked. It never opens a dialog.
    QToolButton* teamFolderButton_ = nullptr;
    QAction* teamFolderButtonAction_ = nullptr;
    QLabel* lineNbField;
    QLabel* sizeField;
    QLabel* dateField;
    QLabel* encodingField;
    std::vector<QAction*> infoToolbarSeparators;

    QToolBar* toolBar;

    QAction* newWindowAction;
    QAction* openAction;
    QAction* closeAction;
    QAction* closeAllAction;
    QAction* exitAction;
    QAction* copyAction;
    QAction* selectAllAction;
    QAction* goToLineAction;
    QAction* goToTimestampAction;
    QAction* searchLimitsTimeRangeAction;
    QAction* searchLimitsAroundLineAction;
    QAction* findAction;
    QAction* clearLogAction;
    QAction* copyPathToClipboardAction;
    QAction* openContainingFolderAction;
    QAction* openInEditorAction;
    QAction* openClipboardAction;
    QAction* openUrlAction;
    QAction* openSessionAction;
    QAction* saveSessionAsAction;
    QAction* openCommandOutputAction;
    // File > Merge Log Files...: the Merge dialog of the tab bar, enabled
    // while two Log Files or more are open (#890).
    QAction* mergeLogFilesAction;
    // File > Export as CSV...: the export of the view's context menu, for the
    // tab in front; enabled while it has a Log Format recognized (#890).
    QAction* exportAsCsvAction;
    QAction* overviewVisibleAction;
    QAction* lineNumbersVisibleInMainAction;
    QAction* lineNumbersVisibleInFilteredAction;
    QAction* followAction;
    QAction* textWrapAction;
    QAction* showValueNamesAction;
    QAction* matchesOnlyAction;
    QAction* copyAsShownAction;
    QAction* reloadAction;
    QAction* stopAction;
    QAction* editHighlightersAction;
    QAction* optionsAction;
    QAction* showScratchPadAction;
    QAction* commandPaletteAction;
    QAction* showFiltersPanelAction;
    QAction* toggleSidebarAction;
    QAction* toggleChartPanelAction;
    QAction* showFilterFrequencyAction;
    QAction* importChipmunkFiltersAction;
    QAction* showDocumentationAction;
    QAction* projectPageAction;
    QAction* whatsNewAction;
    QAction* aboutAction;
    QAction* aboutQtAction;
    QAction* predefinedFiltersDialogAction;
    QAction* valueNamesDialogAction;
    QAction* regexLabAction;
    QAction* manageTabGroupsAction;
    QAction* reportIssueAction;
    QAction* generateDumpAction;
    QAction* pluginsAction;
    QActionGroup* encodingGroup;
    QAction* addToFavoritesAction;
    QAction* addToFavoritesMenuAction;
    QAction* removeFromFavoritesAction;
    QAction* selectOpenFileAction;
    QAction* recentFilesCleanup;
    QActionGroup* favoritesGroup;
    QActionGroup* openedFilesGroup;
    QActionGroup* highlightersActionGroup = nullptr;

    std::map<QString, QShortcut*> shortcuts_;

    QSystemTrayIcon* trayIcon_;

    QIcon mainIcon_;

    IconLoader iconLoader_;

    static QTranslator mTranslator;
    static QTranslator mQtTranslator;

    // QuickFind widget
    QuickFindWidget quickFindWidget_;

    // Multiplex signals to/from the QuickFindWidget
    QuickFindMux quickFindMux_;

    // The main widget
    TabbedCrawlerWidget mainTabWidget_;

    // Welcome dashboard shown as the permanent first tab
    WelcomeDashboard* welcomeDashboard_ = nullptr;

    TabbedScratchPad scratchPad_;

    FiltersPanel filtersPanel_;

    // Right sidebar dock with tabbed panels
    SidebarDock* sidebarDock_{ nullptr };
    QToolButton* sidebarFloatButton_{ nullptr };
    QToolButton* sidebarCloseButton_{ nullptr };
    QTabWidget* sidebarTabs_{ nullptr };
    static constexpr int SidebarFiltersPanelTab = 0;
    static constexpr int SidebarScratchPadTab = 1;
    // The share of the window the sidebar opens at while no width was saved.
    static constexpr int SidebarDefaultWidthPercent = 27;
    // The width the sidebar opens at, or was last left at while docked; 0
    // while none was saved.
    int sidebarWidth_ = 0;
    // Whether the sidebar was docked open since the window was built.
    bool sidebarWidthApplied_ = false;

    QTemporaryDir tempDir_;
    // Where each Log File decompressed into tempDir_ came from, by the path
    // it is read from: the Session saves that instead (#596), and the recent
    // files, tab names and tab groups know it by that (#609).
    QHash<QString, ArchiveMember> archiveMembers_;
    ArchiveMemberChooser chooseArchiveMembers_;
    // The tab names and groups of a Session File for its Log Files from an
    // archive, applied to each as it opens (#576).
    WindowSnapshot pendingTabLabels_;
    // Decompresses the archives of a restored Session into tempDir_ while the
    // window is in use; declared after it, so that it is gone, and has waited
    // for the decompression under way, before tempDir_ is removed (#610).
    ArchiveMemberDecompression archiveRestores_;
    QPointer<QProgressDialog> archiveRestoreProgress_;
    // The Conversions this window started that have not finished, by the Log
    // File asked for: asked for again meanwhile, it is not converted twice.
    std::map<QString, logsquirl::plugins::ConversionId> conversions_;
    // The content checks this window started that have not finished, by the
    // Log File asked for (#861): asked for again meanwhile, it is not checked
    // twice.
    std::map<QString, logsquirl::plugins::ContentCheckId> contentChecks_;
    // What each tab's Log File was added to the Plugin Host's open Log Files
    // as, until the tab closes (#858). Only looked at when a tab closes: a tab
    // that goes with the window takes its Log File away as it is destroyed.
    std::map<const CrawlerWidget*, logsquirl::plugins::PluginLogFiles::Id> pluginLogFiles_;

    // The window's Regex Lab while it is open; it closes with the window.
    QPointer<RegexLabWindow> regexLab_;

    bool isMaximized_ = false;
    bool isCloseFromTray_ = false;

    // Shown, and waiting for the window system to expose the window before
    // asking for the plugins to load (#303).
    bool waitingForExposure_ = false;

    std::once_flag screenChangesConnect_;

    // The application's one Plugin Catalog and Plugin Host, shared by every
    // window and loaded once, after the first window shows (#303).
    std::shared_ptr<logsquirl::plugins::ApplicationPlugins> plugins_;

    // The Command Source of each tab that has one -- standard input, a
    // command's output -- by the tab's path, its spool file (#575). It goes
    // with the tab.
    std::map<QString, std::unique_ptr<CommandSource>> commandSources_;

    // Shows what plugins contribute, when this window is the one the Plugin
    // Host shows them in: the first window built.
    std::unique_ptr<PluginUiAdapter> pluginUi_;

    // Separator between plugin actions (top) and management actions (bottom).
    QAction* pluginMenuSeparator_ = nullptr;

    // Command palette (Ctrl+Shift+P / Cmd+Shift+P)
    CommandPalette* commandPalette_ = nullptr;
};

#endif
