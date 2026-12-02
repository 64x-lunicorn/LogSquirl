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

// The main window and the loads of its Log Files: what a tab brought to the
// front says about its load (#540), a Filters-panel click that runs one
// Search (#538), the tab a restored Session opens on (#542) and where its Log
// Files stand (#559), a Log File restored from its archive (#596), the
// loading progress of the tab in front (#541), its follow and the actions
// reaching it alone (#635), its selected Log Line (#692), and the filter
// checks a restored tab brings back (#985).
// Unlike mainwindow_test.cpp these run on every platform.

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidget>

#include <kcompressiondevice.h>

#include <algorithm>
#include <array>

#include "applicationplugins.h"
#include "archivemember.h"
#include "configuration.h"
#include "crawler_children.h"
#include "crawlerwidget.h"
#include "filterspanel.h"
#include "logfileprovenance.h"
#include "logfiltereddata.h"
#include "logformatcatalog.h"
#include "logmainview.h"
#include "mainwindow.h"
#include "mainwindowtext.h"
#include "open_log_file_of.h"
#include "openlogfile.h"
#include "pathline.h"
#include "predefinedfilters.h"
#include "searchlinewidget_access.h"
#include "session.h"
#include "sessionfile.h"
#include "shortcuts.h"
#include "shown_widget.h"
#include "stored_session.h"
#include "tabbedcrawlerwidget.h"
#include "tabgroupinfo.h"
#include "tabnamemapping.h"
#include "test_policies.h"
#include "test_utils.h"
#include "textencoding.h"
#include "viewstatecodec.h"

namespace {

// The child widgets of a tab a test reads.
struct LoadAccess {
    // The Search line, whose drop-down list shows the Search history.
    static QComboBox& searchLine( CrawlerWidget& crawler )
    {
        return *SearchLineAccess::patternEdit( searchLineOf( crawler ) );
    }

    // The text view of the Log File.
    static const AbstractLogView& textView( const CrawlerWidget& crawler )
    {
        return textViewOf( crawler );
    }
};

// Reloads the Log File of crawler, open in session, with an Encoding the
// indexing fails on -- no converter exists for its name -- and waits until
// the load has finished Failed. encoding must outlive the Log File, which
// holds on to it.
bool failToLoad( const Session& session, CrawlerWidget& crawler, const TextEncoding& encoding )
{
    auto& openLogFile = openLogFileOf( session, crawler );
    bool failed = false;
    QObject context;
    QObject::connect( &openLogFile, &OpenLogFile::loadingFinished, &context,
                      [ &failed ]( const OpenLogFile::LoadFinished& load ) {
                          failed = load.status == LoadingStatus::Failed;
                      } );
    openLogFile.logData()->reload( &encoding );
    return waitUiState( [ &failed ] { return failed; }, 10000 );
}

} // namespace

