/*
 * Copyright (C) 2009, 2010, 2011, 2013, 2014, 2015 Nicolas Bonnefon
 * and other contributors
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

#ifndef CRAWLERWIDGET_H
#define CRAWLERWIDGET_H

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>

#include "chartpanel.h"
#include "colorlabelsmanager.h"
#include "filteredview.h"
#include "iconloader.h"
#include "keptsearches.h"
#include "linetypes.h"
#include "loadingstatus.h"
#include "logdata.h"
#include "logfiltereddata.h"
#include "logmainview.h"
#include "logpresentation.h"
#include "openlogfile.h"
#include "overview.h"
#include "pluginlogfiles.h"
#include "predefinedfilters.h"
#include "searchline.h"
#include "searchlinewidget.h"
#include "viewinterface.h"
#include "viewset.h"

#include "logformatdefinition.h"
#include "settingspolicies.h"
#include "timenavigation.h"
#include "valueproposal.h"

class RegexLabWindow;
class LogFormatCatalog;
class LogFormatForPlugins;
namespace logsquirl::plugins {
class PluginLogFileSource;
}
class LogTableView;
class QuickFindPattern;
class SavedSearches;
class QStandardItemModel;
class OverviewWidget;
struct ViewState;

// Implements the central widget of the application.
// It includes both windows, the search line, the info
// lines and various buttons.
class CrawlerWidget : public QSplitter, public QuickFindMuxSelectorInterface, public ViewInterface {
    Q_OBJECT

public:
    // Builds every view of the Log File from everything they show it with,
    // and restores the view context in it, if any (#248).
    explicit CrawlerWidget( const ViewBuild& build, QWidget* parent = nullptr );
    ~CrawlerWidget() override;

    // Get the selected text as a string (from the main window)
    QString getSelectedText() const;
    // True for partial selection
    bool isPartialSelection() const;

    // How the Search Line reads its pattern now: what a Predefined Filter
    // used here is searched with (#660).
    SearchLine::Flags searchFlags() const;

    // The Regex Lab's samples from this Log File (#659): the Log Lines
    // selected in the view the user was last in -- the Filtered View or the
    // Presentation shown -- and those that view shows around its current
    // line, at most count of each, in order.
    logsquirl::vector<LineNumber> selectedLogLines( LinesCount count ) const;
    logsquirl::vector<LineNumber> logLinesAroundCurrentLine( LinesCount count ) const;

    // The text of the first at most count Log Lines selectedLogLines() gives,
    // for a plugin (#663): each read from at most maxBytes of its bytes, and
    // none read after one that was cut -- the last, then -- or after their
    // UTF-8 text passed maxBytes. more says Log Lines were left unread.
    struct SelectedLogLineTexts {
        QStringList lines;
        bool lastCut = false;
        bool more = false;
    };
    SelectedLogLineTexts selectedLogLineTexts( LinesCount count, qint64 maxBytes ) const;

    // How goToLogLine ended.
    enum class LogLineJump {
        Shown,     // Selected in the Presentation shown.
        NotShown,  // The Log File has it, the Presentation shown has no place for it.
        OutOfRange // The Log File has no such line.
    };

    // Selects the Log Line and shows it, as Go to line does, for a plugin
    // (#663): in the Presentation shown, and the nearest line the Filtered
    // View shows in that. Nothing changes, in neither view, when the Log File
    // has no such line, or the Presentation shown has no place for it: the
    // Table View under Matches Only, for a Log Line that is no Match (#1061).
    LogLineJump goToLogLine( LineNumber line );

    // Marks the Log Lines for a plugin, as the user marks them, or removes
    // their Marks (#866): the views and the Session show it as they would
    // the user's. A Log Line past the end, marked already or -- to remove --
    // not marked is skipped.
    void addMarks( std::span<const LineNumber> lines );
    void removeMarks( std::span<const LineNumber> lines );
    // The Marks of the Log File, in its order, as the Session keeps them.
    QList<LineNumber> marks() const;

    // Opens the Search Line's pattern, with the options it reads it with, in
    // the Regex Lab (#661): tied to this tab, matching with the engine its
    // Searches run on, and offering Apply and Cancel. Apply fills the Search
    // Line with the pattern and sets its buttons; it runs the Search only
    // when auto-refresh is on. Cancel or closing the Lab changes nothing.
    // Asked again while it is open, the Lab comes to the front, with the
    // Search Line's pattern of then unless the user edited the pattern in the
    // Lab. It goes with the tab.
    void openSearchInRegexLab();
    // Reads the text of Log Lines, what a Search matches, also off the UI
    // thread: it holds on to the Log File's data for as long as it lives.
    std::function<logsquirl::vector<QString>( const logsquirl::vector<LineNumber>& )>
    logLineTextReader() const;
    // The Log File's data, for a Search of its own that shows what a pattern
    // would find, as Add as Predefined Filter... previews it (#958): held on
    // to for as long as it is.
    std::shared_ptr<const LogData> logDataToSearch() const;
    // What a pattern for such a Search is prepared with, as the tab's own
    // Searches are: the reader of its Log Format's fields, for Field Terms
    // (OpenLogFile::withFieldReader()). Called on the UI thread; holds on to
    // the Open Log File for as long as it is held.
    std::function<RegularExpressionPattern( RegularExpressionPattern )> searchPreparation() const;
    // Where the message of the Log Line lies in it: the body field of the
    // tab's Log Format, a regex one. None without a Log Format, for a Log
    // Line it does not match, and for a format that places no field in the
    // line (JSON, logfmt).
    std::optional<logsquirl::valuenames::LineRange> messageOf( const QString& logLine ) const;
    // The Log File as plugins read its Log Lines, on any thread (#858), and
    // their fields under the Log Format the tab applies (#867): it holds on
    // to the Log File's data for as long as it lives.
    std::shared_ptr<const logsquirl::plugins::PluginLogFileSource> logFileForPlugins() const;
    // What the plugins offer in the context menu of the tab's Text View,
    // Table View and Filtered Views, those of Searches made later included
    // (#859); asked whenever one opens. Without it, the menus have none.
    void setPluginContextMenu( PluginContextMenuSource source );

    // Instructs the widget to select all the text in the window the user
    // is interacting with
    void selectAll();

    // Get the text description of the encoding effectively used,
    // suitable to display to the user.
    QString encodingText() const;

    // The IANA name of the Encoding the Log Lines are decoded in, as last
    // settled: the one chosen, else the one detected (#803).
    QString encodingName() const;

    // The Log File grows no more -- the command or standard input that wrote
    // it has ended (#575): once what it holds is loaded, it is no longer
    // followed, and cannot be again.
    void endFollowing();

    // Whether a load of its Log File has finished successfully in this tab:
    // an interrupted reload then leaves the tab open (#621).
    bool hasLoaded() const
    {
        return hasLoaded_;
    }

    // The window's File > Export as CSV... (#890): what Export as CSV... in
    // the context menu of the view last in focus does -- the Filtered View's
    // when it was, else the Table View's, which holds every Row of the Log
    // File whichever Presentation is shown. Nothing without a Log Format
    // recognized, as the context menus then offer no such entry.
    void exportAsCsv();

    // The selection's text as the view shows it: Copy as Shown.
    QString getSelectedTextAsShown() const;

    // What the window shows of this tab's Log File, and the one way to
    // observe the tab (#944). The window hears only the tab in front, so it
    // reads this once when the tab comes to the front, and what happened
    // meanwhile -- a load that ended, failed or is under way (#540) -- is
    // told by it (#635).
    struct State {
        // How the last load ended, and the failure of a Failed one; none
        // while a load is under way, which has come as far as loadingProgress.
        std::optional<LoadingStatus> loadStatus;
        QString loadFailure;
        int loadingProgress = 0;
        // Whether a load has finished successfully in this tab (hasLoaded()).
        bool hasLoaded = false;
        // How many Log Lines the Log File has, as far as it is loaded.
        LinesCount lineCount;
        // The Log Format recognized, empty when none is.
        QString logFormatName;
        // The Log Line selected last.
        LineNumber selectedLine;
        // Whether the Log File is followed, as its View Set holds it (#558).
        bool follows = false;
        bool textWrap = false;
        // Whether the tab shows Value Names (#647).
        bool valueNamesShown = false;
        // Whether the tab has a Table View (a Log Format recognized), and
        // whether it shows Matches Only (#798).
        bool hasTableView = false;
        bool matchesOnly = false;
        // The Encoding chosen for the Log File, none when it is detected.
        std::optional<int> encodingMib;
        // Why Go to timestamp and the Search Limits given as a time are not
        // available, empty when they are: the Time Navigation.
        QString goToTimestampUnavailable;
        QString searchLimitsByTimeUnavailable;
        // Whether a time lookup of the Time Navigation is under way: it has
        // not answered, and is cancelled by what makes its answer stale.
        bool lookingUpTime = false;
        // How many Filtered View tabs the tab has -- one, and one more for
        // each kept Search -- and the index of the one in front.
        int filteredViewCount = 0;
        int frontFilteredView = 0;
        // The view QuickFind searches now; for the QuickFind mux, which the
        // window still re-points by a direct call (a follow-up of #635).
        const SearchableWidgetInterface* quickFindSearchable = nullptr;
    };
    State state() const;

    // The Policies this Log File's views show and search under, as last
    // handed down by the Session. They are held -- the Watch and QuickFind
    // Policies here, the others by the View Set -- so that a widget can be given what it
    // needs instead of reaching for the settings itself: every view is
    // handed what it needs from these (#184, #242), and this widget's own
    // settings follow (#185).
    const DecorationPolicy& decorationPolicy() const;
    const PresentationPolicy& presentationPolicy() const;
    const QuickFindPolicy& quickFindPolicy() const;
    const WatchPolicy& watchPolicy() const;

    void registerShortcuts();
    // Adds the Filtered View of a kept Search as a tab named text, connected
    // and with its shortcuts; returns the tab's index.
    int addFilteredViewTab( FilteredView* view, const QString& text );

public Q_SLOTS:
    // Stop the asynchoronous loading of the file if one is in progress
    // The file is identified by the view attached to it.
    void stopLoading();
    // Reload the displayed file
    void reload();
    // Set the encoding
    void setEncoding( std::optional<int> mib );
    // Follow the Log File, or leave it: the window's action, a Log File opened
    // to be followed, or any view of it asking. The View Set holds the
    // outcome and hands it to every view; followModeChanged() says it when it
    // is not what was asked or changed.
    void followSet( bool follow );
    // The Table View shows only the Rows of the current Search's Matches, or
    // every Row again (Matches Only, #798): the window's action. Switched
    // on, the Table View is shown. matchesOnlyChanged() says what it is now.
    void setMatchesOnly( bool on );

    void focusSearchEdit();
    void goToLine();
    // Asks for a time and goes to the first Log Line at or after it.
    void goToTimestamp();
    // Ask for a start and an end time, and limit the Search to the Log Lines
    // between them.
    void setSearchLimitsToTimeRange();
    // Limit the Search to N minutes before and after the current Log Line; N
    // is asked for and remembered.
    void setSearchLimitsAroundCurrentLine();

    // Takes what a tab brought to the front shows afresh -- the Search
    // history, which another tab may have added to, and the status of its
    // data. No configuration: that reaches every open Log File when it
    // changes, whichever tab is in front (#245).
    void broughtToFront();

    // The checks of the Filters panel made in this tab, as the panel's
    // checkedKeys() gave them: the panel shows them while the tab is in
    // front (#984). None in a new tab; those saved with the Session in a
    // restored one (#985).
    const QStringList& filterChecks() const
    {
        return filterChecks_;
    }
    void setFilterChecks( const QStringList& keys )
    {
        filterChecks_ = keys;
    }

    // Which Filter Groups and sections of the Filters panel are expanded in
    // this tab, as the panel's expansion() gave it: the panel shows it while
    // the tab is in front. Empty in a new tab and after a restart, where the
    // panel's rule decides; never saved (#999).
    const QHash<QString, bool>& filterExpansion() const
    {
        return filterExpansion_;
    }
    void setFilterExpansion( const QHash<QString, bool>& expansion )
    {
        filterExpansion_ = expansion;
    }

    // QuickFind is being entered: remember which view had the focus, the
    // Filtered View or a Presentation, so QuickFind searches it while the
    // QuickFind bar has the focus.
    void enteringQuickFind();
    // QuickFind is being closed: the view that had the focus gets it back.
    void exitingQuickFind();

    // Paints every view of this Log File again with the Highlighter Sets now
    // active. A Highlighter Set is user data, not a setting, so nothing is
    // read from the Configuration.
    void applyHighlighterSetChange();

    // Makes every view of this Log File read the Log Lines it shows again,
    // after the Log File's Decoding Policy was replaced.
    void applyDecodingPolicyChange();

public:
    // The object names of the child widgets a user works with, by which a
    // test or the benchmark mode finds them to drive them as a user does
    // (#669, #945).
    struct ChildName {
        static constexpr auto SearchLine = "searchLine";
        static constexpr auto TextView = "textView";
        static constexpr auto TableView = "tableView";
        static constexpr auto TableViewToggle = "tableViewToggle";
        // The stack showing one Presentation, the Text View or the Table View.
        static constexpr auto Presentations = "presentations";
        // The tabs of the Filtered Views, one for each Search.
        static constexpr auto FilteredViewTabs = "filteredViewTabs";
        static constexpr auto ChartPanel = "chartPanel";
    };

protected:
    // Implementation of the ViewInterface functions
    void doApplyChange( const ViewChange& change ) override;
    std::shared_ptr<const ViewContextInterface> doGetViewContext( void ) const override;

    // Implementation of the mux selector interface
    // (for dispatching QuickFind to the right widget): the Filtered View when
    // it has or had the focus, else the Presentation shown, the Text View or
    // the Table View. The Presentation not shown is never searched.
    SearchableWidgetInterface* doGetActiveSearchable() const override;
    std::vector<QObject*> doGetAllSearchables() const override;

Q_SIGNALS:
    // Sent to signal the client load has progressed,
    // passing the completion percentage.
    void loadingProgressed( int progress );
    // Sent to the client when the loading has finished
    // whether successful or not, with the failure of a Failed load. The
    // window learns how the last load ended when the tab comes to the front
    // from state() (#540, #635).
    void loadingFinished( LoadingStatus status, QString failure );
    // Sent when text wrap mode is enabled/disabled
    void textWrapSet( bool checked );
    // Sent when the View menu's Show Value Names switched for this tab: the
    // Text View and every Filtered View show them or not (#647).
    void valueNamesShownSet( bool shown );
    // Sent up when the Log File is now followed or not, as the View Set
    // holds it; the window's action mirrors it (#558).
    void followModeChanged( bool follow );
    // Sent up when the Table View switched Matches Only on or off, as it
    // holds it; the window's action mirrors it (#798).
    void matchesOnlyChanged( bool on );
    // Sent up when the current line number is updated
    void newSelection( LineNumber startLine, LinesCount nLines, LineColumn startCol,
                       LineLength nSymbols );
    // Sent up when Highlight this... was chosen in the Text View or a
    // Filtered View (#896), as AbstractLogView::highlightThisRequested.
    void highlightThisRequested( const QString& selectedText, const QString& logLine );
    // Sent up when Add as Predefined Filter... was chosen in the Text View or
    // a Filtered View (#897), as AbstractLogView::addAsPredefinedFilterRequested:
    // the selection, read as plain text.
    void addAsPredefinedFilterRequested( const QString& selectedText );
    // Sent up when Add as Predefined Filter... was chosen in the Search Line's
    // context menu (#982): its pattern, read as its buttons, searchLineFlags,
    // say -- a regex when its regex button is on -- and the dialog tells which
    // of them the filter does not keep (#983).
    void addSearchAsPredefinedFilterRequested( const QString& pattern,
                                               const SearchLine::Flags& searchLineFlags );

    void sendToScratchpad( QString );
    void replaceDataInScratchpad( QString );

    // Sent up when Name this value... was chosen in the Text View or a
    // Filtered View (#883), as AbstractLogView::nameValueRequested.
    void nameValueRequested( const QString& logLine, qsizetype start, qsizetype length );
    // Sent up when Show Value Names was switched, or Edit Value Names...
    // chosen, in the Value Names submenu of a view's context menu (#997).
    void showValueNamesRequested( bool shown );
    void editValueNamesRequested();

    // Sent when the data status (whether new not seen data are
    // available) has changed
    void dataStatusChanged( DataStatus status );

    // Sent up when the current filtered view has been changed
    void filteredViewChanged();

    // The Log File is read in another Encoding now, chosen or detected by a
    // load: encodingName() names it (#803).
    void encodingChanged();

    // The Log Lines changed, for the plugins (#858): Log Lines were added at
    // the end (Appended), or the Log File was loaded anew or reads
    // differently, in another Encoding or under another Decoding Policy, or
    // its fields under another Log Format, or none (#867) (Replaced).
    // lineCount is how many Log Lines it has now.
    void logLinesChanged( LinesCount lineCount, logsquirl::plugins::PluginLogLinesChange change );

    // The current Search progressed, completed or failed, as the Search Line
    // and the views were just told: for the benchmark mode, which times a
    // Search (#668). Nothing in the application listens.
    void searchProgressed( const SearchSession::State& state );
    // Every Search restored with the tab's view context has finished running
    // once its Log File loaded, or none had a pattern to run (#704). Told
    // once.
    void restoredSearchesFinished();

    // A short note for the status bar.
    void statusMessage( QString message );

public Q_SLOTS:
    // Apply a list of predefined filters as the current search pattern.
    void setSearchPatternFromPredefinedFilters( const QList<PredefinedFilter>& filters );
    // Runs the Search with the Predefined Filter as its pattern, whether or
    // not the Search runs on a change of its pattern: the user asked for it
    // (#897).
    void searchWithPredefinedFilter( const PredefinedFilter& filter );

private Q_SLOTS:
    // Offers a Value Count of each capture group of the current Search.
    void fillCountValuesMenu();

    // Start a new Search with what the Search Line says; with keepResults the
    // current one is kept, and the new one gets a tab of its own.
    void startNewSearch( bool keepResults );
    // Stop the currently ongoing search (if one exists)
    void stopSearch();
    void loadIcons();
    // Called when new data must be displayed in the filtered window.
    void updateFilteredView( SearchSession::State state );
    // Called when a new line has been selected in the filtered view,
    // to instruct the main view to jump to the matching line.
    void jumpToMatchingLine( LineNumber logLine, LinesCount nLines, LineColumn startCol,
                             LineLength nSymbols );
    // Mark Log Lines from a Presentation or a Filtered View.
    void markLinesFromMain( const logsquirl::vector<LineNumber>& lines );

    // Shows what a finished load brought, as the Open Log File followed it.
    // A Failed load is reported to the window, which offers to report it.
    void loadingFinishedHandler( const OpenLogFile::LoadFinished& load );
    // Shows that the Log File was truncated on disk. A failure to check the
    // file is offered to be reported.
    void truncatedHandler( const QString& failure );

    // The Search Line's buttons say flags now, previous before: a changed
    // reading of the pattern stops the auto-refresh of the Search that ran
    // with the old one, and auto-refresh goes to the Open Log File.
    void searchFlagsChangedHandler( const SearchLine::Flags& flags,
                                    const SearchLine::Flags& previous );

    // Called when the user change the visibility combobox
    void changeFilteredViewVisibility( int index );

    // Selects the entry of the visibility combobox that shows visibility.
    void selectVisibility( FilteredView::Visibility visibility );

    // Called when the user add the string to the search
    void addToSearch( const QString& string );
    // The user asked, from a cell of the Table View, to narrow the Search to
    // the Log Lines whose field named column has the value (#798): a Field
    // Term joins the pattern, the logical combination switched on, and the
    // Search runs.
    void searchValueInColumn( const QString& column, const QString& value );

    // Called when the user replaces the search with the selection string
    void replaceSearch( const QString& string );

    // Called when the user excludes selection string from search
    // works only in boolean combination mode
    void excludeFromSearch( const QString& string );

    void clearSearchHistory();
    void editSearchHistory();

    // Add as Predefined Filter... of the Search Line (#982): its pattern as
    // it stands, read as the regex button says.
    void addSearchAsPredefinedFilter();

    // Search Context Menu
    void showSearchContextMenu();

    // Called when a match is hovered on in the filtered view, with its Log Line
    void mouseHoveredOverMatch( LineNumber line );

    // Called when there was activity in the views
    void activityDetected();

    void setSearchLimits( LineNumber startLine, LineNumber endLine );
    void clearSearchLimits();

private:
    // What the Time Navigation reads, and where what it finds goes: the
    // Search Limits through this widget to the Open Log File.
    TimeNavigation::Source timeNavigationSource() const;
    TimeNavigation::Sink timeNavigationSink();
private Q_SLOTS:

    void addColorLabelToSelection( size_t label );
    void addNextColorLabelToSelection();
    void clearColorLabels();

    // Toggle between text view and table view (if a Log Format was recognized)
    void toggleTableView();

public Q_SLOTS:
    void toggleChartPanel();
    // Create chart series from the current search filter patterns and show
    // them in the chart panel.
    void showFilterFrequency();
    // Show a Value Count of the Log Format field in the chart panel.
    void countFieldValues( const QString& fieldName );
    // Show a Value Count of a capture group of the current Search in the chart
    // panel, over the Log Lines the Search matches.
    void countSearchGroupValues( int group );
    // Shows the chart panel and opens the Chart Series dialog proposing a
    // series of the number in the range of the raw Log Line, which Chart this
    // value... of the Text View or a Filtered View asked for (#898).
    void chartValue( const QString& logLine, qsizetype start, qsizetype length );
    // Start a Search for the value, as literal text.
    void searchForValue( const QString& value );

private Q_SLOTS:

    // Makes the Search of the tab brought to the front current.
    void changeFilteredView( int tabIndex );
    // Drops the Search of the tab closed, unless it is the last one.
    void closeFilteredView( int tabIndex );

private:
    // Private functions
    void setup();

    // What a changed Watch Policy does to this Log File's views.
    void applyWatchPolicy( const WatchPolicy& policy );
    // Reads what has no Policy -- the font, the shortcuts, the length of the
    // Search history -- again.
    void rereadSettingsWithoutPolicy();
    // Restores the view context saved with the Session, once the views are
    // built.
    void restoreViewContext( const QString& viewContext );
    // Rebuilds the Searches of a view context, a tab each, and runs them.
    void restoreSearches( const ViewState& state );
    // The text of the tab of a Filtered View showing a Search for pattern.
    static QString searchTabText( const QString& pattern );

    void setShortcuts();
    // Replaces the current Search with the one the Search Line asks for.
    void replaceCurrentSearch();
    // Shows a Search just requested, or its invalid pattern.
    void showSearchRequested( const SearchSession::State& state );
    // Makes the Filtered View ready for a new Search's results.
    void prepareForNewSearch();
    void updateSearchCombo();
    // Tells whom the Session handed over of a change this Log File's views
    // wrote themselves, so that it reaches every open Log File.
    void reportChange( Changed change );
    // The view QuickFind searches, Select All selects in and Esc focuses (see
    // doGetActiveSearchable()).
    QWidget* activeView() const;
    // Whether the Filtered View has the focus, or had it when QuickFind was
    // entered and the Presentation shown has not taken it since.
    bool filteredViewIsActive() const;
    // Whether the Filtered View was the view last in focus in this window,
    // even while another window -- the Regex Lab -- is active.
    bool filteredViewWasLastFocused() const;
    // The Presentation the upper pane shows, as a widget.
    QWidget* shownPresentation() const;
    // The Search Line says what is known of the Search, which does not run:
    // the Matches the Filtered View holds (#406).
    void printSearchInfoMessage();
    void changeDataStatus( DataStatus status );
    // Describes the Encoding the Open Log File settled on.
    void updateEncodingText();
    // The Open Log File reads in another Encoding: the Log Lines are read and
    // extracted for the chart again.
    void applyEncodingChange();
    // The Log Lines decode differently: the chart drops the points extracted
    // before and extracts them all again.
    void restartChartExtraction();
    void changeTopViewSize( int32_t delta );

    // Asks the Search Line for the Search once the edit it answered runNow
    // for is shown (#538).
    void runEditedPattern( bool runNow );

    void resetStateOnSearchPatternChanges();

    void updateColorLabels( const ColorLabelsManager::QuickHighlightersCollection& labels );

    void connectAllFilteredViewSlots( FilteredView* view );

    // The Filtered View of the current Search, the one in the front tab.
    FilteredView* currentFilteredView() const;
    // Builds the Filtered View a Search is shown in; the Kept Searches add it
    // to the View Set.
    FilteredView* buildFilteredView( LogFilteredData* search );

    void saveSplitterSizes() const;

    void changeFontSize( bool increase );

    // The font Log Lines are drawn in, assembled from the settings -- no
    // kerning, fixed pitch, the antialias strategy and bold. This is the one
    // place that font is put together: no view reads it for itself, the View
    // Set hands it to every view.
    static QFont configuredFont();

    // Shows the Log Format the Open Log File just recognized, if any. Only
    // ever called from the load-finished path.
    void showRecognizedFormat();

    // Forget the recognized Log Format, back in the text view.
    void resetLogFormat();

    // Show the Table View in the upper pane, or else the Text View.
    void showPresentation( bool tableView );

    // Both Presentations, the one shown and the one not.
    std::array<LogPresentation*, 2> presentations() const;

    // Connect a Presentation: its selection, and the signals every view
    // shares.
    template <class Presentation>
    void connectPresentation( Presentation* presentation );

    // Connect the signals every view of the Log File emits alike -- both
    // Presentations and every Filtered View -- to the same slots (ADR 0003).
    // A signal added to the set is connected here, once. What only one kind
    // of view emits, and what a selection means, is connected with that kind.
    template <class View>
    void connectSharedSignals( View* view );

    // Called when a Presentation is on a new Log Line. Only the one shown
    // reports; the Presentations not shown follow it.
    void updateLineNumberHandler( const LogPresentation& reporter, LineNumber line,
                                  LinesCount nLines, LineColumn startCol, LineLength nSymbols );

    IconLoader iconLoader_;

    SavedSearches* savedSearches_ = nullptr;

    // The Log File this widget shows: its log data, its current Search, and
    // what they do as the Log File changes on disk.
    std::shared_ptr<OpenLogFile> openLogFile_;

    // Matches overview
    Overview overview_;

    std::shared_ptr<QuickFindPattern> quickFindPattern_;

    LogMainView* logMainView_ = nullptr;
    // One tab for each of the Kept Searches.
    QTabWidget* tabbedFilteredView_ = nullptr;

    OverviewWidget* overviewWidget_;

    QComboBox* visibilityBox_;
    QStandardItemModel* visibilityModel_;

    // The Search's pattern, the buttons that say how it is read and what the
    // line says about it (#399), shown in a widget of its own that this one
    // exchanges values and signals with (#638).
    SearchLineWidget* searchLine_ = nullptr;
    // The Search Line's context menu: the pattern edit's own entries and
    // this widget's.
    QMenu* searchLineContextMenu_ = nullptr;
    // Its entries, one per capture group of the current Search, are made when
    // the menu is shown.
    QMenu* countValuesMenu_ = nullptr;
    // Add as Predefined Filter... of it, enabled while there is a pattern.
    QAction* addSearchAsPredefinedFilterAction_ = nullptr;
    // See filterChecks().
    QStringList filterChecks_;
    // See filterExpansion().
    QHash<QString, bool> filterExpansion_;
    // The Regex Lab the Search Line's pattern is open in, if any.
    QPointer<RegexLabWindow> searchRegexLab_;
    // The pattern the Lab was last given from the Search Line: while the Lab
    // still has it, asking for the Lab again gives it the Search Line's
    // pattern of then.
    RegularExpressionPattern searchRegexLabOpenedWith_;

    std::map<QString, QShortcut*> shortcuts_;

    // Reference to the QuickFind Pattern (not owned)

    // The view that had the focus when QuickFind was entered; a kept
    // Search's Filtered View can be closed meanwhile.
    QPointer<QWidget> qfSavedFocus_;

    // the current dataStatus (whether we have new, not seen, data)
    DataStatus dataStatus_ = DataStatus::OLD_DATA;

    // Last main line number received
    LineNumber currentLineNumber_;

    // Whether a selection is being passed between the Table View and the
    // Filtered View, so neither passes it back.
    bool syncingSelection_ = false;

    // Current number of matches
    LinesCount nbMatches_;

    // The status of the last load, which the window reads in state() when
    // this tab is brought to the front (#540): none while a load is under way,
    // whose progress is kept instead, and the failure of a Failed one.
    std::optional<LoadingStatus> lastLoadStatus_;
    // The Table View's Sort Order when the Log File was truncated, which
    // forgot the Log Format, as the column's name and the direction: sorted
    // by again once a Log Format is recognized.
    std::optional<std::pair<QString, Qt::SortOrder>> sortOrderAcrossTruncation_;
    QString lastLoadFailure_;
    bool hasLoaded_ = false;
    int loadingProgress_ = 0;

    // The Scroll Position of the text view restored with the Session, until
    // the first load of the Log File is done and it can stand there; saved
    // as it was restored until then (#559).
    OptionalLineNumber scrollPositionToRestore_;

    QString encodingText_;

    ColorLabelsManager colorLabelsManager_;

    ChartPanel* chartPanel_ = nullptr;

    // Every view of this Log File, and what all of them show alike: the
    // Decoration and Presentation Policies, the follow allowance,
    // the font, the Color Labels, the Search Limits and the current Search's
    // pattern.
    ViewSet viewSet_;

    // Every Search of this Log File, each shown in a tab of its own; which
    // one is current reaches every view through the View Set. Declared after
    // the View Set, which it hands the current Search.
    KeptSearches keptSearches_;

    // Whether this Log File may be followed.
    WatchPolicy watchPolicy_;
    // Whether following ended for good with endFollowing().
    bool followEnded_ = false;
    // How the Search line reads a pattern, and a saved view context's
    // regexp flag. No view reads it: the window's QuickFind takes it from
    // the Session (#563).
    QuickFindPolicy quickFindPolicy_;

    // Whom a change the views write themselves is told to: the Session.
    std::function<void( Changed )> changeReport_;

    // The Log Format the Table View shows, if any: the one the Open Log File
    // recognized, kept alive for the Table View until it is handed another.
    std::shared_ptr<const LogFormatDefinition> recognizedFormat_;
    // The same Log Format for the plugins, which read the fields of the Log
    // Lines on their own threads (#867): set as a load finishes, and as the
    // Log Format is forgotten. Shared with what they read through.
    std::shared_ptr<LogFormatForPlugins> logFormatForPlugins_;
    // Go to timestamp and the Search Limits by time: this widget only
    // forwards to it and tells it what makes a running lookup stale (#636).
    TimeNavigation timeNavigation_{ [ this ] { return timeNavigationSource(); },
                                    timeNavigationSink(), TimeNavigation::dialogPrompt( this ) };

    // The upper pane shows either the text view or the Table View
    QStackedWidget* mainViewStack_ = nullptr;
    LogTableView* logTableView_ = nullptr;
    QToolButton* tableViewToggle_ = nullptr;
    // The Presentation the upper pane shows: logMainView_ or logTableView_
    LogPresentation* presentation_ = nullptr;

    // What the plugins offer in the views' context menus (#859).
    PluginContextMenuSource pluginContextMenu_;
    // What each view asks as its context menu opens: pluginContextMenu_ as
    // it is then.
    PluginContextMenuSource pluginContextMenuOfViews();
};

#endif
