/*
 * Copyright (C) 2009, 2010, 2011, 2013, 2015 Nicolas Bonnefon and other
 * contributors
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

#ifndef LOGSQUIRL_CONFIGURATION_H
#define LOGSQUIRL_CONFIGURATION_H

#include <QColor>
#include <QFont>
#include <QSettings>
#include <optional>
#include <qcolor.h>
#include <string>
#include <string_view>
#include <vector>

#include "persistable.h"
#include "regexpengine.h"
#include "searchregexptype.h"

static constexpr int MAX_RECENT_FILES = 25;

// A command line run for its output, as the recent commands remember it: the
// line the user typed, the folder it ran in and whether its standard error
// went into the tab with its output (#575).
struct RecentCommand {
    QString commandLine;
    // Empty: the user's home folder.
    QString workingFolder;
    bool includeStandardError = true;

    bool operator==( const RecentCommand& ) const = default;
};

// What Log Lines do with their ANSI color sequences (#573). Stored as its
// numeric value, so the order is fixed.
enum class AnsiColorSequences {
    // Shown as characters, as the Log File holds them.
    ShowAsText,
    // Removed from every Log Line, for display and Search alike.
    Hide,
    // Removed as under Hide, and the Text View paints the colors they ask for.
    ShowColors,
};

// Configuration class containing everything in the "Settings" dialog
class Configuration final : public Persistable<Configuration> {
public:
    static const char* persistableName()
    {
        return "Configuration";
    }
    Configuration();

    // Accesses the main font used for display
    QFont mainFont() const;
    void setMainFont( QFont newFont );

    // The main font as one line of text, for the log: the font the request
    // resolves to, which is what the desktop application draws with. Only an
    // application with a font database can answer that; a command line tool
    // has none and must not reach for one, so there it names the font asked
    // for instead (#345).
    static QString mainFontInWords( const QFont& font );

    QString language() const
    {
        return language_;
    }

    void setLanguage( QString lang )
    {
        language_ = std::move( lang );
    }

    // Accesses the regexp types
    SearchRegexpType mainRegexpType() const
    {
        return mainRegexpType_;
    }
    SearchRegexpType quickfindRegexpType() const
    {
        return quickfindRegexpType_;
    }
    bool isQuickfindIncremental() const
    {
        return quickfindIncremental_;
    }
    void setMainRegexpType( SearchRegexpType type )
    {
        mainRegexpType_ = type;
    }
    void setQuickfindRegexpType( SearchRegexpType type )
    {
        quickfindRegexpType_ = type;
    }
    void setQuickfindIncremental( bool isIncremental )
    {
        quickfindIncremental_ = isIncremental;
    }

    // "Advanced" settings
    bool anyFileWatchEnabled() const
    {
        return nativeFileWatchEnabled() || pollingEnabled();
    }

    bool nativeFileWatchEnabled() const
    {
        return nativeFileWatchEnabled_;
    }
    void setNativeFileWatchEnabled( bool enabled )
    {
        nativeFileWatchEnabled_ = enabled;
    }
    bool pollingEnabled() const
    {
        return pollingEnabled_;
    }
    void setPollingEnabled( bool enabled )
    {
        pollingEnabled_ = enabled;
    }
    int pollIntervalMs() const
    {
        return pollIntervalMs_;
    }
    void setPollIntervalMs( int interval )
    {
        pollIntervalMs_ = interval;
    }

    bool fastModificationDetection() const
    {
        return fastModificationDetection_;
    }

    void setFastModificationDetection( bool fastDetection )
    {
        fastModificationDetection_ = fastDetection;
    }

    bool loadLastSession() const
    {
        return loadLastSession_;
    }
    void setLoadLastSession( bool enabled )
    {
        loadLastSession_ = enabled;
    }
    bool followFileOnLoad() const
    {
        return followFileOnLoad_;
    }
    void setFollowFileOnLoad( bool enabled )
    {
        followFileOnLoad_ = enabled;
    }
    bool allowMultipleWindows() const
    {
        return allowMultipleWindows_;
    }
    void setAllowMultipleWindows( bool enabled )
    {
        allowMultipleWindows_ = enabled;
    }

    bool confirmTabClose() const
    {
        return confirmTabClose_;
    }
    void setConfirmTabClose( bool enabled )
    {
        confirmTabClose_ = enabled;
    }

    // Whether a drop of two or more Log Files opens the Merge dialog, which
    // offers to merge them, instead of opening each in its own tab (#1021).
    bool offerMergeOnDrop() const
    {
        return offerMergeOnDrop_;
    }
    void setOfferMergeOnDrop( bool enabled )
    {
        offerMergeOnDrop_ = enabled;
    }

    // perf settings
    bool useParallelSearch() const
    {
        return useParallelSearch_;
    }
    void setUseParallelSearch( bool enabled )
    {
        useParallelSearch_ = enabled;
    }
    bool useSearchResultsCache() const
    {
        return useSearchResultsCache_;
    }
    void setUseSearchResultsCache( bool enabled )
    {
        useSearchResultsCache_ = enabled;
    }
    unsigned searchResultsCacheLines() const
    {
        return searchResultsCacheLines_;
    }
    void setSearchResultsCacheLines( unsigned lines )
    {
        searchResultsCacheLines_ = lines;
    }
    int indexReadBufferSizeMb() const
    {
        return indexReadBufferSizeMb_;
    }
    void setIndexReadBufferSizeMb( int bufferSizeMb )
    {
        indexReadBufferSizeMb_ = bufferSizeMb;
    }
    int searchReadBufferSizeLines() const
    {
        return searchReadBufferSizeLines_;
    }
    void setSearchReadBufferSizeLines( int lines )
    {
        searchReadBufferSizeLines_ = lines;
    }
    int searchThreadPoolSize() const
    {
        return searchThreadPoolSize_;
    }
    void setSearchThreadPoolSize( int threads )
    {
        searchThreadPoolSize_ = threads;
    }
    bool keepFileClosed() const
    {
        return keepFileClosed_;
    }
    void setKeepFileClosed( bool shouldKeepClosed )
    {
        keepFileClosed_ = shouldKeepClosed;
    }
    bool useCompressedIndex() const
    {
        return useCompressedIndex_;
    }
    void setUseCompressedIndex( bool useCompressedIndex )
    {
        useCompressedIndex_ = useCompressedIndex;
    }

    bool useIndexCache() const
    {
        return useIndexCache_;
    }
    void setUseIndexCache( bool useCache )
    {
        useIndexCache_ = useCache;
    }

    int indexCacheMaxSizeMb() const
    {
        return indexCacheMaxSizeMb_;
    }
    void setIndexCacheMaxSizeMb( int sizeMb )
    {
        indexCacheMaxSizeMb_ = sizeMb;
    }

    // The platform's cache location for Index cache files. Not a stored
    // setting and not user-editable: it is derived from the environment,
    // and this is its one definition.
    QString indexCacheDirectory() const;

    RegexpEngine regexpEngine() const
    {
        return regexpEngine_;
    }

    void setRegexpEngine( RegexpEngine engine )
    {
        regexpEngine_ = engine;
    }

    // Accessors
    bool versionCheckingEnabled() const
    {
        return enableVersionChecking_;
    }
    void setVersionCheckingEnabled( bool enabled )
    {
        enableVersionChecking_ = enabled;
    }

    // Whether the user opted in to beta update notifications
    bool betaVersionCheckingEnabled() const
    {
        return enableBetaVersionChecking_;
    }
    void setBetaVersionCheckingEnabled( bool enabled )
    {
        enableBetaVersionChecking_ = enabled;
    }

    // View settings
    bool isOverviewVisible() const
    {
        return overviewVisible_;
    }
    void setOverviewVisible( bool isVisible )
    {
        overviewVisible_ = isVisible;
    }
    bool mainLineNumbersVisible() const
    {
        return lineNumbersVisibleInMain_;
    }
    bool filteredLineNumbersVisible() const
    {
        return lineNumbersVisibleInFiltered_;
    }
    bool minimizeToTray() const
    {
        return minimizeToTray_;
    }
    QString style() const
    {
        return style_;
    }
    void setMainLineNumbersVisible( bool lineNumbersVisible )
    {
        lineNumbersVisibleInMain_ = lineNumbersVisible;
    }
    void setFilteredLineNumbersVisible( bool lineNumbersVisible )
    {
        lineNumbersVisibleInFiltered_ = lineNumbersVisible;
    }
    void setMinimizeToTray( bool minimizeToTray )
    {
        minimizeToTray_ = minimizeToTray;
    }

    // Number of context lines shown around matches in the filtered view (0 = off).
    int contextLinesCount() const
    {
        return contextLinesCount_;
    }
    void setContextLinesCount( int count )
    {
        contextLinesCount_ = count;
    }

    void setStyle( const QString& style )
    {
        style_ = style;
    }

    bool enableLogging() const
    {
        return enableLogging_;
    }
    int loggingLevel() const
    {
        return loggingLevel_;
    }

    void setEnableLogging( bool enableLogging )
    {
        enableLogging_ = enableLogging;
    }
    void setLoggingLevel( int level )
    {
        loggingLevel_ = level;
    }

    // Default settings for new views
    bool isSearchAutoRefreshDefault() const
    {
        return searchAutoRefresh_;
    }
    void setSearchAutoRefreshDefault( bool autoRefresh )
    {
        searchAutoRefresh_ = autoRefresh;
    }
    bool isSearchIgnoreCaseDefault() const
    {
        return searchIgnoreCase_;
    }
    void setSearchIgnoreCaseDefault( bool ignoreCase )
    {
        searchIgnoreCase_ = ignoreCase;
    }
    bool isSearchLogicalCombiningDefault() const
    {
        return searchLogicalCombining_;
    }
    void setSearchLogicalCombiningDefault( bool logicalCombining )
    {
        searchLogicalCombining_ = logicalCombining;
    }
    QList<int> splitterSizes() const
    {
        return splitterSizes_;
    }
    void setSplitterSizes( QList<int> sizes )
    {
        splitterSizes_ = std::move( sizes );
    }
    // The N of "Search Limits around the current Log Line: +-N minutes".
    int searchWindowMinutes() const
    {
        return searchWindowMinutes_;
    }
    void setSearchWindowMinutes( int minutes )
    {
        searchWindowMinutes_ = minutes;
    }

    bool extractArchives() const
    {
        return extractArchives_;
    }
    void setExtractArchives( bool extract )
    {
        extractArchives_ = extract;
    }

    bool extractArchivesAlways() const
    {
        return extractArchivesAlways_;
    }
    void setExtractArchivesAlways( bool extract )
    {
        extractArchivesAlways_ = extract;
    }

    // The most a compressed Log File, or an archive as a whole, is
    // decompressed to, in MB (#816).
    int decompressionBudgetMb() const
    {
        return decompressionBudgetMb_;
    }
    void setDecompressionBudgetMb( int sizeMb )
    {
        decompressionBudgetMb_ = sizeMb;
    }

    bool verifySslPeers() const
    {
        return verifySslPeers_;
    }
    void setVerifySslPeers( bool verify )
    {
        verifySslPeers_ = verify;
    }

    // The Team Folder: on or off, the repository it clones and the folder
    // inside it that holds the groups.
    bool teamFolderEnabled() const
    {
        return teamFolderEnabled_;
    }
    void setTeamFolderEnabled( bool enabled )
    {
        teamFolderEnabled_ = enabled;
    }
    QString teamFolderUrl() const
    {
        return teamFolderUrl_;
    }
    void setTeamFolderUrl( QString url )
    {
        teamFolderUrl_ = std::move( url );
    }
    QString teamFolderSubfolder() const
    {
        return teamFolderSubfolder_;
    }
    void setTeamFolderSubfolder( QString subfolder )
    {
        teamFolderSubfolder_ = std::move( subfolder );
    }

    bool forceFontAntialiasing() const
    {
        return forceFontAntialiasing_;
    }
    void setForceFontAntialiasing( bool force )
    {
        forceFontAntialiasing_ = force;
    }

    bool useBoldFont() const
    {
        return useBoldFont_;
    }
    void setUseBoldFont( bool bold )
    {
        useBoldFont_ = bold;
    }

    bool enableQtHighDpi() const
    {
        return enableQtHighDpi_;
    }
    void setEnableQtHighDpi( bool enable )
    {
        enableQtHighDpi_ = enable;
    }

    int scaleFactorRounding() const
    {
        return scaleFactorRounding_;
    }
    void setScaleFactorRounding( int rounding )
    {
        scaleFactorRounding_ = rounding;
    }

    bool mainSearchHighlight() const
    {
        return enableMainSearchHighlight_;
    }
    void setEnableMainSearchHighlight( bool enable )
    {
        enableMainSearchHighlight_ = enable;
    }

    bool variateMainSearchHighlight() const
    {
        return enableMainSearchHighlightVariance_;
    }
    void setVariateMainSearchHighlight( bool enable )
    {
        enableMainSearchHighlightVariance_ = enable;
    }

    QColor mainSearchBackColor() const
    {
        return mainSearchBackColor_;
    }
    void setMainSearchBackColor( QColor color )
    {
        mainSearchBackColor_ = color;
    }

    QColor qfBackColor() const
    {
        return qfBackColor_;
    }
    void setQfBackColor( QColor color )
    {
        qfBackColor_ = color;
    }

    bool qfIgnoreCase() const
    {
        return qfIgnoreCase_;
    }
    void setQfIgnoreCase( bool ignore )
    {
        qfIgnoreCase_ = ignore;
    }

    std::map<std::string, QStringList> shortcuts() const
    {
        return shortcuts_;
    }
    void setShortcuts( const std::map<std::string, QStringList>& shortcuts )
    {
        shortcuts_ = shortcuts;
    }

    bool allowFollowOnScroll() const
    {
        return allowFollowOnScroll_;
    }
    void setAllowFollowOnScroll( bool enable )
    {
        allowFollowOnScroll_ = enable;
    }

    // Fast scroll: multiply scroll speed when Alt (Option) is held
    bool fastScrollEnabled() const
    {
        return fastScrollEnabled_;
    }
    void setFastScrollEnabled( bool enable )
    {
        fastScrollEnabled_ = enable;
    }
    int fastScrollMultiplier() const
    {
        return fastScrollMultiplier_;
    }
    void setFastScrollMultiplier( int multiplier )
    {
        fastScrollMultiplier_ = multiplier;
    }

    bool useTextWrap() const
    {
        return useTextWrap_;
    }
    void setUseTextWrap( bool enable )
    {
        useTextWrap_ = enable;
    }

    // Whether a tab starts showing Value Names (#647); the View menu turns
    // them on and off per tab afterwards.
    bool showValueNames() const
    {
        return showValueNames_;
    }
    void setShowValueNames( bool show )
    {
        showValueNames_ = show;
    }

    bool autoRunSearchOnPatternChange() const
    {
        return autoRunSearchOnPatternChange_;
    }
    void setAutoRunSearchOnPatternChange( bool enable )
    {
        autoRunSearchOnPatternChange_ = enable;
    }

    bool optimizeForNotLatinEncodings() const
    {
        return optimizeForNotLatinEncodings_;
    }
    void setOptimizeForNotLatinEncodings( bool enable )
    {
        optimizeForNotLatinEncodings_ = enable;
    }

    AnsiColorSequences ansiColorSequences() const
    {
        return ansiColorSequences_;
    }
    void setAnsiColorSequences( AnsiColorSequences ansiColorSequences )
    {
        ansiColorSequences_ = ansiColorSequences;
    }

    // The separator and the header row the last CSV export used: a comma,
    // a semicolon or a tab.
    QChar csvSeparator() const;
    void setCsvSeparator( QChar separator );
    bool csvHeader() const
    {
        return csvHeader_;
    }
    void setCsvHeader( bool header )
    {
        csvHeader_ = header;
    }

    // The id of the Filter Group Add as Predefined Filter... added to last,
    // proposed the next time (#955); empty for none yet.
    QString lastFilterGroupId() const
    {
        return lastFilterGroupId_;
    }
    void setLastFilterGroupId( const QString& id )
    {
        lastFilterGroupId_ = id;
    }

    // The id of the Naming Group Name This Value named a value in last,
    // proposed the next time (#956); empty for none yet.
    QString lastNamingGroupId() const
    {
        return lastNamingGroupId_;
    }
    void setLastNamingGroupId( const QString& id )
    {
        lastNamingGroupId_ = id;
    }

    // The id of the Highlighter Set Add as Predefined Filter's Also highlight
    // it added to last, proposed the next time (#986); empty for none yet.
    QString lastHighlighterSetId() const
    {
        return lastHighlighterSetId_;
    }
    void setLastHighlighterSetId( const QString& id )
    {
        lastHighlighterSetId_ = id;
    }

    // Whether Also highlight it of Add as Predefined Filter was checked when
    // OK was clicked last: it opens so the next time (#986).
    bool addFilterAlsoHighlights() const
    {
        return addFilterAlsoHighlights_;
    }
    void setAddFilterAlsoHighlights( bool alsoHighlights )
    {
        addFilterAlsoHighlights_ = alsoHighlights;
    }

    int defaultEncodingMib() const
    {
        return defaultEncodingMib_;
    }
    void setDefaultEncodingMib( int mib )
    {
        defaultEncodingMib_ = mib;
    }

    // Stored overrides of Dark Tokens, by Token name (e.g. "Window" ->
    // "#101010"), from the [dark] settings group. See Theme::fromName().
    std::map<QString, QString> darkPalette() const
    {
        return darkPalette_;
    }

    // Splash screen
    bool showSplashScreen() const
    {
        return showSplashScreen_;
    }
    void setShowSplashScreen( bool show )
    {
        showSplashScreen_ = show;
    }

    // Dashboard on startup
    bool showDashboard() const
    {
        return showDashboard_;
    }
    void setShowDashboard( bool show )
    {
        showDashboard_ = show;
    }

    // Toolbar icon size in pixels (default 24)
    int toolbarIconSize() const
    {
        return toolbarIconSize_;
    }
    void setToolbarIconSize( int size )
    {
        toolbarIconSize_ = size;
    }

    // Auto-detect log format (lnav-compatible) — disabled by default
    bool autoDetectLogFormats() const
    {
        return autoDetectLogFormats_;
    }
    void setAutoDetectLogFormats( bool enabled )
    {
        autoDetectLogFormats_ = enabled;
    }

    // Automatically switch to table view when a format is detected
    bool autoShowTableView() const
    {
        return autoShowTableView_;
    }
    void setAutoShowTableView( bool enabled )
    {
        autoShowTableView_ = enabled;
    }

    // Plugin settings
    bool pluginsAutoLoad() const
    {
        return pluginsAutoLoad_;
    }
    void setPluginsAutoLoad( bool enabled )
    {
        pluginsAutoLoad_ = enabled;
    }
    QStringList enabledPlugins() const
    {
        return enabledPlugins_;
    }
    // Writing the enabled plugins is the choice, an empty list included: from
    // then on no start enables the discovered plugins by itself (#820).
    void setEnabledPlugins( const QStringList& plugins )
    {
        enabledPlugins_ = plugins;
        enabledPluginsChosen_ = true;
    }
    // Whether the enabled plugins were chosen, by the user or by a first run
    // that enabled every discovered plugin; false only until then (#820).
    bool enabledPluginsChosen() const
    {
        return enabledPluginsChosen_;
    }

    // Whether a start asks which file types LogSquirl opens, until the user
    // applies a choice or answers "Don't ask again" (#723).
    bool askForFileAssociations() const
    {
        return askForFileAssociations_;
    }
    void setAskForFileAssociations( bool ask )
    {
        askForFileAssociations_ = ask;
    }
    // The ids of the file types the user chose LogSquirl to open; nothing
    // until a choice is kept (#723, #725).
    std::optional<QStringList> chosenFileAssociations() const
    {
        if ( !fileAssociationsChosen_ ) {
            return std::nullopt;
        }
        return chosenFileAssociations_;
    }
    void setChosenFileAssociations( const std::optional<QStringList>& chosen )
    {
        fileAssociationsChosen_ = chosen.has_value();
        chosenFileAssociations_ = chosen.value_or( QStringList{} );
    }
    // The ids of the chosen file types that are no longer LogSquirl's and
    // whose hint the user dismissed, until a choice is applied again (#725).
    QStringList dismissedFileAssociations() const
    {
        return dismissedFileAssociations_;
    }
    void setDismissedFileAssociations( const QStringList& dismissed )
    {
        dismissedFileAssociations_ = dismissed;
    }
    // The ids of the chosen file types LogSquirl was seen to open since they
    // were chosen: only those count as lost when it no longer does (#725).
    QStringList confirmedFileAssociations() const
    {
        return confirmedFileAssociations_;
    }
    void setConfirmedFileAssociations( const QStringList& confirmed )
    {
        confirmedFileAssociations_ = confirmed;
    }

    // Chart presets — app-level named chart configurations
    QMap<QString, QString> chartPresets() const
    {
        return chartPresets_;
    }
    void setChartPreset( const QString& name, const QString& jsonDefs )
    {
        chartPresets_[ name ] = jsonDefs;
    }
    void removeChartPreset( const QString& name )
    {
        chartPresets_.remove( name );
    }

    // The command lines last run for their output, the most recent first
    // (#575). Adding one puts it on top: one with the same command line moves
    // there with what was chosen this time, and only the last
    // MaxRecentCommands are kept. An empty command line is not remembered.
    static constexpr std::size_t MaxRecentCommands = 10;
    const std::vector<RecentCommand>& recentCommands() const
    {
        return recentCommands_;
    }
    void addRecentCommand( const RecentCommand& command );

    // Reads/writes the current config in the QSettings object passed
    void saveToStorage( QSettings& settings ) const;
    void retrieveFromStorage( QSettings& settings );

private:
    // Calls visit( key, member, default[, correction] ) for every stored
    // setting. Defined once in configuration.cpp, it is the only place that
    // names a setting's key and its default.
    template <typename Self, typename Visit>
    static void forEachSetting( Self& config, Visit&& visit );

    // Stored settings; their keys and defaults are declared in forEachSetting.
    QFont mainFont_;
    SearchRegexpType mainRegexpType_{};
    SearchRegexpType quickfindRegexpType_{};
    bool quickfindIncremental_{};

    QString language_;

    bool nativeFileWatchEnabled_{};
    bool pollingEnabled_{};
    int pollIntervalMs_{};

    bool fastModificationDetection_{};

    bool loadLastSession_{};
    bool followFileOnLoad_{};
    bool allowMultipleWindows_{};
    bool confirmTabClose_{};
    bool offerMergeOnDrop_{};

    // View settings
    bool overviewVisible_{};
    bool lineNumbersVisibleInMain_{};
    bool lineNumbersVisibleInFiltered_{};
    bool minimizeToTray_{};
    int contextLinesCount_{};
    QString style_;

    // Default settings for new views
    bool searchAutoRefresh_{};
    bool searchIgnoreCase_{};
    bool searchLogicalCombining_{};
    QList<int> splitterSizes_;
    int searchWindowMinutes_{};

    // Performance settings
    bool useSearchResultsCache_{};
    unsigned searchResultsCacheLines_{};
    bool useParallelSearch_{};
    int indexReadBufferSizeMb_{};
    int searchReadBufferSizeLines_{};
    int searchThreadPoolSize_{};
    bool keepFileClosed_{};
    bool useCompressedIndex_{};
    bool useIndexCache_{};
    int indexCacheMaxSizeMb_{};

    bool enableLogging_{};
    int loggingLevel_{};

    bool enableVersionChecking_{};
    bool enableBetaVersionChecking_{};

    bool extractArchives_{};
    bool extractArchivesAlways_{};
    int decompressionBudgetMb_{};

    bool verifySslPeers_{};

    bool teamFolderEnabled_{};
    QString teamFolderUrl_;
    QString teamFolderSubfolder_;

    bool forceFontAntialiasing_{};
    bool enableQtHighDpi_{};
    bool useBoldFont_{};

    int scaleFactorRounding_{};

    RegexpEngine regexpEngine_{};

    QColor qfBackColor_;
    QColor mainSearchBackColor_;
    bool enableMainSearchHighlight_{};
    bool enableMainSearchHighlightVariance_{};

    bool allowFollowOnScroll_{};
    bool autoRunSearchOnPatternChange_{};

    bool fastScrollEnabled_{};
    int fastScrollMultiplier_{};

    bool optimizeForNotLatinEncodings_{};

    AnsiColorSequences ansiColorSequences_{};

    int defaultEncodingMib_{};

    // Stored by name: "comma", "semicolon" or "tab".
    QString csvSeparator_;
    bool csvHeader_{};

    QString lastFilterGroupId_;
    QString lastNamingGroupId_;
    QString lastHighlighterSetId_;
    bool addFilterAlsoHighlights_ = false;

    bool showSplashScreen_{};

    bool showDashboard_{};

    int toolbarIconSize_{};

    bool autoDetectLogFormats_{};
    bool autoShowTableView_{};

    bool pluginsAutoLoad_{};
    QStringList enabledPlugins_;
    bool enabledPluginsChosen_{};

    bool askForFileAssociations_{};
    bool fileAssociationsChosen_{};
    QStringList chosenFileAssociations_;
    QStringList dismissedFileAssociations_;
    QStringList confirmedFileAssociations_;

    bool qfIgnoreCase_{};

    bool useTextWrap_{};
    bool showValueNames_{};

    std::map<std::string, QStringList> shortcuts_;

    QMap<QString, QString> chartPresets_;

    std::vector<RecentCommand> recentCommands_;

    std::map<QString, QString> darkPalette_;
};

#endif