// The window hears only the tab in front. A Log File that failed to load in a
// background tab keeps that status and replays it when its tab is shown, and
// the window treats it like a failure it heard live: it offers to report it
// and closes the tab (#540).
SCENARIO( "A Log File that failed to load in a background tab says so when its tab is shown",
          "[ui][loading]" )
{
    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    WindowSession windowSession{ appSession, "Main", 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    QTemporaryFile failingFile{ QDir::temp().filePath( "mainwindow_failing_XXXXXX" ) };
    QTemporaryFile otherFile{ QDir::temp().filePath( "mainwindow_loaded_XXXXXX" ) };
    for ( auto* file : { &failingFile, &otherFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }
    const auto failingName = QFileInfo( failingFile.fileName() ).fileName();

    // Outlives the Log Files, which hold on to the Encoding they were reloaded with.
    const TextEncoding unusableEncoding( -4242, "LogSquirl-Unusable-Encoding", std::nullopt );

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    // Every question the window asks is answered No, so that no issue is
    // opened in a browser; the ones asked are counted.
    int questionsAsked = 0;
    QTimer questionDriver;
    QObject::connect( &questionDriver, &QTimer::timeout, [ &questionsAsked ] {
        if ( auto* box = qobject_cast<QMessageBox*>( QApplication::activeModalWidget() ) ) {
            ++questionsAsked;
            box->reject();
        }
    } );
    questionDriver.start( 10 );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    const int baseTabCount = tabArea->count();
    auto* toolBar = mainWindow->findChild<QToolBar*>();
    REQUIRE( toolBar != nullptr );
    auto* infoLine = toolBar->findChild<PathLine*>();
    REQUIRE( infoLine != nullptr );

    mainWindow->loadFileNonInteractive( failingFile.fileName() );
    REQUIRE( waitUiState( [ & ] { return infoLine->text().contains( failingName ); }, 10000 ) );
    auto* failing = qobject_cast<CrawlerWidget*>( tabArea->currentWidget() );
    REQUIRE( failing != nullptr );

    GIVEN( "two Log Files, the one in the background failed to load" )
    {
        mainWindow->loadFileNonInteractive( otherFile.fileName() );
        REQUIRE( waitUiState(
            [ & ] {
                return tabArea->count() == baseTabCount + 2
                       && infoLine->text().contains( QFileInfo( otherFile ).fileName() );
            },
            10000 ) );
        REQUIRE( tabArea->currentWidget() != failing );

        REQUIRE( failToLoad( *appSession, *failing, unusableEncoding ) );
        QTest::qWait( 100 );
        questionsAsked = 0;

        WHEN( "its tab is shown" )
        {
            // The info line is watched from the tab switch until the tab has
            // closed, at every turn of the event loop.
            bool reportedAsLoaded = false;
            const auto watchInfoLine = [ & ] {
                reportedAsLoaded = reportedAsLoaded || infoLine->text().contains( failingName );
            };
            QTimer infoLineWatch;
            QObject::connect( &infoLineWatch, &QTimer::timeout, watchInfoLine );
            infoLineWatch.start( 0 );

            tabArea->setCurrentWidget( failing );
            watchInfoLine();

            THEN( "the failure is offered to be reported and the tab is closed" )
            {
                REQUIRE( waitUiState(
                    [ & ] {
                        watchInfoLine();
                        return questionsAsked == 1 && tabArea->count() == baseTabCount + 1;
                    },
                    10000 ) );
                REQUIRE( tabArea->indexOf( failing ) < 0 );
                infoLineWatch.stop();

                AND_THEN( "the info line never reported the Log File as loaded meanwhile" )
                {
                    REQUIRE_FALSE( reportedAsLoaded );
                }
            }
        }
    }

    GIVEN( "a Log File in front that fails to load" )
    {
        REQUIRE( failToLoad( *appSession, *failing, unusableEncoding ) );

        THEN( "the failure is offered to be reported and the tab is closed" )
        {
            REQUIRE( waitUiState(
                [ & ] { return questionsAsked == 1 && tabArea->count() == baseTabCount; },
                10000 ) );
            REQUIRE_FALSE( infoLine->text().contains( failingName ) );
        }
    }

    questionDriver.stop();
    mainWindow.reset();
}

// Choosing Predefined Filters in the Filters panel edits the Search line's
// pattern, and the Search line answers whether the Search runs now, as it does
// for adding a word, excluding one or replacing the pattern: the window does
// not start the Search again itself (#538).
SCENARIO( "One Filters-panel click runs one Search", "[ui][search]" )
{
    const auto autoRun = GENERATE( true, false );

    auto policies = testSettingsPolicies();
    policies.quickFind.autoRunSearchOnPatternChange = autoRun;
    auto appSession = std::make_shared<Session>( policies, std::make_shared<LogFormatCatalog>() );
    WindowSession windowSession{ appSession, "Main", 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    QTemporaryFile file{ QDir::temp().filePath( "mainwindow_filters_XXXXXX" ) };
    REQUIRE( file.open() );
    file.write( "alpha Log Line\nbeta Log Line\n" );
    file.flush();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* filtersPanel = mainWindow->findChild<FiltersPanel*>();
    REQUIRE( filtersPanel != nullptr );

    mainWindow->loadFileNonInteractive( file.fileName() );
    CrawlerWidget* crawler = nullptr;
    REQUIRE( waitUiState(
        [ & ] {
            crawler = qobject_cast<CrawlerWidget*>( tabArea->currentWidget() );
            return crawler != nullptr && crawler->state().lineCount.get() == 2;
        },
        10000 ) );
    QTest::qWait( 100 );

    // Every Search started clears the one before, and shows the Search
    // history it saved in the Search line's drop-down list.
    int searchesStarted = 0;
    QObject context;
    QObject::connect( openLogFileOf( *appSession, *crawler ).filteredData().get(),
                      &LogFilteredData::searchStateChanged, &context,
                      [ &searchesStarted ]( const SearchSession::State& state ) {
                          if ( state.phase == SearchSession::Phase::Idle ) {
                              ++searchesStarted;
                          }
                      } );
    auto& searchLine = LoadAccess::searchLine( *crawler );
    QSignalSpy historyShown( searchLine.model(), &QAbstractItemModel::rowsInserted );

    GIVEN( ( autoRun ? "a Search line that runs the Search as its pattern changes"
                     : "a Search line that waits for Enter as its pattern changes" ) )
    {
        WHEN( "a Predefined Filter is chosen in the Filters panel" )
        {
            Q_EMIT filtersPanel->filtersChanged( { { "beta", "beta", false } } );
            QTest::qWait( 300 );

            THEN( "the Search line shows its pattern" )
            {
                REQUIRE( searchLine.currentText() == "beta" );
            }

            if ( autoRun ) {
                THEN( "exactly one Search is started, and the Search history saved once" )
                {
                    REQUIRE( searchesStarted == 1 );
                    REQUIRE( historyShown.count() == 1 );
                }
            }
            else {
                THEN( "no Search is started" )
                {
                    REQUIRE( searchesStarted == 0 );
                    REQUIRE( historyShown.isEmpty() );
                }
            }
        }
    }

    mainWindow.reset();
}

// The restorer of the Predefined Filters Collection a test replaced.
struct KeepsPredefinedFilters {
    KeepsPredefinedFilters()
        : sets( PredefinedFiltersCollection::getSynced().filterSets() )
    {
    }
    ~KeepsPredefinedFilters()
    {
        auto& collection = PredefinedFiltersCollection::getSynced();
        collection.setFilterSets( sets );
        collection.save();
    }
    KeepsPredefinedFilters( const KeepsPredefinedFilters& ) = delete;
    KeepsPredefinedFilters& operator=( const KeepsPredefinedFilters& ) = delete;

    QList<PredefinedFilterSet> sets;
};

// The checks of the Filters panel belong to the tab they were made in: the
// panel shows those of the tab in front, and a switch of tabs runs no Search
// (#984).
SCENARIO( "Each tab keeps its own checks of the Filters panel", "[ui][search][filterspanel]" )
{
    const KeepsPredefinedFilters keepsFilters;
    {
        auto group = PredefinedFilterSet::createNewSet( "PerTab" );
        group.setFilters( { { "X", "alpha", false }, { "Y", "beta", false } } );
        auto& collection = PredefinedFiltersCollection::getSynced();
        collection.setFilterSets( { group } );
        collection.save();
    }

    auto policies = testSettingsPolicies();
    policies.quickFind.autoRunSearchOnPatternChange = true;
    auto appSession = std::make_shared<Session>( policies, std::make_shared<LogFormatCatalog>() );
    WindowSession windowSession{ appSession, "Main", 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    QTemporaryFile files[ 3 ]
        = { QTemporaryFile{ QDir::temp().filePath( "mainwindow_pertab_a_XXXXXX" ) },
            QTemporaryFile{ QDir::temp().filePath( "mainwindow_pertab_b_XXXXXX" ) },
            QTemporaryFile{ QDir::temp().filePath( "mainwindow_pertab_c_XXXXXX" ) } };
    for ( auto& file : files ) {
        REQUIRE( file.open() );
        file.write( "alpha Log Line\nbeta Log Line\n" );
        file.flush();
    }

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* filtersPanel = mainWindow->findChild<FiltersPanel*>();
    REQUIRE( filtersPanel != nullptr );

    const auto open = [ & ]( QTemporaryFile& file ) {
        const auto* before = tabArea->currentWidget();
        mainWindow->loadFileNonInteractive( file.fileName() );
        CrawlerWidget* crawler = nullptr;
        REQUIRE( waitUiState(
            [ & ] {
                crawler = qobject_cast<CrawlerWidget*>( tabArea->currentWidget() );
                return crawler != nullptr && crawler != before
                       && crawler->state().lineCount.get() == 2;
            },
            10000 ) );
        return crawler;
    };
    auto* tabA = open( files[ 0 ] );
    auto* tabB = open( files[ 1 ] );
    QTest::qWait( 100 );

    int searchesStarted = 0;
    QObject context;
    for ( auto* crawler : { tabA, tabB } ) {
        QObject::connect( openLogFileOf( *appSession, *crawler ).filteredData().get(),
                          &LogFilteredData::searchStateChanged, &context,
                          [ &searchesStarted ]( const SearchSession::State& state ) {
                              if ( state.phase == SearchSession::Phase::Idle ) {
                                  ++searchesStarted;
                              }
                          } );
    }

    const auto filterItem = [ & ]( int index ) {
        auto* tree = filtersPanel->findChild<QTreeWidget*>();
        REQUIRE( tree != nullptr );
        // The groups are under the sections of the tab (#998).
        const auto found
            = tree->findItems( QStringLiteral( "PerTab" ), Qt::MatchExactly | Qt::MatchRecursive );
        if ( found.size() == 1 ) {
            return found.first()->child( index );
        }
        FAIL( "no group PerTab" );
        return static_cast<QTreeWidgetItem*>( nullptr );
    };
    const auto checkedCount = [ & ] { return filtersPanel->checkedKeys().size(); };
    const auto bringToFront = [ & ]( CrawlerWidget* crawler ) {
        tabArea->setCurrentWidget( crawler );
        QTest::qWait( 300 );
    };

    bringToFront( tabA );
    filterItem( 0 )->setCheckState( 0, Qt::Checked );
    REQUIRE( waitUiState(
        [ & ] { return LoadAccess::searchLine( *tabA ).currentText() == "alpha"; }, 5000 ) );
    QTest::qWait( 300 );
    searchesStarted = 0;
    const auto patternOfB = LoadAccess::searchLine( *tabB ).currentText();

    WHEN( "the other tab comes to the front" )
    {
        bringToFront( tabB );

        THEN( "no filter is checked, its Search is unchanged and no Search runs" )
        {
            REQUIRE( checkedCount() == 0 );
            REQUIRE( LoadAccess::searchLine( *tabB ).currentText() == patternOfB );
            REQUIRE( LoadAccess::searchLine( *tabA ).currentText() == "alpha" );
            REQUIRE( searchesStarted == 0 );
        }

        AND_WHEN( "the first tab comes back to the front" )
        {
            bringToFront( tabA );

            THEN( "X is checked again, its Search unchanged, and no Search runs" )
            {
                REQUIRE( checkedCount() == 1 );
                REQUIRE( filterItem( 0 )->checkState( 0 ) == Qt::Checked );
                REQUIRE( LoadAccess::searchLine( *tabA ).currentText() == "alpha" );
                REQUIRE( searchesStarted == 0 );
            }
        }

        AND_WHEN( "Y is checked in it" )
        {
            filterItem( 1 )->setCheckState( 0, Qt::Checked );
            QTest::qWait( 300 );

            THEN( "it searches with Y only, and the first tab keeps its Search" )
            {
                REQUIRE( LoadAccess::searchLine( *tabB ).currentText() == "beta" );
                REQUIRE( LoadAccess::searchLine( *tabA ).currentText() == "alpha" );
            }

            AND_WHEN( "the filter list is refreshed" )
            {
                searchesStarted = 0;
                QObject tabAContext;
                int searchesOfA = 0;
                QObject::connect( openLogFileOf( *appSession, *tabA ).filteredData().get(),
                                  &LogFilteredData::searchStateChanged, &tabAContext,
                                  [ &searchesOfA ]( const SearchSession::State& state ) {
                                      if ( state.phase == SearchSession::Phase::Idle ) {
                                          ++searchesOfA;
                                      }
                                  } );
                filtersPanel->refreshFilters();
                QTest::qWait( 300 );

                THEN( "the tab in front keeps Y, and the other tab runs no Search" )
                {
                    REQUIRE( checkedCount() == 1 );
                    REQUIRE( filterItem( 1 )->checkState( 0 ) == Qt::Checked );
                    REQUIRE( searchesOfA == 0 );
                    REQUIRE( LoadAccess::searchLine( *tabA ).currentText() == "alpha" );
                }
            }

            AND_WHEN( "the first tab comes to the front and Uncheck All is clicked" )
            {
                // #1001: one Search of the tab in front, and no other tab
                // changes.
                bringToFront( tabA );
                searchesStarted = 0;
                QPushButton* uncheckAll = nullptr;
                for ( auto* button : filtersPanel->findChildren<QPushButton*>() ) {
                    if ( button->text() == QStringLiteral( "Uncheck All" ) ) {
                        uncheckAll = button;
                    }
                }
                REQUIRE( uncheckAll != nullptr );
                REQUIRE( uncheckAll->isEnabled() );
                uncheckAll->click();
                QTest::qWait( 300 );

                THEN( "its checks and its filters are gone, with one Search, and the other tab "
                      "keeps Y" )
                {
                    REQUIRE( checkedCount() == 0 );
                    REQUIRE( LoadAccess::searchLine( *tabA ).currentText().isEmpty() );
                    REQUIRE( searchesStarted == 1 );
                    REQUIRE( LoadAccess::searchLine( *tabB ).currentText() == "beta" );
                }

                AND_WHEN( "the other tab comes to the front" )
                {
                    bringToFront( tabB );

                    THEN( "Y is still checked in it" )
                    {
                        REQUIRE( checkedCount() == 1 );
                        REQUIRE( filterItem( 1 )->checkState( 0 ) == Qt::Checked );
                        REQUIRE( LoadAccess::searchLine( *tabB ).currentText() == "beta" );
                    }
                }
            }
        }
    }

    WHEN( "another Log File is opened" )
    {
        auto* tabC = open( files[ 2 ] );
        QTest::qWait( 100 );

        THEN( "its tab shows no checks" )
        {
            REQUIRE( tabArea->currentWidget() == tabC );
            REQUIRE( checkedCount() == 0 );
        }
    }

    mainWindow.reset();
}

// What is expanded in the Filters panel belongs to the tab it was expanded
// in, as its checks do; a group without a checked filter starts collapsed
// (#999).
SCENARIO( "Each tab keeps what is expanded in the Filters panel", "[ui][filterspanel][expansion]" )
{
    const KeepsPredefinedFilters keepsFilters;
    auto groupG = PredefinedFilterSet::createNewSet( "GroupG" );
    groupG.setFilters( { { "X", "alpha", false } } );
    auto groupH = PredefinedFilterSet::createNewSet( "GroupH" );
    groupH.setFilters( { { "Y", "beta", false } } );
    {
        auto& collection = PredefinedFiltersCollection::getSynced();
        collection.setFilterSets( { groupG, groupH } );
        collection.save();
    }

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    WindowSession windowSession{ appSession, "Main", 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    QTemporaryFile files[ 2 ]
        = { QTemporaryFile{ QDir::temp().filePath( "mainwindow_expansion_a_XXXXXX" ) },
            QTemporaryFile{ QDir::temp().filePath( "mainwindow_expansion_b_XXXXXX" ) } };
    for ( auto& file : files ) {
        REQUIRE( file.open() );
        file.write( "alpha Log Line\nbeta Log Line\n" );
        file.flush();
    }

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* filtersPanel = mainWindow->findChild<FiltersPanel*>();
    REQUIRE( filtersPanel != nullptr );

    const auto open = [ & ]( QTemporaryFile& file ) {
        const auto* before = tabArea->currentWidget();
        mainWindow->loadFileNonInteractive( file.fileName() );
        CrawlerWidget* crawler = nullptr;
        REQUIRE( waitUiState(
            [ & ] {
                crawler = qobject_cast<CrawlerWidget*>( tabArea->currentWidget() );
                return crawler != nullptr && crawler != before
                       && crawler->state().lineCount.get() == 2;
            },
            10000 ) );
        return crawler;
    };
    const auto group = [ & ]( const QString& name ) {
        auto* tree = filtersPanel->findChild<QTreeWidget*>();
        REQUIRE( tree != nullptr );
        const auto found = tree->findItems( name, Qt::MatchExactly | Qt::MatchRecursive );
        REQUIRE( found.size() == 1 );
        return found.first();
    };
    const auto bringToFront = [ & ]( CrawlerWidget* crawler ) {
        tabArea->setCurrentWidget( crawler );
        QTest::qWait( 200 );
    };

    auto* tabA = open( files[ 0 ] );

    THEN( "a Log File opened with nothing checked shows every group collapsed" )
    {
        REQUIRE_FALSE( group( "GroupG" )->isExpanded() );
        REQUIRE_FALSE( group( "GroupH" )->isExpanded() );
    }

    WHEN( "a filter of GroupG is checked" )
    {
        group( "GroupG" )->child( 0 )->setCheckState( 0, Qt::Checked );
        QTest::qWait( 200 );

        THEN( "GroupG is expanded, GroupH stays collapsed" )
        {
            REQUIRE( group( "GroupG" )->isExpanded() );
            REQUIRE_FALSE( group( "GroupH" )->isExpanded() );
        }

        AND_WHEN( "GroupG is collapsed by hand, and another tab comes to the front and goes" )
        {
            group( "GroupG" )->setExpanded( false );
            auto* tabB = open( files[ 1 ] );
            bringToFront( tabA );
            REQUIRE( tabB != tabA );

            THEN( "GroupG stays collapsed" )
            {
                REQUIRE_FALSE( group( "GroupG" )->isExpanded() );
            }
        }
    }

    WHEN( "GroupH is expanded by hand, and another tab comes to the front" )
    {
        group( "GroupH" )->setExpanded( true );
        auto* tabB = open( files[ 1 ] );

        THEN( "that tab follows its own state: every group collapsed" )
        {
            REQUIRE_FALSE( group( "GroupG" )->isExpanded() );
            REQUIRE_FALSE( group( "GroupH" )->isExpanded() );
        }

        AND_WHEN( "the first tab comes back to the front" )
        {
            bringToFront( tabA );

            THEN( "GroupH is still expanded in it" )
            {
                REQUIRE( group( "GroupH" )->isExpanded() );
                REQUIRE_FALSE( group( "GroupG" )->isExpanded() );
            }

            AND_WHEN( "the other comes back again" )
            {
                bringToFront( tabB );

                THEN( "GroupH is collapsed in it" )
                {
                    REQUIRE_FALSE( group( "GroupH" )->isExpanded() );
                }
            }
        }

        AND_WHEN( "back in the first tab, a filter is added to GroupG, as by the Edit dialog" )
        {
            bringToFront( tabA );
            auto changed = groupG;
            changed.setFilters( { { "X", "alpha", false }, { "Z", "gamma", false } } );
            auto& collection = PredefinedFiltersCollection::getSynced();
            collection.setFilterSets( { changed, groupH } );
            collection.save();
            appSession->applyChange( Changed::PredefinedFilters );
            QTest::qWait( 200 );

            THEN( "the groups of the tab in front stay as they were" )
            {
                REQUIRE( group( "GroupG" )->childCount() == 2 );
                REQUIRE( group( "GroupH" )->isExpanded() );
                REQUIRE_FALSE( group( "GroupG" )->isExpanded() );
            }
        }
    }

    mainWindow.reset();
}

// The checks of the Filters panel are saved with their tab in the Session and
// come back with it: the panel shows them once the tab is in front, without
// a Search of their own, as the restored Search already is what they built.
// A check whose filter is gone is dropped; one of a Plugin's group, which
// comes only after the restore, is checked once it comes (#985).
SCENARIO( "A restored window shows each tab's own filter checks without a Search for them",
          "[ui][session][filterspanel]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_985" );
    const KeepsPredefinedFilters keepsFilters;

    auto own = PredefinedFilterSet::createNewSet( "Restored" );
    own.setFilters( { { "X", "alpha", false }, { "Y", "beta", false } } );
    {
        auto& collection = PredefinedFiltersCollection::getSynced();
        collection.setFilterSets( { own } );
        collection.save();
    }
    auto shipped = PredefinedFilterSet::createNewSet( "Shipped" );
    shipped.setFilters( { { "P", "gamma", false } } );
    // No plugin's group is there before the plugins load.
    PredefinedFiltersCollection::get().setPluginFilterGroups( {} );
    struct DropsPluginGroups {
        ~DropsPluginGroups()
        {
            PredefinedFiltersCollection::get().setPluginFilterGroups( {} );
        }
    } dropsPluginGroups;

    const auto keyX = own.id() + QStringLiteral( "/X" );
    const auto keyY = own.id() + QStringLiteral( "/Y" );
    const auto keyGone = own.id() + QStringLiteral( "/Deleted" );
    const auto keyP = shipped.id() + QStringLiteral( "/P" );
    const auto sorted = []( QStringList keys ) {
        keys.sort();
        return keys;
    };

    QTemporaryFile files[ 3 ]
        = { QTemporaryFile{ QDir::temp().filePath( "mainwindow_checks_first_XXXXXX" ) },
            QTemporaryFile{ QDir::temp().filePath( "mainwindow_checks_second_XXXXXX" ) },
            QTemporaryFile{ QDir::temp().filePath( "mainwindow_checks_third_XXXXXX" ) } };
    for ( auto& file : files ) {
        REQUIRE( file.open() );
        file.write( "alpha Log Line\nbeta Log Line\ngamma Log Line\n" );
        file.flush();
    }

    ViewState first;
    first.searches = { KeptSearchState{ .pattern = "alpha|gamma", .useRegexp = true } };
    first.filterChecks = { keyX, keyGone, keyP };
    ViewState second;
    second.searches = { KeptSearchState{ .pattern = "beta" } };
    second.filterChecks = { keyY };
    // The third saved by a release before the checks were kept.
    const auto older = QStringLiteral( R"({"S":[400,125],"KS":[{"P":"alpha"}],"KC":0})" );

    auto policies = testSettingsPolicies();
    policies.quickFind.autoRunSearchOnPatternChange = true;
    auto appSession = std::make_shared<Session>( policies, std::make_shared<LogFormatCatalog>() );
    const StoredSessionWindow stored{
        windowId,
        { { QFileInfo( files[ 0 ] ).absoluteFilePath(), encodeViewState( first ) },
          { QFileInfo( files[ 1 ] ).absoluteFilePath(), encodeViewState( second ) },
          { QFileInfo( files[ 2 ] ).absoluteFilePath(), older } },
        0
    };
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    mainWindow->reloadSession();

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* filtersPanel = mainWindow->findChild<FiltersPanel*>();
    REQUIRE( filtersPanel != nullptr );
    std::vector<CrawlerWidget*> crawlers;
    for ( auto& file : files ) {
        const auto path = QFileInfo( file ).absoluteFilePath();
        for ( auto* crawler : tabArea->findChildren<CrawlerWidget*>() ) {
            if ( windowSession.getFilename( crawler ) == path ) {
                crawlers.push_back( crawler );
            }
        }
    }
    REQUIRE( crawlers.size() == 3 );
    REQUIRE( tabArea->currentWidget() == crawlers[ 0 ] );

    const auto savedChecks = []( const CrawlerWidget& crawler ) {
        return decodeViewState( crawler.context()->toString(), QuickFindPolicy{} ).filterChecks;
    };
    const auto bringToFront = [ & ]( CrawlerWidget* crawler ) {
        tabArea->setCurrentWidget( crawler );
        QTest::qWait( 300 );
    };

    // How many Searches each tab started.
    std::array<int, 3> searches{};
    for ( std::size_t tab = 0; tab < crawlers.size(); ++tab ) {
        QObject::connect(
            &openLogFileOf( *appSession, *crawlers[ tab ] ), &OpenLogFile::searchUpdated,
            mainWindow.get(),
            [ &searches, tab, idle = true ]( const SearchSessionState& state ) mutable {
                const auto nowIdle = state.phase == SearchSession::Phase::Idle;
                if ( idle && !nowIdle ) {
                    ++searches[ tab ];
                }
                idle = nowIdle;
            } );
    }

    WHEN( "a tab whose Log File has not loaded yet comes to the front at once" )
    {
        // Neither the Log File nor the plugins have loaded yet.
        REQUIRE_FALSE( crawlers[ 1 ]->state().loadStatus.has_value() );
        REQUIRE_FALSE( plugins->isLoaded() );
        tabArea->setCurrentWidget( crawlers[ 1 ] );
        const auto checksOfSecond = filtersPanel->checkedKeys();
        tabArea->setCurrentWidget( crawlers[ 0 ] );

        THEN( "it shows its checks, and the first keeps the Plugin's check for when it comes" )
        {
            REQUIRE( checksOfSecond == QStringList{ keyY } );
            REQUIRE( filtersPanel->checkedKeys() == QStringList{ keyX } );
            REQUIRE( savedChecks( *crawlers[ 0 ] ).contains( keyP ) );
        }
    }

    // Every restored Search has run once, and nothing else follows.
    REQUIRE( waitUiState(
        [ & ] { return std::ranges::all_of( searches, []( int n ) { return n == 1; } ); },
        10000 ) );
    QTest::qWait( 300 );
    const auto restoredSearches = searches;
    REQUIRE( restoredSearches == std::array<int, 3>{ 1, 1, 1 } );

    const auto loadPlugins = [ & ] {
        plugins->loadSoon();
        REQUIRE( waitUiState( [ & ] { return plugins->isLoaded(); } ) );
        QTest::qWait( 100 );
    };

    THEN( "the tab in front shows its check of a filter there, and keeps the Plugin's" )
    {
        REQUIRE( filtersPanel->checkedKeys() == QStringList{ keyX } );
        REQUIRE( savedChecks( *crawlers[ 0 ] ).contains( keyP ) );
    }

    WHEN( "the plugins load with the Plugin's group" )
    {
        loadPlugins();
        PredefinedFiltersCollection::get().setPluginFilterGroups( { { shipped, "Some Plugin" } } );
        appSession->applyChange( Changed::PredefinedFilters );
        QTest::qWait( 300 );

        THEN( "its group comes expanded, as it holds a check (#999)" )
        {
            auto* tree = filtersPanel->findChild<QTreeWidget*>();
            const auto found = tree->findItems( QStringLiteral( "Shipped" ),
                                                Qt::MatchContains | Qt::MatchRecursive );
            REQUIRE( found.size() == 1 );
            REQUIRE( found.first()->isExpanded() );
        }

        THEN( "its filter is checked too, and no Search runs" )
        {
            REQUIRE( sorted( filtersPanel->checkedKeys() ) == sorted( { keyX, keyP } ) );
            REQUIRE( searches == restoredSearches );
            REQUIRE( LoadAccess::searchLine( *crawlers[ 0 ] ).currentText() == "alpha|gamma" );
        }

        THEN( "the tab saves the checks shown, without the one of the deleted filter" )
        {
            REQUIRE( sorted( savedChecks( *crawlers[ 0 ] ) ) == sorted( { keyX, keyP } ) );
        }
    }

    // Whether the Filter Group Restored is expanded in the tab in front.
    const auto restoredExpanded = [ & ] {
        auto* tree = filtersPanel->findChild<QTreeWidget*>();
        REQUIRE( tree != nullptr );
        const auto found = tree->findItems( QStringLiteral( "Restored" ),
                                            Qt::MatchExactly | Qt::MatchRecursive );
        REQUIRE( found.size() == 1 );
        return found.first()->isExpanded();
    };

    WHEN( "the other tabs come to the front" )
    {
        const auto firstExpanded = restoredExpanded();
        bringToFront( crawlers[ 1 ] );
        const auto checksOfSecond = filtersPanel->checkedKeys();
        const auto secondExpanded = restoredExpanded();
        bringToFront( crawlers[ 2 ] );
        const auto checksOfThird = filtersPanel->checkedKeys();
        const auto thirdExpanded = restoredExpanded();

        THEN( "in each, exactly the groups with a checked filter are expanded (#999)" )
        {
            REQUIRE( firstExpanded );
            REQUIRE( secondExpanded );
            REQUIRE_FALSE( thirdExpanded );
        }

        THEN( "each shows its own checks, the older one none, and no Search runs" )
        {
            REQUIRE( checksOfSecond == QStringList{ keyY } );
            REQUIRE( checksOfThird.isEmpty() );
            REQUIRE( savedChecks( *crawlers[ 2 ] ).isEmpty() );
            REQUIRE( searches == restoredSearches );
            REQUIRE( LoadAccess::searchLine( *crawlers[ 1 ] ).currentText() == "beta" );
            REQUIRE( LoadAccess::searchLine( *crawlers[ 2 ] ).currentText() == "alpha" );
        }

        AND_WHEN( "the first comes back to the front" )
        {
            bringToFront( crawlers[ 0 ] );

            THEN( "it shows its check again, and, the plugins loaded without the Plugin's "
                  "group, drops the checks of the filters that are not there" )
            {
                REQUIRE( plugins->isLoaded() );
                REQUIRE( filtersPanel->checkedKeys() == QStringList{ keyX } );
                REQUIRE( savedChecks( *crawlers[ 0 ] ) == QStringList{ keyX } );
                REQUIRE( searches == restoredSearches );
            }
        }
    }

    WHEN( "a filter is checked in the second tab" )
    {
        bringToFront( crawlers[ 1 ] );
        auto* tree = filtersPanel->findChild<QTreeWidget*>();
        REQUIRE( tree != nullptr );
        // The groups are under the sections of the tab (#998).
        const auto found = tree->findItems( QStringLiteral( "Restored" ),
                                            Qt::MatchExactly | Qt::MatchRecursive );
        REQUIRE( found.size() == 1 );
        auto* group = found.first();
        group->child( 0 )->setCheckState( 0, Qt::Checked );
        QTest::qWait( 300 );

        THEN( "the tab saves both its checks with the Session" )
        {
            REQUIRE( sorted( savedChecks( *crawlers[ 1 ] ) ) == sorted( { keyX, keyY } ) );
        }
    }

    mainWindow.reset();
}

// A window restored from the Session shows the tab that was in front when the
// Session was saved, not the last one (#542).
SCENARIO( "A restored window shows the tab that was in front", "[ui][session]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_542" );

    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_restore_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_restore_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    const StoredSessionWindow stored{ windowId,
                                      { { QFileInfo( firstFile ).absoluteFilePath(), QString{} },
                                        { QFileInfo( secondFile ).absoluteFilePath(), QString{} } },
                                      0 };
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    WHEN( "the window's Session is restored with its first tab saved in front" )
    {
        mainWindow->reloadSession();

        THEN( "the first tab is in front" )
        {
            auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
            REQUIRE( tabArea != nullptr );
            REQUIRE( tabArea->findChildren<CrawlerWidget*>().size() == 2 );
            // The Log Files' tabs are the last two, in the order they were
            // saved; a dashboard tab, if any, comes before them.
            REQUIRE( tabArea->currentIndex() == tabArea->count() - 2 );
        }
    }

    mainWindow.reset();
}

// The restore brings the window back to the tab that was in front once every
// tab is added. That is the restore's own tab change, not the user activating
// the tab, which would run its Kept Searches at once (#781): they stay held
// until the queued Log Files have loaded, as #780 holds them (#787).
SCENARIO( "The window's own restore holds the tab in front's Kept Searches until the queued Log "
          "Files have loaded",
          "[ui][session][keptsearches]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_787" );

    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_restore_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_restore_second_XXXXXX" ) };
    QTemporaryFile thirdFile{ QDir::temp().filePath( "mainwindow_restore_third_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile, &thirdFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }

    // One Kept Search of two Matches in every tab.
    ViewState saved;
    saved.searches = { KeptSearchState{ .pattern = "Log Line" } };
    saved.currentSearch = 0;
    const auto context = encodeViewState( saved );

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    // The first tab in front: the last tab added is current until the restore
    // brings the window back to it.
    const StoredSessionWindow stored{ windowId,
                                      { { QFileInfo( firstFile ).absoluteFilePath(), context },
                                        { QFileInfo( secondFile ).absoluteFilePath(), context },
                                        { QFileInfo( thirdFile ).absoluteFilePath(), context } },
                                      0 };
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    WHEN( "the window's Session is restored" )
    {
        mainWindow->reloadSession();

        auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
        REQUIRE( tabArea != nullptr );
        // The tabs in the order they were saved, found by their Log Files.
        std::vector<CrawlerWidget*> crawlers;
        for ( auto* file : { &firstFile, &secondFile, &thirdFile } ) {
            const auto path = QFileInfo( *file ).absoluteFilePath();
            for ( auto* crawler : tabArea->findChildren<CrawlerWidget*>() ) {
                if ( windowSession.getFilename( crawler ) == path ) {
                    crawlers.push_back( crawler );
                }
            }
        }
        REQUIRE( crawlers.size() == 3 );
        auto* front = qobject_cast<CrawlerWidget*>( tabArea->currentWidget() );
        REQUIRE( front == crawlers.front() );

        // What each tab did, in order: "loaded" or "searched".
        std::vector<std::pair<QString, int>> steps;
        for ( auto tab = 0; tab < 3; ++tab ) {
            auto& openLogFile
                = openLogFileOf( *appSession, *crawlers[ static_cast<size_t>( tab ) ] );
            QObject::connect( &openLogFile, &OpenLogFile::loadingFinished, mainWindow.get(),
                              [ &steps, tab ] { steps.emplace_back( "loaded", tab ); } );
            QObject::connect(
                &openLogFile, &OpenLogFile::searchUpdated, mainWindow.get(),
                [ &steps, tab ]( const SearchSessionState& state ) {
                    if ( state.phase != SearchSession::Phase::Idle
                         && std::ranges::find( steps, std::pair{ QString( "searched" ), tab } )
                                == steps.end() ) {
                        steps.emplace_back( "searched", tab );
                    }
                } );
        }

        THEN( "the tab in front's Kept Search is held still as the restore returns" )
        {
            REQUIRE( openLogFileOf( *appSession, *front ).holdsSearches() );
        }

        THEN( "it starts only once the last queued Log File has loaded" )
        {
            REQUIRE( waitUiState( [ & ] {
                return std::ranges::count_if(
                           steps, []( const auto& step ) { return step.first == "searched"; } )
                       == 3;
            } ) );
            const auto at = [ &steps ]( const char* step, int tab ) {
                const auto found = std::ranges::find( steps, std::pair{ QString( step ), tab } );
                REQUIRE( found != steps.end() );
                return found - steps.begin();
            };
            REQUIRE( at( "searched", 0 ) > at( "loaded", 1 ) );
            REQUIRE( at( "searched", 0 ) > at( "loaded", 2 ) );
            REQUIRE( at( "searched", 0 ) < at( "searched", 1 ) );
            REQUIRE( at( "searched", 1 ) < at( "searched", 2 ) );
        }
    }

    mainWindow.reset();
}

// A restored Log File shows the Log Line that was at the top of its Viewport
// when the Session was saved, once its first load is done; one still waiting
// for its turn keeps that Scroll Position for the next save (#559).
SCENARIO( "A restored Log File stands where it stood", "[ui][session]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_559" );

    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_position_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_position_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        for ( auto line = 0; line < 3000; ++line ) {
            file->write( QByteArray( "Log Line " ) + QByteArray::number( line ) + '\n' );
        }
        file->flush();
    }

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    const StoredSessionWindow stored{
        windowId,
        { { QFileInfo( firstFile ).absoluteFilePath(), R"({"S":[400,100],"SP":1200})" },
          { QFileInfo( secondFile ).absoluteFilePath(), R"({"S":[400,100],"SP":900})" } },
        0
    };
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    WHEN( "the window's Session is restored" )
    {
        mainWindow->reloadSession();
        auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
        REQUIRE( tabArea != nullptr );
        const auto logFileTabs = tabArea->logFileTabs();
        REQUIRE( logFileTabs.size() == 2 );
        const auto* first = qobject_cast<CrawlerWidget*>( tabArea->widget( logFileTabs.front() ) );
        const auto* second = qobject_cast<CrawlerWidget*>( tabArea->widget( logFileTabs.back() ) );
        REQUIRE( first != nullptr );
        REQUIRE( second != nullptr );

        THEN( "the text view of the tab in front stands on the saved Log Line once loaded" )
        {
            const auto& textView = LoadAccess::textView( *first );
            REQUIRE( waitUiState( [ & ] { return textView.getTopLine() == 1200_lnum; }, 10000 ) );
        }

        AND_THEN( "the tab behind it saves the Scroll Position it was restored with, loaded or "
                  "not" )
        {
            const auto saved = decodeViewState( second->context()->toString(), QuickFindPolicy{} );
            REQUIRE( saved.scrollPosition == 900 );
        }
    }

    mainWindow.reset();
}

namespace {

// Waits until the archives of the window's restored Session are decompressed,
// and their tabs added or left out (#610).
bool waitForArchiveRestores( const MainWindow& window )
{
    const auto* restores = window.findChild<ArchiveMemberDecompression*>();
    return restores != nullptr && waitUiState( [ restores ] { return restores->isIdle(); }, 10000 );
}

} // namespace

// A Log File decompressed from an archive is read from a temporary file that
// is gone by the next start. A restored window decompresses the archive again,
// without asking, and the Log File comes back where it stood; one whose
// archive is gone does not come back, and nothing is said about it (#596).
SCENARIO( "A restored window reopens a decompressed Log File from its archive",
          "[ui][session][archive]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_596" );

    QTemporaryDir archives;
    REQUIRE( archives.isValid() );
    const auto archivePath = archives.filePath( "restored.log.gz" );
    {
        KCompressionDevice archive( archivePath, KCompressionDevice::GZip );
        REQUIRE( archive.open( QIODevice::WriteOnly ) );
        for ( auto line = 0; line < 3000; ++line ) {
            archive.write( QByteArray( "Log Line " ) + QByteArray::number( line ) + '\n' );
        }
    }
    const ArchiveMember member{ archivePath, { QString{} } };
    const ArchiveMember goneMember{ archives.filePath( "gone.zip" ), { "app.log" } };

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    // Stored after the Session was built, which reads the settings store, and
    // written to it, so that the window reads it too. The temporary files the
    // two were read from are gone.
    auto& stored = SessionInfo::getSynced();
    stored.add( windowId );
    stored.setOpenFiles(
        windowId,
        { { archives.filePath( "restored.log.gz.AbCdEf" ), R"({"S":[400,100],"SP":1200})", member },
          { archives.filePath( "app.log.GhIjKl" ), QString{}, goneMember } },
        0 );
    stored.save();
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    // Whatever the window asks or reports is counted and closed.
    int messagesShown = 0;
    QTimer messageDriver;
    QObject::connect( &messageDriver, &QTimer::timeout, [ &messagesShown ] {
        if ( auto* box = qobject_cast<QMessageBox*>( QApplication::activeModalWidget() ) ) {
            ++messagesShown;
            box->reject();
        }
    } );
    messageDriver.start( 10 );

    WHEN( "the window's Session is restored" )
    {
        mainWindow->reloadSession();
        auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
        REQUIRE( tabArea != nullptr );
        // The archives decompress in the background (#610).
        REQUIRE( waitForArchiveRestores( *mainWindow ) );
        const auto logFileTabs = tabArea->logFileTabs();

        THEN( "the Log File is back from its archive, where it stood, and nothing else is" )
        {
            REQUIRE( logFileTabs.size() == 1 );
            auto* restored = qobject_cast<CrawlerWidget*>( tabArea->widget( logFileTabs.front() ) );
            REQUIRE( restored != nullptr );
            const auto& textView = LoadAccess::textView( *restored );
            REQUIRE( waitUiState( [ & ] { return textView.getTopLine() == 1200_lnum; }, 10000 ) );
            REQUIRE( restored->state().lineCount.get() == 3000 );
            QTest::qWait( 50 );
            REQUIRE( messagesShown == 0 );
        }

        AND_WHEN( "the application quits, which saves the Session" )
        {
            appSession->setExitRequested( true );
            mainWindow->close();
            appSession->setExitRequested( false );

            THEN( "the Log File is saved with its archive once more" )
            {
                const auto saved = SessionInfo::get().openFiles( windowId );
                REQUIRE( saved.size() == 1 );
                REQUIRE( saved.front().archiveMember == member );
            }
        }
    }

    mainWindow.reset();
    auto& left = SessionInfo::getSynced();
    left.remove( windowId );
    left.save();
}

// A restored window does not wait for the archives of its decompressed Log
// Files: the other tabs are there, and in use, at once, and the tab of each
// archive comes once it is decompressed, where it stood and with its view
// state. It takes the front only while the window shows the tab the restore
// put there. A broken archive's tab never comes, and nothing is said about
// it; a window closed meanwhile saves the Log File with its archive (#610).
SCENARIO( "A restored window is in use while the archive of a Log File decompresses",
          "[ui][session][archive]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_610" );

    QTemporaryDir archives;
    REQUIRE( archives.isValid() );
    const auto archivePath = archives.filePath( "restored.log.gz" );
    {
        KCompressionDevice archive( archivePath, KCompressionDevice::GZip );
        REQUIRE( archive.open( QIODevice::WriteOnly ) );
        for ( auto line = 0; line < 3000; ++line ) {
            archive.write( QByteArray( "Log Line " ) + QByteArray::number( line ) + '\n' );
        }
    }
    // Named as an archive, and none.
    const auto brokenPath = archives.filePath( "broken.zip" );
    {
        QFile broken( brokenPath );
        REQUIRE( broken.open( QIODevice::WriteOnly ) );
        broken.write( "not an archive at all\n" );
    }
    const ArchiveMember member{ archivePath, { QString{} } };
    const ArchiveMember brokenMember{ brokenPath, { "app.log" } };

    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_archive_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_archive_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }
    const auto firstPath = QFileInfo( firstFile ).absoluteFilePath();
    const auto secondPath = QFileInfo( secondFile ).absoluteFilePath();

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    // The Log File from the archive was in front. The temporary files the two
    // decompressed ones were read from are gone.
    const StoredSessionWindow stored{
        windowId,
        { { firstPath, QString{} },
          { archives.filePath( "restored.log.gz.AbCdEf" ), R"({"S":[400,100],"SP":1200})", member },
          { archives.filePath( "app.log.GhIjKl" ), QString{}, brokenMember },
          { secondPath, QString{} } },
        1
    };
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    // Whatever the window asks or reports is counted and closed.
    int messagesShown = 0;
    QTimer messageDriver;
    QObject::connect( &messageDriver, &QTimer::timeout, [ &messagesShown ] {
        if ( auto* box = qobject_cast<QMessageBox*>( QApplication::activeModalWidget() ) ) {
            ++messagesShown;
            box->reject();
        }
    } );
    messageDriver.start( 10 );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    const auto crawlerAt = [ tabArea ]( qsizetype logFileTab ) {
        return qobject_cast<CrawlerWidget*>(
            tabArea->widget( tabArea->logFileTabs().at( logFileTab ) ) );
    };
    const auto pathOf = [ tabArea ]( qsizetype logFileTab ) {
        return QDir::fromNativeSeparators(
            tabArea->tabToolTip( tabArea->logFileTabs().at( logFileTab ) ) );
    };

    WHEN( "the window's Session is restored" )
    {
        mainWindow->reloadSession();

        THEN( "the other tabs are there at once, the one before it in front" )
        {
            REQUIRE( tabArea->logFileTabs().size() == 2 );
            REQUIRE( pathOf( 0 ) == firstPath );
            REQUIRE( pathOf( 1 ) == secondPath );
            REQUIRE( tabArea->currentWidget() == crawlerAt( 0 ) );
        }

        AND_THEN( "its tab comes once decompressed, where it stood, in front and with its view "
                  "state, and the broken archive's never does" )
        {
            REQUIRE( waitForArchiveRestores( *mainWindow ) );
            REQUIRE( tabArea->logFileTabs().size() == 3 );
            REQUIRE( pathOf( 0 ) == firstPath );
            REQUIRE( QFileInfo( pathOf( 1 ) ).fileName().startsWith( "restored.log.gz" ) );
            REQUIRE( pathOf( 2 ) == secondPath );

            auto* restored = crawlerAt( 1 );
            REQUIRE( tabArea->currentWidget() == restored );
            const auto& textView = LoadAccess::textView( *restored );
            REQUIRE( waitUiState( [ & ] { return textView.getTopLine() == 1200_lnum; }, 10000 ) );
            REQUIRE( restored->state().lineCount.get() == 3000 );
            QTest::qWait( 50 );
            REQUIRE( messagesShown == 0 );
        }
    }

    WHEN( "the user brings another tab to the front before the archive is decompressed" )
    {
        mainWindow->reloadSession();
        auto* chosen = crawlerAt( 1 );
        tabArea->setCurrentWidget( chosen );
        REQUIRE( waitForArchiveRestores( *mainWindow ) );

        THEN( "its tab comes where it stood, behind the one the user chose" )
        {
            REQUIRE( tabArea->logFileTabs().size() == 3 );
            REQUIRE( QFileInfo( pathOf( 1 ) ).fileName().startsWith( "restored.log.gz" ) );
            REQUIRE( tabArea->currentWidget() == chosen );
        }
    }

    WHEN( "the window closes, which saves the Session, before the archive is decompressed" )
    {
        mainWindow->reloadSession();
        appSession->setExitRequested( true );
        mainWindow->close();
        appSession->setExitRequested( false );

        THEN( "the Log Files are saved with their archives, where they stood, the one in front "
              "still in front" )
        {
            const auto saved = SessionInfo::get().openFiles( windowId );
            REQUIRE( saved.size() == 4 );
            REQUIRE( saved[ 1 ].archiveMember == member );
            REQUIRE( saved[ 2 ].archiveMember == brokenMember );
            REQUIRE( SessionInfo::get().currentFile( windowId ) == 1 );
        }

        AND_THEN( "no tab comes to the closed window, and it goes without waiting for one" )
        {
            QTest::qWait( 200 );
            REQUIRE( tabArea->logFileTabs().isEmpty() );
            mainWindow.reset();
        }
    }

    WHEN( "the window goes while the archive decompresses" )
    {
        mainWindow->reloadSession();
        mainWindow.reset();

        THEN( "nothing arrives after it" )
        {
            QTest::qWait( 200 );
            REQUIRE( messagesShown == 0 );
        }
    }

    mainWindow.reset();
}

