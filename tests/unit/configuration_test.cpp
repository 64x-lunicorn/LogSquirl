/*
 * Copyright (C) 2026 LogSquirl Contributors
 *
 * This file is part of LogSquirl.
 *
 * LogSquirl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * LogSquirl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with LogSquirl.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <catch2/catch_test_macros.hpp>

#include "configuration.h"
#include "configurationfixture.h"

#include <algorithm>

#include <QDir>
#include <QFont>
#include <QFontInfo>
#include <QSettings>
#include <QTemporaryDir>

using namespace configuration_fixture;

SCENARIO( "Configuration default values", "[configuration]" )
{
    GIVEN( "A freshly constructed Configuration" )
    {
        Configuration config;

        THEN( "Regexp type defaults to ExtendedRegexp" )
        {
            REQUIRE( config.mainRegexpType() == SearchRegexpType::ExtendedRegexp );
        }

        THEN( "Quickfind regexp type defaults to FixedString" )
        {
            REQUIRE( config.quickfindRegexpType() == SearchRegexpType::FixedString );
        }

        THEN( "Quickfind incremental is enabled by default" )
        {
            REQUIRE( config.isQuickfindIncremental() );
        }

        THEN( "Language defaults to en" )
        {
            REQUIRE( config.language() == "en" );
        }

        THEN( "Plugins auto-load is enabled by default" )
        {
            REQUIRE( config.pluginsAutoLoad() );
        }

        THEN( "Enabled plugins list is empty by default" )
        {
            REQUIRE( config.enabledPlugins().isEmpty() );
        }

        THEN( "The enabled plugins have not been chosen yet" )
        {
            REQUIRE_FALSE( config.enabledPluginsChosen() );
        }

        THEN( "Native file watch is enabled by default" )
        {
            REQUIRE( config.nativeFileWatchEnabled() );
        }

        THEN( "Load last session is enabled" )
        {
            REQUIRE( config.loadLastSession() );
        }

        THEN( "Follow file on load is disabled" )
        {
            REQUIRE_FALSE( config.followFileOnLoad() );
        }

        THEN( "Multiple windows are disabled" )
        {
            REQUIRE_FALSE( config.allowMultipleWindows() );
        }

        THEN( "Overview is visible" )
        {
            REQUIRE( config.isOverviewVisible() );
        }

        THEN( "Search auto-refresh defaults to off" )
        {
            REQUIRE_FALSE( config.isSearchAutoRefreshDefault() );
        }

        THEN( "Search ignore case defaults to off" )
        {
            REQUIRE_FALSE( config.isSearchIgnoreCaseDefault() );
        }

        THEN( "Parallel search is enabled" )
        {
            REQUIRE( config.useParallelSearch() );
        }

        THEN( "Search results cache is enabled" )
        {
            REQUIRE( config.useSearchResultsCache() );
        }

        THEN( "Compressed index is enabled" )
        {
            REQUIRE( config.useCompressedIndex() );
        }

        THEN( "Version checking is enabled" )
        {
            REQUIRE( config.versionCheckingEnabled() );
        }

        THEN( "Archive extraction is enabled but not always" )
        {
            REQUIRE( config.extractArchives() );
            REQUIRE_FALSE( config.extractArchivesAlways() );
        }

        THEN( "A compressed Log File is decompressed to 16 GiB at most" )
        {
            REQUIRE( config.decompressionBudgetMb() == 16 * 1024 );
        }

        THEN( "SSL peer verification is on" )
        {
            REQUIRE( config.verifySslPeers() );
        }

        THEN( "A drop of several Log Files offers to merge them" )
        {
            REQUIRE( config.offerMergeOnDrop() );
        }

        THEN( "There is no Team Folder" )
        {
            REQUIRE_FALSE( config.teamFolderEnabled() );
            REQUIRE( config.teamFolderUrl().isEmpty() );
            REQUIRE( config.teamFolderSubfolder().isEmpty() );
        }

        THEN( "Regexp engine defaults to Vectorscan" )
        {
            REQUIRE( config.regexpEngine() == RegexpEngine::Vectorscan );
        }

        THEN( "Text wrap is disabled" )
        {
            REQUIRE_FALSE( config.useTextWrap() );
        }

        THEN( "a tab starts showing Value Names" )
        {
            REQUIRE( config.showValueNames() );
        }

        THEN( "ANSI color sequences are shown as text" )
        {
            REQUIRE( config.ansiColorSequences() == AnsiColorSequences::ShowAsText );
        }

        THEN( "Context lines count defaults to 5" )
        {
            REQUIRE( config.contextLinesCount() == 5 );
        }

        THEN( "Logging is disabled" )
        {
            REQUIRE_FALSE( config.enableLogging() );
        }

        THEN( "A CSV export is separated by commas and has a header row" )
        {
            REQUIRE( config.csvSeparator() == QChar( ',' ) );
            REQUIRE( config.csvHeader() );
        }

        THEN( "No Filter Group was chosen last" )
        {
            REQUIRE( config.lastFilterGroupId().isEmpty() );
        }

        THEN( "No Naming Group was chosen last" )
        {
            REQUIRE( config.lastNamingGroupId().isEmpty() );
        }

        THEN( "No Highlighter Set was chosen last, and Also highlight it is unchecked" )
        {
            REQUIRE( config.lastHighlighterSetId().isEmpty() );
            REQUIRE_FALSE( config.addFilterAlsoHighlights() );
        }
    }
}

SCENARIO( "Configuration setters and getters", "[configuration]" )
{
    GIVEN( "A Configuration object" )
    {
        Configuration config;

        WHEN( "Setting main regexp type to Wildcard" )
        {
            config.setMainRegexpType( SearchRegexpType::Wildcard );
            THEN( "Getter returns Wildcard" )
            {
                REQUIRE( config.mainRegexpType() == SearchRegexpType::Wildcard );
            }
        }

        WHEN( "Setting language to de" )
        {
            config.setLanguage( "de" );
            THEN( "Getter returns de" )
            {
                REQUIRE( config.language() == "de" );
            }
        }

        WHEN( "Toggling file watch settings" )
        {
            config.setNativeFileWatchEnabled( false );
            config.setPollingEnabled( true );
            config.setPollIntervalMs( 5000 );

            THEN( "Values are updated" )
            {
                REQUIRE_FALSE( config.nativeFileWatchEnabled() );
                REQUIRE( config.pollingEnabled() );
                REQUIRE( config.pollIntervalMs() == 5000 );
            }

            THEN( "anyFileWatchEnabled still returns true when polling is on" )
            {
                REQUIRE( config.anyFileWatchEnabled() );
            }
        }

        WHEN( "Disabling all file watching" )
        {
            config.setNativeFileWatchEnabled( false );
            config.setPollingEnabled( false );

            THEN( "anyFileWatchEnabled returns false" )
            {
                REQUIRE_FALSE( config.anyFileWatchEnabled() );
            }
        }

        WHEN( "Setting performance options" )
        {
            config.setUseParallelSearch( false );
            config.setSearchResultsCacheLines( 500000 );
            config.setIndexReadBufferSizeMb( 32 );
            config.setSearchReadBufferSizeLines( 20000 );
            config.setSearchThreadPoolSize( 4 );
            config.setKeepFileClosed( true );

            THEN( "All values are persisted in memory" )
            {
                REQUIRE_FALSE( config.useParallelSearch() );
                REQUIRE( config.searchResultsCacheLines() == 500000 );
                REQUIRE( config.indexReadBufferSizeMb() == 32 );
                REQUIRE( config.searchReadBufferSizeLines() == 20000 );
                REQUIRE( config.searchThreadPoolSize() == 4 );
                REQUIRE( config.keepFileClosed() );
            }
        }

        WHEN( "Setting view options" )
        {
            config.setOverviewVisible( false );
            config.setMainLineNumbersVisible( true );
            config.setFilteredLineNumbersVisible( false );
            config.setMinimizeToTray( true );
            config.setContextLinesCount( 5 );

            THEN( "Values are reflected" )
            {
                REQUIRE_FALSE( config.isOverviewVisible() );
                REQUIRE( config.mainLineNumbersVisible() );
                REQUIRE_FALSE( config.filteredLineNumbersVisible() );
                REQUIRE( config.minimizeToTray() );
                REQUIRE( config.contextLinesCount() == 5 );
            }
        }

        WHEN( "Setting search defaults" )
        {
            config.setSearchAutoRefreshDefault( true );
            config.setSearchIgnoreCaseDefault( true );
            config.setSearchLogicalCombiningDefault( true );

            THEN( "Defaults are updated" )
            {
                REQUIRE( config.isSearchAutoRefreshDefault() );
                REQUIRE( config.isSearchIgnoreCaseDefault() );
                REQUIRE( config.isSearchLogicalCombiningDefault() );
            }
        }
    }
}

SCENARIO( "Configuration save and restore round-trip", "[configuration]" )
{
    GIVEN( "A Configuration with non-default values" )
    {
        Configuration config;
        config.setMainRegexpType( SearchRegexpType::Wildcard );
        config.setLanguage( "fr" );
        config.setNativeFileWatchEnabled( false );
        config.setPollingEnabled( true );
        config.setPollIntervalMs( 3000 );
        config.setLoadLastSession( false );
        config.setFollowFileOnLoad( true );
        config.setUseParallelSearch( false );
        config.setSearchAutoRefreshDefault( true );
        config.setOverviewVisible( false );
        config.setEnableLogging( true );
        config.setLoggingLevel( 2 );
        config.setAnsiColorSequences( AnsiColorSequences::Hide );
        config.setUseTextWrap( true );
        config.setShowValueNames( false );
        config.setContextLinesCount( 10 );
        config.setCsvSeparator( '\t' );
        config.setCsvHeader( false );
        config.setLastFilterGroupId( "{a-filter-group}" );
        config.setLastNamingGroupId( "{a-naming-group}" );
        config.setLastHighlighterSetId( "{a-highlighter-set}" );
        config.setAddFilterAlsoHighlights( true );

        WHEN( "Saved to QSettings and restored" )
        {
            // Use a temporary directory so QSettings can freely create and write
            // its own file — avoids file-locking issues on Windows.
            QTemporaryDir tmpDir;
            REQUIRE( tmpDir.isValid() );
            QString tmpPath = tmpDir.path() + QDir::separator() + "test_config.ini";

            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                config.saveToStorage( settings );
                settings.sync();
            }

            Configuration restored;
            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                restored.retrieveFromStorage( settings );
            }

            THEN( "Regexp type is preserved" )
            {
                REQUIRE( restored.mainRegexpType() == SearchRegexpType::Wildcard );
            }

            THEN( "Language is preserved" )
            {
                REQUIRE( restored.language() == "fr" );
            }

            THEN( "File watch settings are preserved" )
            {
                REQUIRE_FALSE( restored.nativeFileWatchEnabled() );
                REQUIRE( restored.pollingEnabled() );
                REQUIRE( restored.pollIntervalMs() == 3000 );
            }

            THEN( "Session settings are preserved" )
            {
                REQUIRE_FALSE( restored.loadLastSession() );
                REQUIRE( restored.followFileOnLoad() );
            }

            THEN( "Performance settings are preserved" )
            {
                REQUIRE_FALSE( restored.useParallelSearch() );
            }

            THEN( "Search defaults are preserved" )
            {
                REQUIRE( restored.isSearchAutoRefreshDefault() );
            }

            THEN( "View settings are preserved" )
            {
                REQUIRE_FALSE( restored.isOverviewVisible() );
            }

            THEN( "Logging settings are preserved" )
            {
                REQUIRE( restored.enableLogging() );
                REQUIRE( restored.loggingLevel() == 2 );
            }

            THEN( "Feature flags are preserved" )
            {
                REQUIRE( restored.ansiColorSequences() == AnsiColorSequences::Hide );
                REQUIRE( restored.useTextWrap() );
                REQUIRE_FALSE( restored.showValueNames() );
                REQUIRE( restored.contextLinesCount() == 10 );
            }

            THEN( "The CSV export's separator and header row are preserved" )
            {
                REQUIRE( restored.csvSeparator() == QChar( '\t' ) );
                REQUIRE_FALSE( restored.csvHeader() );
            }

            THEN( "The Filter Group Add as Predefined Filter... chose last is preserved" )
            {
                REQUIRE( restored.lastFilterGroupId() == "{a-filter-group}" );
            }

            THEN( "The Naming Group Name This Value chose last is preserved" )
            {
                REQUIRE( restored.lastNamingGroupId() == "{a-naming-group}" );
            }

            THEN( "Also highlight it of Add as Predefined Filter, and its Highlighter Set, are "
                  "preserved" )
            {
                REQUIRE( restored.lastHighlighterSetId() == "{a-highlighter-set}" );
                REQUIRE( restored.addFilterAlsoHighlights() );
            }
        }
    }
}

SCENARIO( "Configuration plugin settings round-trip", "[configuration][plugins]" )
{
    GIVEN( "A Configuration with plugin settings" )
    {
        Configuration config;
        config.setPluginsAutoLoad( false );
        config.setEnabledPlugins( QStringList{ "com.example.a", "com.example.b" } );

        WHEN( "Saved and restored" )
        {
            QTemporaryDir tmpDir;
            REQUIRE( tmpDir.isValid() );
            QString tmpPath = tmpDir.path() + QDir::separator() + "plugin_config.ini";

            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                config.saveToStorage( settings );
                settings.sync();
            }

            Configuration restored;
            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                restored.retrieveFromStorage( settings );
            }

            THEN( "Auto-load setting is preserved" )
            {
                REQUIRE_FALSE( restored.pluginsAutoLoad() );
            }

            THEN( "Enabled plugins list is preserved" )
            {
                const auto ids = restored.enabledPlugins();
                REQUIRE( ids.size() == 2 );
                REQUIRE( ids.contains( "com.example.a" ) );
                REQUIRE( ids.contains( "com.example.b" ) );
            }

            THEN( "The enabled plugins stay chosen" )
            {
                REQUIRE( restored.enabledPluginsChosen() );
            }
        }
    }
}

// The first start enables every discovered plugin once; from then on the
// user's choice stands, an empty one included. The choice is recognized by a
// marker of its own, not by the enabled list being empty (#820).
SCENARIO( "The enabled plugins are chosen once their list is written", "[configuration][plugins]" )
{
    GIVEN( "A Configuration whose last plugin was disabled" )
    {
        Configuration config;
        config.setEnabledPlugins( {} );

        THEN( "The enabled plugins are chosen although none is enabled" )
        {
            REQUIRE( config.enabledPluginsChosen() );
            REQUIRE( config.enabledPlugins().isEmpty() );
        }

        WHEN( "It is saved and loaded again" )
        {
            SettingsFile file;
            file.write( config );
            const auto restored = file.load();

            THEN( "The empty choice stands" )
            {
                REQUIRE( restored.enabledPluginsChosen() );
                REQUIRE( restored.enabledPlugins().isEmpty() );
            }
        }
    }

    GIVEN( "A settings file from before the marker, with plugins enabled" )
    {
        SettingsFile file;
        file.setValue( "plugins.enabledPlugins", QStringList{ "com.example.a" } );

        WHEN( "It is loaded" )
        {
            const auto config = file.load();

            THEN( "The enabled plugins count as chosen, so nothing changes for the user" )
            {
                REQUIRE( config.enabledPluginsChosen() );
                REQUIRE( config.enabledPlugins() == QStringList{ "com.example.a" } );
            }
        }
    }

    GIVEN( "A settings file from before the marker, with no plugin enabled" )
    {
        SettingsFile file;
        file.setValue( "plugins.autoLoad", true );

        WHEN( "It is loaded" )
        {
            const auto config = file.load();

            THEN( "The enabled plugins are not chosen yet, so the first run is still to come" )
            {
                REQUIRE_FALSE( config.enabledPluginsChosen() );
                REQUIRE( config.enabledPlugins().isEmpty() );
            }
        }
    }
}

SCENARIO( "Log format settings default values", "[configuration]" )
{
    GIVEN( "A freshly constructed Configuration" )
    {
        Configuration config;

        THEN( "Auto-detect log formats is disabled by default" )
        {
            REQUIRE_FALSE( config.autoDetectLogFormats() );
        }

        THEN( "Auto-show table view is disabled by default" )
        {
            REQUIRE_FALSE( config.autoShowTableView() );
        }
    }
}

SCENARIO( "Log format settings round-trip through QSettings", "[configuration]" )
{
    GIVEN( "A temporary settings file" )
    {
        QTemporaryDir tmpDir;
        REQUIRE( tmpDir.isValid() );
        const auto tmpPath = tmpDir.path() + "/test_logformat.ini";

        WHEN( "Log format settings are saved and restored" )
        {
            {
                Configuration config;
                config.setAutoDetectLogFormats( true );
                config.setAutoShowTableView( true );
                QSettings settings( tmpPath, QSettings::IniFormat );
                config.saveToStorage( settings );
            }

            Configuration restored;
            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                restored.retrieveFromStorage( settings );
            }

            THEN( "Auto-detect is preserved" )
            {
                REQUIRE( restored.autoDetectLogFormats() );
            }

            THEN( "Auto-show table view is preserved" )
            {
                REQUIRE( restored.autoShowTableView() );
            }
        }
    }
}

SCENARIO( "Dark palette overrides round-trip through QSettings", "[configuration]" )
{
    GIVEN( "A freshly constructed Configuration" )
    {
        Configuration config;

        THEN( "No Dark Token is overridden" )
        {
            REQUIRE( config.darkPalette().empty() );
        }
    }

    GIVEN( "Settings with stored dark palette entries" )
    {
        QTemporaryDir tmpDir;
        REQUIRE( tmpDir.isValid() );
        const QString tmpPath = QDir( tmpDir.path() ).filePath( "test.ini" );
        {
            QSettings settings( tmpPath, QSettings::IniFormat );
            settings.beginGroup( "dark" );
            settings.setValue( "Window", "#101010" );
            settings.setValue( "Chrome", "#202020" );
            settings.endGroup();
        }

        WHEN( "Loaded, saved and loaded again" )
        {
            Configuration loaded;
            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                loaded.retrieveFromStorage( settings );
            }
            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                loaded.saveToStorage( settings );
            }
            Configuration restored;
            {
                QSettings settings( tmpPath, QSettings::IniFormat );
                restored.retrieveFromStorage( settings );
            }

            THEN( "Exactly the stored entries are overrides" )
            {
                const std::map<QString, QString> expected{ { "Chrome", "#202020" },
                                                           { "Window", "#101010" } };
                REQUIRE( loaded.darkPalette() == expected );
                REQUIRE( restored.darkPalette() == expected );
            }
        }
    }
}

namespace {

// Every setting the Configuration stores. A setting missing from the write
// path, or stored under a new key, changes this list. Dark Token overrides
// ("dark") are only stored when there are some; the settings file test and
// the dark palette scenario cover them.
const QStringList StoredSettingNames = {
    "addPredefinedFilter.alsoHighlight",
    "archives.decompressionBudgetMb",
    "archives.extract",
    "archives.extractAlways",
    "chartPresets",
    "commandSource.recentCommands",
    "defaultView.encodingMib",
    "defaultView.searchAutoRefresh",
    "defaultView.searchIgnoreCase",
    "defaultView.searchLogicalCombining",
    "defaultView.searchWindowMinutes",
    "defaultView.splitterSizes",
    "export.csvHeader",
    "export.csvSeparator",
    "fileAssociations.ask",
    "fileAssociations.chosen",
    "fileAssociations.chosenTypes",
    "fileAssociations.confirmed",
    "fileAssociations.dismissed",
    "filewatch.allowFollowOnScroll",
    "filewatch.fastModificationDetection",
    "filewatch.pollingIntervalMs",
    "filewatch.useNative",
    "filewatch.usePolling",
    "groupChooser.lastFilterGroup",
    "groupChooser.lastHighlighterSet",
    "groupChooser.lastNamingGroup",
    "logformat.autoDetect",
    "logformat.autoShowTable",
    "logging.enableLogging",
    "logging.verbosity",
    "mainFont.antialiasing",
    "mainFont.bold",
    "mainFont.family",
    "mainFont.size",
    "net.verifySslPeers",
    "perf.indexCacheMaxSizeMb",
    "perf.indexReadBufferSizeMb",
    "perf.keepFileClosed",
    "perf.optimizeForNotLatinEncodings",
    "perf.searchReadBufferSizeLines",
    "perf.searchResultsCacheLines",
    "perf.searchThreadPoolSize",
    "perf.useCompressedIndex",
    "perf.useIndexCache",
    "perf.useParallelSearch",
    "perf.useSearchResultsCache",
    "plugins.autoLoad",
    "plugins.chosen",
    "plugins.enabledPlugins",
    "quickfind.ignore_case",
    "quickfind.incremental",
    "regexpType.autoRunSearch",
    "regexpType.engine",
    "regexpType.main",
    "regexpType.mainBackColor",
    "regexpType.mainHighlight",
    "regexpType.mainHighlightVariate",
    "regexpType.quickfind",
    "regexpType.quickfindBackColor",
    "session.confirmTabClose",
    "session.followOnLoad",
    "session.loadLast",
    "session.multipleWindows",
    "session.offerMergeOnDrop",
    "shortcuts",
    "teamFolder.enabled",
    "teamFolder.subfolder",
    "teamFolder.url",
    "versionchecker.betaEnabled",
    "versionchecker.enabled",
    "view.contextLinesCount",
    "view.fastScrollEnabled",
    "view.ansiColorSequences",
    "view.fastScrollMultiplier",
    "view.language",
    "view.lineNumbersVisibleInFiltered",
    "view.lineNumbersVisibleInMain",
    "view.minimizeToTray",
    "view.overviewVisible",
    "view.qtHiDpi",
    "view.scaleFactorRounding",
    "view.showDashboard",
    "view.showSplashScreen",
    "view.showValueNames",
    "view.style",
    "view.textWrap",
    "view.toolbarIconSize",
};

void checkSameSettings( const Configuration& expected, const Configuration& actual )
{
    CHECK( QFontInfo( actual.mainFont() ).family() == QFontInfo( expected.mainFont() ).family() );
    CHECK( QFontInfo( actual.mainFont() ).pointSize()
           == QFontInfo( expected.mainFont() ).pointSize() );
    CHECK( actual.forceFontAntialiasing() == expected.forceFontAntialiasing() );
    CHECK( actual.useBoldFont() == expected.useBoldFont() );
    CHECK( actual.language() == expected.language() );
    CHECK( actual.enableQtHighDpi() == expected.enableQtHighDpi() );
    CHECK( actual.scaleFactorRounding() == expected.scaleFactorRounding() );

    CHECK( actual.mainRegexpType() == expected.mainRegexpType() );
    CHECK( actual.quickfindRegexpType() == expected.quickfindRegexpType() );
    CHECK( actual.regexpEngine() == expected.regexpEngine() );
    CHECK( actual.isQuickfindIncremental() == expected.isQuickfindIncremental() );
    CHECK( actual.mainSearchHighlight() == expected.mainSearchHighlight() );
    CHECK( actual.variateMainSearchHighlight() == expected.variateMainSearchHighlight() );
    CHECK( actual.mainSearchBackColor() == expected.mainSearchBackColor() );
    CHECK( actual.qfBackColor() == expected.qfBackColor() );
    CHECK( actual.qfIgnoreCase() == expected.qfIgnoreCase() );
    CHECK( actual.autoRunSearchOnPatternChange() == expected.autoRunSearchOnPatternChange() );

    CHECK( actual.nativeFileWatchEnabled() == expected.nativeFileWatchEnabled() );
    CHECK( actual.pollingEnabled() == expected.pollingEnabled() );
    CHECK( actual.pollIntervalMs() == expected.pollIntervalMs() );
    CHECK( actual.fastModificationDetection() == expected.fastModificationDetection() );
    CHECK( actual.allowFollowOnScroll() == expected.allowFollowOnScroll() );
    CHECK( actual.fastScrollEnabled() == expected.fastScrollEnabled() );
    CHECK( actual.fastScrollMultiplier() == expected.fastScrollMultiplier() );

    CHECK( actual.loadLastSession() == expected.loadLastSession() );
    CHECK( actual.allowMultipleWindows() == expected.allowMultipleWindows() );
    CHECK( actual.followFileOnLoad() == expected.followFileOnLoad() );
    CHECK( actual.confirmTabClose() == expected.confirmTabClose() );
    CHECK( actual.offerMergeOnDrop() == expected.offerMergeOnDrop() );

    CHECK( actual.enableLogging() == expected.enableLogging() );
    CHECK( actual.loggingLevel() == expected.loggingLevel() );
    CHECK( actual.versionCheckingEnabled() == expected.versionCheckingEnabled() );
    CHECK( actual.betaVersionCheckingEnabled() == expected.betaVersionCheckingEnabled() );
    CHECK( actual.extractArchives() == expected.extractArchives() );
    CHECK( actual.extractArchivesAlways() == expected.extractArchivesAlways() );
    CHECK( actual.decompressionBudgetMb() == expected.decompressionBudgetMb() );

    CHECK( actual.useParallelSearch() == expected.useParallelSearch() );
    CHECK( actual.useSearchResultsCache() == expected.useSearchResultsCache() );
    CHECK( actual.searchResultsCacheLines() == expected.searchResultsCacheLines() );
    CHECK( actual.indexReadBufferSizeMb() == expected.indexReadBufferSizeMb() );
    CHECK( actual.searchReadBufferSizeLines() == expected.searchReadBufferSizeLines() );
    CHECK( actual.searchThreadPoolSize() == expected.searchThreadPoolSize() );
    CHECK( actual.keepFileClosed() == expected.keepFileClosed() );
    CHECK( actual.optimizeForNotLatinEncodings() == expected.optimizeForNotLatinEncodings() );
    CHECK( actual.useCompressedIndex() == expected.useCompressedIndex() );
    CHECK( actual.useIndexCache() == expected.useIndexCache() );
    CHECK( actual.indexCacheMaxSizeMb() == expected.indexCacheMaxSizeMb() );
    CHECK( actual.verifySslPeers() == expected.verifySslPeers() );
    CHECK( actual.teamFolderEnabled() == expected.teamFolderEnabled() );
    CHECK( actual.teamFolderUrl() == expected.teamFolderUrl() );
    CHECK( actual.teamFolderSubfolder() == expected.teamFolderSubfolder() );

    CHECK( actual.isOverviewVisible() == expected.isOverviewVisible() );
    CHECK( actual.mainLineNumbersVisible() == expected.mainLineNumbersVisible() );
    CHECK( actual.filteredLineNumbersVisible() == expected.filteredLineNumbersVisible() );
    CHECK( actual.minimizeToTray() == expected.minimizeToTray() );
    CHECK( actual.contextLinesCount() == expected.contextLinesCount() );
    CHECK( actual.ansiColorSequences() == expected.ansiColorSequences() );
    CHECK( actual.useTextWrap() == expected.useTextWrap() );
    CHECK( actual.showValueNames() == expected.showValueNames() );
    CHECK( actual.style() == expected.style() );

    CHECK( actual.isSearchAutoRefreshDefault() == expected.isSearchAutoRefreshDefault() );
    CHECK( actual.isSearchIgnoreCaseDefault() == expected.isSearchIgnoreCaseDefault() );
    CHECK( actual.isSearchLogicalCombiningDefault() == expected.isSearchLogicalCombiningDefault() );
    CHECK( actual.defaultEncodingMib() == expected.defaultEncodingMib() );
    CHECK( actual.splitterSizes() == expected.splitterSizes() );
    CHECK( actual.searchWindowMinutes() == expected.searchWindowMinutes() );

    CHECK( actual.shortcuts() == expected.shortcuts() );
    CHECK( actual.showSplashScreen() == expected.showSplashScreen() );
    CHECK( actual.showDashboard() == expected.showDashboard() );
    CHECK( actual.toolbarIconSize() == expected.toolbarIconSize() );
    CHECK( actual.autoDetectLogFormats() == expected.autoDetectLogFormats() );
    CHECK( actual.autoShowTableView() == expected.autoShowTableView() );
    CHECK( actual.pluginsAutoLoad() == expected.pluginsAutoLoad() );
    CHECK( actual.enabledPlugins() == expected.enabledPlugins() );
    CHECK( actual.enabledPluginsChosen() == expected.enabledPluginsChosen() );
    CHECK( actual.askForFileAssociations() == expected.askForFileAssociations() );
    CHECK( actual.chosenFileAssociations() == expected.chosenFileAssociations() );
    CHECK( actual.dismissedFileAssociations() == expected.dismissedFileAssociations() );
    CHECK( actual.confirmedFileAssociations() == expected.confirmedFileAssociations() );
    CHECK( actual.chartPresets() == expected.chartPresets() );
    CHECK( actual.csvSeparator() == expected.csvSeparator() );
    CHECK( actual.csvHeader() == expected.csvHeader() );
    CHECK( actual.lastFilterGroupId() == expected.lastFilterGroupId() );
    CHECK( actual.lastNamingGroupId() == expected.lastNamingGroupId() );
    CHECK( actual.lastHighlighterSetId() == expected.lastHighlighterSetId() );
    CHECK( actual.addFilterAlsoHighlights() == expected.addFilterAlsoHighlights() );
    CHECK( actual.recentCommands() == expected.recentCommands() );
    CHECK( actual.darkPalette() == expected.darkPalette() );
}

} // namespace

// The main font is resolved as a fixed-pitch outline font. Every
// Configuration resolves its own, not only the first one of the process (#229).
// The command lines run for their output are remembered, the most recent first,
// each with its working folder and whether standard error was included (#575).
SCENARIO( "The last ten commands run for their output are remembered", "[configuration]" )
{
    const auto command = []( int number ) {
        return RecentCommand{ QStringLiteral( "tail -f /var/log/%1.log" ).arg( number ),
                              QStringLiteral( "/tmp/%1" ).arg( number ), number % 2 == 0 };
    };

    GIVEN( "A Configuration with no command run yet" )
    {
        Configuration config;
        REQUIRE( config.recentCommands().empty() );

        WHEN( "Twelve different commands are run" )
        {
            for ( int number = 1; number <= 12; ++number ) {
                config.addRecentCommand( command( number ) );
            }

            THEN( "The last ten are kept, the most recent first" )
            {
                const auto& recent = config.recentCommands();
                REQUIRE( recent.size() == 10 );
                REQUIRE( recent.front() == command( 12 ) );
                REQUIRE( recent.back() == command( 3 ) );
            }

            AND_WHEN( "An older one is run again, from another folder, without standard error" )
            {
                auto again = command( 5 );
                again.workingFolder = QStringLiteral( "/srv" );
                again.includeStandardError = !again.includeStandardError;
                config.addRecentCommand( again );

                THEN( "It moves to the top with what was chosen this time, and is kept once" )
                {
                    const auto& recent = config.recentCommands();
                    REQUIRE( recent.size() == 10 );
                    REQUIRE( recent.front() == again );
                    REQUIRE(
                        std::ranges::count( recent, again.commandLine, &RecentCommand::commandLine )
                        == 1 );
                    REQUIRE( recent.back() == command( 3 ) );
                }
            }

            AND_WHEN( "The Configuration is saved and loaded" )
            {
                SettingsFile file;
                file.write( config );
                const auto restored = file.load();

                THEN( "The same commands come back, in the same order" )
                {
                    REQUIRE( restored.recentCommands() == config.recentCommands() );
                }
            }
        }

        WHEN( "An empty command line is added" )
        {
            config.addRecentCommand( RecentCommand{ QStringLiteral( "  " ), {}, true } );

            THEN( "Nothing is remembered" )
            {
                REQUIRE( config.recentCommands().empty() );
            }
        }
    }
}

SCENARIO( "Every Configuration resolves its main font", "[configuration]" )
{
    const auto isResolved = []( const QFont& font ) {
        return font.styleHint() == QFont::Courier
               && ( font.styleStrategy() & QFont::PreferOutline ) != 0;
    };

    GIVEN( "A Configuration whose main font was already resolved" )
    {
        const Configuration first;
        REQUIRE( isResolved( first.mainFont() ) );

        WHEN( "Another Configuration is built in the same process" )
        {
            Configuration second;

            THEN( "Its main font is resolved too" )
            {
                CHECK( isResolved( second.mainFont() ) );
            }

            THEN( "A main font set on it is resolved" )
            {
                second.setMainFont( QFont( "DejaVu Sans Mono", 12 ) );
                CHECK( isResolved( second.mainFont() ) );
                CHECK( second.mainFont().pointSize() == 12 );
            }

            THEN( "A main font loaded into it is resolved" )
            {
                SettingsFile file;
                file.setValue( "mainFont.family", "DejaVu Sans Mono" );
                file.setValue( "mainFont.size", 13 );
                const auto loaded = file.load();
                CHECK( isResolved( loaded.mainFont() ) );
                CHECK( loaded.mainFont().pointSize() == 13 );
            }
        }
    }
}

SCENARIO( "The main font is logged as the font it resolves to", "[configuration]" )
{
    // The unit tests run as a QApplication, so this is the desktop
    // application's path: there is a font database, and what is logged is the
    // font the request resolves to, not the family asked for (#345). The
    // command line tool's path, with no font database, is covered by the grep
    // CLI test, which would abort the process here.
    GIVEN( "a main font whose family is not installed" )
    {
        const QFont asked( "No Such Family At All", 11 );
        REQUIRE( QFontInfo( asked ).family() != asked.family() );

        THEN( "it is named as the family it resolves to, with its size" )
        {
            const auto words = Configuration::mainFontInWords( asked );
            CHECK( words.contains( QFontInfo( asked ).family() ) );
            CHECK( words.contains( QString::number( QFontInfo( asked ).pointSize() ) ) );
            CHECK_FALSE( words.contains( asked.family() ) );
        }
    }
}

SCENARIO( "Every stored setting survives a save and a load", "[configuration]" )
{
    GIVEN( "A Configuration where every setting holds a value other than its default" )
    {
        const auto config = nonDefaultConfiguration();
        REQUIRE_FALSE( nonDefaultFontFamily().isEmpty() );

        SettingsFile file;
        file.write( config );
        const auto stored = file.values();
        const auto defaults = storedSettings( Configuration{} );

        THEN( "Exactly the known settings are written" )
        {
            auto expectedNames = StoredSettingNames;
            expectedNames.sort();
            CHECK( settingNames( stored ) == expectedNames );
        }

        THEN( "No stored value is the default one" )
        {
            for ( const auto& key : stored.keys() ) {
                INFO( key.toStdString() );
                CHECK( stored.value( key ) != defaults.value( key ) );
            }
        }

        WHEN( "It is loaded into a fresh Configuration" )
        {
            const auto restored = file.load();

            THEN( "Every setting has the saved value" )
            {
                checkSameSettings( config, restored );
            }

            THEN( "Saving it again writes the same values" )
            {
                const auto restoredStored = storedSettings( restored );
                CHECK( restoredStored.keys() == stored.keys() );
                for ( const auto& key : stored.keys() ) {
                    INFO( key.toStdString() );
                    CHECK( restoredStored.value( key ) == stored.value( key ) );
                }
            }
        }
    }
}

SCENARIO( "A settings file written by v26.07.0 loads unchanged", "[configuration]" )
{
    GIVEN( "The settings file of v26.07.0 with every setting changed" )
    {
        const auto file
            = SettingsFile::copyOf( QStringLiteral( LOGSQUIRL_CONFIGURATION_TEST_DATA_DIR )
                                    + "/configuration-v26.07.0.ini" );
        const auto release = file->values();
        REQUIRE_FALSE( release.isEmpty() );

        THEN( "No value in it is the default one" )
        {
            const auto defaults = storedSettings( Configuration{} );
            for ( const auto& key : release.keys() ) {
                // The default depends on the platform.
                if ( key == "filewatch.usePolling" ) {
                    continue;
                }
                INFO( key.toStdString() );
                CHECK( release.value( key ) != defaults.value( key ) );
            }
        }

        WHEN( "It is loaded" )
        {
            const auto config = file->load();

            THEN( "Saving writes back every value unchanged" )
            {
                auto stored = storedSettings( config );
                // The ANSI color sequences checkbox became a setting of three
                // values under a new key; the scenario on retired keys covers
                // it.
                auto releaseValues = release;
                releaseValues.remove( "view.hideAnsiColorSequences" );
                REQUIRE( stored.contains( "view.ansiColorSequences" ) );
                stored.remove( "view.ansiColorSequences" );
                // Settings added after v26.07.0 are not in its file; loading it
                // leaves them at their default.
                for ( const auto* added : { "defaultView.searchWindowMinutes",
                                            "teamFolder.enabled",
                                            "teamFolder.url",
                                            "teamFolder.subfolder",
                                            "export.csvSeparator",
                                            "export.csvHeader",
                                            "commandSource.recentCommands/size",
                                            "view.showValueNames",
                                            "fileAssociations.ask",
                                            "fileAssociations.chosen",
                                            "fileAssociations.chosenTypes",
                                            "fileAssociations.dismissed",
                                            "fileAssociations.confirmed",
                                            "archives.decompressionBudgetMb",
                                            "plugins.chosen",
                                            "groupChooser.lastFilterGroup",
                                            "groupChooser.lastNamingGroup",
                                            "groupChooser.lastHighlighterSet",
                                            "addPredefinedFilter.alsoHighlight",
                                            "session.offerMergeOnDrop" } ) {
                    stored.remove( added );
                }
                CHECK( stored.keys() == releaseValues.keys() );
                for ( const auto& key : releaseValues.keys() ) {
                    // The stored family is the one the platform resolves.
                    if ( key == "mainFont.family" ) {
                        continue;
                    }
                    INFO( key.toStdString() );
                    CHECK( stored.value( key ) == releaseValues.value( key ) );
                }
            }

            THEN( "Values that need a conversion are read correctly" )
            {
                CHECK( config.mainFont().family()
                       == release.value( "mainFont.family" ).toString() );
                CHECK( config.mainFont().pointSize() == 14 );
                CHECK( config.mainRegexpType() == SearchRegexpType::FixedString );
                CHECK( config.quickfindRegexpType() == SearchRegexpType::ExtendedRegexp );
                CHECK( config.regexpEngine() == RegexpEngine::QRegularExpression );
                // Its hideAnsiColorSequences=true.
                CHECK( config.ansiColorSequences() == AnsiColorSequences::Hide );
                CHECK( config.mainSearchBackColor() == QColor( 0x12, 0x34, 0x56, 0x80 ) );
                CHECK( config.qfBackColor() == QColor( 0xab, 0xcd, 0xef ) );
                CHECK( config.searchResultsCacheLines() == 500000u );
                CHECK( config.style() == Theme::DarkKey );
                CHECK( config.defaultEncodingMib() == 106 );
                CHECK( config.splitterSizes() == QList<int>{ 300, 200 } );
                CHECK( config.enabledPlugins() == QStringList{ "com.example.a", "com.example.b" } );
                // Enabled before the marker existed: the choice stands (#820).
                CHECK( config.enabledPluginsChosen() );
                CHECK( config.shortcuts().at( FixtureShortcutAction ) == FixtureShortcutKeys );
                CHECK( config.chartPresets().value( "Errors" ) == "[]" );
                CHECK( config.chartPresets().value( "Latency" )
                       == R"({"series": [{"field": "duration", "unit": "ms"}]})" );
                CHECK( config.darkPalette().at( "Window" )
                       == release.value( "dark/Window" ).toString() );
                // Exactly the stored entries are Dark Token overrides.
                CHECK( config.darkPalette().size() == 17 );
            }
        }
    }
}

SCENARIO( "Settings stored under retired keys are moved to the current keys", "[configuration]" )
{
    GIVEN( "A settings file with the retired file watch and shortcut keys" )
    {
        SettingsFile file;
        file.setValue( "nativeFileWatch.enabled", false );
        file.setValue( "polling.enabled", true );
        file.setValue( "polling.intervalMs", 1234 );
        file.setValue( "shortcuts.mapping", QVariantMap{ { ShortcutAction::LogViewJumpToButtom,
                                                           QStringList{ "F7" } } } );

        WHEN( "It is loaded" )
        {
            const auto config = file.load();

            THEN( "The values are taken from the retired keys" )
            {
                CHECK_FALSE( config.nativeFileWatchEnabled() );
                CHECK( config.pollingEnabled() );
                CHECK( config.pollIntervalMs() == 1234 );
                CHECK( config.shortcuts().at( ShortcutAction::LogViewJumpToBottom )
                       == QStringList{ "F7" } );
            }

            THEN( "The retired keys are removed" )
            {
                const auto values = file.values();
                CHECK_FALSE( values.contains( "nativeFileWatch.enabled" ) );
                CHECK_FALSE( values.contains( "polling.enabled" ) );
                CHECK_FALSE( values.contains( "polling.intervalMs" ) );
                CHECK_FALSE( values.contains( "shortcuts.mapping" ) );
            }
        }
    }

    GIVEN( "A settings file with both a retired and a current key" )
    {
        SettingsFile file;
        file.setValue( "nativeFileWatch.enabled", false );
        file.setValue( "filewatch.useNative", true );

        THEN( "The current key wins" )
        {
            CHECK( file.load().nativeFileWatchEnabled() );
        }
    }

    GIVEN( "A shortcut stored under the misspelled action name" )
    {
        SettingsFile file;
        {
            Configuration config;
            config.setShortcuts( { { ShortcutAction::LogViewJumpToButtom, { "F8" } } } );
            file.write( config );
        }

        THEN( "It is loaded under the corrected name" )
        {
            const auto shortcuts = file.load().shortcuts();
            CHECK( shortcuts.at( ShortcutAction::LogViewJumpToBottom ) == QStringList{ "F8" } );
            CHECK_FALSE( shortcuts.contains( ShortcutAction::LogViewJumpToButtom ) );
        }
    }
}

SCENARIO( "The ANSI color sequences checkbox of earlier releases becomes the three-valued setting",
          "[configuration]" )
{
    const auto retiredKey = QStringLiteral( "view.hideAnsiColorSequences" );

    GIVEN( "a settings file whose checkbox hid ANSI color sequences" )
    {
        SettingsFile file;
        file.setValue( retiredKey, true );

        WHEN( "it is loaded" )
        {
            const auto config = file.load();

            THEN( "they are hidden" )
            {
                CHECK( config.ansiColorSequences() == AnsiColorSequences::Hide );
            }

            THEN( "the retired key is removed" )
            {
                CHECK_FALSE( file.values().contains( retiredKey ) );
            }
        }
    }

    GIVEN( "a settings file whose checkbox showed them" )
    {
        SettingsFile file;
        file.setValue( retiredKey, false );

        THEN( "they are shown as text, and the retired key is removed" )
        {
            CHECK( file.load().ansiColorSequences() == AnsiColorSequences::ShowAsText );
            CHECK_FALSE( file.values().contains( retiredKey ) );
        }
    }

    GIVEN( "a settings file without either key" )
    {
        SettingsFile file;
        file.setValue( "view.textWrap", true );

        THEN( "they are shown as text" )
        {
            CHECK( file.load().ansiColorSequences() == AnsiColorSequences::ShowAsText );
        }
    }

    GIVEN( "a settings file with the retired and the current key" )
    {
        SettingsFile file;
        file.setValue( retiredKey, true );
        file.setValue( "view.ansiColorSequences",
                       static_cast<int>( AnsiColorSequences::ShowColors ) );

        THEN( "the current key wins, and the retired key is removed" )
        {
            CHECK( file.load().ansiColorSequences() == AnsiColorSequences::ShowColors );
            CHECK_FALSE( file.values().contains( retiredKey ) );
        }
    }
}

SCENARIO( "Stored values outside their range are corrected on load", "[configuration]" )
{
    GIVEN( "An index cache size below zero" )
    {
        SettingsFile file;
        file.setValue( "perf.indexCacheMaxSizeMb", -5 );
        THEN( "It is loaded as zero" )
        {
            CHECK( file.load().indexCacheMaxSizeMb() == 0 );
        }
    }

    GIVEN( "An index cache size too large to count in bytes" )
    {
        SettingsFile file;
        file.setValue( "perf.indexCacheMaxSizeMb", 9'000'000 );
        THEN( "It is loaded as the largest size allowed" )
        {
            CHECK( file.load().indexCacheMaxSizeMb() == 8'000'000 );
        }
    }

    GIVEN( "A decompression budget of nothing" )
    {
        SettingsFile file;
        file.setValue( "archives.decompressionBudgetMb", 0 );
        THEN( "It is loaded as one MB: nothing would decompress nothing (#816)" )
        {
            CHECK( file.load().decompressionBudgetMb() == 1 );
        }
    }

    GIVEN( "A decompression budget too large to count in bytes" )
    {
        SettingsFile file;
        file.setValue( "archives.decompressionBudgetMb", 9'000'000 );
        THEN( "It is loaded as the largest budget allowed" )
        {
            CHECK( file.load().decompressionBudgetMb() == 8'000'000 );
        }
    }

    GIVEN( "A style that does not exist" )
    {
        SettingsFile file;
        file.setValue( "view.style", "No Such Style" );
        THEN( "The platform's default style is loaded" )
        {
            CHECK( file.load().style() == Theme::defaultTheme() );
        }
    }

    GIVEN( "An ANSI color sequences value that does not exist" )
    {
        SettingsFile file;
        file.setValue( "view.ansiColorSequences", 7 );
        THEN( "They are shown as text" )
        {
            CHECK( file.load().ansiColorSequences() == AnsiColorSequences::ShowAsText );
        }
    }

    GIVEN( "A CSV separator that does not exist" )
    {
        SettingsFile file;
        file.setValue( "export.csvSeparator", "pipe" );
        THEN( "The comma is loaded" )
        {
            CHECK( file.load().csvSeparator() == QChar( ',' ) );
        }
    }
}