namespace {

// The window's action with this text, as the menus show it.
QAction* windowAction( const MainWindow& window, const char* text )
{
    const auto translated = QApplication::translate( "logsquirl::mainwindow::action", text );
    for ( auto* action : window.findChildren<QAction*>() ) {
        if ( action->text() == translated ) {
            return action;
        }
    }
    return nullptr;
}

} // namespace

// The window hears only the tab in front. A tab brought to the front while
// its Log File is still loading -- a restored Log File still waiting for its
// turn, or one being reloaded -- replays that it is loading, and the window
// shows it loading at once instead of what it showed for the tab before, even
// before the load has made any progress (#540).
SCENARIO( "A Log File still loading in a background tab shows as loading when its tab is shown",
          "[ui][loading]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_540" );

    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_loading_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_loading_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }
    const auto firstName = QFileInfo( firstFile ).fileName();
    const auto secondName = QFileInfo( secondFile ).fileName();

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    const StoredSessionWindow stored{ windowId,
                                      { { QFileInfo( firstFile ).absoluteFilePath(), QString{} },
                                        { QFileInfo( secondFile ).absoluteFilePath(), QString{} } },
                                      0 };
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* toolBar = mainWindow->findChild<QToolBar*>();
    REQUIRE( toolBar != nullptr );
    auto* infoLine = toolBar->findChild<PathLine*>();
    REQUIRE( infoLine != nullptr );
    auto* reloadAction = windowAction( *mainWindow, logsquirl::mainwindow::action::reloadText );
    REQUIRE( reloadAction != nullptr );
    auto* stopAction = windowAction( *mainWindow, logsquirl::mainwindow::action::stopText );
    REQUIRE( stopAction != nullptr );

    const auto showsLoading = [ & ]( const QString& name ) {
        return infoLine->text().contains( name ) && !reloadAction->isEnabled()
               && stopAction->isEnabled();
    };
    const auto showsLoaded = [ & ]( const QString& name ) {
        return infoLine->text().contains( name ) && reloadAction->isEnabled()
               && !stopAction->isEnabled();
    };

    GIVEN( "a restored Session whose second Log File waits for its turn" )
    {
        mainWindow->reloadSession();
        const auto logFileTabs = tabArea->logFileTabs();
        REQUIRE( logFileTabs.size() == 2 );
        REQUIRE( tabArea->currentIndex() == logFileTabs.front() );

        WHEN( "its tab is shown before it has loaded" )
        {
            tabArea->setCurrentIndex( logFileTabs.back() );

            THEN( "the window shows it loading at once" )
            {
                REQUIRE( showsLoading( secondName ) );

                AND_THEN( "it shows it loaded once the load has finished" )
                {
                    REQUIRE( waitUiState( [ & ] { return showsLoaded( secondName ); }, 10000 ) );
                }
            }
        }
    }

    GIVEN( "two loaded Log Files, the one in the background reloaded" )
    {
        mainWindow->loadFileNonInteractive( firstFile.fileName() );
        mainWindow->loadFileNonInteractive( secondFile.fileName() );
        REQUIRE( waitUiState(
            [ & ] { return tabArea->logFileTabs().size() == 2 && showsLoaded( secondName ); },
            10000 ) );
        auto* first
            = qobject_cast<CrawlerWidget*>( tabArea->widget( tabArea->logFileTabs().front() ) );
        REQUIRE( first != nullptr );
        REQUIRE( tabArea->currentWidget() != first );
        QTest::qWait( 100 );

        first->reload();

        WHEN( "its tab is shown before the reload has finished" )
        {
            tabArea->setCurrentWidget( first );

            THEN( "the window shows it loading, not the Log File shown before" )
            {
                REQUIRE( showsLoading( firstName ) );

                AND_THEN( "it shows it loaded once the reload has finished" )
                {
                    REQUIRE( waitUiState( [ & ] { return showsLoaded( firstName ); }, 10000 ) );
                }
            }
        }
    }

    mainWindow.reset();
}

// The window shows the loading progress of the tab in front only. A tab keeps
// the progress of its load and shows it at once when it is brought to the
// front; a tab that has loaded takes the gauge away (#541).
SCENARIO( "Loading progress follows the tab in front", "[ui][loading]" )
{
    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_progress_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_progress_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }
    const auto firstName = QFileInfo( firstFile ).fileName();
    const auto secondName = QFileInfo( secondFile ).fileName();

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    WindowSession windowSession{ appSession, "Main", 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* toolBar = mainWindow->findChild<QToolBar*>();
    REQUIRE( toolBar != nullptr );
    auto* infoLine = toolBar->findChild<PathLine*>();
    REQUIRE( infoLine != nullptr );
    auto* reloadAction = windowAction( *mainWindow, logsquirl::mainwindow::action::reloadText );
    REQUIRE( reloadAction != nullptr );

    // The gauge is the gradient behind the info line's text.
    const auto showsGauge = [ & ] {
        return infoLine->palette().brush( infoLine->backgroundRole() ).gradient() != nullptr;
    };
    const auto showsLoaded = [ & ]( const QString& name ) {
        return infoLine->text().contains( name ) && reloadAction->isEnabled() && !showsGauge();
    };

    GIVEN( "two loaded Log Files, the second in front" )
    {
        mainWindow->loadFileNonInteractive( firstFile.fileName() );
        mainWindow->loadFileNonInteractive( secondFile.fileName() );
        REQUIRE( waitUiState(
            [ & ] { return tabArea->logFileTabs().size() == 2 && showsLoaded( secondName ); },
            10000 ) );
        auto* first
            = qobject_cast<CrawlerWidget*>( tabArea->widget( tabArea->logFileTabs().front() ) );
        auto* second
            = qobject_cast<CrawlerWidget*>( tabArea->widget( tabArea->logFileTabs().back() ) );
        REQUIRE( first != nullptr );
        REQUIRE( second != nullptr );
        REQUIRE( tabArea->currentWidget() == second );
        QTest::qWait( 100 );

        WHEN( "the Log File in the background tells that its load has progressed" )
        {
            // As a load under way tells it; these Log Files are too small to
            // be caught between two ticks of a real load.
            Q_EMIT openLogFileOf( *appSession, *first ).loadingProgressed( 42 );
            QTest::qWait( 50 );

            THEN( "the window still shows the Log File in front, loaded, with no gauge" )
            {
                REQUIRE( showsLoaded( secondName ) );
                REQUIRE_FALSE( infoLine->text().contains( "42 %" ) );
            }

            AND_WHEN( "its tab is brought to the front" )
            {
                tabArea->setCurrentWidget( first );

                THEN( "the window shows its progress at once" )
                {
                    REQUIRE( infoLine->text().contains( firstName ) );
                    REQUIRE( infoLine->text().contains( "(42 %)" ) );
                    REQUIRE( showsGauge() );
                    REQUIRE_FALSE( reloadAction->isEnabled() );

                    AND_WHEN( "the loaded tab is brought back to the front" )
                    {
                        tabArea->setCurrentWidget( second );

                        THEN( "the gauge is gone" )
                        {
                            REQUIRE( showsLoaded( secondName ) );
                        }
                    }
                }
            }
        }
    }

    mainWindow.reset();
}

namespace {

// Leaves the stored tab names and groups as they were once it goes.
class KeptTabLabels {
public:
    KeptTabLabels()
        : names_( TabNameMapping::getSynced() )
        , groups_( TabGroupInfo::getSynced() )
    {
    }

    ~KeptTabLabels()
    {
        names_.save();
        TabNameMapping::getSynced();
        groups_.save();
        TabGroupInfo::getSynced();
    }

    KeptTabLabels( const KeptTabLabels& ) = delete;
    KeptTabLabels& operator=( const KeptTabLabels& ) = delete;
    KeptTabLabels( KeptTabLabels&& ) = delete;
    KeptTabLabels& operator=( KeptTabLabels&& ) = delete;

private:
    const TabNameMapping names_;
    const TabGroupInfo groups_;
};

} // namespace

// File > Save Session As... writes the window's Session to a Session File, and
// File > Open Session... opens it in a new window: the Log Files in their
// order, the tab in front, each where it stood, with its tab name and group,
// and one from an archive decompressed again. A Log File open already stays
// where it is; when none can be opened, the notice alone shows (#576).
SCENARIO( "A window's Session saves to a Session File and opens from it in a new window",
          "[ui][session][file]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_576" );
    const auto openerId = QStringLiteral( "mainwindow_load_test_window_576_opener" );
    const auto openedId = QStringLiteral( "mainwindow_load_test_window_576_opened" );
    const KeptTabLabels keptLabels;

    QTemporaryDir folder;
    REQUIRE( folder.isValid() );
    const auto logPath = [ &folder ]( const QString& name ) {
        const auto path
            = QDir::cleanPath( QFileInfo( folder.filePath( name ) ).absoluteFilePath() );
        QFile file( path );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        for ( auto line = 0; line < 3000; ++line ) {
            file.write( QByteArray( "Log Line " ) + QByteArray::number( line ) + '\n' );
        }
        return path;
    };
    const auto firstPath = logPath( "first.log" );
    const auto secondPath = logPath( "second.log" );
    const auto archivePath = folder.filePath( "archived.log.gz" );
    {
        KCompressionDevice archive( archivePath, KCompressionDevice::GZip );
        REQUIRE( archive.open( QIODevice::WriteOnly ) );
        archive.write( "archived Log Line\n" );
    }
    const ArchiveMember member{ archivePath, { QString{} } };
    const auto sessionPath = folder.filePath( "incident.logsquirl-session" );

    TabNameMapping::getSynced().setTabName( firstPath, "Alpha" ).save();
    auto& groups = TabGroupInfo::getSynced();
    groups.addTabToGroup( groups.addGroup( "Session576", QColor( "#3a7bd5" ) ), secondPath );
    groups.save();

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    const StoredSessionWindow stored{ windowId,
                                      { { firstPath, QString{} },
                                        { folder.filePath( "archived.log.AbCdEf" ), QString{},
                                          member },
                                        { secondPath, R"({"S":[400,100],"SP":1200})" } },
                                      2 };
    WindowSession windowSession{ appSession, windowId, 0 };
    WindowSession openerSession{ appSession, openerId, 1 };
    WindowSession openedSession{ appSession, openedId, 2 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    std::unique_ptr<MainWindow> opener;
    std::unique_ptr<MainWindow> opened;
    QTimer::singleShot( 0, [ & ] {
        mainWindow.reset( new MainWindow( windowSession, plugins ) );
        opener.reset( new MainWindow( openerSession, plugins ) );
    } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    REQUIRE( opener != nullptr );
    showUntilExposed( *mainWindow );

    // The new window the application would open for a Session File.
    int windowsAskedFor = 0;
    bool openedExposed = false;
    QObject::connect( opener.get(), &MainWindow::sessionFileOpened,
                      [ & ]( const SessionFileRead& read ) {
                          ++windowsAskedFor;
                          opened.reset( new MainWindow( openedSession, plugins ) );
                          opened->restoreSessionFile( read );
                          // In the emit of the opener: a failed wait is
                          // required outside it.
                          opened->show();
                          openedExposed = QTest::qWaitForWindowExposed( opened.get() );
                      } );

    // Whatever a window says is kept and closed.
    QStringList messages;
    QTimer messageDriver;
    QObject::connect( &messageDriver, &QTimer::timeout, [ &messages ] {
        if ( auto* box = qobject_cast<QMessageBox*>( QApplication::activeModalWidget() ) ) {
            messages.append( box->text() );
            box->reject();
        }
    } );
    messageDriver.start( 10 );

    mainWindow->reloadSession();
    REQUIRE( waitForArchiveRestores( *mainWindow ) );
    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    REQUIRE( tabArea->logFileTabs().size() == 3 );

    THEN( "the File menu offers both, and each can be given a shortcut" )
    {
        REQUIRE( windowAction( *mainWindow, "Open Session..." ) != nullptr );
        REQUIRE( windowAction( *mainWindow, "Save Session As..." ) != nullptr );
        const auto& shortcuts = ShortcutAction::defaultShortcutList();
        REQUIRE( shortcuts.contains( ShortcutAction::MainWindowOpenSession ) );
        REQUIRE( shortcuts.contains( ShortcutAction::MainWindowSaveSessionAs ) );
    }

    WHEN( "the window's Session is saved to a Session File" )
    {
        REQUIRE( mainWindow->saveSessionFile( sessionPath ) );
        REQUIRE( QFileInfo::exists( sessionPath ) );

        AND_WHEN( "it is opened while its Log Files are open in the window" )
        {
            opener->openSessionFile( sessionPath );

            THEN( "no window opens, and the notice names the Log Files" )
            {
                REQUIRE( waitUiState( [ & ] { return !messages.isEmpty(); }, 5000 ) );
                REQUIRE( windowsAskedFor == 0 );
                REQUIRE( messages.front().contains( QDir::toNativeSeparators( firstPath ) ) );
            }
        }

        AND_WHEN( "the window is closed and the Session File opened" )
        {
            appSession->setExitRequested( true );
            mainWindow->close();
            appSession->setExitRequested( false );
            mainWindow.reset();
            // What the tabs are named and grouped in comes from the file.
            TabNameMapping::getSynced().setTabName( firstPath, QString{} ).save();
            TabGroupInfo::getSynced().removeTabFromGroup( secondPath ).save();

            opener->openSessionFile( sessionPath );
            REQUIRE( windowsAskedFor == 1 );
            REQUIRE( opened != nullptr );
            REQUIRE( openedExposed );
            REQUIRE( waitForArchiveRestores( *opened ) );
            auto* openedTabs = opened->findChild<TabbedCrawlerWidget*>();
            REQUIRE( openedTabs != nullptr );
            const auto tabs = openedTabs->logFileTabs();

            THEN( "a new window shows its Log Files in order, the saved tab in front where it "
                  "stood, with their names and groups, and nothing is said" )
            {
                REQUIRE( tabs.size() == 3 );
                const auto pathOf = [ openedTabs ]( int index ) {
                    return QDir::fromNativeSeparators( openedTabs->tabToolTip( index ) );
                };
                REQUIRE( pathOf( tabs[ 0 ] ) == firstPath );
                REQUIRE( QFileInfo( pathOf( tabs[ 1 ] ) ).fileName().startsWith( "archived.log" ) );
                REQUIRE( pathOf( tabs[ 2 ] ) == secondPath );
                REQUIRE( openedTabs->currentIndex() == tabs[ 2 ] );
                REQUIRE( openedTabs->tabText( tabs[ 0 ] ) == "Alpha" );
                const auto group = openedTabs->groupOfTab( tabs[ 2 ] );
                REQUIRE( group.has_value() );
                REQUIRE( group->name == "Session576" );
                REQUIRE( group->color == QColor( "#3a7bd5" ) );

                auto* front = qobject_cast<CrawlerWidget*>( openedTabs->widget( tabs[ 2 ] ) );
                REQUIRE( front != nullptr );
                const auto& textView = LoadAccess::textView( *front );
                REQUIRE(
                    waitUiState( [ & ] { return textView.getTopLine() == 1200_lnum; }, 10000 ) );
                QTest::qWait( 50 );
                REQUIRE( messages.isEmpty() );
            }
        }
    }

    WHEN( "a file that is not a Session File is opened" )
    {
        const auto notSession = folder.filePath( "not.logsquirl-session" );
        {
            QFile file( notSession );
            REQUIRE( file.open( QIODevice::WriteOnly ) );
            file.write( R"({"format":"something-else","version":1})" );
        }
        opener->openSessionFile( notSession );

        THEN( "it says so, and no window opens" )
        {
            REQUIRE( waitUiState( [ & ] { return !messages.isEmpty(); }, 5000 ) );
            REQUIRE( messages.front()
                     == sessionFileErrorText( SessionFileError::NotASessionFile ) );
            REQUIRE( windowsAskedFor == 0 );
        }
    }

    messageDriver.stop();
    opened.reset();
    opener.reset();
    mainWindow.reset();
    auto& left = SessionInfo::getSynced();
    for ( const auto& id : { windowId, openerId, openedId } ) {
        left.remove( id );
    }
    left.save();
}

// A Session File names and groups the tabs of the Log Files that open from
// it; one whose archive cannot be decompressed again opens no tab, and its
// name and group are not stored (#576).
SCENARIO( "A Session File names and groups only the Log Files that open", "[ui][session][file]" )
{
    const auto openedId = QStringLiteral( "mainwindow_load_test_window_576_labels" );
    const KeptTabLabels keptLabels;

    QTemporaryDir folder;
    REQUIRE( folder.isValid() );
    const auto logPath
        = QDir::cleanPath( QFileInfo( folder.filePath( "kept.log" ) ).absoluteFilePath() );
    {
        QFile file( logPath );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        file.write( "a Log Line\n" );
    }
    const ArchiveMember goneMember{ folder.filePath( "gone.log.gz" ), { QString{} } };

    SessionFileRead read;
    read.window.files = { { logPath, QString{} },
                          { folder.filePath( "gone.log.AbCdEf" ), QString{}, goneMember } };
    read.window.currentFile = 0;
    read.window.tabs = { { "Kept", "Opened576" }, { "Gone", "Gone576" } };
    read.window.groups
        = { { "Opened576", QColor( "#3a7bd5" ) }, { "Gone576", QColor( "#d53a3a" ) } };

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    WindowSession openedSession{ appSession, openedId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> opened;
    QTimer::singleShot( 0, [ & ] { opened.reset( new MainWindow( openedSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( opened != nullptr );
    opened->restoreSessionFile( read );
    showUntilExposed( *opened );
    REQUIRE( waitForArchiveRestores( *opened ) );

    auto* tabs = opened->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabs != nullptr );
    const auto logFileTabs = tabs->logFileTabs();
    REQUIRE( logFileTabs.size() == 1 );
    const auto group = tabs->groupOfTab( logFileTabs.front() );
    REQUIRE( group.has_value() );
    REQUIRE( group->name == "Opened576" );
    REQUIRE( tabs->tabText( logFileTabs.front() ).endsWith( "Kept" ) );

    REQUIRE( TabNameMapping::get().tabName( goneMember.key() ).isEmpty() );
    REQUIRE_FALSE( TabGroupInfo::get().groupForTab( goneMember.key() ).has_value() );
    REQUIRE( std::ranges::none_of( TabGroupInfo::get().groups(), []( const auto& stored ) {
        return stored.name == "Gone576";
    } ) );

    opened.reset();
    auto& left = SessionInfo::getSynced();
    left.remove( openedId );
    left.save();
}

namespace {

// Opens the Log Files to be followed as the settings ask, for as long as it
// lives.
class FollowedOnLoad {
public:
    FollowedOnLoad()
        : before_( Configuration::get().followFileOnLoad() )
    {
        Configuration::get().setFollowFileOnLoad( true );
    }

    ~FollowedOnLoad()
    {
        Configuration::get().setFollowFileOnLoad( before_ );
    }

    FollowedOnLoad( const FollowedOnLoad& ) = delete;
    FollowedOnLoad& operator=( const FollowedOnLoad& ) = delete;
    FollowedOnLoad( FollowedOnLoad&& ) = delete;
    FollowedOnLoad& operator=( FollowedOnLoad&& ) = delete;

private:
    const bool before_;
};

} // namespace

// The window's follow action mirrors the View Set of the Log File in front:
// a Log File opened to be followed asks its View Set, and the action follows
// from its answer, not from the window setting it beside (#635).
SCENARIO( "A Log File opened to be followed shows followed in the window", "[ui][loading]" )
{
    const auto windowId = QStringLiteral( "mainwindow_load_test_window_635" );

    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_follow_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_follow_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }

    const FollowedOnLoad followedOnLoad;
    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    const StoredSessionWindow stored{ windowId,
                                      { { QFileInfo( firstFile ).absoluteFilePath(), QString{} },
                                        { QFileInfo( secondFile ).absoluteFilePath(), QString{} } },
                                      1 };
    WindowSession windowSession{ appSession, windowId, 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* followAction = windowAction( *mainWindow, logsquirl::mainwindow::action::followText );
    REQUIRE( followAction != nullptr );
    const auto frontFollowed = [ & ] {
        auto* front = qobject_cast<CrawlerWidget*>( tabArea->currentWidget() );
        return front != nullptr && front->state().follows && followAction->isChecked();
    };

    GIVEN( "a Log File opened" )
    {
        mainWindow->loadFileNonInteractive( firstFile.fileName() );

        THEN( "its tab is followed and the follow action checked" )
        {
            REQUIRE( waitUiState( frontFollowed, 10000 ) );
        }
    }

    GIVEN( "a Log File opened to be followed" )
    {
        // What the tab is as it opens, before the event loop turns: a
        // command that ends at once must find its tab followed already, or
        // a follow arriving later would outlast the command's end.
        std::optional<bool> followedAsOpened;
        auto provenance = LogFileProvenance::ordinary();
        provenance.whenOpened = [ & ]( CrawlerWidget* crawler ) {
            REQUIRE( crawler != nullptr );
            followedAsOpened = crawler->state().follows && followAction->isChecked();
            crawler->followSet( false );
        };
        REQUIRE( mainWindow->openLogFile( QFileInfo( firstFile ).absoluteFilePath(),
                                          std::move( provenance ), true ) );
        REQUIRE( waitUiState( [ & ] { return followedAsOpened.has_value(); }, 10000 ) );

        THEN( "its tab is followed the moment it opens, and a follow turned off then stays "
              "off" )
        {
            REQUIRE( *followedAsOpened );
            QTest::qWait( 50 );
            auto* front = qobject_cast<CrawlerWidget*>( tabArea->currentWidget() );
            REQUIRE( front != nullptr );
            REQUIRE_FALSE( front->state().follows );
            REQUIRE_FALSE( followAction->isChecked() );
        }
    }

    GIVEN( "a restored Session" )
    {
        mainWindow->reloadSession();
        const auto logFileTabs = tabArea->logFileTabs();
        REQUIRE( logFileTabs.size() == 2 );
        REQUIRE( tabArea->currentIndex() == logFileTabs.back() );

        THEN( "the tab in front is followed and the follow action checked" )
        {
            REQUIRE( waitUiState( frontFollowed, 10000 ) );
        }
    }

    mainWindow.reset();
}

// The window's actions reach the tab in front, and it alone, once, however
// often the tabs were switched (#635).
SCENARIO( "The window's actions reach only the tab in front and only once", "[ui][loading]" )
{
    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_actions_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_actions_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        file->write( "first Log Line\nsecond Log Line\n" );
        file->flush();
    }

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    WindowSession windowSession{ appSession, "Main", 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    auto* reloadAction = windowAction( *mainWindow, logsquirl::mainwindow::action::reloadText );
    REQUIRE( reloadAction != nullptr );

    mainWindow->loadFileNonInteractive( firstFile.fileName() );
    mainWindow->loadFileNonInteractive( secondFile.fileName() );
    REQUIRE( waitUiState(
        [ & ] { return tabArea->logFileTabs().size() == 2 && reloadAction->isEnabled(); },
        10000 ) );
    auto* first = qobject_cast<CrawlerWidget*>( tabArea->widget( tabArea->logFileTabs().front() ) );
    auto* second = qobject_cast<CrawlerWidget*>( tabArea->widget( tabArea->logFileTabs().back() ) );
    REQUIRE( first != nullptr );
    REQUIRE( second != nullptr );
    REQUIRE( waitUiState( [ & ] { return first->hasLoaded() && second->hasLoaded(); }, 10000 ) );
    QTest::qWait( 100 );

    GIVEN( "the tabs switched back and forth, the second in front" )
    {
        tabArea->setCurrentWidget( second );
        tabArea->setCurrentWidget( first );
        tabArea->setCurrentWidget( second );
        tabArea->setCurrentWidget( first );
        tabArea->setCurrentWidget( second );
        REQUIRE( reloadAction->isEnabled() );

        QSignalSpy firstFinished( first, &CrawlerWidget::loadingFinished );
        QSignalSpy secondFinished( second, &CrawlerWidget::loadingFinished );

        WHEN( "the reload action is triggered" )
        {
            reloadAction->trigger();

            THEN( "the Log File in front is reloaded, once, and the other not" )
            {
                REQUIRE( waitUiState( [ & ] { return !secondFinished.isEmpty(); }, 10000 ) );
                QTest::qWait( 300 );
                REQUIRE( secondFinished.count() == 1 );
                REQUIRE( secondFinished.first().at( 0 ).value<LoadingStatus>()
                         == LoadingStatus::Successful );
                REQUIRE( firstFinished.isEmpty() );
            }
        }
    }

    mainWindow.reset();
}

// A loaded Log File brought to the front shows beside the info line the Log
// Line selected in it, not the first (#692).
SCENARIO( "The window shows the selected Log Line of the tab brought to the front",
          "[ui][loading]" )
{
    QTemporaryFile firstFile{ QDir::temp().filePath( "mainwindow_selected_first_XXXXXX" ) };
    QTemporaryFile secondFile{ QDir::temp().filePath( "mainwindow_selected_second_XXXXXX" ) };
    for ( auto* file : { &firstFile, &secondFile } ) {
        REQUIRE( file->open() );
        for ( int line = 0; line < 10; ++line ) {
            file->write( QByteArray( "Log Line " ) + QByteArray::number( line ) + '\n' );
        }
        file->flush();
    }

    auto appSession
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    WindowSession windowSession{ appSession, "Main", 0 };
    const auto plugins = std::make_shared<logsquirl::plugins::ApplicationPlugins>();

    std::unique_ptr<MainWindow> mainWindow;
    QTimer::singleShot( 0,
                        [ & ] { mainWindow.reset( new MainWindow( windowSession, plugins ) ); } );
    QTest::qWait( 100 );
    REQUIRE( mainWindow != nullptr );
    showUntilExposed( *mainWindow );

    auto* tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabArea != nullptr );
    // The field beside the info line that says the selected Log Line.
    const auto lineField = [ & ]() -> QString {
        for ( const auto* label : mainWindow->findChildren<QLabel*>() ) {
            if ( label->text().startsWith( "Ln:" ) ) {
                return label->text();
            }
        }
        return {};
    };

    mainWindow->loadFileNonInteractive( firstFile.fileName() );
    mainWindow->loadFileNonInteractive( secondFile.fileName() );
    REQUIRE( waitUiState( [ & ] { return tabArea->logFileTabs().size() == 2; }, 10000 ) );
    auto* first = qobject_cast<CrawlerWidget*>( tabArea->widget( tabArea->logFileTabs().front() ) );
    auto* second = qobject_cast<CrawlerWidget*>( tabArea->widget( tabArea->logFileTabs().back() ) );
    REQUIRE( first != nullptr );
    REQUIRE( second != nullptr );
    REQUIRE( waitUiState( [ & ] { return first->hasLoaded() && second->hasLoaded(); }, 10000 ) );
    QTest::qWait( 100 );

    GIVEN( "a Log Line selected in the first Log File" )
    {
        tabArea->setCurrentWidget( first );
        auto* textView = first->findChild<LogMainView*>();
        REQUIRE( textView != nullptr );
        textView->selectAndDisplayLine( 5_lnum );
        REQUIRE( waitUiState( [ & ] { return lineField().startsWith( "Ln:6/10" ); }, 10000 ) );

        WHEN( "the other tab is shown, and the first again" )
        {
            tabArea->setCurrentWidget( second );
            tabArea->setCurrentWidget( first );

            THEN( "the window shows the Log Line selected in it" )
            {
                REQUIRE( lineField().startsWith( "Ln:6/10" ) );
            }
        }
    }

    mainWindow.reset();
}
