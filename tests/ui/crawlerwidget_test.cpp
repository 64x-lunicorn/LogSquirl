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

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "scroll_position_string.h"
#include "textencoding.h"
#include <QApplication>
#include <QHeaderView>
#include <QImage>
#include <QPointer>
#include <QScrollBar>
#include <QShortcut>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>
#include <QTimer>
#include <qglobal.h>
#include <qnamespace.h>
#include <qtestmouse.h>

#include "logformatcatalog.h"
#include "savedsearches.h"
#include "session.h"
#include "sessioninfo.h"
#include "stored_session.h"
#include "test_policies.h"
#include "test_utils.h"
#include "valuenames_fixture.h"

#include "logdata.h"
#include "logfiltereddata.h"

#include "abstractlogview.h"
#include "chartpanel.h"
#include "chartseriesdialog.h"
#include "configuration.h"
#include "crawler_children.h"
#include "crawlerwidget.h"
#include "fake_file_watch.h"
#include "filteredview.h"
#include "fontutils.h"
#include "highlighterset.h"
#include "infoline.h"
#include "logformatdefinition.h"
#include "logtableview.h"
#include "open_log_file_of.h"
#include "optionsdialog.h"
#include "quickfindmux.h"
#include "quickfindpattern.h"
#include "searchlinewidget_access.h"
#include "shortcuts.h"
#include "sidebartab.h"
#include "source_body_format.h"
#include "textviewscrolling.h"
#include "viewstatecodec.h"

#include "shown_widget.h"
#include "theme.h"

#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

static const qint64 SL_NB_LINES = 100LL;

namespace {
bool generateDataFiles( QTemporaryFile& file )
{
    char newLine[ 90 ];

    if ( file.open() ) {
        for ( int i = 0; i < SL_NB_LINES; i++ ) {
            snprintf( newLine, 89,
                      "LOGDATA \t is a part of glogg, we are going to test it thoroughly, this is "
                      "line %06d",
                      i );
            file.write( newLine, static_cast<qint64>( qstrlen( newLine ) ) );
#ifdef Q_OS_WIN
            file.write( "\r\n", 2 );
#else
            file.write( "\n", 1 );
#endif
        }
        file.flush();
    }

    return true;
}

// The Log Format the Table View tests have their Log Files recognized with:
// a source word and a body, as every Log Line generateDataFiles() writes.
constexpr auto PresentationsFormatName = "crawlerwidget_test_presentations";

// The Log Format Catalog of a Session whose Log Files are recognized with
// PresentationsFormatName, its Policies recognizingPolicies().
std::shared_ptr<LogFormatCatalog> presentationsCatalog()
{
    return sourceBodyFormatCatalog( PresentationsFormatName );
}

} // namespace

struct CrawlerWidgetPrivate {};

template <>
struct TextViewScrolling::access_by<CrawlerWidgetPrivate> {
    // Whether the Visual Lines of the bottom lines are kept from the last
    // count, to be extended when lines are appended.
    static bool bottomLinesKept( const TextViewScrolling& scrolling )
    {
        return scrolling.bottomLines_.has_value();
    }
};

template <>
struct AbstractLogView::access_by<CrawlerWidgetPrivate> {
    static bool bottomLinesKept( const AbstractLogView& view )
    {
        return TextViewScrolling::access_by<CrawlerWidgetPrivate>::bottomLinesKept(
            view.scrolling_ );
    }
    // What runs the view's QuickFind searches.
    static QuickFind* quickFind( const AbstractLogView& view )
    {
        return view.quickFind_;
    }
    // The selected Log Line, or the one in the middle of the view.
    static OptionalLineNumber viewPosition( const AbstractLogView& view )
    {
        return view.getViewPosition();
    }
    // The Search Limits the view subdues the Log Lines outside of.
    static std::pair<LineNumber, LineNumber> searchLimits( const AbstractLogView& view )
    {
        return { view.searchStart_, view.searchEnd_ };
    }
    // The words of every Color Label the view was handed.
    static const std::vector<QStringList>& colorLabels( const AbstractLogView& view )
    {
        return view.colorLabelWords_;
    }
    // Whether the view shows its overview: the Overview is visible, and the
    // widget drawing it not hidden.
    static bool overviewShown( const AbstractLogView& view )
    {
        return view.overview_ != nullptr && view.overview_->isVisible()
               && view.overviewWidget_ != nullptr && !view.overviewWidget_->isHidden();
    }
};

template <>
struct LogTableView::access_by<CrawlerWidgetPrivate> {
    // The Search whose Marks and Matches the Table View shows: its delegate
    // paints them from the one the view holds.
    static const LogFilteredData* search( const LogTableView& view )
    {
        return view.state_.currentSearch;
    }
    // What dragging over characters inside a cell does: they are selected.
    static void selectInCell( LogTableView& view, int row, int column, int startChar, int endChar )
    {
        view.state_.selection.selectInCell( row, column, startChar, endChar );
        view.showInCellSelection();
    }
    // What runs the view's QuickFind searches.
    static QuickFind* quickFind( const LogTableView& view )
    {
        return view.quickFind_.get();
    }
    // What "Find next" and "Find previous" of the context menu do.
    static void findSelected( LogTableView& view, bool forward )
    {
        view.findSelected( forward );
    }
};

namespace {

// A tab, driven as a user does through its child widgets, found by their
// object names, and observed through its State, its child widgets and its
// Open Log File (#945).
struct CrawlerWidgetVisitor {
    std::unique_ptr<CrawlerWidget> crawler;

    bool isLoadingFinished()
    {
        return crawler->state().loadStatus.has_value();
    }

    // The Search line of the tab.
    SearchLineWidget& searchLine() const
    {
        return searchLineOf( *crawler );
    }

    // Whether a time lookup of the Time Navigation is under way.
    bool isLookingUpTime() const
    {
        return crawler->state().lookingUpTime;
    }

    // What the Open Log File tells as it finds the Log File truncated: it
    // has forgotten the Log Format, and the tab forgets it too.
    void truncateForgettingLogFormat()
    {
        Q_EMIT openLogFile().truncated( QString{} );
    }

    // How the last load of the Log File ended, if one has.
    std::optional<LoadingStatus> lastLoadStatus() const
    {
        return crawler->state().loadStatus;
    }

    // The Open Log File the Session built the tab with (#944).
    OpenLogFile& openLogFile() const
    {
        return openLogFileOf( *crawler );
    }

    LinesCount getLogNbLines()
    {
        return crawler->state().lineCount;
    }

    LinesCount getLogFilteredNbLines()
    {
        return openLogFile().filteredData()->getNbLine();
    }

    void selectAllInMainView()
    {
        textView()->selectAll();
    }

    void selectAllInFilteredView()
    {
        filteredView()->selectAll();
    }

    QString mainViewSelectedText()
    {
        return textView()->getSelectedText();
    }

    QString filteredViewSelectedText()
    {
        return filteredView()->getSelectedText();
    }

    void setSearchPattern( const QString& pattern )
    {
        QTest::keyClicks( SearchLineAccess::patternEdit( searchLine() ), pattern );
    }

    void enableCaseSensitiveSearch()
    {
        if ( !SearchLineAccess::matchCaseButton( searchLine() )->isChecked() ) {
            QTest::mouseClick( SearchLineAccess::matchCaseButton( searchLine() ), Qt::LeftButton );
            QTest::qWait( 100 );
        }
    }

    void disableCaseSensitiveSearch()
    {
        if ( SearchLineAccess::matchCaseButton( searchLine() )->isChecked() ) {
            QTest::mouseClick( SearchLineAccess::matchCaseButton( searchLine() ), Qt::LeftButton );
            QTest::qWait( 100 );
        }
    }

    void enableInverseMatch()
    {
        if ( !SearchLineAccess::inverseButton( searchLine() )->isChecked() ) {
            QTest::mouseClick( SearchLineAccess::inverseButton( searchLine() ), Qt::LeftButton );
            QTest::qWait( 100 );
        }
    }

    void enableBooleanCombinationMode()
    {
        if ( !SearchLineAccess::booleanButton( searchLine() )->isChecked() ) {
            QTest::mouseClick( SearchLineAccess::booleanButton( searchLine() ), Qt::LeftButton );
            QTest::qWait( 100 );
        }
    }

    // The click alone: the Search starts, and nothing is waited for.
    void clickSearch()
    {
        QTest::mouseClick( SearchLineAccess::searchButton( searchLine() ), Qt::LeftButton );
    }

    void runSearch()
    {
        QTest::mouseClick( SearchLineAccess::searchButton( searchLine() ), Qt::LeftButton );

        QTest::qWait( 100 );

        waitUiState( [ & ]() { return SearchLineAccess::stopButton( searchLine() )->isHidden(); } );
    }

    void render()
    {
        crawler->grab();
    }

    void showSized()
    {
        crawler->resize( 800, 600 );
        showUntilExposed( *crawler );
        QCoreApplication::processEvents();
    }

    ScrollPosition mainViewScrollPosition()
    {
        return textView()->scrollPosition();
    }

    // Rows of the main view, a partly visible one included.
    int mainViewRows()
    {
        return textView()->verticalScrollBar()->pageStep();
    }

    void selectInFilteredView( LineNumber line )
    {
        filteredView()->selectAndDisplayLine( line );
    }

    // Shows the Table View or the Text View of a Log File the Session's Log
    // Format Catalog recognized: one opened in a Session made with
    // recognizingPolicies() and presentationsCatalog().
    void showTableView( bool tableView )
    {
        REQUIRE( waitUiState(
            [ this ] { return crawler->state().logFormatName == PresentationsFormatName; } ) );
        tableViewToggleOf( *crawler ).setChecked( tableView );
        QTest::qWait( 50 );
    }

    LogMainView* textView() const
    {
        return &textViewOf( *crawler );
    }

    LogTableView* tableView() const
    {
        return &tableViewOf( *crawler );
    }

    // The Presentation shown.
    LogPresentation* presentation() const
    {
        return shownPresentationOf( *crawler );
    }

    bool isMarked( LineNumber line )
    {
        return openLogFile().filteredData()->lineTypeByLine( line ).testFlag(
            AbstractLogData::LineTypeFlags::Mark );
    }

    QString searchText()
    {
        return SearchLineAccess::patternEdit( searchLine() )->currentText();
    }

    QString logLineString( LineNumber line )
    {
        return openLogFile().logData()->getLineString( line );
    }

    void clearSearchPattern()
    {
        SearchLineAccess::patternEdit( searchLine() )->clearEditText();
    }

    // What the Keep Results button does: the next Search opens a tab of its
    // own, and the current one keeps its results.
    void keepSearchResults()
    {
        SearchLineAccess::keepResultsButton( searchLine() )->setChecked( true );
    }

    // The Filtered View in tab index, current or not.
    FilteredView* filteredViewInTab( int index ) const
    {
        return filteredViewOf( *crawler, index );
    }

    int currentFilteredViewTab()
    {
        return crawler->state().frontFilteredView;
    }

    // What the Color Label shortcuts and menus do: the text selected in the
    // main view, here the whole of the given Log Line, gets the label.
    void addColorLabelToLogLine( LineNumber line, size_t label )
    {
        textView()->selectAndDisplayLine( line );
        Q_EMIT textView()->addColorLabel( label );
        QCoreApplication::processEvents();
    }

    // What "clear all Color Labels" does in any view of the Log File.
    void clearColorLabels()
    {
        Q_EMIT textView()->clearColorLabels();
        QCoreApplication::processEvents();
    }

    // What the Search Limits context menu entries do in any view.
    void setSearchLimits( LineNumber startLine, LineNumber endLine )
    {
        Q_EMIT textView()->changeSearchLimits( startLine, endLine );
        QCoreApplication::processEvents();
    }

    void clearSearchLimits()
    {
        Q_EMIT textView()->clearSearchLimits();
        QCoreApplication::processEvents();
    }

    // The Search Limits every view of the Log File was handed last, as the
    // main view, one of them, holds them.
    std::pair<LineNumber, LineNumber> searchLimits() const
    {
        return AbstractLogView::access_by<CrawlerWidgetPrivate>::searchLimits( *textView() );
    }

    // The words of every Color Label every view of the Log File was handed,
    // as the main view, one of them, holds them.
    const std::vector<QStringList>& colorLabels() const
    {
        return AbstractLogView::access_by<CrawlerWidgetPrivate>::colorLabels( *textView() );
    }

    // What a Log File growing in the background does: its Open Log File
    // tells of a load that appended Log Lines, and its tab shows new data.
    void showNewData()
    {
        OpenLogFile::LoadFinished load;
        load.onlyAppended = true;
        Q_EMIT openLogFile().loadingFinished( load );
    }

    // What marking a Log Line in the main view does.
    void markLogLine( LineNumber line )
    {
        Q_EMIT textView()->markLines( { line } );
        QCoreApplication::processEvents();
    }

    // What clicking a Filtered View's tab does.
    void makeFilteredViewTabCurrent( int index )
    {
        filteredViewTabsOf( *crawler ).setCurrentIndex( index );
        QCoreApplication::processEvents();
    }

    int filteredViewTabCount() const
    {
        return crawler->state().filteredViewCount;
    }

    QWidget* filteredViewTab( int index ) const
    {
        return filteredViewTabsOf( *crawler ).widget( index );
    }

    // The current Search, held no longer than the Log File holds it.
    std::weak_ptr<const LogFilteredData> currentSearch() const
    {
        return openLogFile().filteredData();
    }

    // The Search the Table View shows the Marks and Matches of.
    const LogFilteredData* tableViewSearch() const
    {
        return LogTableView::access_by<CrawlerWidgetPrivate>::search( *tableView() );
    }

    // What the close button of a Filtered View's tab does.
    void closeFilteredViewTab( int index )
    {
        Q_EMIT filteredViewTabsOf( *crawler ).tabCloseRequested( index );
    }

    // The Filtered View of the current Search: the tab in front, as the
    // State says.
    FilteredView* filteredView() const
    {
        return filteredViewInTab( crawler->state().frontFilteredView );
    }

    // Whether the overview of this Log File is shown beside the main view.
    // Asked of the widget, not of whether it is on screen, so that it answers
    // for a Log File whose tab is not the current one as well.
    bool overviewShown() const
    {
        return AbstractLogView::access_by<CrawlerWidgetPrivate>::overviewShown( *textView() );
    }

    // Whether the Search line reads its pattern as a regexp.
    bool useRegexpChecked() const
    {
        return SearchLineAccess::useRegexpButton( searchLine() )->isChecked();
    }

    // Whether the Search matches case.
    bool matchCaseChecked() const
    {
        return SearchLineAccess::matchCaseButton( searchLine() )->isChecked();
    }

    // Whether the Search refreshes as the Log File grows.
    bool autoRefreshChecked() const
    {
        return SearchLineAccess::autoRefreshButton( searchLine() )->isChecked();
    }

    // Whether the Search pattern is read as a logical combination.
    bool booleanCombiningChecked() const
    {
        return SearchLineAccess::booleanButton( searchLine() )->isChecked();
    }

    // What the user does by hand: clicks the match case, auto-refresh and
    // logical combining buttons of the search button row.
    // What the font-size shortcuts and Ctrl+wheel do in any view of the Log File.
    void zoom( bool increase )
    {
        Q_EMIT textView()->changeFontSize( increase );
        QCoreApplication::processEvents();
    }

    // What the user does by hand: asks for the Search to follow the Log File.
    void enableAutoRefresh()
    {
        if ( !SearchLineAccess::autoRefreshButton( searchLine() )->isChecked() ) {
            QTest::mouseClick( SearchLineAccess::autoRefreshButton( searchLine() ),
                               Qt::LeftButton );
            QCoreApplication::processEvents();
        }
    }

    QString searchInfoText() const
    {
        return SearchLineAccess::infoLine( searchLine() )->text();
    }

    bool isSearchRunning() const
    {
        return !SearchLineAccess::stopButton( searchLine() )->isHidden();
    }

    bool mainViewKeepsBottomLines() const
    {
        return AbstractLogView::access_by<CrawlerWidgetPrivate>::bottomLinesKept( *textView() );
    }

    // What the user does by hand: shows the chart and adds a series counting
    // the Log Lines that match pattern.
    void showChartCounting( const QString& pattern )
    {
        showUntilExposed( chartPanelOf( *crawler ) );
        chartPanelOf( *crawler ).addFilterFrequencySeries( { pattern }, true );
    }

    // What the user does by hand: asks for the frequency of the Search's
    // patterns.
    void showFilterFrequency()
    {
        crawler->showFilterFrequency();
        QCoreApplication::processEvents();
    }

    // The points the chart shows for each of its series, in their order.
    QList<qsizetype> chartPointsPerSeries() const
    {
        QList<qsizetype> points;
        for ( const auto& series : chartPanelOf( *crawler ).seriesDefinitions() ) {
            points.append( series.points.size() );
        }
        return points;
    }

    // The points the chart shows for its first series.
    qsizetype chartPoints() const
    {
        const auto series = chartPanelOf( *crawler ).seriesDefinitions();
        return series.isEmpty() ? 0 : series.front().points.size();
    }

    // What the user does by hand: asks for the Search pattern to be read as a
    // regexp.
    void enableRegexpSearch()
    {
        if ( !SearchLineAccess::useRegexpButton( searchLine() )->isChecked() ) {
            QTest::mouseClick( SearchLineAccess::useRegexpButton( searchLine() ), Qt::LeftButton );
            QCoreApplication::processEvents();
        }
    }

    // What the user does by hand: asks for the Search pattern to be read as a
    // fixed string.
    void disableRegexpSearch()
    {
        if ( SearchLineAccess::useRegexpButton( searchLine() )->isChecked() ) {
            QTest::mouseClick( SearchLineAccess::useRegexpButton( searchLine() ), Qt::LeftButton );
            QCoreApplication::processEvents();
        }
    }

    // What the window does as its QuickFind bar opens: the bar takes the
    // focus, here the Search line standing in for it.
    void enterQuickFind()
    {
        crawler->enteringQuickFind();
        SearchLineAccess::patternEdit( searchLine() )->setFocus();
        QCoreApplication::processEvents();
    }

    // What the window does as its QuickFind bar closes.
    void leaveQuickFind()
    {
        crawler->exitingQuickFind();
        QCoreApplication::processEvents();
    }
};

} // namespace

SCENARIO( "Crawler widget search", "[ui]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();

    REQUIRE( session.savedSearches().recentSearches().empty() );

    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );

    waitUiState( [ & ]() { return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES; } );
    waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );

    crawlerVisitor.render();

    REQUIRE( crawlerVisitor.getLogNbLines().get() == SL_NB_LINES );

    GIVEN( "loaded log data" )
    {
        THEN( "Has no lines in log view" )
        {
            REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 0 );
        }

        WHEN( "search for lines" )
        {
            crawlerVisitor.setSearchPattern( "this is line" );
            crawlerVisitor.runSearch();

            REQUIRE( waitUiState( [ &crawlerVisitor ]() {
                return crawlerVisitor.getLogFilteredNbLines().get() == SL_NB_LINES;
            } ) );

            THEN( "all lines are matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == SL_NB_LINES );
            }

            AND_WHEN( "copy all from main view" )
            {
                crawlerVisitor.selectAllInMainView();
                auto text = crawlerVisitor.mainViewSelectedText();
                THEN( "text has same number of lines" )
                {
                    REQUIRE( text.split( QChar::LineFeed ).size() == SL_NB_LINES );
                }
            }

            AND_WHEN( "copy all from filtered view" )
            {
                crawlerVisitor.selectAllInFilteredView();
                auto text = crawlerVisitor.filteredViewSelectedText();
                THEN( "text has same number of lines" )
                {
                    REQUIRE( text.split( QChar::LineFeed ).size() == SL_NB_LINES );
                }
            }
        }

        WHEN( "search for 10" )
        {
            crawlerVisitor.setSearchPattern( "10" );

            crawlerVisitor.runSearch();

            waitUiState( [ & ]() { return crawlerVisitor.getLogFilteredNbLines().get() == 1; } );

            THEN( "single line match" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 1 );
            }
        }

        WHEN( "case sensitive search" )
        {
            crawlerVisitor.setSearchPattern( "THIS" );
            crawlerVisitor.enableCaseSensitiveSearch();
            crawlerVisitor.runSearch();

            THEN( "no lines matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 0 );
            }
        }

        WHEN( "inverse match search" )
        {
            crawlerVisitor.setSearchPattern( "not match" );
            crawlerVisitor.enableInverseMatch();
            crawlerVisitor.runSearch();

            THEN( "all lines matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == SL_NB_LINES );
            }
        }

        WHEN( "boolean search" )
        {
            crawlerVisitor.setSearchPattern( "\"glogg\" or \"logsquirl\"" );
            crawlerVisitor.enableBooleanCombinationMode();
            crawlerVisitor.runSearch();

            THEN( "has lines matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() >= 2 );
            }
        }
    }
}

SCENARIO( "An auto-refreshed Search follows a Log File truncated on disk", "[ui][autorefresh]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "truncated.log" );
    const auto writeLogLines = [ &path ]( int count ) {
        QFile file( path );
        if ( !file.open( QIODevice::WriteOnly | QIODevice::Truncate ) ) {
            return false;
        }
        for ( int i = 0; i < count; i++ ) {
            file.write( QString( "LOGDATA is a part of logsquirl, this is line %1\n" )
                            .arg( i, 6, 10, QChar( '0' ) )
                            .toUtf8() );
        }
        return true;
    };
    REQUIRE( writeLogLines( SL_NB_LINES ) );

    // The Log File hears of the truncation at once, when the test reports it.
    const auto fileWatch = std::make_shared<FakeFileWatch>();
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>(), fileWatch };
    session.savedSearches().clear();

    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( path, buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES
               && crawlerVisitor.isLoadingFinished();
    } ) );

    GIVEN( "an auto-refreshed Search with its matches and a Mark" )
    {
        crawlerVisitor.enableAutoRefresh();
        // Log Lines 10 to 19.
        crawlerVisitor.setSearchPattern( "line 00001" );
        crawlerVisitor.runSearch();
        REQUIRE(
            waitUiState( [ & ]() { return crawlerVisitor.getLogFilteredNbLines().get() == 10; } ) );
        crawlerVisitor.markLogLine( 50_lnum );
        REQUIRE( crawlerVisitor.isMarked( 50_lnum ) );

        WHEN( "the Log File is truncated to fewer Log Lines" )
        {
            REQUIRE( writeLogLines( 15 ) );
            REQUIRE( fileWatch->reportChange( path ) );

            REQUIRE( waitUiState( [ & ]() {
                return crawlerVisitor.getLogNbLines().get() == 15
                       && crawlerVisitor.getLogFilteredNbLines().get() == 5
                       && !crawlerVisitor.isSearchRunning();
            } ) );

            THEN( "the Search started again and shows the matches of the truncated Log File" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 5 );
                REQUIRE( crawlerVisitor.searchInfoText() == "5 matches found" );
            }

            THEN( "the Marks are gone" )
            {
                REQUIRE_FALSE( crawlerVisitor.isMarked( 50_lnum ) );
            }
        }
    }
}

SCENARIO( "A Log File growing under an unchanged Encoding keeps what scrolling counted",
          "[ui][encoding]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "growing.log" );
    QByteArray content;
    for ( int i = 0; i < SL_NB_LINES; i++ ) {
        content += QString( "LOGDATA is a part of logsquirl, this is line %1\n" )
                       .arg( i, 6, 10, QChar( '0' ) )
                       .toUtf8();
    }
    {
        QFile file( path );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        REQUIRE( file.write( content ) == content.size() );
    }

    const auto fileWatch = std::make_shared<FakeFileWatch>();
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>(), fileWatch };
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( path, buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES
               && crawlerVisitor.isLoadingFinished();
    } ) );
    crawlerVisitor.showSized();

    WHEN( "Log Lines are appended to the Log File" )
    {
        REQUIRE( fileWatch->grow( path, "one more Log Line\nand another\n" ) );
        REQUIRE( waitUiState( [ & ]() {
            return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES + 2
                   && crawlerVisitor.isLoadingFinished();
        } ) );
        QCoreApplication::processEvents();

        THEN( "the main view keeps the Visual Lines counted for its bottom, as nothing was "
              "decoded differently" )
        {
            REQUIRE( crawlerVisitor.mainViewKeepsBottomLines() );
        }
    }
}

SCENARIO( "Search Limits set on a Log File stay as it grows", "[ui][limits]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "growing.log" );
    QByteArray content;
    for ( int i = 0; i < SL_NB_LINES; i++ ) {
        content += QString( "LOGDATA is a part of logsquirl, this is line %1\n" )
                       .arg( i, 6, 10, QChar( '0' ) )
                       .toUtf8();
    }
    {
        QFile file( path );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        REQUIRE( file.write( content ) == content.size() );
    }

    const auto fileWatch = std::make_shared<FakeFileWatch>();
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>(), fileWatch };
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( path, buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES
               && crawlerVisitor.isLoadingFinished();
    } ) );

    const auto grow = [ & ] {
        REQUIRE( fileWatch->grow( path, "one more Log Line\nand another\n" ) );
        REQUIRE( waitUiState( [ & ]() {
            return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES + 2
                   && crawlerVisitor.isLoadingFinished();
        } ) );
        QCoreApplication::processEvents();
    };

    GIVEN( "Search Limits narrowed to Log Lines 10 to 20" )
    {
        crawlerVisitor.setSearchLimits( 10_lnum, 20_lnum );

        WHEN( "Log Lines are appended to the Log File" )
        {
            grow();

            THEN( "every view still subdues the Log Lines outside them" )
            {
                REQUIRE( crawlerVisitor.searchLimits() == std::make_pair( 10_lnum, 20_lnum ) );
            }
        }
    }

    GIVEN( "Search Limits that are the whole Log File" )
    {
        crawlerVisitor.clearSearchLimits();

        WHEN( "Log Lines are appended to the Log File" )
        {
            grow();

            THEN( "they reach its new end, and no Log Line is subdued" )
            {
                REQUIRE( crawlerVisitor.searchLimits()
                         == std::make_pair( 0_lnum, LineNumber( SL_NB_LINES + 2 ) ) );
            }
        }
    }
}

SCENARIO( "The chart extracts its points again under a changed Encoding", "[ui][encoding][chart]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "encoded.log" );
    {
        QFile file( path );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        for ( int i = 0; i < SL_NB_LINES; i++ ) {
            file.write( QByteArray( "caf\xC3\xA9 order " ) + QByteArray::number( i ) + "\n" );
        }
    }

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( path, buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES
               && crawlerVisitor.isLoadingFinished();
    } ) );
    crawlerVisitor.showSized();

    GIVEN( "a chart counting the Log Lines that read an accented word decoded as UTF-8" )
    {
        crawlerVisitor.crawler->setEncoding( TextEncoding::forName( "UTF-8" )->mibEnum() );
        crawlerVisitor.showChartCounting( QString::fromUtf8( "caf\xC3\xA9" ) );
        REQUIRE(
            waitUiState( [ & ]() { return crawlerVisitor.chartPoints() == SL_NB_LINES; }, 20000 ) );

        WHEN( "the Log File is displayed as ISO-8859-1, where none reads so" )
        {
            crawlerVisitor.crawler->setEncoding( TextEncoding::forName( "ISO-8859-1" )->mibEnum() );

            THEN( "the chart drops the points extracted under the old Encoding" )
            {
                REQUIRE( waitUiState(
                    [ & ]() {
                        return crawlerVisitor.isLoadingFinished()
                               && crawlerVisitor.chartPoints() == 0;
                    },
                    20000 ) );
            }
        }
    }
}

SCENARIO( "Selecting a Match in the Filtered View moves the main view only when it is off screen",
          "[ui][jump]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();

    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );

    waitUiState( [ & ]() { return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES; } );
    waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );
    crawlerVisitor.showSized();

    crawlerVisitor.setSearchPattern( "this is line" );
    crawlerVisitor.runSearch();
    REQUIRE( waitUiState( [ &crawlerVisitor ]() {
        return crawlerVisitor.getLogFilteredNbLines().get() == SL_NB_LINES;
    } ) );

    // Line 50 is off screen, and not so near the end that the bottom stops it.
    REQUIRE( crawlerVisitor.mainViewScrollPosition().lineNumber < 10_lnum );
    REQUIRE( crawlerVisitor.mainViewRows() < 40 );

    WHEN( "a Match off screen in the main view is selected" )
    {
        crawlerVisitor.selectInFilteredView( 50_lnum );

        THEN( "its Log Line is put on the main view's top row" )
        {
            REQUIRE( crawlerVisitor.mainViewScrollPosition() == ScrollPosition{ 50_lnum, 0 } );
        }

        AND_WHEN( "a Match already wholly visible in the main view is selected" )
        {
            crawlerVisitor.selectInFilteredView( 51_lnum );

            THEN( "the main view does not scroll" )
            {
                REQUIRE( crawlerVisitor.mainViewScrollPosition() == ScrollPosition{ 50_lnum, 0 } );
            }
        }
    }
}

namespace {

QStringList savedLines( const QString& fileName )
{
    QFile file{ fileName };
    REQUIRE( file.open( QIODevice::ReadOnly ) );
    return QString::fromUtf8( file.readAll() ).split( '\n', Qt::SkipEmptyParts );
}

// Opens a Log File of SL_NB_LINES Log Lines in a shown CrawlerWidget.
void openCrawler( Session& session, QTemporaryFile& file, CrawlerWidgetVisitor& crawlerVisitor )
{
    REQUIRE( generateDataFiles( file ) );
    session.savedSearches().clear();

    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );

    waitUiState( [ & ]() { return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES; } );
    waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );
    crawlerVisitor.showSized();
}

} // namespace

// The CrawlerWidget holds the Presentation Policy and the QuickFind Policy of
// its Log File and reads no setting on those two axes for itself (#185).
// Every Policy below says something other than the shipped default, so a
// widget that still reached for the settings store would fail these.
SCENARIO( "The Crawler Widget shows and searches under the Policies it was handed",
          "[ui][settings]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };

    GIVEN( "a Policy wrapping text, and one reading the Search line as a fixed string" )
    {
        auto policies = testSettingsPolicies();
        policies.presentation.useTextWrap = true;
        policies.quickFind.mainRegexpType = SearchRegexpType::FixedString;

        Session session{ policies, std::make_shared<LogFormatCatalog>() };
        CrawlerWidgetVisitor crawlerVisitor;
        openCrawler( session, file, crawlerVisitor );

        THEN( "every text view of the Log File wraps" )
        {
            REQUIRE( crawlerVisitor.crawler->state().textWrap );
            REQUIRE( crawlerVisitor.filteredView()->isTextWrapEnabled() );
        }

        THEN( "the Search line does not read its pattern as a regexp" )
        {
            REQUIRE( !crawlerVisitor.useRegexpChecked() );
        }

        WHEN( "a QuickFind Policy reading it as an extended regexp arrives" )
        {
            policies.quickFind.mainRegexpType = SearchRegexpType::ExtendedRegexp;
            session.applyPolicies( policies );

            // Nothing is handed on to the window: its QuickFind bar takes the
            // Policy from its session (#231).
            THEN( "the Log File already open holds it" )
            {
                REQUIRE( crawlerVisitor.crawler->quickFindPolicy().mainRegexpType
                         == SearchRegexpType::ExtendedRegexp );
            }
        }
    }

    GIVEN( "a Policy that does not wrap text" )
    {
        auto policies = testSettingsPolicies();
        policies.presentation.useTextWrap = false;

        Session session{ policies, std::make_shared<LogFormatCatalog>() };
        CrawlerWidgetVisitor crawlerVisitor;
        openCrawler( session, file, crawlerVisitor );

        THEN( "no text view of the Log File wraps" )
        {
            REQUIRE( !crawlerVisitor.crawler->state().textWrap );
            REQUIRE( !crawlerVisitor.filteredView()->isTextWrapEnabled() );
        }
    }
}

// Value Names start as the Presentation Policy says, in the Text View and
// every Filtered View of the tab, and are switched for the tab as a whole
// (#647).
SCENARIO( "The Crawler Widget shows Value Names as its Policy and its switch say",
          "[ui][settings][valuenames]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    const valuenamesfixture::ScopedValueNames valueNames;

    for ( const bool shown : { true, false } ) {
        GIVEN( "a Policy that " << ( shown ? "shows" : "does not show" ) << " Value Names" )
        {
            auto policies = testSettingsPolicies();
            policies.presentation.showValueNames = shown;

            Session session{ policies, std::make_shared<LogFormatCatalog>() };
            CrawlerWidgetVisitor crawlerVisitor;
            openCrawler( session, file, crawlerVisitor );
            auto& crawler = *crawlerVisitor.crawler;

            THEN( "the Text View and the Filtered View show them as it says" )
            {
                REQUIRE( crawler.state().valueNamesShown == shown );
                REQUIRE( crawler.state().valueNamesShown == shown );
                REQUIRE( crawlerVisitor.filteredView()->isValueNamesShownSet() == shown );
                REQUIRE( crawlerVisitor.filteredView()->showsValueNames() == shown );
            }

            WHEN( "the tab's switch is turned the other way" )
            {
                Q_EMIT crawler.valueNamesShownSet( !shown );

                THEN( "both views follow it" )
                {
                    REQUIRE( crawler.state().valueNamesShown == !shown );
                    REQUIRE( crawlerVisitor.filteredView()->isValueNamesShownSet() == !shown );
                }
            }
        }
    }
}

SCENARIO( "Save selected to file writes the selection of the Presentation shown",
          "[ui][presentation]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    Session session{ recognizingPolicies(), presentationsCatalog() };
    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );

    const QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto fileName = dir.filePath( "crawlerwidget_save_selected_test.log" );

    GIVEN( "Log Line 3 selected in the Table View and Log Line 10 in the Text View" )
    {
        crawlerVisitor.showTableView( true );
        REQUIRE( crawlerVisitor.tableView()->model() != nullptr );
        crawlerVisitor.tableView()->selectRow( 3 );
        crawlerVisitor.textView()->selectAndDisplayLine( 10_lnum );

        WHEN( "the Table View is shown and the selection is saved" )
        {
            REQUIRE( crawlerVisitor.presentation() == crawlerVisitor.tableView() );
            crawlerVisitor.presentation()->saveSelectedTo( fileName );

            THEN( "the file holds the Table View's Log Line" )
            {
                const auto lines = savedLines( fileName );
                REQUIRE( lines.size() == 1 );
                REQUIRE( lines[ 0 ].contains( "line 000003" ) );
            }
        }

        WHEN( "the Text View is shown and the selection is saved" )
        {
            crawlerVisitor.showTableView( false );
            REQUIRE( crawlerVisitor.presentation() == crawlerVisitor.textView() );
            crawlerVisitor.presentation()->saveSelectedTo( fileName );

            THEN( "the file holds the Text View's Log Line" )
            {
                const auto lines = savedLines( fileName );
                REQUIRE( lines.size() == 1 );
                REQUIRE( lines[ 0 ].contains( "line 000010" ) );
            }
        }
    }
}

SCENARIO( "Both Presentations report to the CrawlerWidget alike", "[ui][presentation]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    Session session{ recognizingPolicies(), presentationsCatalog() };
    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );

    // Sends the reports through whichever Presentation is shown, and checks
    // what the CrawlerWidget made of them.
    const auto reportThroughShownPresentation = [ & ]( QObject* shown ) {
        QSignalSpy newSelection( crawlerVisitor.crawler.get(), &CrawlerWidget::newSelection );
        QSignalSpy scratchpad( crawlerVisitor.crawler.get(), &CrawlerWidget::sendToScratchpad );

        if ( auto* textView = qobject_cast<LogMainView*>( shown ) ) {
            Q_EMIT textView->newSelection( 7_lnum, 1_lcount, 0_lcol, 0_length );
            Q_EMIT textView->markLines( { 5_lnum } );
            Q_EMIT textView->addToSearch( "needle" );
            Q_EMIT textView->sendSelectionToScratchpad();
        }
        else if ( auto* tableView = qobject_cast<LogTableView*>( shown ) ) {
            Q_EMIT tableView->newSelection( 7_lnum, 1_lcount, 0_lcol, 0_length );
            Q_EMIT tableView->markLines( { 5_lnum } );
            Q_EMIT tableView->addToSearch( "needle" );
            Q_EMIT tableView->sendSelectionToScratchpad();
        }

        REQUIRE( newSelection.size() == 1 );
        REQUIRE( newSelection.first().at( 0 ).value<LineNumber>() == 7_lnum );
        REQUIRE( crawlerVisitor.isMarked( 5_lnum ) );
        REQUIRE( crawlerVisitor.searchText().contains( "needle" ) );
        REQUIRE( scratchpad.size() == 1 );
        REQUIRE( scratchpad.first().at( 0 ).toString()
                 == crawlerVisitor.presentation()->selectedText() );
    };

    WHEN( "the Text View is shown" )
    {
        crawlerVisitor.showTableView( false );

        THEN( "its selection, Marks, Search and scratchpad reports reach the CrawlerWidget" )
        {
            reportThroughShownPresentation( crawlerVisitor.textView() );
        }
    }

    WHEN( "the Table View is shown" )
    {
        crawlerVisitor.showTableView( true );

        THEN( "its selection, Marks, Search and scratchpad reports reach the CrawlerWidget" )
        {
            reportThroughShownPresentation( crawlerVisitor.tableView() );
        }
    }
}

namespace {

// Any view of a Log File that emits the signals every view shares.
using SharedSignalView = std::variant<LogMainView*, LogTableView*, FilteredView*>;

// What a Crawler Widget made of a shared signal, watched from before it was
// emitted.
struct SharedSignalArrivals {
    explicit SharedSignalArrivals( CrawlerWidget* crawler )
        : dataStatus( crawler, &CrawlerWidget::dataStatusChanged )
        , sentToScratchpad( crawler, &CrawlerWidget::sendToScratchpad )
        , replacedInScratchpad( crawler, &CrawlerWidget::replaceDataInScratchpad )
    {
    }

    QSignalSpy dataStatus;
    QSignalSpy sentToScratchpad;
    QSignalSpy replacedInScratchpad;
    // The changes the views reported for every open Log File.
    std::vector<Changed> reported;
};

// One signal of the set every view shares (ADR 0003): how a view emits it,
// and whether the Crawler Widget did what it asks.
struct SharedSignal {
    const char* name;
    std::function<void( SharedSignalView )> emit;
    std::function<bool( CrawlerWidgetVisitor&, const SharedSignalArrivals& )> arrived;
};

// Emits through whichever view is handed.
template <class Emit>
std::function<void( SharedSignalView )> emitting( Emit emit )
{
    return [ emit ]( SharedSignalView view ) { std::visit( emit, view ); };
}

// The Search line reads "haystack", the Search Limits are Log Lines 3 to 8,
// Color Label 1 holds Log Line 10, which is selected in the main view, and
// the tab shows new data, before any of these is emitted.
std::vector<SharedSignal> sharedSignals()
{
    return {
        { "markLines", emitting( []( auto* view ) { Q_EMIT view->markLines( { 5_lnum } ); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) { return crawler.isMarked( 5_lnum ); } },
        { "highlightersChange", emitting( []( auto* view ) { Q_EMIT view->highlightersChange(); } ),
          []( CrawlerWidgetVisitor&, const auto& arrivals ) {
              return arrivals.reported == std::vector<Changed>{ Changed::HighlighterSets };
          } },
        { "addToSearch", emitting( []( auto* view ) { Q_EMIT view->addToSearch( "needle" ); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              return crawler.searchText().contains( "haystack" )
                     && crawler.searchText().contains( "needle" );
          } },
        { "excludeFromSearch",
          emitting( []( auto* view ) { Q_EMIT view->excludeFromSearch( "needle" ); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              return crawler.searchText().contains( "haystack" )
                     && crawler.searchText().contains( "not(" )
                     && crawler.searchText().contains( "needle" );
          } },
        { "replaceSearch", emitting( []( auto* view ) { Q_EMIT view->replaceSearch( "needle" ); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              return crawler.searchText() == "needle";
          } },
        { "activity", emitting( []( auto* view ) { Q_EMIT view->activity(); } ),
          []( CrawlerWidgetVisitor&, const auto& arrivals ) {
              return arrivals.dataStatus.size() == 1
                     && arrivals.dataStatus.first().at( 0 ).template value<DataStatus>()
                            == DataStatus::OLD_DATA;
          } },
        { "changeSearchLimits",
          emitting( []( auto* view ) { Q_EMIT view->changeSearchLimits( 4_lnum, 9_lnum ); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              return crawler.searchLimits() == std::make_pair( 4_lnum, 9_lnum );
          } },
        { "clearSearchLimits", emitting( []( auto* view ) { Q_EMIT view->clearSearchLimits(); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              return crawler.searchLimits() == std::make_pair( 0_lnum, LineNumber( SL_NB_LINES ) );
          } },
        { "saveDefaultSplitterSizes",
          emitting( []( auto* view ) { Q_EMIT view->saveDefaultSplitterSizes(); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              return Configuration::get().splitterSizes() == crawler.crawler->sizes();
          } },
        { "addColorLabel", emitting( []( auto* view ) { Q_EMIT view->addColorLabel( 0 ); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              return !crawler.colorLabels()[ 0 ].isEmpty();
          } },
        { "clearColorLabels", emitting( []( auto* view ) { Q_EMIT view->clearColorLabels(); } ),
          []( CrawlerWidgetVisitor& crawler, const auto& ) {
              const auto& labels = crawler.colorLabels();
              return std::all_of( labels.cbegin(), labels.cend(),
                                  []( const auto& words ) { return words.isEmpty(); } );
          } },
        { "sendSelectionToScratchpad",
          emitting( []( auto* view ) { Q_EMIT view->sendSelectionToScratchpad(); } ),
          []( CrawlerWidgetVisitor&, const auto& arrivals ) {
              return arrivals.sentToScratchpad.size() == 1;
          } },
        { "replaceScratchpadWithSelection",
          emitting( []( auto* view ) { Q_EMIT view->replaceScratchpadWithSelection(); } ),
          []( CrawlerWidgetVisitor&, const auto& arrivals ) {
              return arrivals.replacedInScratchpad.size() == 1;
          } },
    };
}

// The splitter sizes saved in the settings, restored when this object goes.
class PinnedSplitterSizes {
public:
    PinnedSplitterSizes()
        : sizes_( Configuration::get().splitterSizes() )
    {
    }

    ~PinnedSplitterSizes()
    {
        auto& config = Configuration::get();
        config.setSplitterSizes( sizes_ );
        config.save();
    }

    PinnedSplitterSizes( const PinnedSplitterSizes& ) = delete;
    PinnedSplitterSizes& operator=( const PinnedSplitterSizes& ) = delete;

private:
    QList<int> sizes_;
};

} // namespace

// The views of a Log File share one set of signals (ADR 0003), and the
// Crawler Widget connects that set in one place for the Presentations and
// the Filtered Views alike (#391).
SCENARIO( "Every shared signal reaches the Crawler Widget from a Presentation and from a "
          "Filtered View",
          "[ui][presentation]" )
{
    const auto table = sharedSignals();
    const auto& shared = table.at( GENERATE( range( std::size_t{ 0 }, sharedSignals().size() ) ) );
    const auto viewName = GENERATE( as<std::string>{}, "Text View", "Table View", "Filtered View" );

    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();
    const PinnedSplitterSizes pinnedSplitterSizes;

    std::vector<Changed> reported;
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset( static_cast<CrawlerWidget*>(
        session.open( file.fileName(), [ & ]( const ViewBuild& build ) {
            auto recording = build;
            recording.changeReport
                = [ &reported ]( Changed change ) { reported.push_back( change ); };
            return buildCrawlerWidget( recording );
        } ) ) );
    waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );
    crawlerVisitor.showSized();

    crawlerVisitor.setSearchPattern( "haystack" );
    crawlerVisitor.setSearchLimits( 3_lnum, 8_lnum );
    crawlerVisitor.addColorLabelToLogLine( 10_lnum, 1 );
    crawlerVisitor.showNewData();
    Configuration::get().setSplitterSizes( { 1, 2 } );

    const auto view = [ & ]() -> SharedSignalView {
        if ( viewName == "Text View" ) {
            return crawlerVisitor.textView();
        }
        if ( viewName == "Table View" ) {
            return crawlerVisitor.tableView();
        }
        return crawlerVisitor.filteredView();
    }();

    WHEN( std::string{ "the " } + viewName + " emits " + shared.name )
    {
        SharedSignalArrivals arrivals{ crawlerVisitor.crawler.get() };
        shared.emit( view );
        QCoreApplication::processEvents();
        arrivals.reported = reported;

        THEN( "the Crawler Widget does what it asks" )
        {
            INFO( "Search line: " << crawlerVisitor.searchText().toStdString() );
            REQUIRE( shared.arrived( crawlerVisitor, arrivals ) );
        }
    }
}

SCENARIO( "A Row selected in the Table View is selected in the Filtered View too",
          "[ui][presentation]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    Session session{ recognizingPolicies(), presentationsCatalog() };
    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );

    GIVEN( "the Table View shown and Log Lines 10 to 19 matching the search" )
    {
        crawlerVisitor.showTableView( true );
        REQUIRE( crawlerVisitor.presentation() == crawlerVisitor.tableView() );

        crawlerVisitor.setSearchPattern( "this is line 00001" );
        crawlerVisitor.runSearch();
        REQUIRE( waitUiState( [ &crawlerVisitor ]() {
            return crawlerVisitor.getLogFilteredNbLines().get() == 10;
        } ) );

        WHEN( "the Row of the matching Log Line 15 is selected" )
        {
            crawlerVisitor.tableView()->selectRow( 15 );

            THEN( "the Filtered View selects Log Line 15" )
            {
                REQUIRE( crawlerVisitor.filteredViewSelectedText().contains( "line 000015" ) );
                REQUIRE( crawlerVisitor.tableView()->selectedLogLines()
                         == logsquirl::vector<LineNumber>{ 15_lnum } );
            }
        }

        WHEN( "the Row of Log Line 30, which does not match, is selected" )
        {
            crawlerVisitor.tableView()->selectRow( 30 );

            THEN( "the Filtered View selects the Match before it, and the Table View keeps "
                  "its selection" )
            {
                REQUIRE( crawlerVisitor.filteredViewSelectedText().contains( "line 000019" ) );
                REQUIRE( crawlerVisitor.tableView()->selectedLogLines()
                         == logsquirl::vector<LineNumber>{ 30_lnum } );
            }
        }
    }
}

namespace {

// The Highlighter Sets, which of them are active, and the colors of the Color
// Labels, restored when this object goes: nothing a test ticks leaks into the
// tests that run next.
class PinnedHighlighterSets {
public:
    PinnedHighlighterSets()
        : sets_( HighlighterSetCollection::get().highlighterSets() )
        , activeSetIds_( HighlighterSetCollection::get().activeSetIds() )
        , colorLabels_( HighlighterSetCollection::get().quickHighlighters() )
    {
    }

    ~PinnedHighlighterSets()
    {
        auto& collection = HighlighterSetCollection::get();
        collection.setQuickHighlighters( colorLabels_ );
        collection.setHighlighterSets( sets_ );
        collection.deactivateAll();
        for ( const auto& setId : activeSetIds_ ) {
            collection.activateSet( setId );
        }
    }

    PinnedHighlighterSets( const PinnedHighlighterSets& ) = delete;
    PinnedHighlighterSets& operator=( const PinnedHighlighterSets& ) = delete;

private:
    QList<HighlighterSet> sets_;
    QStringList activeSetIds_;
    QList<QuickHighlighter> colorLabels_;
};

bool showsColor( QWidget* view, const QColor& color )
{
    const auto image = view->grab().toImage();
    for ( auto y = 0; y < image.height(); ++y ) {
        for ( auto x = 0; x < image.width(); ++x ) {
            if ( image.pixelColor( x, y ).rgb() == color.rgb() ) {
                return true;
            }
        }
    }
    return false;
}

std::vector<QPointer<QShortcut>> shortcutsOf( const QObject& crawler )
{
    std::vector<QPointer<QShortcut>> shortcuts;
    for ( auto* shortcut : crawler.findChildren<QShortcut*>() ) {
        shortcuts.emplace_back( shortcut );
    }
    return shortcuts;
}

bool allAlive( const std::vector<QPointer<QShortcut>>& shortcuts )
{
    return std::all_of( shortcuts.cbegin(), shortcuts.cend(),
                        []( const auto& shortcut ) { return !shortcut.isNull(); } );
}

} // namespace

SCENARIO( "A Highlighter Set change re-highlights the views and nothing else",
          "[ui][highlighters]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );

    const PinnedHighlighterSets pinnedSets;
    auto& collection = HighlighterSetCollection::get();
    collection.deactivateAll();

    // A color nothing else in the views is painted with.
    const QColor highlightColor{ 0x12, 0x34, 0x56 };
    auto set = HighlighterSet::createNewSet( "crawlerwidget_test_highlighters" );
    set.addHighlighter( Highlighter{ "line 000003", false, false, Qt::white, highlightColor } );
    auto sets = collection.highlighterSets();
    sets.append( set );
    collection.setHighlighterSets( sets );

    GIVEN( "Log Line 3 shown in the main and the Filtered View, with no Highlighter Set active" )
    {
        crawlerVisitor.setSearchPattern( "this is line 000003" );
        crawlerVisitor.runSearch();
        REQUIRE( waitUiState(
            [ &crawlerVisitor ]() { return crawlerVisitor.getLogFilteredNbLines().get() == 1; } ) );
        QTest::qWait( 50 );

        REQUIRE_FALSE( showsColor( crawlerVisitor.textView(), highlightColor ) );
        REQUIRE_FALSE( showsColor( crawlerVisitor.filteredView(), highlightColor ) );

        // What a view's Highlighters menu does when a set is ticked: the set
        // is activated, then the view reports the change.
        collection.activateSet( set.id() );
        const auto shortcuts = shortcutsOf( *crawlerVisitor.crawler );
        REQUIRE_FALSE( shortcuts.empty() );

        WHEN( "the set is ticked in the Filtered View" )
        {
            Q_EMIT crawlerVisitor.filteredView()->highlightersChange();
            QTest::qWait( 50 );

            THEN( "the main and the Filtered View are painted with it" )
            {
                REQUIRE( showsColor( crawlerVisitor.textView(), highlightColor ) );
                REQUIRE( showsColor( crawlerVisitor.filteredView(), highlightColor ) );
            }

            THEN( "the Configuration is not applied again: no shortcut is registered anew" )
            {
                REQUIRE( allAlive( shortcuts ) );
            }
        }

        WHEN( "the set is ticked in the Text View" )
        {
            Q_EMIT crawlerVisitor.textView()->highlightersChange();
            QTest::qWait( 50 );

            THEN( "the main and the Filtered View are painted with it" )
            {
                REQUIRE( showsColor( crawlerVisitor.textView(), highlightColor ) );
                REQUIRE( showsColor( crawlerVisitor.filteredView(), highlightColor ) );
            }

            THEN( "the Configuration is not applied again: no shortcut is registered anew" )
            {
                REQUIRE( allAlive( shortcuts ) );
            }
        }

        WHEN( "the set is ticked in the Table View" )
        {
            Q_EMIT crawlerVisitor.tableView()->highlightersChange();
            QTest::qWait( 50 );

            THEN( "the Configuration is not applied again: no shortcut is registered anew" )
            {
                REQUIRE( allAlive( shortcuts ) );
            }
        }
    }
}

SCENARIO( "Hiding ANSI color sequences reaches an open Log File through its Decoding Policy",
          "[ui][settings]" )
{
    QTemporaryFile file{ "crawler_ansi_test_XXXXXX" };
    REQUIRE( file.open() );
    file.write( "plain line\n" );
    file.write( "\x1B[31mERROR\x1B[0m: disk full\n" );
    file.write( "another plain line\n" );
    file.flush();

    auto policies = testSettingsPolicies();
    policies.decoding.hideAnsiColorSequences = false;
    Session session{ policies, std::make_shared<LogFormatCatalog>() };
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ &crawlerVisitor ]() {
        return crawlerVisitor.getLogNbLines().get() == 3 && crawlerVisitor.isLoadingFinished();
    } ) );

    REQUIRE( crawlerVisitor.logLineString( 1_lnum ).contains( "\x1B[31m" ) );

    WHEN( "the Policies re-derived after the setting was ticked are applied" )
    {
        policies.decoding.hideAnsiColorSequences = true;
        session.applyPolicies( policies );

        THEN( "the Log Line reads without them" )
        {
            REQUIRE( crawlerVisitor.logLineString( 1_lnum ) == "ERROR: disk full" );
        }

        AND_WHEN( "the CrawlerWidget reads the settings without a Policy again, while the store "
                  "still shows them" )
        {
            auto& config = Configuration::get();
            const auto ansiColorSequences = config.ansiColorSequences();
            config.setAnsiColorSequences( AnsiColorSequences::ShowAsText );
            crawlerVisitor.crawler->applyChange(
                ViewChange{ .rereadSettingsWithoutPolicy = true } );
            config.setAnsiColorSequences( ansiColorSequences );

            THEN( "the Log Line still reads without them: only the Policy decides" )
            {
                REQUIRE( crawlerVisitor.logLineString( 1_lnum ) == "ERROR: disk full" );
            }
        }
    }
}

namespace {

void writeAnsiLogFile( QTemporaryFile& file )
{
    REQUIRE( file.open() );
    file.write( "plain line\n" );
    file.write( "\x1B[31mERROR\x1B[0m: disk full\n" );
    file.write( "another plain line\n" );
    file.flush();
}

void openAnsiCrawler( Session& session, QTemporaryFile& file, CrawlerWidgetVisitor& crawlerVisitor )
{
    writeAnsiLogFile( file );
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ &crawlerVisitor ]() {
        return crawlerVisitor.getLogNbLines().get() == 3 && crawlerVisitor.isLoadingFinished();
    } ) );
    crawlerVisitor.showSized();
}

void searchFor( CrawlerWidgetVisitor& crawlerVisitor, const QString& pattern )
{
    crawlerVisitor.clearSearchPattern();
    crawlerVisitor.setSearchPattern( pattern );
    crawlerVisitor.runSearch();
    REQUIRE( waitUiState(
        [ &crawlerVisitor ]() { return crawlerVisitor.getLogFilteredNbLines().get() == 1; } ) );
    QTest::qWait( 50 );
}

} // namespace

SCENARIO( "Every view of every open Log File shows its Log Lines under a changed Decoding Policy",
          "[ui][settings]" )
{
    QTemporaryFile firstFile{ "crawler_ansi_first_XXXXXX" };
    QTemporaryFile secondFile{ "crawler_ansi_second_XXXXXX" };

    auto policies = testSettingsPolicies();
    policies.decoding.hideAnsiColorSequences = false;
    Session session{ policies, std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();

    const PinnedHighlighterSets pinnedSets;
    auto& collection = HighlighterSetCollection::get();
    collection.deactivateAll();

    // The ANSI color sequences split this text in the Log File, so a view
    // is painted with the color only once it shows the Log Line without them.
    const QColor highlightColor{ 0x65, 0x43, 0x21 };
    auto set = HighlighterSet::createNewSet( "crawlerwidget_test_decoding" );
    set.addHighlighter(
        Highlighter{ "ERROR: disk full", false, false, Qt::white, highlightColor } );
    auto sets = collection.highlighterSets();
    sets.append( set );
    collection.setHighlighterSets( sets );
    collection.activateSet( set.id() );

    CrawlerWidgetVisitor first;
    CrawlerWidgetVisitor second;
    openAnsiCrawler( session, firstFile, first );
    openAnsiCrawler( session, secondFile, second );

    GIVEN( "two Log Files shown with their sequences, one with a kept Search in a tab not current" )
    {
        searchFor( first, "disk full" );
        first.keepSearchResults();
        searchFor( first, "ERROR" );
        REQUIRE( first.currentFilteredViewTab() == 1 );
        REQUIRE( first.filteredViewInTab( 0 ) != nullptr );
        REQUIRE( first.filteredViewInTab( 1 ) != nullptr );

        searchFor( second, "disk full" );

        // Every view has painted the Log Lines as they read now.
        REQUIRE( first.logLineString( 1_lnum ).contains( "\x1B[31m" ) );
        REQUIRE_FALSE( showsColor( first.textView(), highlightColor ) );
        REQUIRE_FALSE( showsColor( first.filteredViewInTab( 0 ), highlightColor ) );
        REQUIRE_FALSE( showsColor( first.filteredViewInTab( 1 ), highlightColor ) );
        REQUIRE_FALSE( showsColor( second.textView(), highlightColor ) );
        REQUIRE_FALSE( showsColor( second.filteredView(), highlightColor ) );

        // As in a window's tabs: the second Log File is not the current one.
        second.crawler->hide();

        WHEN( "the Policies re-derived after hiding ANSI color sequences was ticked are applied" )
        {
            policies.decoding.hideAnsiColorSequences = true;
            session.applyPolicies( policies );
            QTest::qWait( 50 );

            THEN( "the main view and both Filtered Views of the first Log File show them hidden" )
            {
                REQUIRE( showsColor( first.textView(), highlightColor ) );
                REQUIRE( showsColor( first.filteredViewInTab( 0 ), highlightColor ) );
                REQUIRE( showsColor( first.filteredViewInTab( 1 ), highlightColor ) );
            }

            THEN( "the views of the Log File in the tab not current show them hidden too" )
            {
                second.showSized();
                REQUIRE( showsColor( second.textView(), highlightColor ) );
                REQUIRE( showsColor( second.filteredView(), highlightColor ) );
            }
        }
    }
}

namespace {

// The background an ANSI truecolor sequence asks for in the Log File below.
const QColor AnsiTruecolorBack{ 0x12, 0x34, 0x56 };

// A Log File whose second Log Line has an ANSI truecolor background, a word
// after it and a tab after that, and whose third a basic background the
// Theme colors. Its source and body fit PresentationsFormatName.
void writeAnsiColoredLogFile( QTemporaryFile& file )
{
    REQUIRE( file.open() );
    file.write( "app plain line\n" );
    file.write( "app \x1B[48;2;18;52;86mERROR\x1B[0m: disk\tfull\n" );
    file.write( "app \x1B[44mblue\x1B[49m and plain\n" );
    file.flush();
}

// The text of a Log Line the view selected, after a QuickFind for pattern
// from the top.
QString quickFound( AbstractLogView& view, QuickFindPattern& quickFindPattern,
                    const QString& pattern )
{
    view.selectAndDisplayLine( 0_lnum );
    quickFindPattern.changeSearchPattern( pattern, false, false, false );
    QSignalSpy done( AbstractLogView::access_by<CrawlerWidgetPrivate>::quickFind( view ),
                     &QuickFind::searchDone );
    view.searchForward();
    REQUIRE( waitUiState( [ &done ] { return !done.isEmpty(); } ) );
    return view.getSelectedText();
}

} // namespace

SCENARIO( "Show colors paints the ANSI colors in the main and the Filtered View",
          "[ui][settings][ansi]" )
{
    QTemporaryFile file{ "crawler_ansi_colors_XXXXXX" };
    writeAnsiColoredLogFile( file );

    // A Theme of its own, so the basic ANSI colors are Light's.
    Theme::apply( Theme::LightKey );

    // Hide, as the settings derive it.
    auto policies = recognizingPolicies();
    policies.decoding.hideAnsiColorSequences = true;
    policies.decoration.showAnsiColors = false;
    Session session{ policies, presentationsCatalog() };
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ &crawlerVisitor ]() {
        return crawlerVisitor.getLogNbLines().get() == 3 && crawlerVisitor.isLoadingFinished();
    } ) );
    crawlerVisitor.showSized();
    searchFor( crawlerVisitor, "disk" );

    const auto xtermBlue = QColor( "#0000EE" );
    REQUIRE_FALSE( showsColor( crawlerVisitor.textView(), AnsiTruecolorBack ) );
    REQUIRE_FALSE( showsColor( crawlerVisitor.filteredView(), AnsiTruecolorBack ) );

    // The QuickFind pattern the views of the Log File search and paint: the
    // Session's, which the window's QuickFind bar drives.
    auto& quickFindPattern = *session.quickFindPattern();
    const auto hiddenMatch = quickFound( *crawlerVisitor.textView(), quickFindPattern, "disk" );
    const auto hiddenMatchAfterTab
        = quickFound( *crawlerVisitor.textView(), quickFindPattern, "full" );
    crawlerVisitor.selectAllInMainView();
    const auto hiddenCopy = crawlerVisitor.mainViewSelectedText();
    REQUIRE( hiddenMatch == "disk" );
    REQUIRE( hiddenMatchAfterTab == "full" );
    REQUIRE_FALSE( hiddenCopy.contains( QChar( 0x1B ) ) );
    // A Log Line selected as a whole shows the selection colors instead of
    // its own: only the first one stays selected.
    crawlerVisitor.textView()->selectAndDisplayLine( 0_lnum );

    GIVEN( "Show colors chosen in the settings" )
    {
        QSignalSpy decodingChanged( &crawlerVisitor.openLogFile(),
                                    &OpenLogFile::decodingPolicyChanged );
        auto* search = const_cast<LogFilteredData*>( crawlerVisitor.currentSearch().lock().get() );
        REQUIRE( search != nullptr );
        QSignalSpy searchRuns( search, &LogFilteredData::searchStateChanged );

        policies.decoration.showAnsiColors = true;
        session.applyPolicies( policies );
        QTest::qWait( 50 );

        THEN( "the main and the Filtered View paint the colors the sequences ask for" )
        {
            REQUIRE( showsColor( crawlerVisitor.textView(), AnsiTruecolorBack ) );
            REQUIRE( showsColor( crawlerVisitor.textView(), xtermBlue ) );
            REQUIRE( showsColor( crawlerVisitor.filteredView(), AnsiTruecolorBack ) );
        }

        THEN( "the Log File is not read again and the Search not run again" )
        {
            REQUIRE( decodingChanged.isEmpty() );
            REQUIRE( searchRuns.isEmpty() );
            REQUIRE( crawlerVisitor.getLogFilteredNbLines() == 1_lcount );
        }

        THEN( "QuickFind, selection and copy use the same columns as under Hide" )
        {
            REQUIRE( quickFound( *crawlerVisitor.textView(), quickFindPattern, "disk" )
                     == hiddenMatch );
            REQUIRE( quickFound( *crawlerVisitor.textView(), quickFindPattern, "full" )
                     == hiddenMatchAfterTab );
            crawlerVisitor.selectAllInMainView();
            REQUIRE( crawlerVisitor.mainViewSelectedText() == hiddenCopy );
        }

        THEN( "the Table View shows the text as under Hide, without the colors" )
        {
            crawlerVisitor.showTableView( true );
            auto* table = crawlerVisitor.tableView();
            REQUIRE( waitUiState( [ table ]() {
                return table->model() != nullptr && table->model()->rowCount() == 3;
            } ) );
            QStringList cells;
            for ( int column = 0; column < table->model()->columnCount(); ++column ) {
                cells << table->model()->index( 1, column ).data( Qt::DisplayRole ).toString();
            }
            REQUIRE( cells.contains( "ERROR: disk\tfull" ) );
            REQUIRE_FALSE( cells.join( QString() ).contains( QChar( 0x1B ) ) );
            REQUIRE_FALSE( showsColor( table, AnsiTruecolorBack ) );
            REQUIRE_FALSE( showsColor( table, xtermBlue ) );
            crawlerVisitor.showTableView( false );
        }

        WHEN( "the Theme changes" )
        {
            Theme::apply( Theme::SmyckKey );
            QTest::qWait( 50 );

            THEN( "the basic colors are the new Theme's" )
            {
                REQUIRE( showsColor( crawlerVisitor.textView(), QColor( "#4E90A7" ) ) );
                REQUIRE_FALSE( showsColor( crawlerVisitor.textView(), xtermBlue ) );
            }
        }

        WHEN( "Hide is chosen again" )
        {
            policies.decoration.showAnsiColors = false;
            session.applyPolicies( policies );
            QTest::qWait( 50 );

            THEN( "the colors are gone, still without reading the Log File again" )
            {
                REQUIRE_FALSE( showsColor( crawlerVisitor.textView(), AnsiTruecolorBack ) );
                REQUIRE_FALSE( showsColor( crawlerVisitor.filteredView(), AnsiTruecolorBack ) );
                REQUIRE( decodingChanged.isEmpty() );
                REQUIRE( searchRuns.isEmpty() );
            }
        }
    }

    Theme::apply( Theme::defaultTheme() );
}

namespace {

// The Log Files of generateDataFiles(), in which "line 000003" and
// "line 000007" each end one Log Line. A main-search match is colored only
// where it matches, and the end of the Log Line lies past the right edge of
// the view in a wider font -- Windows' offscreen platform draws in one -- so
// the Search matches from the first column on, which every view shows
// whatever the font.
void searchForOneLine( CrawlerWidgetVisitor& crawlerVisitor, const QString& lineEnd )
{
    crawlerVisitor.clearSearchPattern();
    crawlerVisitor.setSearchPattern( "LOGDATA.*" + lineEnd );
    crawlerVisitor.runSearch();
    REQUIRE( waitUiState(
        [ &crawlerVisitor ]() { return crawlerVisitor.getLogFilteredNbLines().get() == 1; } ) );
    QTest::qWait( 50 );
}

} // namespace

// The Decoration Policy travels as an Axis like the others (#190): the
// Session hands it to every open Log File, and the CrawlerWidget derives
// none from the settings store. The store's shipped default colors no
// main-search match at all, so a view painted in the Policy's color was
// painted under the Policy.
SCENARIO( "A changed Decoration Policy reaches every view of every open Log File",
          "[ui][settings]" )
{
    QTemporaryFile firstFile{ "crawler_decoration_first_XXXXXX" };
    QTemporaryFile secondFile{ "crawler_decoration_second_XXXXXX" };

    // Colors nothing else in the views is painted with.
    const QColor openedColor{ 0x21, 0x43, 0x65 };
    const QColor changedColor{ 0x56, 0x34, 0x12 };

    auto policies = testSettingsPolicies();
    policies.decoration.mainSearchHighlight = true;
    policies.decoration.variateMainSearchHighlight = false;
    policies.decoration.mainSearchBackColor = openedColor;
    Session session{ policies, std::make_shared<LogFormatCatalog>() };

    const PinnedHighlighterSets pinnedSets;
    HighlighterSetCollection::get().deactivateAll();

    CrawlerWidgetVisitor first;
    CrawlerWidgetVisitor second;
    openCrawler( session, firstFile, first );
    openCrawler( session, secondFile, second );

    GIVEN( "two Log Files, one with a kept Search in a tab not current" )
    {
        searchForOneLine( first, "line 000003" );
        first.keepSearchResults();
        searchForOneLine( first, "line 000007" );
        REQUIRE( first.currentFilteredViewTab() == 1 );
        REQUIRE( first.filteredViewInTab( 0 ) != nullptr );
        REQUIRE( first.filteredViewInTab( 1 ) != nullptr );

        searchForOneLine( second, "line 000003" );

        THEN( "every view was painted in the colors of the Policy it was opened under" )
        {
            REQUIRE( first.crawler->decorationPolicy() == policies.decoration );
            REQUIRE( showsColor( first.textView(), openedColor ) );
            REQUIRE( showsColor( first.filteredViewInTab( 0 ), openedColor ) );
            REQUIRE( showsColor( first.filteredViewInTab( 1 ), openedColor ) );
            REQUIRE( showsColor( second.textView(), openedColor ) );
            REQUIRE( showsColor( second.filteredView(), openedColor ) );
        }

        // As in a window's tabs: the second Log File is not the current one.
        second.crawler->hide();

        WHEN( "the Policies re-derived after the main-search color was changed are applied" )
        {
            auto changed = policies;
            changed.decoration.mainSearchBackColor = changedColor;
            session.applyPolicies( changed );
            QTest::qWait( 50 );

            THEN( "the main view and both Filtered Views of the first Log File take the new color" )
            {
                REQUIRE( first.crawler->decorationPolicy() == changed.decoration );
                REQUIRE( showsColor( first.textView(), changedColor ) );
                REQUIRE( showsColor( first.filteredViewInTab( 0 ), changedColor ) );
                REQUIRE( showsColor( first.filteredViewInTab( 1 ), changedColor ) );
                REQUIRE_FALSE( showsColor( first.textView(), openedColor ) );
            }

            THEN(
                "the views of the Log File in the tab not current take it too, with no new Search" )
            {
                showUntilExposed( *second.crawler );
                QCoreApplication::processEvents();
                REQUIRE( second.crawler->decorationPolicy() == changed.decoration );
                REQUIRE( showsColor( second.textView(), changedColor ) );
                REQUIRE( showsColor( second.filteredView(), changedColor ) );
                REQUIRE_FALSE( showsColor( second.textView(), openedColor ) );
            }
        }

        WHEN( "a Policy that changes some other axis arrives" )
        {
            auto changed = policies;
            changed.watch.pollingEnabled = false;
            session.applyPolicies( changed );
            QTest::qWait( 50 );

            THEN( "the Decoration Policy the views hold is left exactly as it was" )
            {
                REQUIRE( first.crawler->decorationPolicy() == policies.decoration );
                REQUIRE( second.crawler->decorationPolicy() == policies.decoration );
                REQUIRE( showsColor( first.textView(), openedColor ) );
                REQUIRE( showsColor( first.filteredViewInTab( 0 ), openedColor ) );
            }
        }

        WHEN( "the CrawlerWidget reads the settings without a Policy again, while the store "
              "colors main-search matches otherwise" )
        {
            auto& config = Configuration::get();
            const auto mainSearchHighlight = config.mainSearchHighlight();
            const auto mainSearchBackColor = config.mainSearchBackColor();
            config.setEnableMainSearchHighlight( true );
            config.setMainSearchBackColor( changedColor );
            first.crawler->applyChange( ViewChange{ .rereadSettingsWithoutPolicy = true } );
            config.setEnableMainSearchHighlight( mainSearchHighlight );
            config.setMainSearchBackColor( mainSearchBackColor );
            QTest::qWait( 50 );

            THEN( "the views still show the Policy's color: only the Policy decides" )
            {
                REQUIRE( showsColor( first.textView(), openedColor ) );
                REQUIRE_FALSE( showsColor( first.textView(), changedColor ) );
                REQUIRE( showsColor( first.filteredViewInTab( 1 ), openedColor ) );
            }
        }

        WHEN( "the kept Search's Filtered View is destroyed and a Policy arrives afterwards" )
        {
            const QPointer<FilteredView> kept{ first.filteredViewInTab( 0 ) };
            first.closeFilteredViewTab( 0 );
            QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
            REQUIRE( kept.isNull() );

            auto changed = policies;
            changed.decoration.mainSearchBackColor = changedColor;
            session.applyPolicies( changed );
            QTest::qWait( 50 );

            THEN( "the surviving one is still reached, and nothing dangles" )
            {
                REQUIRE( first.filteredViewInTab( 0 ) != nullptr );
                REQUIRE( showsColor( first.filteredViewInTab( 0 ), changedColor ) );
                REQUIRE( showsColor( first.textView(), changedColor ) );
            }
        }
    }
}

namespace {

bool showsLineNumbers( const AbstractLogView* view )
{
    return view->viewportLayout().input().lineNumbersVisible;
}

} // namespace

// Whether line numbers are drawn and whether the overview is shown ride the
// Presentation Policy (#192): the CrawlerWidget reads neither from the
// settings store, so a change reaches every open Log File the way every other
// Presentation setting does, not only the one in the active tab.
SCENARIO( "Line numbers and the overview follow the Presentation Policy in every open Log File",
          "[ui][settings]" )
{
    QTemporaryFile firstFile{ "crawler_line_numbers_first_XXXXXX" };
    QTemporaryFile secondFile{ "crawler_line_numbers_second_XXXXXX" };

    // The other way round from the shipped defaults, so a widget that still
    // read the settings store would show the defaults instead.
    auto policies = testSettingsPolicies();
    policies.presentation.mainLineNumbersVisible = true;
    policies.presentation.filteredLineNumbersVisible = false;
    policies.presentation.overviewVisible = false;
    Session session{ policies, std::make_shared<LogFormatCatalog>() };

    CrawlerWidgetVisitor first;
    CrawlerWidgetVisitor second;
    openCrawler( session, firstFile, first );
    openCrawler( session, secondFile, second );

    GIVEN( "two Log Files, one with a kept Search in a tab not current" )
    {
        searchForOneLine( first, "line 000003" );
        first.keepSearchResults();
        searchForOneLine( first, "line 000007" );
        REQUIRE( first.currentFilteredViewTab() == 1 );

        searchForOneLine( second, "line 000003" );

        THEN( "every view shows what the Policy it was opened under says" )
        {
            REQUIRE( showsLineNumbers( first.textView() ) );
            REQUIRE_FALSE( showsLineNumbers( first.filteredViewInTab( 0 ) ) );
            REQUIRE_FALSE( showsLineNumbers( first.filteredViewInTab( 1 ) ) );
            REQUIRE_FALSE( first.overviewShown() );
            REQUIRE( showsLineNumbers( second.textView() ) );
            REQUIRE_FALSE( showsLineNumbers( second.filteredView() ) );
            REQUIRE_FALSE( second.overviewShown() );
        }

        // As in a window's tabs: the second Log File is not the current one.
        second.crawler->hide();

        WHEN( "the Policies re-derived after line numbers in the main view were switched off "
              "are applied" )
        {
            auto changed = policies;
            changed.presentation.mainLineNumbersVisible = false;
            session.applyPolicies( changed );

            THEN( "the main view of either Log File draws none, the tab not current included" )
            {
                REQUIRE_FALSE( showsLineNumbers( first.textView() ) );
                REQUIRE_FALSE( showsLineNumbers( second.textView() ) );
                REQUIRE( second.crawler->presentationPolicy() == changed.presentation );
            }

            THEN( "the Filtered Views are left as they were" )
            {
                REQUIRE_FALSE( showsLineNumbers( first.filteredViewInTab( 0 ) ) );
                REQUIRE_FALSE( showsLineNumbers( first.filteredViewInTab( 1 ) ) );
                REQUIRE_FALSE( showsLineNumbers( second.filteredView() ) );
            }
        }

        WHEN( "the Policies re-derived after line numbers in the Filtered View were switched on "
              "are applied" )
        {
            auto changed = policies;
            changed.presentation.filteredLineNumbersVisible = true;
            session.applyPolicies( changed );

            THEN( "every Filtered View of either Log File draws them, the kept Search's included" )
            {
                REQUIRE( showsLineNumbers( first.filteredViewInTab( 0 ) ) );
                REQUIRE( showsLineNumbers( first.filteredViewInTab( 1 ) ) );
                REQUIRE( showsLineNumbers( second.filteredView() ) );
            }

            THEN( "a Filtered View built by a Search kept afterwards draws them too" )
            {
                first.keepSearchResults();
                searchForOneLine( first, "line 000005" );
                REQUIRE( first.currentFilteredViewTab() == 2 );
                REQUIRE( showsLineNumbers( first.filteredViewInTab( 2 ) ) );
            }
        }

        WHEN( "the Policies re-derived after the overview was switched on are applied" )
        {
            auto changed = policies;
            changed.presentation.overviewVisible = true;
            session.applyPolicies( changed );

            THEN( "the overview of either Log File is shown, the tab not current included" )
            {
                REQUIRE( first.overviewShown() );
                REQUIRE( second.overviewShown() );
            }
        }

        WHEN( "a Policy that changes some other axis arrives" )
        {
            // Set on the views behind the Policy's back: were the Presentation
            // Policy handed down again, they would be put back as it says.
            first.textView()->setLineNumbersVisible( false );
            second.filteredView()->setLineNumbersVisible( true );

            auto changed = policies;
            changed.watch.pollingEnabled = false;
            session.applyPolicies( changed );

            THEN( "the Presentation Policy is handed to no view of either Log File" )
            {
                REQUIRE_FALSE( showsLineNumbers( first.textView() ) );
                REQUIRE( showsLineNumbers( second.filteredView() ) );
            }
        }
    }
}

// The search defaults ride the QuickFind Policy (#193): the whole search button
// row starts in the state that Policy says, and none of it is read from the
// settings store. They are a starting state, not a live one: a user who then
// sets a button by hand is not editing a setting, and a Policy arriving later
// leaves that button alone.
SCENARIO( "The search button row starts in the state the QuickFind Policy says", "[ui][settings]" )
{
    QTemporaryFile firstFile{ "crawler_search_defaults_first_XXXXXX" };
    QTemporaryFile secondFile{ "crawler_search_defaults_second_XXXXXX" };

    // Every one the other way round from the shipped defaults, so a widget that
    // still read the settings store would start in the shipped state instead.
    auto policies = testSettingsPolicies();
    policies.quickFind.searchIgnoreCaseDefault = true;
    policies.quickFind.searchAutoRefreshDefault = true;
    policies.quickFind.searchLogicalCombiningDefault = true;
    Session session{ policies, std::make_shared<LogFormatCatalog>() };

    GIVEN( "a Log File opened under that Policy" )
    {
        CrawlerWidgetVisitor first;
        openCrawler( session, firstFile, first );

        THEN( "the buttons start as the Policy says" )
        {
            REQUIRE_FALSE( first.matchCaseChecked() );
            REQUIRE( first.autoRefreshChecked() );
            REQUIRE( first.booleanCombiningChecked() );
        }

        WHEN( "a changed QuickFind Policy arrives" )
        {
            auto changed = policies;
            changed.quickFind.incremental = !policies.quickFind.incremental;
            session.applyPolicies( changed );

            // Whether the buttons keep what the user set is the Search Line
            // widget's to say (searchlinewidget_test.cpp).
            THEN( "the Log File holds the new Policy" )
            {
                REQUIRE( first.crawler->quickFindPolicy() == changed.quickFind );
            }
        }

        WHEN( "a Policy with other defaults arrives and another Log File is opened" )
        {
            auto changed = policies;
            changed.quickFind.searchIgnoreCaseDefault = false;
            changed.quickFind.searchAutoRefreshDefault = false;
            changed.quickFind.searchLogicalCombiningDefault = false;
            session.applyPolicies( changed );

            CrawlerWidgetVisitor second;
            openCrawler( session, secondFile, second );

            THEN( "the new Log File starts as the new Policy says" )
            {
                REQUIRE( second.matchCaseChecked() );
                REQUIRE_FALSE( second.autoRefreshChecked() );
                REQUIRE_FALSE( second.booleanCombiningChecked() );
            }

            THEN( "the Log File already open keeps the state it started in" )
            {
                REQUIRE_FALSE( first.matchCaseChecked() );
                REQUIRE( first.autoRefreshChecked() );
                REQUIRE( first.booleanCombiningChecked() );
            }
        }
    }
}

namespace {

// Holds the three settings that make the font Log Lines are drawn in, and puts
// back what they were: they live in the settings singleton the other tests
// share.
class ConfiguredFont {
public:
    ConfiguredFont( const QFont& font, bool bold, bool forceAntialiasing )
        : font_( Configuration::get().mainFont() )
        , bold_( Configuration::get().useBoldFont() )
        , forceAntialiasing_( Configuration::get().forceFontAntialiasing() )
    {
        auto& config = Configuration::get();
        config.setMainFont( font );
        config.setUseBoldFont( bold );
        config.setForceFontAntialiasing( forceAntialiasing );
    }

    ~ConfiguredFont()
    {
        auto& config = Configuration::get();
        config.setMainFont( font_ );
        config.setUseBoldFont( bold_ );
        config.setForceFontAntialiasing( forceAntialiasing_ );
    }

    ConfiguredFont( const ConfiguredFont& ) = delete;
    ConfiguredFont& operator=( const ConfiguredFont& ) = delete;

private:
    QFont font_;
    bool bold_;
    bool forceAntialiasing_;
};

// Whether a view draws in the font assembled from the settings: no kerning,
// fixed pitch, bold and forced antialiasing, at pointSize.
bool drawsInAssembledFont( const QWidget* view, int pointSize )
{
    const auto font = view->font();
    return !font.kerning() && font.fixedPitch() && font.bold()
           && ( font.styleStrategy() & QFont::PreferAntialias ) != 0
           && font.pointSize() == pointSize;
}

} // namespace

// The font Log Lines are drawn in is assembled from the settings in one place,
// by the Crawler Widget, and handed to its views: the Table View reads no
// setting for it (#194). Every view is handed it before it is first painted,
// and again on every zoom.
SCENARIO( "Every view of a Log File draws in the configured font from its first frame",
          "[ui][settings]" )
{
    QTemporaryFile file{ "crawler_font_XXXXXX" };

    // Bold and forced antialiasing are the other way round from the shipped
    // defaults, and the size is not the shipped one either.
    const auto shippedFont = Configuration{}.mainFont();
    const auto configuredSize = shippedFont.pointSize() + 4;
    const ConfiguredFont configured{ QFont{ shippedFont.family(), configuredSize }, true, true };

    auto policies = recognizingPolicies();
    Session session{ policies, presentationsCatalog() };

    GIVEN( "a Log File just opened, not yet painted" )
    {
        REQUIRE( generateDataFiles( file ) );
        session.savedSearches().clear();

        CrawlerWidgetVisitor crawlerVisitor;
        crawlerVisitor.crawler.reset(
            static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );

        THEN( "every view already holds the assembled font" )
        {
            REQUIRE( drawsInAssembledFont( crawlerVisitor.tableView(), configuredSize ) );
            REQUIRE( drawsInAssembledFont( crawlerVisitor.textView(), configuredSize ) );
            REQUIRE( drawsInAssembledFont( crawlerVisitor.filteredView(), configuredSize ) );
        }

        WHEN( "it is shown and the settings without a Policy are read again afterwards" )
        {
            waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );
            crawlerVisitor.showSized();
            crawlerVisitor.showTableView( true );
            const auto rowHeight
                = crawlerVisitor.tableView()->verticalHeader()->defaultSectionSize();
            const auto tableFont = crawlerVisitor.tableView()->font();

            crawlerVisitor.crawler->applyChange(
                ViewChange{ .rereadSettingsWithoutPolicy = true } );
            QCoreApplication::processEvents();

            THEN( "the Table View neither changes its font nor resizes its rows" )
            {
                REQUIRE( crawlerVisitor.tableView()->font() == tableFont );
                REQUIRE( crawlerVisitor.tableView()->verticalHeader()->defaultSectionSize()
                         == rowHeight );
            }
        }

        WHEN( "the user zooms in with a kept Search in a tab not current" )
        {
            waitUiState( [ & ]() { return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES; } );
            waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );
            crawlerVisitor.showSized();
            searchForOneLine( crawlerVisitor, "line 000003" );
            crawlerVisitor.keepSearchResults();
            searchForOneLine( crawlerVisitor, "line 000007" );
            REQUIRE( crawlerVisitor.currentFilteredViewTab() == 1 );

            crawlerVisitor.zoom( true );
            const auto zoomedSize = Configuration::get().mainFont().pointSize();
            REQUIRE( zoomedSize > configuredSize );

            THEN( "both Presentations and every Filtered View draw in the assembled, larger font" )
            {
                REQUIRE( drawsInAssembledFont( crawlerVisitor.textView(), zoomedSize ) );
                REQUIRE( drawsInAssembledFont( crawlerVisitor.tableView(), zoomedSize ) );
                REQUIRE(
                    drawsInAssembledFont( crawlerVisitor.filteredViewInTab( 0 ), zoomedSize ) );
                REQUIRE(
                    drawsInAssembledFont( crawlerVisitor.filteredViewInTab( 1 ), zoomedSize ) );
            }
        }
    }
}

// A zoom steps from the configured size to the next size offered for the
// family, whether or not the configured size is one of them. It looked the
// size up in the offered ones and stepped past the end of the list when it was
// not there, reading whatever lay behind it: on Windows' offscreen platform,
// which had no fonts to resolve the configured one, a zoom in from 14pt made
// the font 12pt (#220).
SCENARIO( "A zoom steps to the next offered font size from any configured size", "[ui][settings]" )
{
    QTemporaryFile file{ "crawler_zoom_XXXXXX" };

    const auto family = Configuration{}.mainFont().family();
    const auto offeredSizes = FontUtils::availableFontSizes( family );

    // Two neighbouring offered sizes with a size between them that is not
    // offered itself. Where every size up to the largest is offered, the size
    // is one above the largest, and a zoom in keeps it.
    auto below = offeredSizes.last();
    auto above = offeredSizes.last() + 1;
    for ( auto i = 1; i < offeredSizes.size(); ++i ) {
        if ( offeredSizes[ i ] - offeredSizes[ i - 1 ] > 1 ) {
            below = offeredSizes[ i - 1 ];
            above = offeredSizes[ i ];
            break;
        }
    }
    const auto between = below + 1;

    const ConfiguredFont configured{ QFont{ family, between }, true, true };

    auto policies = testSettingsPolicies();
    Session session{ policies, std::make_shared<LogFormatCatalog>() };

    GIVEN( "a Log File opened with a font size that is not offered" )
    {
        REQUIRE( generateDataFiles( file ) );

        CrawlerWidgetVisitor crawlerVisitor;
        crawlerVisitor.crawler.reset(
            static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
        waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );

        WHEN( "the user zooms in" )
        {
            crawlerVisitor.zoom( true );

            THEN( "the font takes the next offered size above it, if there is one" )
            {
                REQUIRE( Configuration::get().mainFont().pointSize() == above );
            }
        }

        WHEN( "the user zooms out" )
        {
            crawlerVisitor.zoom( false );

            THEN( "the font takes the next offered size below it" )
            {
                REQUIRE( Configuration::get().mainFont().pointSize() == below );
            }
        }
    }
}

namespace {

// The font of every widget in each of widgets, the widgets themselves
// included, by widget.
std::map<const QWidget*, QFont> fontsOf( std::initializer_list<const QWidget*> widgets )
{
    std::map<const QWidget*, QFont> fonts;
    for ( const auto* widget : widgets ) {
        fonts.emplace( widget, widget->font() );
        for ( const auto* child : widget->findChildren<QWidget*>() ) {
            fonts.emplace( child, child->font() );
        }
    }
    return fonts;
}

} // namespace

// The text roles of dialogs and panels follow the application font, never the
// Log Font: a zoom of the Log Font leaves them as they are (#1012).
SCENARIO( "A zoom of the Log Font leaves every dialog and the sidebar unchanged",
          "[ui][settings][textRoles]" )
{
    QTemporaryFile file{ "crawler_zoom_dialogs_XXXXXX" };
    const auto shippedFont = Configuration{}.mainFont();
    const ConfiguredFont configured{ QFont{ shippedFont.family(), shippedFont.pointSize() + 2 },
                                     false, false };

    Theme::apply( Theme::LightKey );
    auto policies = testSettingsPolicies();
    Session session{ policies, std::make_shared<LogFormatCatalog>() };

    GIVEN( "a Log File, a sidebar tab and dialogs with secondary text and headings shown" )
    {
        REQUIRE( generateDataFiles( file ) );
        CrawlerWidgetVisitor crawlerVisitor;
        crawlerVisitor.crawler.reset(
            static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
        waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );
        crawlerVisitor.showSized();

        SidebarTab sidebar( QStringLiteral( "Search filters..." ) );
        showUntilExposed( sidebar );
        LogFormatCatalog catalog;
        OptionsDialog options( catalog );
        showUntilExposed( options );
        ChartSeriesDialog series;
        showUntilExposed( series );

        const auto applicationFont = QApplication::font();
        const auto before = fontsOf( { &sidebar, &options, &series } );
        const auto logFontBefore = Configuration::get().mainFont().pointSize();

        for ( const auto increase : { true, false } ) {
            WHEN( ( increase ? "the user zooms the Log Font in"
                             : "the user zooms the Log Font out" ) )
            {
                crawlerVisitor.zoom( increase );
                REQUIRE( Configuration::get().mainFont().pointSize() != logFontBefore );

                THEN( "the application font and every font of the dialogs and the sidebar "
                      "stay as they were" )
                {
                    REQUIRE( QApplication::font() == applicationFont );
                    const auto after = fontsOf( { &sidebar, &options, &series } );
                    REQUIRE( after.size() == before.size() );
                    for ( const auto& [ widget, font ] : before ) {
                        INFO( widget->metaObject()->className()
                              << " " << widget->objectName().toStdString() );
                        CHECK( after.at( widget ) == font );
                    }
                }
            }
        }
    }

    Theme::apply( Theme::defaultTheme() );
}

namespace {

// How many pixels of the view are painted in the color a Log Line outside the
// Search Limits is subdued in. The separator beside the bullets is drawn in
// it too, so only a change of the count within one view says something.
//
// The color is read off the view rather than set on it (#373). A Line
// Decorator subdues with QPalette::Disabled's text color
// (linedecorator.cpp:46), and a Theme applies a stylesheet to the whole
// application, which decides that color over any palette a test hands the
// widget. This scenario used to set its own palette and look for the color it
// had chosen: that worked only while no Theme had been applied, so it passed
// alone and failed after any scenario that applies one.
int subduedPixels( QWidget* view )
{
    const auto subdued = view->palette().color( QPalette::Disabled, QPalette::Text ).rgb();
    const auto image = view->grab().toImage();
    auto count = 0;
    for ( auto y = 0; y < image.height(); ++y ) {
        for ( auto x = 0; x < image.width(); ++x ) {
            if ( image.pixelColor( x, y ).rgb() == subdued ) {
                ++count;
            }
        }
    }
    return count;
}

// The Color Labels of the Highlighter Set Collection, the first two in colors
// nothing else in the views is painted with.
void setColorLabelColors( const QColor& first, const QColor& second )
{
    auto& collection = HighlighterSetCollection::get();
    auto labels = collection.quickHighlighters();
    while ( labels.size() < 2 ) {
        labels.append( QuickHighlighter{ "label", HighlightColor{ Qt::black, Qt::white }, true } );
    }
    labels[ 0 ].color = HighlightColor{ Qt::white, first };
    labels[ 1 ].color = HighlightColor{ Qt::white, second };
    collection.setQuickHighlighters( labels );
}

} // namespace

// Color Labels and Search Limits belong to the Log File, not to one of its
// Filtered Views (#234): a change is painted in every Filtered View the Log
// File has, the ones of kept Searches in tabs not current included, and a
// Filtered View built afterwards starts with them.
SCENARIO( "Color Labels and Search Limits reach every Filtered View of the Log File",
          "[ui][decoration]" )
{
    QTemporaryFile file{ "crawler_labels_limits_XXXXXX" };

    // Colors nothing else in the views is painted with.
    const QColor firstLabelColor{ 0x13, 0x57, 0x9b };
    const QColor secondLabelColor{ 0x9b, 0x57, 0x13 };

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };

    const PinnedHighlighterSets pinnedSets;
    HighlighterSetCollection::get().deactivateAll();
    setColorLabelColors( firstLabelColor, secondLabelColor );

    // A Theme of its own, so the colors the views paint with are this
    // scenario's and not whichever Theme ran before it (#373).
    Theme::apply( Theme::defaultTheme() );

    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );

    GIVEN( "a kept Search in a tab not current, both Searches showing Log Line 3" )
    {
        searchForOneLine( crawlerVisitor, "line 000003" );
        crawlerVisitor.keepSearchResults();
        searchForOneLine( crawlerVisitor, "line 000003" );
        REQUIRE( crawlerVisitor.currentFilteredViewTab() == 1 );
        REQUIRE( crawlerVisitor.filteredViewInTab( 0 ) != nullptr );
        REQUIRE( crawlerVisitor.filteredViewInTab( 1 ) != nullptr );

        REQUIRE_FALSE( showsColor( crawlerVisitor.filteredViewInTab( 0 ), firstLabelColor ) );
        REQUIRE_FALSE( showsColor( crawlerVisitor.filteredViewInTab( 1 ), firstLabelColor ) );

        WHEN( "Log Line 3 gets a Color Label" )
        {
            crawlerVisitor.addColorLabelToLogLine( 3_lnum, 0 );

            THEN( "every Filtered View colors it, the kept Search's included" )
            {
                REQUIRE( showsColor( crawlerVisitor.textView(), firstLabelColor ) );
                REQUIRE( showsColor( crawlerVisitor.filteredViewInTab( 1 ), firstLabelColor ) );
                REQUIRE( showsColor( crawlerVisitor.filteredViewInTab( 0 ), firstLabelColor ) );
            }

            AND_WHEN( "the text is given another Color Label" )
            {
                crawlerVisitor.addColorLabelToLogLine( 3_lnum, 1 );

                THEN( "every Filtered View colors it in the other label's color" )
                {
                    for ( const auto tab : { 0, 1 } ) {
                        CAPTURE( tab );
                        auto* view = crawlerVisitor.filteredViewInTab( tab );
                        REQUIRE( showsColor( view, secondLabelColor ) );
                        REQUIRE_FALSE( showsColor( view, firstLabelColor ) );
                    }
                }
            }

            AND_WHEN( "the Color Labels are cleared" )
            {
                crawlerVisitor.clearColorLabels();

                THEN( "no Filtered View colors it any more, the kept Search's included" )
                {
                    REQUIRE_FALSE(
                        showsColor( crawlerVisitor.filteredViewInTab( 0 ), firstLabelColor ) );
                    REQUIRE_FALSE(
                        showsColor( crawlerVisitor.filteredViewInTab( 1 ), firstLabelColor ) );
                }
            }
        }

        WHEN( "Search Limits are set that end before Log Line 3" )
        {
            const auto keptBefore = subduedPixels( crawlerVisitor.filteredViewInTab( 0 ) );
            const auto currentBefore = subduedPixels( crawlerVisitor.filteredViewInTab( 1 ) );

            crawlerVisitor.setSearchLimits( 0_lnum, 3_lnum );

            THEN( "every Filtered View subdues it, the kept Search's included" )
            {
                REQUIRE( subduedPixels( crawlerVisitor.filteredViewInTab( 1 ) ) > currentBefore );
                REQUIRE( subduedPixels( crawlerVisitor.filteredViewInTab( 0 ) ) > keptBefore );
            }

            AND_WHEN( "the Search Limits are cleared" )
            {
                crawlerVisitor.clearSearchLimits();

                THEN( "no Filtered View subdues it any more, the kept Search's included" )
                {
                    REQUIRE( subduedPixels( crawlerVisitor.filteredViewInTab( 1 ) )
                             == currentBefore );
                    REQUIRE( subduedPixels( crawlerVisitor.filteredViewInTab( 0 ) ) == keptBefore );
                }
            }
        }

        // The Search Limits reach the Line Decorator as Log Lines: a Log Line
        // shown before a start the Filtered View doesn't show is outside them
        // (#243).
        WHEN( "a Search shows Log Lines 3 and 7, and Search Limits start between them" )
        {
            crawlerVisitor.clearSearchPattern();
            crawlerVisitor.setSearchPattern( "LOGDATA.*line 00000[37]" );
            crawlerVisitor.runSearch();
            REQUIRE( waitUiState( [ &crawlerVisitor ]() {
                return crawlerVisitor.getLogFilteredNbLines().get() == 2;
            } ) );
            QTest::qWait( 50 );

            auto* view = crawlerVisitor.filteredView();
            const auto inside = subduedPixels( view );

            crawlerVisitor.setSearchLimits( 5_lnum, 10_lnum );
            const auto firstOutside = subduedPixels( view );

            crawlerVisitor.setSearchLimits( 8_lnum, 10_lnum );
            const auto bothOutside = subduedPixels( view );

            THEN( "Log Line 3 is subdued, and Log Line 7 is not" )
            {
                REQUIRE( firstOutside > inside );
                REQUIRE( bothOutside > firstOutside );
            }
        }

        WHEN( "with a Color Label on Log Line 7 and Search Limits that end after it, "
              "a Search is kept and a new one shows Log Line 7 and the marked 9" )
        {
            crawlerVisitor.addColorLabelToLogLine( 7_lnum, 0 );
            crawlerVisitor.setSearchLimits( 0_lnum, 8_lnum );

            crawlerVisitor.keepSearchResults();
            searchForOneLine( crawlerVisitor, "line 000007" );
            REQUIRE( crawlerVisitor.currentFilteredViewTab() == 2 );
            crawlerVisitor.markLogLine( 9_lnum );
            REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 2 );

            THEN( "the new Filtered View starts with the Color Label" )
            {
                REQUIRE( showsColor( crawlerVisitor.filteredViewInTab( 2 ), firstLabelColor ) );
            }

            THEN( "the new Filtered View starts with the Search Limits: Log Line 9 is subdued" )
            {
                const auto limited = subduedPixels( crawlerVisitor.filteredViewInTab( 2 ) );
                crawlerVisitor.clearSearchLimits();
                REQUIRE( limited > subduedPixels( crawlerVisitor.filteredViewInTab( 2 ) ) );
            }
        }
    }
}

// The Search Limits belong to the Open Log File, which tells the View Set as
// a load settles them and as they are set; the View Set hands them to every
// view of the Log File, with no sync by the widget (#556).
SCENARIO( "The views of a Log File follow the Search Limits of its Open Log File", "[ui][limits]" )
{
    QTemporaryFile file{ "crawler_limits_follow_XXXXXX" };
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );
    QCoreApplication::processEvents();

    using ViewAccess = AbstractLogView::access_by<CrawlerWidgetPrivate>;
    const auto viewsHave = [ & ]( LineNumber startLine, LineNumber endLine ) {
        const auto limits = std::make_pair( startLine, endLine );
        REQUIRE( crawlerVisitor.searchLimits() == limits );
        REQUIRE( ViewAccess::searchLimits( *crawlerVisitor.textView() ) == limits );
        REQUIRE( ViewAccess::searchLimits( *crawlerVisitor.filteredView() ) == limits );
    };

    GIVEN( "a Log File that has loaded" )
    {
        THEN( "every view has the Search Limits the load settled: the whole Log File" )
        {
            viewsHave( 0_lnum, LineNumber( SL_NB_LINES ) );
        }

        WHEN( "Search Limits are set on the Open Log File" )
        {
            crawlerVisitor.openLogFile().setSearchLimits( 10_lnum, 20_lnum );
            QCoreApplication::processEvents();

            THEN( "every view has them" )
            {
                viewsHave( 10_lnum, 20_lnum );
            }
        }
    }
}

namespace {

// What the application does once a Highlighter Set, or the color of a Color
// Label, has been changed -- in the Highlighters dialog, the Highlighters
// menu or by an import: it tells the Session, whatever window it happened in.
void changeHighlighterSets( Session& session )
{
    session.applyChange( Changed::HighlighterSets );
    QCoreApplication::processEvents();
}

} // namespace

// A Color Label caches its color alongside its words in each Log File, so a
// change of the Highlighter Set Collection has to reach every open Log File,
// not only the one the current tab shows (#237).
SCENARIO( "A Highlighter Set change re-colors Color Labels in every open Log File",
          "[ui][highlighters]" )
{
    QTemporaryFile currentFile{ "crawler_labels_current_XXXXXX" };
    QTemporaryFile backgroundFile{ "crawler_labels_background_XXXXXX" };

    // Colors nothing else in the views is painted with.
    const QColor oldLabelColor{ 0x13, 0x57, 0x9b };
    const QColor newLabelColor{ 0x57, 0x9b, 0x13 };
    const QColor otherLabelColor{ 0x9b, 0x57, 0x13 };

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };

    const PinnedHighlighterSets pinnedSets;
    HighlighterSetCollection::get().deactivateAll();
    setColorLabelColors( oldLabelColor, otherLabelColor );

    // Destroyed before the Session they were opened from.
    CrawlerWidgetVisitor current;
    openCrawler( session, currentFile, current );
    CrawlerWidgetVisitor background;
    openCrawler( session, backgroundFile, background );

    GIVEN( "two open Log Files, both with a Color Label on Log Line 3, one in the background" )
    {
        current.addColorLabelToLogLine( 3_lnum, 0 );
        background.addColorLabelToLogLine( 3_lnum, 0 );

        REQUIRE( showsColor( current.textView(), oldLabelColor ) );
        REQUIRE( showsColor( background.textView(), oldLabelColor ) );

        // As a tab not current is.
        background.crawler->hide();
        QCoreApplication::processEvents();

        WHEN( "the Color Label is given another color in the Highlighter Set Collection" )
        {
            setColorLabelColors( newLabelColor, otherLabelColor );
            changeHighlighterSets( session );

            THEN( "the current Log File shows the new color" )
            {
                REQUIRE( showsColor( current.textView(), newLabelColor ) );
                REQUIRE_FALSE( showsColor( current.textView(), oldLabelColor ) );
            }

            THEN( "the Log File in the background shows it too" )
            {
                REQUIRE( showsColor( background.textView(), newLabelColor ) );
                REQUIRE_FALSE( showsColor( background.textView(), oldLabelColor ) );
            }

            AND_WHEN( "the Log File in the background is brought to the front" )
            {
                background.showSized();

                THEN( "it shows the new color without any further action" )
                {
                    REQUIRE( showsColor( background.textView(), newLabelColor ) );
                    REQUIRE_FALSE( showsColor( background.textView(), oldLabelColor ) );
                }
            }
        }
    }
}

namespace {

// The keys of the shortcuts a Crawler Widget has registered and not yet let go.
QStringList shortcutKeysOf( const QObject& crawler )
{
    QStringList keys;
    for ( const auto& shortcut : shortcutsOf( crawler ) ) {
        if ( !shortcut.isNull() ) {
            keys.append( shortcut->key().toString() );
        }
    }
    return keys;
}

// Holds the configured shortcuts, and puts back what they were.
class ConfiguredShortcuts {
public:
    ConfiguredShortcuts()
        : shortcuts_( Configuration::get().shortcuts() )
    {
    }

    ~ConfiguredShortcuts()
    {
        Configuration::get().setShortcuts( shortcuts_ );
    }

    ConfiguredShortcuts( const ConfiguredShortcuts& ) = delete;
    ConfiguredShortcuts& operator=( const ConfiguredShortcuts& ) = delete;

private:
    std::map<std::string, QStringList> shortcuts_;
};

} // namespace

// The font and the shortcuts have no Policy, but a change to them travels the
// way a Policy does: the Session tells every open Log File to read them again,
// not only the one the current tab shows, and a tab brought to the front
// applies nothing (#245).
SCENARIO( "A changed font or shortcut reaches every open Log File", "[ui][settings]" )
{
    QTemporaryFile currentFile{ "crawler_settings_current_XXXXXX" };
    QTemporaryFile backgroundFile{ "crawler_settings_background_XXXXXX" };

    const auto shippedFont = Configuration{}.mainFont();
    const auto openedSize = shippedFont.pointSize() + 2;
    const ConfiguredFont configured{ QFont{ shippedFont.family(), openedSize }, true, true };
    const ConfiguredShortcuts configuredShortcuts;

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };

    // Destroyed before the Session they were opened from.
    CrawlerWidgetVisitor current;
    openCrawler( session, currentFile, current );
    CrawlerWidgetVisitor background;
    openCrawler( session, backgroundFile, background );

    const QString changedKey = QStringLiteral( "Ctrl+Alt+Shift+F11" );

    GIVEN( "two open Log Files, one in the background" )
    {
        // As a tab not current is.
        background.crawler->hide();
        QCoreApplication::processEvents();

        REQUIRE( drawsInAssembledFont( background.textView(), openedSize ) );
        REQUIRE_FALSE( shortcutKeysOf( *background.crawler ).contains( changedKey ) );

        const auto changedSize = openedSize + 3;
        auto& config = Configuration::get();

        WHEN( "the font and a shortcut are changed in the settings and the Session is told" )
        {
            config.setMainFont( QFont{ shippedFont.family(), changedSize } );
            auto shortcuts = config.shortcuts();
            shortcuts[ ShortcutAction::LogViewClearColorLabels ] = QStringList{ changedKey };
            config.setShortcuts( shortcuts );

            session.applyChange( Changed::Settings );
            QCoreApplication::processEvents();

            THEN( "the Log File in the background draws in the new font, without being brought "
                  "to the front" )
            {
                REQUIRE( drawsInAssembledFont( background.textView(), changedSize ) );
                REQUIRE( drawsInAssembledFont( background.filteredView(), changedSize ) );
            }

            THEN( "the Log File in the background answers to the new shortcut" )
            {
                REQUIRE( shortcutKeysOf( *background.crawler ).contains( changedKey ) );
            }

            THEN( "the current Log File takes both too" )
            {
                REQUIRE( drawsInAssembledFont( current.textView(), changedSize ) );
                REQUIRE( shortcutKeysOf( *current.crawler ).contains( changedKey ) );
            }
        }

        WHEN( "a Search is kept, a view's shortcut is changed in the settings and the Session is "
              "told" )
        {
            searchForOneLine( current, "line 000003" );
            current.keepSearchResults();
            searchForOneLine( current, "line 000007" );
            REQUIRE( current.currentFilteredViewTab() == 1 );

            auto shortcuts = config.shortcuts();
            shortcuts[ ShortcutAction::LogViewJumpToTop ] = QStringList{ changedKey };
            config.setShortcuts( shortcuts );

            session.applyChange( Changed::Settings );
            QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );

            THEN( "the kept Search's Filtered View answers to it, as the current one does" )
            {
                REQUIRE( shortcutKeysOf( *current.filteredViewInTab( 0 ) ).contains( changedKey ) );
                REQUIRE( shortcutKeysOf( *current.filteredViewInTab( 1 ) ).contains( changedKey ) );
                REQUIRE( shortcutKeysOf( *current.textView() ).contains( changedKey ) );
            }
        }

        WHEN( "the user zooms in the current Log File" )
        {
            // A key listed twice for a view -- the platform's standard
            // bindings can repeat one the defaults list, as on Linux --
            // released a shortcut, deleted only later: it is gone before the
            // shortcuts are counted.
            QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
            const auto shortcutsBefore = shortcutsOf( *background.crawler );
            current.zoom( true );
            // Shortcuts registered anew delete the old ones later.
            QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
            const auto zoomedSize = Configuration::get().mainFont().pointSize();
            REQUIRE( zoomedSize > openedSize );

            THEN( "the Log File in the background draws in the zoomed font too" )
            {
                REQUIRE( drawsInAssembledFont( background.textView(), zoomedSize ) );
                REQUIRE( drawsInAssembledFont( background.filteredView(), zoomedSize ) );
            }

            THEN( "only the font is taken again: the shortcuts are not rebuilt" )
            {
                REQUIRE( allAlive( shortcutsBefore ) );
            }
        }

        WHEN( "the font is changed in the settings, nobody is told, and the Log File in the "
              "background is brought to the front" )
        {
            const auto shortcutsBefore = shortcutsOf( *background.crawler );
            config.setMainFont( QFont{ shippedFont.family(), changedSize } );

            background.crawler->broughtToFront();
            background.showSized();

            THEN( "it applies no configuration: neither the font nor its shortcuts are taken "
                  "again" )
            {
                REQUIRE( drawsInAssembledFont( background.textView(), openedSize ) );
                REQUIRE( allAlive( shortcutsBefore ) );
            }
        }
    }
}

namespace {

// The tabs of one window restored from the Session info, as the main window
// restores them at startup: a Crawler Widget per Log File, in tab order.
struct RestoredWindow {
    // Before the Crawler Widgets, which it outlives.
    std::shared_ptr<Session> appSession;
    // Before the window, which finds it in the Session (#608).
    StoredSessionWindow stored;
    std::unique_ptr<WindowSession> window;
    std::vector<std::unique_ptr<CrawlerWidget>> tabs;

    // The Log Files from an archive the restore left to be decompressed
    // (#610); none unless asked for.
    std::vector<WindowSession::DeferredArchiveFile> deferred;

    // Restores the window with these Log Files and view contexts, the last one
    // its current tab.
    RestoredWindow( const QString& windowId,
                    const std::vector<std::pair<QString, QString>>& openFiles )
        : RestoredWindow( windowId, toOpenFiles( openFiles ), -1, false )
    {
        REQUIRE( tabs.size() == openFiles.size() );
    }

    // Restores the window with these stored Log Files, the one at currentFile
    // in front; with deferArchives, those from an archive are left to
    // openDeferred().
    RestoredWindow( const QString& windowId, const std::vector<SessionInfo::OpenFile>& openFiles,
                    int currentFile, bool deferArchives )
        : appSession( std::make_shared<Session>( testSettingsPolicies(),
                                                 std::make_shared<LogFormatCatalog>() ) )
        , stored( windowId, openFiles, currentFile )
    {
        window = std::make_unique<WindowSession>( appSession, windowId, 0 );
        int currentFileIndex = -1;
        window->restore( factory(), &currentFileIndex, {}, deferArchives ? &deferred : nullptr );
    }

    // Opens the deferred Log File `id`, decompressed to fileName, among the
    // tabs open now with `current` in front, as the window does (#610).
    WindowSession::DeferredOpen openDeferred( int id, const QString& fileName,
                                              const ViewInterface* current )
    {
        std::vector<const ViewInterface*> open;
        for ( const auto& tab : tabs ) {
            open.push_back( tab.get() );
        }
        return window->openDeferred( id, fileName, factory(), open, current );
    }

    // Opens a Log File by hand, as the window does: with the view context
    // stored for it, if any.
    ViewInterface* open( const QString& fileName )
    {
        return window->open( fileName, factory() );
    }

    ViewFactory factory()
    {
        return [ this ]( const ViewBuild& build ) {
            tabs.emplace_back( static_cast<CrawlerWidget*>( buildCrawlerWidget( build ) ) );
            return tabs.back().get();
        };
    }

    ~RestoredWindow()
    {
        tabs.clear();
    }

    RestoredWindow( const RestoredWindow& ) = delete;
    RestoredWindow& operator=( const RestoredWindow& ) = delete;

private:
    static std::vector<SessionInfo::OpenFile>
    toOpenFiles( const std::vector<std::pair<QString, QString>>& openFiles )
    {
        std::vector<SessionInfo::OpenFile> saved;
        for ( const auto& [ fileName, viewContext ] : openFiles ) {
            saved.emplace_back( fileName, viewContext );
        }
        return saved;
    }
};

} // namespace

SCENARIO( "A restored tab whose Log File loads after the current one shows what was saved for it",
          "[ui][session]" )
{
    const auto windowId = QStringLiteral( "crawlerwidget_test_window_300" );
    QTemporaryFile marked{ "crawler_test_marked_XXXXXX" };
    QTemporaryFile current{ "crawler_test_current_XXXXXX" };
    REQUIRE( generateDataFiles( marked ) );
    REQUIRE( generateDataFiles( current ) );

    // What was saved for the Log File in an earlier run: two Marks and a Search
    // that matches case.
    const auto savedContext = [ & ] {
        Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
        CrawlerWidgetVisitor earlier;
        earlier.crawler.reset(
            static_cast<CrawlerWidget*>( session.open( marked.fileName(), buildCrawlerWidget ) ) );
        REQUIRE( waitUiState( [ & ] { return earlier.isLoadingFinished(); } ) );
        earlier.markLogLine( 3_lnum );
        earlier.markLogLine( 7_lnum );
        earlier.enableCaseSensitiveSearch();
        REQUIRE( earlier.isMarked( 3_lnum ) );
        return earlier.crawler->context()->toString();
    }();

    // The tab of the marked Log File, not the current one.
    const auto activate = []( RestoredWindow& restored ) {
        CrawlerWidgetVisitor tab;
        tab.crawler = std::move( restored.tabs.front() );
        restored.window->startLoading( tab.crawler.get() );
        return tab;
    };

    GIVEN( "a Session restored with that Log File in a tab that is not the current one" )
    {
        RestoredWindow restored{
            windowId, { { marked.fileName(), savedContext }, { current.fileName(), {} } }
        };

        WHEN( "its tab is activated" )
        {
            auto tab = activate( restored );
            REQUIRE( waitUiState( [ & ] {
                return tab.isLoadingFinished() && tab.getLogNbLines().get() == SL_NB_LINES;
            } ) );

            THEN( "it shows the Log File with its Marks and its Search settings" )
            {
                REQUIRE( tab.isMarked( 3_lnum ) );
                REQUIRE( tab.isMarked( 7_lnum ) );
                REQUIRE_FALSE( tab.isMarked( 5_lnum ) );
                REQUIRE( tab.matchCaseChecked() );
            }

            THEN( "a Search runs over the whole Log File" )
            {
                tab.render();
                tab.clearSearchPattern();
                tab.setSearchPattern( "this is line" );
                tab.runSearch();
                REQUIRE( waitUiState(
                    [ & ] { return tab.getLogFilteredNbLines().get() == SL_NB_LINES; } ) );
            }
        }

        WHEN( "the Session is saved and restored again before that Log File has loaded" )
        {
            const auto savedAgain = restored.tabs.front()->context()->toString();
            restored.tabs.clear();
            RestoredWindow restoredAgain{
                windowId, { { marked.fileName(), savedAgain }, { current.fileName(), {} } }
            };
            auto tab = activate( restoredAgain );
            REQUIRE( waitUiState( [ & ] {
                return tab.isLoadingFinished() && tab.getLogNbLines().get() == SL_NB_LINES;
            } ) );

            THEN( "its Marks were kept" )
            {
                REQUIRE( tab.isMarked( 3_lnum ) );
                REQUIRE( tab.isMarked( 7_lnum ) );
                REQUIRE( tab.matchCaseChecked() );
            }
        }

        WHEN( "it is reloaded before its Log File has been attached" )
        {
            // The user interface does not reach this today -- activating a
            // tab starts its load first -- but reloading such a tab loads it
            // instead of reaching for log data that is not there (#332).
            CrawlerWidgetVisitor tab;
            tab.crawler = std::move( restored.tabs.front() );
            tab.crawler->reload();
            REQUIRE( waitUiState( [ & ] {
                return tab.isLoadingFinished() && tab.getLogNbLines().get() == SL_NB_LINES;
            } ) );

            THEN( "its Log File loads with what was saved for it, dropping nothing" )
            {
                REQUIRE( tab.isMarked( 3_lnum ) );
                REQUIRE( tab.isMarked( 7_lnum ) );
                REQUIRE( tab.matchCaseChecked() );
            }
        }
    }
}

SCENARIO( "A restored tab runs every Kept Search again once its Log File has loaded",
          "[ui][session][keptsearches]" )
{
    const auto windowId = QStringLiteral( "crawlerwidget_test_window_704" );
    QTemporaryFile searched{ "crawler_test_kept_XXXXXX" };
    QTemporaryFile current{ "crawler_test_current_XXXXXX" };
    REQUIRE( generateDataFiles( searched ) );
    REQUIRE( generateDataFiles( current ) );

    // Three Searches of ten Matches each, the second one current, and two
    // Marks.
    ViewState saved;
    saved.sizes = { 400, 100 };
    saved.marks = { 3, 7 };
    saved.searches = { KeptSearchState{ .pattern = "line 00001", .useRegexp = true },
                       KeptSearchState{ .pattern = "LINE 00002", .ignoreCase = true },
                       KeptSearchState{ .pattern = "line 00004" } };
    saved.currentSearch = 1;

    // Restored in a tab that is not the current one: its Log File loads only
    // once it is activated.
    RestoredWindow restored{
        windowId, { { searched.fileName(), encodeViewState( saved ) }, { current.fileName(), {} } }
    };
    CrawlerWidgetVisitor tab;
    tab.crawler = std::move( restored.tabs.front() );
    bool finished = false;
    QObject::connect( tab.crawler.get(), &CrawlerWidget::restoredSearchesFinished,
                      [ &finished ] { finished = true; } );

    THEN( "while the Log File has not loaded, every Search has its tab, the second one current" )
    {
        REQUIRE( tab.filteredViewTabCount() == 3 );
        REQUIRE( tab.currentFilteredViewTab() == 1 );
        REQUIRE( tab.searchText() == "LINE 00002" );
        REQUIRE_FALSE( tab.matchCaseChecked() );
        REQUIRE_FALSE( tab.useRegexpChecked() );
    }

    WHEN( "the Session is saved again before the Log File has loaded" )
    {
        const auto savedAgain
            = decodeViewState( tab.crawler->context()->toString(), QuickFindPolicy{} );

        THEN( "it keeps the same Searches, the same one current" )
        {
            REQUIRE( savedAgain.searches == saved.searches );
            REQUIRE( savedAgain.currentSearch == 1 );
        }
    }

    WHEN( "the Log File has loaded" )
    {
        restored.window->startLoading( tab.crawler.get() );
        REQUIRE( waitUiState( [ & ] {
            return tab.isLoadingFinished() && tab.getLogNbLines().get() == SL_NB_LINES;
        } ) );
        REQUIRE( waitUiState( [ & ] { return finished; } ) );

        THEN( "the second Search is current, shows its Matches and carries the Marks" )
        {
            REQUIRE( tab.currentFilteredViewTab() == 1 );
            REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
            REQUIRE( tab.isMarked( 3_lnum ) );
            REQUIRE( tab.isMarked( 7_lnum ) );
            REQUIRE( tab.getLogFilteredNbLines() == 12_lcount );
        }

        THEN( "the other two show their Matches in their own Filtered Views" )
        {
            tab.makeFilteredViewTabCurrent( 0 );
            REQUIRE( tab.openLogFile().searchState().phase == SearchSession::Phase::Complete );
            REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
            tab.makeFilteredViewTabCurrent( 2 );
            REQUIRE( tab.openLogFile().searchState().phase == SearchSession::Phase::Complete );
            REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
        }

        THEN( "a save keeps the same Searches, the same one current" )
        {
            const auto savedAgain
                = decodeViewState( tab.crawler->context()->toString(), QuickFindPolicy{} );
            REQUIRE( savedAgain.searches == saved.searches );
            REQUIRE( savedAgain.currentSearch == 1 );
        }
    }
}

namespace {

// What a restored window's tabs did, in the order they did it: a first load
// finished, the current Search started, or every restored Search finished.
// With each step, which tabs still held their Searches then: a held Search,
// current or kept, has not started (#779). The order of the steps is exact:
// a first load's end and a Search's start are told from the main thread, as
// they happen, never queued behind another step.
struct RestoreSteps {
    enum class Step { Loaded, SearchStarted, SearchesFinished };
    std::vector<CrawlerWidgetVisitor> tabs;
    std::vector<std::pair<Step, int>> steps;
    std::vector<std::vector<bool>> holding;
    // What the user does at a step, right as it is recorded (#781).
    std::function<void( Step, int )> onStep;

    // Takes over these tabs of a restored window, and lets them go before it
    // goes: declared after it.
    explicit RestoreSteps( std::vector<std::unique_ptr<CrawlerWidget>>& restoredTabs )
        : tabs( restoredTabs.size() )
    {
        for ( auto tab = 0; tab < logsquirl::isize( tabs ); ++tab ) {
            const auto index = static_cast<size_t>( tab );
            auto& visitor = tabs[ index ];
            visitor.crawler = std::move( restoredTabs[ index ] );
            QObject::connect( &visitor.openLogFile(), &OpenLogFile::loadingFinished,
                              [ this, tab ] { once( Step::Loaded, tab ); } );
            QObject::connect( &visitor.openLogFile(), &OpenLogFile::searchUpdated,
                              [ this, tab ]( const SearchSessionState& state ) {
                                  if ( state.phase != SearchSession::Phase::Idle ) {
                                      once( Step::SearchStarted, tab );
                                  }
                              } );
            QObject::connect( visitor.crawler.get(), &CrawlerWidget::restoredSearchesFinished,
                              [ this, tab ] { once( Step::SearchesFinished, tab ); } );
        }
    }

    // Where step was taken for tab, or -1.
    int at( Step step, int tab ) const
    {
        const auto found = std::ranges::find( steps, std::pair{ step, tab } );
        return found == steps.end() ? -1 : static_cast<int>( found - steps.begin() );
    }

    // Whether tab still held its Searches when step was taken for tab `taken`.
    bool heldAt( Step step, int taken, int tab ) const
    {
        const auto index = at( step, taken );
        REQUIRE( index >= 0 );
        return holding[ static_cast<size_t>( index ) ][ static_cast<size_t>( tab ) ];
    }

    int count( Step step ) const
    {
        return static_cast<int>(
            std::ranges::count_if( steps, [ step ]( const auto& s ) { return s.first == step; } ) );
    }

    // Closes this tab in the window: its Log File and views are gone.
    void close( WindowSession& window, int tab )
    {
        auto& crawler = tabs[ static_cast<size_t>( tab ) ].crawler;
        window.close( crawler.get() );
        crawler.reset();
    }

private:
    void once( Step step, int tab )
    {
        if ( at( step, tab ) < 0 ) {
            steps.emplace_back( step, tab );
            auto& held = holding.emplace_back();
            for ( auto& visitor : tabs ) {
                // A closed tab holds nothing.
                held.push_back( visitor.crawler && visitor.openLogFile().holdsSearches() );
            }
            if ( onStep ) {
                onStep( step, tab );
            }
        }
    }
};

} // namespace

SCENARIO( "A restore runs its Kept Searches once every queued first load has finished, the tab "
          "in front's first",
          "[ui][session][keptsearches]" )
{
    using Step = RestoreSteps::Step;
    const auto windowId = QStringLiteral( "crawlerwidget_test_window_780" );
    QTemporaryFile first{ "crawler_test_first_XXXXXX" };
    QTemporaryFile second{ "crawler_test_second_XXXXXX" };
    QTemporaryFile front{ "crawler_test_front_XXXXXX" };
    REQUIRE( generateDataFiles( first ) );
    REQUIRE( generateDataFiles( second ) );
    REQUIRE( generateDataFiles( front ) );

    // Three Searches of ten Matches each, the second one current.
    ViewState saved;
    saved.searches
        = { KeptSearchState{ .pattern = "line 00001" }, KeptSearchState{ .pattern = "line 00002" },
            KeptSearchState{ .pattern = "line 00004" } };
    saved.currentSearch = 1;
    const auto context = encodeViewState( saved );

    GIVEN( "three tabs with Kept Searches, the last one in front" )
    {
        RestoredWindow restored{ windowId,
                                 { { first.fileName(), context },
                                   { second.fileName(), context },
                                   { front.fileName(), context } } };
        RestoreSteps steps{ restored.tabs };
        REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );

        THEN( "the Log Files load as before: the tab in front first, then the others in order" )
        {
            REQUIRE( steps.at( Step::Loaded, 2 ) >= 0 );
            REQUIRE( steps.at( Step::Loaded, 2 ) < steps.at( Step::Loaded, 0 ) );
            REQUIRE( steps.at( Step::Loaded, 0 ) < steps.at( Step::Loaded, 1 ) );
        }

        THEN( "no Search starts before the last first load has finished" )
        {
            for ( auto tab = 0; tab < 3; ++tab ) {
                REQUIRE( steps.heldAt( Step::Loaded, 1, tab ) );
                REQUIRE( steps.at( Step::SearchStarted, tab ) > steps.at( Step::Loaded, 1 ) );
            }
        }

        THEN( "the tab in front's Searches run first, then each tab's once the one before has "
              "finished, in the order their Log Files loaded" )
        {
            REQUIRE( steps.at( Step::SearchStarted, 2 ) >= 0 );
            REQUIRE( steps.at( Step::SearchStarted, 2 ) < steps.at( Step::SearchesFinished, 2 ) );
            REQUIRE( steps.at( Step::SearchesFinished, 2 ) < steps.at( Step::SearchStarted, 0 ) );
            REQUIRE( steps.at( Step::SearchesFinished, 0 ) < steps.at( Step::SearchStarted, 1 ) );
            // The kept ones too: those of the tabs behind are held still.
            REQUIRE( steps.heldAt( Step::SearchStarted, 2, 0 ) );
            REQUIRE( steps.heldAt( Step::SearchStarted, 2, 1 ) );
            REQUIRE( steps.heldAt( Step::SearchStarted, 0, 1 ) );
            REQUIRE( steps.heldAt( Step::SearchesFinished, 0, 1 ) );
        }

        THEN( "every tab's Searches found their Matches" )
        {
            for ( auto& tab : steps.tabs ) {
                REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
            }
        }
    }

    GIVEN( "three tabs with Kept Searches, the first one's Log File gone" )
    {
        const auto gone = first.fileName();
        first.remove();
        RestoredWindow restored{
            windowId,
            { { gone, context }, { second.fileName(), context }, { front.fileName(), context } }
        };
        RestoreSteps steps{ restored.tabs };

        THEN( "every tab tells its Searches finished, and the tab after the gone one runs its "
              "own" )
        {
            REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );
            REQUIRE( steps.at( Step::SearchesFinished, 2 ) >= 0 );
            REQUIRE( steps.at( Step::SearchStarted, 1 ) > steps.at( Step::SearchesFinished, 2 ) );
            REQUIRE( steps.tabs[ 1 ].openLogFile().matchCount() == 10_lcount );
        }
    }
}

namespace {

// The shortcuts each widget under crawler holds, by widget, counting those
// deleted later still: a shortcut registered a second time leaves its first
// one behind until the event loop deletes it.
std::map<const QObject*, int> shortcutsByWidget( const QObject& crawler )
{
    std::map<const QObject*, int> counts;
    for ( const auto* shortcut : crawler.findChildren<QShortcut*>() ) {
        ++counts[ shortcut->parent() ];
    }
    return counts;
}

// How many shortcuts each widget under crawler leaves to be deleted later:
// a key two actions share leaves one per view by design, the last registered
// wins; registering a widget's shortcuts again leaves every one of them.
std::map<const QObject*, int> staleShortcutsByWidget( const QObject& crawler )
{
    auto stale = shortcutsByWidget( crawler );
    QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
    for ( const auto& [ widget, live ] : shortcutsByWidget( crawler ) ) {
        stale[ widget ] -= live;
    }
    return stale;
}

} // namespace

// A tab with Kept Searches registers each Filtered View's shortcuts once,
// its own once: nothing is deleted and registered again while the Log Files
// of a restore index (#786).
SCENARIO( "A tab's shortcuts are registered once, and each kept Search's Filtered View brings its "
          "own",
          "[ui][session][keptsearches][shortcuts]" )
{
    const auto windowId = QStringLiteral( "crawlerwidget_test_window_786" );
    QTemporaryFile file{ "crawler_test_file_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );

    ViewState saved;
    saved.searches
        = { KeptSearchState{ .pattern = "line 00001" }, KeptSearchState{ .pattern = "line 00002" },
            KeptSearchState{ .pattern = "line 00004" } };
    saved.currentSearch = 1;

    // What a tab without Kept Searches leaves to be deleted later: its own,
    // its main view's and its one Filtered View's shared keys.
    RestoredWindow plain{ windowId + "_plain", { { file.fileName(), QString{} } } };
    CrawlerWidgetVisitor plainTab;
    plainTab.crawler = std::move( plain.tabs.front() );
    const auto plainStale = staleShortcutsByWidget( *plainTab.crawler );
    const auto ownStale = plainStale.at( plainTab.crawler.get() );
    const auto mainViewStale = plainStale.at( plainTab.textView() );
    const auto filteredViewStale = plainStale.at( plainTab.filteredViewTab( 0 ) );
    const auto filteredViewLive
        = shortcutsByWidget( *plainTab.crawler ).at( plainTab.filteredViewTab( 0 ) );
    REQUIRE( filteredViewLive > 0 );

    GIVEN( "a tab restored with three Kept Searches" )
    {
        RestoredWindow restored{ windowId, { { file.fileName(), encodeViewState( saved ) } } };
        CrawlerWidgetVisitor tab;
        tab.crawler = std::move( restored.tabs.front() );
        REQUIRE( tab.filteredViewTabCount() == 3 );
        const auto stale = staleShortcutsByWidget( *tab.crawler );

        THEN( "neither its own shortcuts nor a view's were registered twice" )
        {
            REQUIRE( stale.at( tab.crawler.get() ) == ownStale );
            REQUIRE( stale.at( tab.textView() ) == mainViewStale );
            for ( auto index = 0; index < 3; ++index ) {
                REQUIRE( stale.at( tab.filteredViewTab( index ) ) == filteredViewStale );
            }
        }

        THEN( "every Filtered View has its shortcuts" )
        {
            const auto live = shortcutsByWidget( *tab.crawler );
            for ( auto index = 0; index < 3; ++index ) {
                REQUIRE( live.at( tab.filteredViewTab( index ) ) == filteredViewLive );
            }
        }

        WHEN( "the user keeps the results and starts another Search" )
        {
            restored.window->activate( tab.crawler.get() );
            REQUIRE( waitUiState( [ & ] { return tab.isLoadingFinished(); } ) );
            tab.keepSearchResults();
            tab.clearSearchPattern();
            tab.setSearchPattern( "line 00003" );
            tab.runSearch();
            REQUIRE( tab.filteredViewTabCount() == 4 );

            THEN( "the new Filtered View brings its shortcuts, and no other is registered again" )
            {
                const auto live = shortcutsByWidget( *tab.crawler );
                REQUIRE( live.at( tab.filteredViewTab( 3 ) ) == filteredViewLive );
                const auto again = staleShortcutsByWidget( *tab.crawler );
                REQUIRE( again.at( tab.crawler.get() ) == 0 );
                REQUIRE( again.at( tab.textView() ) == 0 );
                REQUIRE( again.at( tab.filteredViewTab( 0 ) ) == 0 );
            }
        }
    }
}

SCENARIO( "What the user does during a restore runs ahead of the Kept Searches it holds",
          "[ui][session][keptsearches]" )
{
    using Step = RestoreSteps::Step;
    const auto windowId = QStringLiteral( "crawlerwidget_test_window_781" );
    QTemporaryFile first{ "crawler_test_first_XXXXXX" };
    QTemporaryFile second{ "crawler_test_second_XXXXXX" };
    QTemporaryFile front{ "crawler_test_front_XXXXXX" };
    REQUIRE( generateDataFiles( first ) );
    REQUIRE( generateDataFiles( second ) );
    REQUIRE( generateDataFiles( front ) );

    // Three Searches of ten Matches each, the second one current.
    ViewState saved;
    saved.searches
        = { KeptSearchState{ .pattern = "line 00001" }, KeptSearchState{ .pattern = "line 00002" },
            KeptSearchState{ .pattern = "line 00004" } };
    saved.currentSearch = 1;
    const auto context = encodeViewState( saved );

    GIVEN( "three tabs with Kept Searches, the last one in front" )
    {
        RestoredWindow restored{ windowId,
                                 { { first.fileName(), context },
                                   { second.fileName(), context },
                                   { front.fileName(), context } } };
        RestoreSteps steps{ restored.tabs };

        WHEN( "the user activates the first tab, still queued, as the restore starts" )
        {
            restored.window->activate( steps.tabs[ 0 ].crawler.get() );
            REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );

            THEN( "it loads at once, and its Searches run as it has loaded, before the queued "
                  "tab has" )
            {
                REQUIRE( steps.at( Step::Loaded, 0 ) >= 0 );
                REQUIRE( steps.at( Step::Loaded, 0 ) < steps.at( Step::Loaded, 1 ) );
                REQUIRE( steps.at( Step::SearchStarted, 0 ) >= 0 );
                REQUIRE( steps.at( Step::SearchStarted, 0 ) < steps.at( Step::Loaded, 1 ) );
                REQUIRE( steps.heldAt( Step::SearchStarted, 0, 1 ) );
                REQUIRE( steps.heldAt( Step::SearchStarted, 0, 2 ) );
            }

            THEN( "the tab in front's Searches follow once every tab has loaded, then the other's" )
            {
                REQUIRE( steps.at( Step::SearchStarted, 2 ) > steps.at( Step::Loaded, 1 ) );
                REQUIRE( steps.at( Step::SearchStarted, 2 )
                         > steps.at( Step::SearchesFinished, 0 ) );
                REQUIRE( steps.at( Step::SearchStarted, 1 )
                         > steps.at( Step::SearchesFinished, 2 ) );
                for ( auto& tab : steps.tabs ) {
                    REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
                }
            }
        }

        WHEN( "the user activates the second tab, loaded and waiting, while the tab in front's "
              "Searches run" )
        {
            steps.onStep = [ & ]( Step step, int tab ) {
                if ( step == Step::SearchStarted && tab == 2 ) {
                    restored.window->activate( steps.tabs[ 1 ].crawler.get() );
                }
            };
            REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );

            THEN( "its Searches run at once, beside the tab in front's, and the first tab's "
                  "wait for both" )
            {
                REQUIRE( steps.at( Step::SearchStarted, 1 ) >= 0 );
                REQUIRE( steps.at( Step::SearchStarted, 1 )
                         < steps.at( Step::SearchesFinished, 2 ) );
                REQUIRE( steps.heldAt( Step::SearchStarted, 1, 0 ) );
                REQUIRE( steps.at( Step::SearchStarted, 0 )
                         > steps.at( Step::SearchesFinished, 1 ) );
                REQUIRE( steps.at( Step::SearchStarted, 0 )
                         > steps.at( Step::SearchesFinished, 2 ) );
                for ( auto& tab : steps.tabs ) {
                    REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
                }
            }
        }

        WHEN( "the user starts a Search in the first tab, waiting, while the tab in front's "
              "Searches run" )
        {
            steps.onStep = [ & ]( Step step, int tab ) {
                if ( step == Step::SearchStarted && tab == 2 ) {
                    auto& waiting = steps.tabs[ 0 ];
                    waiting.clearSearchPattern();
                    waiting.setSearchPattern( "line 000" );
                    waiting.clickSearch();
                }
            };
            REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );

            THEN( "it runs at once, and the tab's Kept Searches wait their turn" )
            {
                REQUIRE( steps.at( Step::SearchStarted, 0 ) >= 0 );
                REQUIRE( steps.at( Step::SearchStarted, 0 )
                         < steps.at( Step::SearchesFinished, 2 ) );
                // The kept ones are held still as the user's runs.
                REQUIRE( steps.heldAt( Step::SearchStarted, 0, 0 ) );
                REQUIRE( steps.at( Step::SearchesFinished, 0 )
                         > steps.at( Step::SearchesFinished, 2 ) );
                REQUIRE( steps.at( Step::SearchStarted, 1 )
                         > steps.at( Step::SearchesFinished, 0 ) );
                // All hundred Log Lines, as the user asked.
                REQUIRE( steps.tabs[ 0 ].openLogFile().matchCount() == 100_lcount );
            }
        }

        WHEN( "the user closes the first tab, waiting, while the tab in front's Searches run" )
        {
            steps.onStep = [ & ]( Step step, int tab ) {
                if ( step == Step::SearchStarted && tab == 2 ) {
                    steps.close( *restored.window, 0 );
                }
            };
            REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 2; } ) );

            THEN( "nothing runs for it, and the second tab's Searches follow the tab in front's" )
            {
                REQUIRE( steps.at( Step::SearchStarted, 0 ) < 0 );
                REQUIRE( steps.at( Step::SearchStarted, 1 )
                         > steps.at( Step::SearchesFinished, 2 ) );
                REQUIRE( steps.at( Step::SearchesFinished, 1 ) >= 0 );
                REQUIRE( steps.tabs[ 1 ].openLogFile().matchCount() == 10_lcount );
            }
        }
    }
}

SCENARIO(
    "Every way a set of tabs is restored holds its Kept Searches as the restore at start does",
    "[ui][session][keptsearches]" )
{
    using Step = RestoreSteps::Step;
    const auto windowId = QStringLiteral( "crawlerwidget_test_window_782" );
    QTemporaryFile first{ "crawler_test_first_XXXXXX" };
    QTemporaryFile second{ "crawler_test_second_XXXXXX" };
    QTemporaryFile front{ "crawler_test_front_XXXXXX" };
    QTemporaryFile alone{ "crawler_test_alone_XXXXXX" };
    REQUIRE( generateDataFiles( first ) );
    REQUIRE( generateDataFiles( second ) );
    REQUIRE( generateDataFiles( front ) );
    REQUIRE( generateDataFiles( alone ) );

    // Three Searches of ten Matches each, the second one current.
    ViewState saved;
    saved.searches
        = { KeptSearchState{ .pattern = "line 00001" }, KeptSearchState{ .pattern = "line 00002" },
            KeptSearchState{ .pattern = "line 00004" } };
    saved.currentSearch = 1;
    const auto context = encodeViewState( saved );

    GIVEN( "a Session File with three tabs and Kept Searches, opened into a new window beside a "
           "loaded one" )
    {
        RestoredWindow restored{ windowId, { { alone.fileName(), QString{} } } };
        CrawlerWidgetVisitor loaded;
        loaded.crawler = std::move( restored.tabs.front() );
        restored.tabs.clear();
        REQUIRE( waitUiState( [ & ] { return loaded.isLoadingFinished(); } ) );

        // What opening a Session File does in a new window (#576): the
        // snapshot read from it, restored by the window it opens.
        WindowSnapshot snapshot;
        snapshot.files = { { first.fileName(), context },
                           { second.fileName(), context },
                           { front.fileName(), context } };
        snapshot.currentFile = 2;
        WindowSession other{ restored.appSession, windowId + "_other", 1 };
        int currentFileIndex = -1;
        other.restore( snapshot, restored.factory(), &currentFileIndex );
        REQUIRE( restored.tabs.size() == 3 );
        RestoreSteps steps{ restored.tabs };
        REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );

        THEN( "its Log Files load as the restore at start loads them, the tab in front first" )
        {
            REQUIRE( steps.at( Step::Loaded, 2 ) >= 0 );
            REQUIRE( steps.at( Step::Loaded, 2 ) < steps.at( Step::Loaded, 0 ) );
            REQUIRE( steps.at( Step::Loaded, 0 ) < steps.at( Step::Loaded, 1 ) );
        }

        THEN( "no Search starts before the last of its first loads has finished, and the tab in "
              "front's run first, then each tab's in turn" )
        {
            for ( auto tab = 0; tab < 3; ++tab ) {
                REQUIRE( steps.heldAt( Step::Loaded, 1, tab ) );
            }
            REQUIRE( steps.at( Step::SearchStarted, 2 ) > steps.at( Step::Loaded, 1 ) );
            REQUIRE( steps.at( Step::SearchesFinished, 2 ) < steps.at( Step::SearchStarted, 0 ) );
            REQUIRE( steps.at( Step::SearchesFinished, 0 ) < steps.at( Step::SearchStarted, 1 ) );
            for ( auto& tab : steps.tabs ) {
                REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
            }
        }
    }

    GIVEN( "a Session whose archive tab, carrying Kept Searches, is decompressed after the "
           "restore, behind the tab in front" )
    {
        const auto member = ArchiveMember{ "/logs/app.log.gz", { QString{} } };
        RestoredWindow restored{ windowId,
                                 { { first.fileName(), context },
                                   { "/tmp/app.log.gz.AbCdEf", context, member },
                                   { front.fileName(), context } },
                                 2,
                                 true };
        REQUIRE( restored.tabs.size() == 2 );
        REQUIRE( restored.deferred.size() == 1 );
        // Decompressed while the tab in front still is: it goes behind.
        const auto opened = restored.openDeferred( restored.deferred.front().id, second.fileName(),
                                                   restored.tabs[ 1 ].get() );
        REQUIRE( opened.view != nullptr );
        REQUIRE_FALSE( opened.inFront );
        // Tabs as they were built: first, front, then the one decompressed.
        RestoreSteps steps{ restored.tabs };
        REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );

        THEN( "it loads after the tabs restored before it, and every Search waits for it" )
        {
            REQUIRE( steps.at( Step::Loaded, 1 ) < steps.at( Step::Loaded, 0 ) );
            REQUIRE( steps.at( Step::Loaded, 0 ) < steps.at( Step::Loaded, 2 ) );
            for ( auto tab = 0; tab < 3; ++tab ) {
                REQUIRE( steps.heldAt( Step::Loaded, 2, tab ) );
            }
        }

        THEN( "its Searches run last, after the tab in front's and the first tab's" )
        {
            REQUIRE( steps.at( Step::SearchStarted, 1 ) > steps.at( Step::Loaded, 2 ) );
            REQUIRE( steps.at( Step::SearchesFinished, 1 ) < steps.at( Step::SearchStarted, 0 ) );
            REQUIRE( steps.at( Step::SearchesFinished, 0 ) < steps.at( Step::SearchStarted, 2 ) );
            for ( auto& tab : steps.tabs ) {
                REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
            }
        }
    }

    GIVEN( "a Session whose archive tab, carrying Kept Searches, was the tab in front and is "
           "decompressed after the restore" )
    {
        const auto member = ArchiveMember{ "/logs/app.log.gz", { QString{} } };
        RestoredWindow restored{ windowId,
                                 { { first.fileName(), context },
                                   { "/tmp/app.log.gz.AbCdEf", context, member },
                                   { second.fileName(), context } },
                                 1,
                                 true };
        REQUIRE( restored.tabs.size() == 2 );
        REQUIRE( restored.deferred.size() == 1 );
        // The restore put the tab before it in front; decompressed while
        // that one still is, it takes the front.
        const auto opened = restored.openDeferred( restored.deferred.front().id, front.fileName(),
                                                   restored.tabs[ 0 ].get() );
        REQUIRE( opened.view != nullptr );
        REQUIRE( opened.inFront );
        // Tabs as they were built: first, second, then the one in front.
        RestoreSteps steps{ restored.tabs };
        REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 3; } ) );

        THEN( "its Searches run first, once every tab has loaded, then the others' in order" )
        {
            for ( auto tab = 0; tab < 3; ++tab ) {
                REQUIRE( steps.heldAt( Step::Loaded, 1, tab ) );
                REQUIRE( steps.at( Step::SearchStarted, tab ) > steps.at( Step::Loaded, 1 ) );
            }
            REQUIRE( steps.at( Step::SearchesFinished, 2 ) < steps.at( Step::SearchStarted, 0 ) );
            REQUIRE( steps.at( Step::SearchesFinished, 0 ) < steps.at( Step::SearchStarted, 1 ) );
            for ( auto& tab : steps.tabs ) {
                REQUIRE( tab.openLogFile().matchCount() == 10_lcount );
            }
        }
    }

    GIVEN( "a Log File with Kept Searches opened by hand while a restore still loads its tabs" )
    {
        RestoredWindow restored{ windowId,
                                 { { first.fileName(), context },
                                   { second.fileName(), context },
                                   { front.fileName(), context } } };
        // Its Kept Searches: the view context stored for it, from another window.
        const StoredSessionWindow aloneContextStored{ windowId + "_alone",
                                                      { { alone.fileName(), context } } };
        restored.open( alone.fileName() );
        REQUIRE( restored.tabs.size() == 4 );
        RestoreSteps steps{ restored.tabs };
        REQUIRE( waitUiState( [ & ] { return steps.count( Step::SearchesFinished ) == 4; } ) );

        THEN( "its Searches run right after its first load, while the restore's wait" )
        {
            REQUIRE( steps.at( Step::SearchStarted, 3 ) >= 0 );
            REQUIRE( steps.at( Step::SearchStarted, 3 ) < steps.at( Step::Loaded, 1 ) );
            REQUIRE_FALSE( steps.heldAt( Step::SearchStarted, 3, 3 ) );
            for ( auto tab = 0; tab < 3; ++tab ) {
                REQUIRE( steps.heldAt( Step::SearchStarted, 3, tab ) );
            }
            REQUIRE( steps.tabs[ 3 ].openLogFile().matchCount() == 10_lcount );
        }
    }
}

namespace {

// Log Lines holding a word with quotes in it: 5 read alpha say "hi", 5 read
// beta say "hi", and 10 read alpha say hi, without the quotes.
bool generateQuotedWordFile( QTemporaryFile& file )
{
    if ( !file.open() ) {
        return false;
    }
    const auto writeLines = [ & ]( const char* line, int count ) {
        for ( int i = 0; i < count; ++i ) {
            file.write( line );
            file.write( "\n" );
        }
    };
    writeLines( R"(alpha say "hi")", 5 );
    writeLines( R"(beta say "hi")", 5 );
    writeLines( "alpha say hi", 10 );
    file.flush();
    return true;
}

} // namespace

// In the boolean combination mode every sub-pattern is enclosed in quotes and
// a quote inside it is written \" (#398).
SCENARIO( "A word with quotes added to a Search keeps its pattern valid", "[ui][search]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateQuotedWordFile( file ) );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.isLoadingFinished() && crawlerVisitor.getLogNbLines().get() == 20;
    } ) );
    crawlerVisitor.showSized();

    const QString quotedWord = R"(say "hi")";
    auto* view = crawlerVisitor.textView();

    // Runs the Search on the Search line and tells whether it ran without an
    // error in its pattern.
    const auto searchRuns = [ & ] {
        crawlerVisitor.runSearch();
        QCoreApplication::processEvents();
        UNSCOPED_INFO( "pattern: " << crawlerVisitor.searchText().toStdString() << ", search info: "
                                   << crawlerVisitor.searchInfoText().toStdString() );
        return !crawlerVisitor.searchInfoText().startsWith( "Error" );
    };

    // Read as a regexp, the word is escaped and its quotes with it; read as a
    // fixed string, it is not.
    for ( const auto useRegexp : { false, true } ) {
        if ( useRegexp ) {
            crawlerVisitor.enableRegexpSearch();
        }
        else {
            crawlerVisitor.disableRegexpSearch();
        }
        const std::string reading = useRegexp ? " read as a regexp" : " read as a fixed string";

        GIVEN( "a Search in the boolean combination mode," << reading )
        {
            crawlerVisitor.enableBooleanCombinationMode();

            WHEN( "the word is added to a Search for nothing" )
            {
                crawlerVisitor.setSearchPattern( R"("nothing")" );
                Q_EMIT view->addToSearch( quotedWord );

                THEN( "the Search runs and matches the Log Lines with the word and its quotes" )
                {
                    REQUIRE( searchRuns() );
                    REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 10 );
                }
            }

            WHEN( "the word is excluded from a Search for alpha" )
            {
                crawlerVisitor.setSearchPattern( R"("alpha")" );
                Q_EMIT view->excludeFromSearch( quotedWord );

                THEN( "the Search runs and matches the alpha Log Lines without the quotes" )
                {
                    REQUIRE( searchRuns() );
                    REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 10 );
                }
            }

            WHEN( "the Search is replaced with the word" )
            {
                crawlerVisitor.setSearchPattern( R"("alpha")" );
                Q_EMIT view->replaceSearch( quotedWord );

                THEN( "the Search runs and matches the Log Lines with the word and its quotes" )
                {
                    REQUIRE( searchRuns() );
                    REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 10 );
                }
            }

            WHEN( "Predefined Filters for the word and for beta are combined" )
            {
                crawlerVisitor.crawler->setSearchPatternFromPredefinedFilters(
                    { { "word", quotedWord, false }, { "beta", "beta", false } } );

                THEN( "the Search runs and matches the Log Lines with either" )
                {
                    REQUIRE( searchRuns() );
                    REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 10 );
                }
            }
        }

        GIVEN( "a Search for the word, not in the boolean combination mode," << reading )
        {
            crawlerVisitor.setSearchPattern( quotedWord );

            WHEN( "beta is excluded from it" )
            {
                Q_EMIT view->excludeFromSearch( "beta" );

                THEN( "the Search runs in the boolean combination mode and matches the alpha Log "
                      "Lines with the word and its quotes" )
                {
                    REQUIRE( crawlerVisitor.booleanCombiningChecked() );
                    REQUIRE( searchRuns() );
                    REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 5 );
                }
            }
        }
    }
}

// A fixed string has no alternatives: adding a word to a plain Search or
// combining Predefined Filters switches the logical combination on (#408).
SCENARIO( "Adding a word to a plain Search keeps both words searchable", "[ui][search]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateQuotedWordFile( file ) );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.isLoadingFinished() && crawlerVisitor.getLogNbLines().get() == 20;
    } ) );
    crawlerVisitor.showSized();
    crawlerVisitor.disableRegexpSearch();
    REQUIRE_FALSE( crawlerVisitor.booleanCombiningChecked() );

    const auto searchMatches = [ & ] {
        crawlerVisitor.runSearch();
        QCoreApplication::processEvents();
        UNSCOPED_INFO( "pattern: " << crawlerVisitor.searchText().toStdString() << ", search info: "
                                   << crawlerVisitor.searchInfoText().toStdString() );
        return crawlerVisitor.getLogFilteredNbLines().get();
    };

    WHEN( "a word is added to a plain Search for beta" )
    {
        crawlerVisitor.setSearchPattern( "beta" );
        Q_EMIT crawlerVisitor.textView()->addToSearch( "alpha say hi" );

        THEN( "the logical combination is on and the Search matches the Log Lines of either" )
        {
            REQUIRE( crawlerVisitor.booleanCombiningChecked() );
            REQUIRE( searchMatches() == 15 );
        }
    }

    WHEN( "Predefined Filters for both are combined" )
    {
        crawlerVisitor.crawler->setSearchPatternFromPredefinedFilters(
            { { "beta", "beta", false }, { "alpha", "alpha say hi", false } } );

        THEN( "the logical combination is on and the Search matches the Log Lines of either" )
        {
            REQUIRE( crawlerVisitor.booleanCombiningChecked() );
            REQUIRE( searchMatches() == 15 );
        }
    }
}

// The Search Line holds the pattern the Search runs with; the line starts
// with the latest Search of the history in it (#399).
SCENARIO( "A Search started without typing runs the pattern the Search line shows", "[ui][search]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();
    session.savedSearches().addRecent( "10" );

    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.isLoadingFinished()
               && crawlerVisitor.getLogNbLines().get() == SL_NB_LINES;
    } ) );

    GIVEN( "a Search history whose latest Search is 10" )
    {
        REQUIRE( crawlerVisitor.searchText() == "10" );

        WHEN( "the Search is started" )
        {
            crawlerVisitor.runSearch();

            THEN( "it runs for 10" )
            {
                REQUIRE( waitUiState(
                    [ & ]() { return crawlerVisitor.getLogFilteredNbLines().get() == 1; } ) );
            }
        }
    }

    session.savedSearches().clear();
}

namespace {
bool generateFilterFrequencyFile( QTemporaryFile& file )
{
    if ( !file.open() ) {
        return false;
    }
    const auto writeLines = [ & ]( const char* line, int count ) {
        for ( int i = 0; i < count; ++i ) {
            file.write( line );
            file.write( "\n" );
        }
    };
    writeLines( R"(alpha say "hi")", 3 );
    writeLines( "beta a or b", 4 );
    writeLines( "gamma x.y", 2 );
    writeLines( "delta xzy", 1 );
    writeLines( "epsilon say hi", 2 );
    file.flush();
    return true;
}
} // namespace

// Filter frequency charts each sub-pattern of a logical Search on its own,
// read as the Search reads it (#410).
SCENARIO( "Filter frequency counts the patterns the Search matches", "[ui][search][chart]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateFilterFrequencyFile( file ) );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.isLoadingFinished() && crawlerVisitor.getLogNbLines().get() == 12;
    } ) );
    crawlerVisitor.showSized();

    // Shows the filter frequency and waits for the chart to count as expected.
    const auto chartCounts = [ & ]( const QList<qsizetype>& expected ) {
        crawlerVisitor.showFilterFrequency();
        waitUiState( [ & ]() { return crawlerVisitor.chartPointsPerSeries() == expected; }, 10000 );
        UNSCOPED_INFO( "pattern: " << crawlerVisitor.searchText().toStdString() );
        return crawlerVisitor.chartPointsPerSeries();
    };

    GIVEN( "a logical Search for a quoted word, a phrase with or and a dotted word" )
    {
        crawlerVisitor.enableBooleanCombinationMode();
        crawlerVisitor.setSearchPattern( R"("say \"hi\"" or "a or b" or "x.y")" );

        WHEN( "its patterns are fixed strings" )
        {
            crawlerVisitor.disableRegexpSearch();

            THEN( "the chart counts the Log Lines with each, as written" )
            {
                REQUIRE( chartCounts( { 3, 4, 2 } ) == QList<qsizetype>{ 3, 4, 2 } );
            }
        }

        WHEN( "its patterns are regexps" )
        {
            crawlerVisitor.enableRegexpSearch();

            THEN( "the chart counts the Log Lines each matches" )
            {
                REQUIRE( chartCounts( { 3, 4, 3 } ) == QList<qsizetype>{ 3, 4, 3 } );
            }
        }
    }

    GIVEN( "a logical Search excluding a word" )
    {
        crawlerVisitor.enableBooleanCombinationMode();
        crawlerVisitor.disableRegexpSearch();
        crawlerVisitor.setSearchPattern( R"("say" and not("hi"))" );

        WHEN( "its filter frequency is shown" )
        {
            THEN( "the chart counts the Log Lines with each word, the excluded one too" )
            {
                REQUIRE( chartCounts( { 5, 5 } ) == QList<qsizetype>{ 5, 5 } );
            }
        }
    }

    GIVEN( "a Search for a dotted word, not logical" )
    {
        crawlerVisitor.setSearchPattern( "x.y" );

        WHEN( "it is a fixed string" )
        {
            crawlerVisitor.disableRegexpSearch();

            THEN( "the chart counts the Log Lines with it, as written" )
            {
                REQUIRE( chartCounts( { 2 } ) == QList<qsizetype>{ 2 } );
            }
        }

        WHEN( "it is a regexp" )
        {
            crawlerVisitor.enableRegexpSearch();

            THEN( "the chart counts the Log Lines it matches" )
            {
                REQUIRE( chartCounts( { 3 } ) == QList<qsizetype>{ 3 } );
            }
        }
    }

    GIVEN( "a regexp Search with alternatives, not logical" )
    {
        crawlerVisitor.enableRegexpSearch();
        crawlerVisitor.setSearchPattern( "x.y|beta" );

        WHEN( "its filter frequency is shown" )
        {
            THEN( "the chart counts the Log Lines each alternative matches" )
            {
                REQUIRE( chartCounts( { 3, 4 } ) == QList<qsizetype>{ 3, 4 } );
            }
        }
    }
}

namespace {
bool generateCaseAndGroupsFile( QTemporaryFile& file )
{
    if ( !file.open() ) {
        return false;
    }
    const auto writeLines = [ & ]( const char* line, int count ) {
        for ( int i = 0; i < count; ++i ) {
            file.write( line );
            file.write( "\n" );
        }
    };
    writeLines( "alpha error", 2 );
    writeLines( "beta Error", 1 );
    writeLines( "gamma ERROR", 1 );
    writeLines( "ac", 2 );
    writeLines( "bc", 3 );
    writeLines( "xoo", 1 );
    writeLines( "yoo", 2 );
    file.flush();
    return true;
}
} // namespace

// Filter frequency charts with the Search's Match case, and splits a regexp
// Search only into its top-level alternatives (#411).
SCENARIO( "Filter frequency follows the Search's Match case and regexp groups",
          "[ui][search][chart]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateCaseAndGroupsFile( file ) );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };
    session.savedSearches().clear();
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() {
        return crawlerVisitor.isLoadingFinished() && crawlerVisitor.getLogNbLines().get() == 12;
    } ) );
    crawlerVisitor.showSized();

    // Shows the filter frequency and waits for the chart to count as expected.
    const auto chartCounts = [ & ]( const QList<qsizetype>& expected ) {
        crawlerVisitor.showFilterFrequency();
        waitUiState( [ & ]() { return crawlerVisitor.chartPointsPerSeries() == expected; }, 10000 );
        UNSCOPED_INFO( "pattern: " << crawlerVisitor.searchText().toStdString() );
        return crawlerVisitor.chartPointsPerSeries();
    };

    GIVEN( "a Search for a word in lower case" )
    {
        crawlerVisitor.disableRegexpSearch();
        crawlerVisitor.setSearchPattern( "error" );

        WHEN( "Match case is off" )
        {
            crawlerVisitor.disableCaseSensitiveSearch();

            THEN( "the chart counts the Log Lines with the word in any case" )
            {
                REQUIRE( chartCounts( { 4 } ) == QList<qsizetype>{ 4 } );
            }
        }

        WHEN( "Match case is on" )
        {
            crawlerVisitor.enableCaseSensitiveSearch();

            THEN( "the chart counts the Log Lines with the word as written" )
            {
                REQUIRE( chartCounts( { 2 } ) == QList<qsizetype>{ 2 } );
            }
        }
    }

    GIVEN( "a logical Search for a word in lower case, Match case off" )
    {
        crawlerVisitor.enableBooleanCombinationMode();
        crawlerVisitor.disableRegexpSearch();
        crawlerVisitor.disableCaseSensitiveSearch();
        crawlerVisitor.setSearchPattern( R"("error" or "xoo")" );

        WHEN( "its filter frequency is shown" )
        {
            THEN( "the chart counts the Log Lines with each word in any case" )
            {
                REQUIRE( chartCounts( { 4, 1 } ) == QList<qsizetype>{ 4, 1 } );
            }
        }
    }

    GIVEN( "a regexp Search with alternatives inside a group" )
    {
        crawlerVisitor.enableRegexpSearch();
        crawlerVisitor.setSearchPattern( "(a|b)c" );

        WHEN( "its filter frequency is shown" )
        {
            THEN( "the chart counts the Log Lines the whole regexp matches, as one series" )
            {
                REQUIRE( chartCounts( { 5 } ) == QList<qsizetype>{ 5 } );
            }
        }
    }

    GIVEN( "a regexp Search with top-level alternatives" )
    {
        crawlerVisitor.enableRegexpSearch();
        crawlerVisitor.setSearchPattern( "x|y" );

        WHEN( "its filter frequency is shown" )
        {
            THEN( "the chart counts the Log Lines each alternative matches" )
            {
                REQUIRE( chartCounts( { 1, 2 } ) == QList<qsizetype>{ 1, 2 } );
            }
        }
    }
}

namespace {

bool isMatch( const LogFilteredData* search, LineNumber line )
{
    return search != nullptr
           && search->lineTypeByLine( line ).testFlag( AbstractLogData::LineTypeFlags::Match );
}

} // namespace

// Which Search is current reaches every view of the Log File through its Kept
// Searches and View Set, the Table View included; closing a kept Search's tab
// leaves no view holding it (#518). Run under ASan, painting the views after a
// tab was closed reads nothing freed.
SCENARIO( "Making a kept Search current reaches every view, the Table View included",
          "[ui][presentation][search]" )
{
    QTemporaryFile file{ "crawler_kept_searches_XXXXXX" };
    Session session{ recognizingPolicies(), presentationsCatalog() };
    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );

    GIVEN( "the Table View shown and a Search matching Log Line 3 whose results are kept" )
    {
        crawlerVisitor.showTableView( true );
        REQUIRE( crawlerVisitor.presentation() == crawlerVisitor.tableView() );
        searchForOneLine( crawlerVisitor, "line 000003" );
        const auto kept = crawlerVisitor.currentSearch();
        crawlerVisitor.keepSearchResults();

        WHEN( "another Search, matching Log Line 7, runs in a tab of its own" )
        {
            searchForOneLine( crawlerVisitor, "line 000007" );
            const auto another = crawlerVisitor.currentSearch();
            REQUIRE( crawlerVisitor.currentFilteredViewTab() == 1 );
            REQUIRE( another.lock() != kept.lock() );

            THEN( "the Table View shows the Matches of the new Search" )
            {
                REQUIRE( crawlerVisitor.tableViewSearch() == another.lock().get() );
                REQUIRE( isMatch( crawlerVisitor.tableViewSearch(), 7_lnum ) );
                REQUIRE_FALSE( isMatch( crawlerVisitor.tableViewSearch(), 3_lnum ) );
            }

            AND_WHEN( "the kept Search's tab is made current" )
            {
                crawlerVisitor.makeFilteredViewTabCurrent( 0 );

                THEN( "the Table View shows the Marks and Matches of the kept Search" )
                {
                    REQUIRE( crawlerVisitor.currentSearch().lock() == kept.lock() );
                    REQUIRE( crawlerVisitor.tableViewSearch() == kept.lock().get() );
                    REQUIRE( isMatch( crawlerVisitor.tableViewSearch(), 3_lnum ) );
                    REQUIRE_FALSE( isMatch( crawlerVisitor.tableViewSearch(), 7_lnum ) );
                }

                AND_WHEN( "the tab of the other Search is closed" )
                {
                    crawlerVisitor.closeFilteredViewTab( 1 );
                    QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
                    crawlerVisitor.render();
                    crawlerVisitor.showTableView( false );
                    crawlerVisitor.render();

                    THEN( "that Search is gone, and every view shows the kept one" )
                    {
                        REQUIRE( another.expired() );
                        REQUIRE( crawlerVisitor.filteredViewTabCount() == 1 );
                        REQUIRE( crawlerVisitor.tableViewSearch() == kept.lock().get() );
                    }
                }
            }

            AND_WHEN( "the kept Search's tab, not current, is closed" )
            {
                crawlerVisitor.closeFilteredViewTab( 0 );
                QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
                crawlerVisitor.render();
                crawlerVisitor.showTableView( false );
                crawlerVisitor.render();

                THEN( "the kept Search is gone, and every view shows the other one" )
                {
                    REQUIRE( kept.expired() );
                    REQUIRE( crawlerVisitor.currentSearch().lock() == another.lock() );
                    REQUIRE( crawlerVisitor.tableViewSearch() == another.lock().get() );
                }
            }

            AND_WHEN( "the current Search's tab is closed" )
            {
                crawlerVisitor.closeFilteredViewTab( 1 );
                QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
                crawlerVisitor.render();

                THEN( "that Search is gone, and the kept one is current in every view" )
                {
                    REQUIRE( another.expired() );
                    REQUIRE( crawlerVisitor.currentSearch().lock() == kept.lock() );
                    REQUIRE( crawlerVisitor.currentFilteredViewTab() == 0 );
                    REQUIRE( crawlerVisitor.tableViewSearch() == kept.lock().get() );
                    REQUIRE( isMatch( crawlerVisitor.tableViewSearch(), 3_lnum ) );
                }
            }
        }
    }
}

namespace {

// The column of the Table View's model whose cell of row shows text, and where.
std::optional<std::pair<int, int>> cellShowing( const LogTableView& view, int row,
                                                const QString& text )
{
    for ( int column = 0; column < view.model()->columnCount(); ++column ) {
        const auto cell = view.model()->index( row, column ).data( Qt::DisplayRole ).toString();
        if ( const auto at = cell.indexOf( text ); at >= 0 ) {
            return std::make_pair( column, static_cast<int>( at ) );
        }
    }
    return std::nullopt;
}

} // namespace

// The QuickFind bar asks the Crawler Widget which view to search: the Filtered
// View when it has or had the focus, else the Presentation shown, the Table
// View included (#523). The Presentation not shown is never searched.
SCENARIO( "QuickFind searches the Presentation shown, never the hidden one",
          "[ui][presentation][quickfind]" )
{
    QTemporaryFile file{ "crawler_quickfind_XXXXXX" };
    Session session{ recognizingPolicies(), presentationsCatalog() };
    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );
    crawlerVisitor.crawler->activateWindow();
    REQUIRE( QTest::qWaitForWindowActive( crawlerVisitor.crawler.get() ) );

    // The window's QuickFind bar drives the mux, the mux the view the Crawler
    // Widget names.
    QuickFindMux mux{ session.quickFindPattern() };
    auto policy = testSettingsPolicies().quickFind;
    policy.incremental = true;
    mux.setQuickFindPolicy( policy );
    mux.registerSelector( crawlerVisitor.crawler.get() );
    mux.setDirection( QuickFindMux::Forward );

    auto* table = crawlerVisitor.tableView();
    auto* text = crawlerVisitor.textView();
    // Every search either Presentation runs ends in its QuickFind's result.
    QSignalSpy tableSearches( LogTableView::access_by<CrawlerWidgetPrivate>::quickFind( *table ),
                              &QuickFind::searchDone );
    QSignalSpy textSearches( AbstractLogView::access_by<CrawlerWidgetPrivate>::quickFind( *text ),
                             &QuickFind::searchDone );
    // The Log Line a view last reported as its QuickFind result.
    const auto lastSearchResult = []( const QSignalSpy& searches ) {
        return searches.isEmpty() ? std::optional<LineNumber>{}
                                  : std::optional<LineNumber>{
                                        qvariant_cast<Portion>( searches.last().at( 1 ) ).line()
                                    };
    };
    const auto tableSelects = [ table ]( LineNumber line ) {
        return waitUiState( [ table, line ]() {
            return table->selectedLogLines() == logsquirl::vector<LineNumber>{ line };
        } );
    };

    GIVEN( "the Table View shown and focused, on the Row of Log Line 12" )
    {
        crawlerVisitor.showTableView( true );
        REQUIRE( crawlerVisitor.presentation() == table );
        REQUIRE( waitUiState( [ table ]() {
            return table->model() != nullptr && table->model()->rowCount() == SL_NB_LINES;
        } ) );
        table->selectRow( 12 );
        table->setFocus();
        QCoreApplication::processEvents();
        REQUIRE( QApplication::focusWidget() == table );

        WHEN( "QuickFind is entered and a pattern confirmed, then next and previous pressed" )
        {
            crawlerVisitor.enterQuickFind();
            mux.confirmPattern( "line 00001", false, false );

            mux.searchNext();
            const bool first = tableSelects( 13_lnum );
            mux.searchNext();
            const bool second = tableSelects( 14_lnum );
            mux.searchPrevious();
            const bool back = tableSelects( 13_lnum );

            THEN( "the Table View selects the Row of each match in turn, from its current Row" )
            {
                REQUIRE( first );
                REQUIRE( second );
                REQUIRE( back );
            }

            THEN( "the hidden Text View is never searched" )
            {
                QTest::qWait( 50 );
                REQUIRE( tableSearches.size() == 3 );
                REQUIRE( textSearches.isEmpty() );
            }

            AND_WHEN( "QuickFind is left" )
            {
                crawlerVisitor.leaveQuickFind();

                THEN( "the focus returns to the Table View" )
                {
                    REQUIRE( QApplication::focusWidget() == table );
                }
            }
        }

        WHEN( "a pattern is typed, searched for as it is typed, and the search is cancelled" )
        {
            crawlerVisitor.enterQuickFind();
            mux.setNewPattern( "line 000042", false, false );
            const bool found = tableSelects( 42_lnum );
            mux.cancelSearch();
            const bool restored = tableSelects( 12_lnum );

            THEN( "the Table View selects the match, then its Row from before again" )
            {
                REQUIRE( found );
                REQUIRE( restored );
                REQUIRE( textSearches.isEmpty() );
            }
        }

        WHEN( "\"Find previous\" is chosen from the Table View's context menu on selected "
              "characters" )
        {
            table->selectRow( 25 );
            const auto cell = cellShowing( *table, 25, "glogg" );
            REQUIRE( cell.has_value() );
            LogTableView::access_by<CrawlerWidgetPrivate>::selectInCell(
                *table, 25, cell->first, cell->second, cell->second + 5 );
            LogTableView::access_by<CrawlerWidgetPrivate>::findSelected( *table, false );
            const bool found = tableSelects( 24_lnum );

            THEN( "the QuickFind bar searches the same pattern in the same direction" )
            {
                REQUIRE( found );
                REQUIRE( session.quickFindPattern()->getPattern() == "glogg" );

                mux.searchNext();
                REQUIRE( tableSelects( 23_lnum ) );
                REQUIRE( textSearches.isEmpty() );
            }
        }
    }

    GIVEN( "the Table View shown and the Filtered View focused on the Match of Log Line 12" )
    {
        crawlerVisitor.showTableView( true );
        REQUIRE( crawlerVisitor.presentation() == table );
        crawlerVisitor.setSearchPattern( "this is line 00001" );
        crawlerVisitor.runSearch();
        REQUIRE( waitUiState( [ &crawlerVisitor ]() {
            return crawlerVisitor.getLogFilteredNbLines().get() == 10;
        } ) );
        crawlerVisitor.selectInFilteredView( 12_lnum );
        auto* filtered = crawlerVisitor.filteredView();
        filtered->setFocus();
        QCoreApplication::processEvents();
        REQUIRE( QApplication::focusWidget() == filtered );
        QSignalSpy filteredSearches(
            AbstractLogView::access_by<CrawlerWidgetPrivate>::quickFind( *filtered ),
            &QuickFind::searchDone );

        WHEN( "QuickFind is entered and next pressed" )
        {
            crawlerVisitor.enterQuickFind();
            mux.confirmPattern( "line 00001", false, false );
            mux.searchNext();

            THEN( "the Filtered View is searched, as before, and neither Presentation is" )
            {
                REQUIRE( waitUiState(
                    [ & ]() { return lastSearchResult( filteredSearches ) == 13_lnum; } ) );
                REQUIRE( tableSearches.isEmpty() );
                REQUIRE( textSearches.isEmpty() );
            }

            AND_WHEN( "QuickFind is left" )
            {
                crawlerVisitor.leaveQuickFind();

                THEN( "the focus returns to the Filtered View" )
                {
                    REQUIRE( QApplication::focusWidget() == filtered );
                }
            }
        }
    }

    GIVEN( "the Text View shown and focused" )
    {
        crawlerVisitor.showTableView( false );
        REQUIRE( crawlerVisitor.presentation() == text );
        text->selectAndDisplayLine( 12_lnum );
        text->setFocus();
        QCoreApplication::processEvents();

        WHEN( "QuickFind is entered and next pressed" )
        {
            crawlerVisitor.enterQuickFind();
            mux.confirmPattern( "line 00001", false, false );
            mux.searchNext();

            THEN( "the Text View is searched, as before, and the hidden Table View never is" )
            {
                REQUIRE( waitUiState(
                    [ & ]() { return lastSearchResult( textSearches ) == 13_lnum; } ) );
                REQUIRE( tableSearches.isEmpty() );
            }
        }
    }
}

// A restored Log File stands on the Scroll Position it was saved with once
// its first successful load is done. A load interrupted before that keeps the
// Scroll Position: for the next load, and for a save in between (#559).
SCENARIO( "A restored Log File whose first load is interrupted stands where it stood once loaded",
          "[ui][session]" )
{
    const auto windowId = QStringLiteral( "crawlerwidget_test_window_559" );
    // Big enough that a load interrupted at once has not finished yet: some
    // 60 MB, which a fast machine indexes in about 50 ms. 3 MB were indexed
    // before the interrupt came on a macOS runner (#702).
    constexpr auto nbLines = 1'000'000;
    QTemporaryFile big{ "crawler_test_interrupted_XXXXXX" };
    REQUIRE( big.open() );
    QByteArray block;
    for ( auto line = 0; line < nbLines; ++line ) {
        block += QByteArray( "Log Line of a Log File big enough to take a while, number " )
                 + QByteArray::number( line ) + '\n';
        if ( block.size() > 1024 * 1024 ) {
            REQUIRE( big.write( block ) == block.size() );
            block.clear();
        }
    }
    REQUIRE( big.write( block ) == block.size() );
    big.flush();

    QTemporaryFile current{ "crawler_test_current_XXXXXX" };
    REQUIRE( generateDataFiles( current ) );

    // The big Log File in a tab that is not the current one: its load waits
    // for its tab to be activated.
    RestoredWindow restored{
        windowId, { { big.fileName(), R"({"S":[400,100],"SP":1200})" }, { current.fileName(), {} } }
    };
    CrawlerWidgetVisitor tab;
    tab.crawler = std::move( restored.tabs.front() );

    GIVEN( "its first load interrupted as soon as it started" )
    {
        restored.window->startLoading( tab.crawler.get() );
        tab.crawler->stopLoading();
        REQUIRE( waitUiState( [ & ] { return tab.isLoadingFinished(); }, 10000 ) );
        tab.showSized();
        REQUIRE( tab.lastLoadStatus() == LoadingStatus::Interrupted );

        THEN( "a save writes the Scroll Position it was restored with" )
        {
            const auto saved
                = decodeViewState( tab.crawler->context()->toString(), QuickFindPolicy{} );
            REQUIRE( saved.scrollPosition == 1200 );
        }

        WHEN( "it is loaded again, to the end" )
        {
            tab.crawler->reload();
            REQUIRE( waitUiState(
                [ & ] {
                    return tab.lastLoadStatus() == LoadingStatus::Successful
                           && tab.getLogNbLines().get() == nbLines;
                },
                30000 ) );

            THEN( "its text view stands on the saved Log Line" )
            {
                REQUIRE( waitUiState( [ & ] { return tab.textView()->getTopLine() == 1200_lnum; },
                                      10000 ) );
            }
        }
    }
}

// The window hears only the tab in front, so it reads the state of a tab's
// Log File once when the tab is brought to the front (#635): how its last load
// ended, failed included, and a load still under way as loading, never as
// loaded (#540); and what the window's menus show of it.
SCENARIO( "A Log File tells the window its state in one value", "[ui][loading]" )
{
    QTemporaryFile file{ "crawler_state_test_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );

    // Outlives the Log File, which holds on to the Encoding it was reloaded with.
    const TextEncoding unusableEncoding( -4242, "LogSquirl-Unusable-Encoding", std::nullopt );

    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };

    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    auto& crawler = *crawlerVisitor.crawler;

    REQUIRE( waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); }, 10000 ) );

    QSignalSpy finished( &crawler, &CrawlerWidget::loadingFinished );

    GIVEN( "a Log File that has loaded" )
    {
        const auto state = crawler.state();

        THEN( "its state says the load was successful" )
        {
            REQUIRE( state.loadStatus == LoadingStatus::Successful );
            REQUIRE( state.loadFailure.isEmpty() );
        }

        THEN( "its state says what the window's menus show of it" )
        {
            REQUIRE( state.lineCount == LinesCount( SL_NB_LINES ) );
            REQUIRE( state.selectedLine == 0_lnum );
            REQUIRE_FALSE( state.follows );
            REQUIRE( state.textWrap == crawlerVisitor.textView()->isTextWrapEnabled() );
            REQUIRE( state.valueNamesShown == crawlerVisitor.textView()->isValueNamesShownSet() );
            REQUIRE_FALSE( state.encodingMib.has_value() );
            // No Log Format is recognized for it: no Table View and no time
            // navigation.
            REQUIRE( state.logFormatName.isEmpty() );
            REQUIRE_FALSE( state.hasTableView );
            REQUIRE_FALSE( state.goToTimestampUnavailable.isEmpty() );
            REQUIRE_FALSE( state.searchLimitsByTimeUnavailable.isEmpty() );
            // The one Filtered View, of the current Search.
            REQUIRE( state.filteredViewCount == 1 );
            REQUIRE( state.frontFilteredView == 0 );
            REQUIRE(
                state.quickFindSearchable
                == static_cast<const SearchableWidgetInterface*>( crawlerVisitor.textView() ) );
        }

        WHEN( "a Search is kept and another one run" )
        {
            crawlerVisitor.showSized();
            searchForOneLine( crawlerVisitor, "line 000003" );
            crawlerVisitor.keepSearchResults();
            searchForOneLine( crawlerVisitor, "line 000007" );

            THEN( "its state counts a Filtered View tab for each, the new one in front" )
            {
                const auto kept = crawler.state();
                REQUIRE( kept.filteredViewCount == 2 );
                REQUIRE( kept.frontFilteredView == 1 );
            }

            AND_WHEN( "the first tab is brought to the front" )
            {
                crawlerVisitor.makeFilteredViewTabCurrent( 0 );

                THEN( "its state says the first one is in front" )
                {
                    REQUIRE( crawler.state().filteredViewCount == 2 );
                    REQUIRE( crawler.state().frontFilteredView == 0 );
                }
            }
        }

        WHEN( "it is followed and an Encoding is chosen for it" )
        {
            crawler.followSet( true );
            const auto mib = TextEncoding::forName( "ISO-8859-1" )->mibEnum();
            crawler.setEncoding( mib );

            THEN( "its state says so" )
            {
                const auto followed = crawler.state();
                REQUIRE( followed.follows );
                REQUIRE( followed.encodingMib == mib );
            }
        }

        WHEN( "it is reloaded" )
        {
            crawler.reload();

            THEN( "its state says it is loading, not loaded, while the load is under way" )
            {
                const auto loading = crawler.state();
                REQUIRE_FALSE( loading.loadStatus.has_value() );
                REQUIRE( loading.loadingProgress == 0 );

                AND_WHEN( "the load has finished" )
                {
                    REQUIRE( finished.wait( 10000 ) );

                    THEN( "its state says the load was successful" )
                    {
                        REQUIRE( crawler.state().loadStatus == LoadingStatus::Successful );
                    }
                }
            }
        }

        WHEN( "it fails to load" )
        {
            crawlerVisitor.openLogFile().logData()->reload( &unusableEncoding );
            REQUIRE( waitUiState(
                [ & ] {
                    return !finished.isEmpty()
                           && finished.last().at( 0 ).value<LoadingStatus>()
                                  == LoadingStatus::Failed;
                },
                10000 ) );

            THEN( "its state says the load failed, and why" )
            {
                const auto failed = crawler.state();
                REQUIRE( failed.loadStatus == LoadingStatus::Failed );
                REQUIRE_FALSE( failed.loadFailure.isEmpty() );
                REQUIRE( failed.loadFailure == finished.last().at( 1 ).toString() );
            }
        }
    }
}

SCENARIO( "A Log File tells in its state the Log Format recognized", "[ui][loading]" )
{
    QTemporaryFile file{ "crawler_state_format_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );
    Session session{ recognizingPolicies(), presentationsCatalog() };

    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    REQUIRE( waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); }, 10000 ) );

    THEN( "its state names the Log Format, and says the tab has a Table View" )
    {
        const auto state = crawlerVisitor.crawler->state();
        REQUIRE( state.logFormatName == PresentationsFormatName );
        REQUIRE( state.hasTableView );
        REQUIRE( state.lineCount == LinesCount( SL_NB_LINES ) );
    }
}

namespace {

// What pressing the keys of action does: its shortcut in the Crawler Widget
// fires.
void pressShortcut( const CrawlerWidgetVisitor& crawlerVisitor, const std::string& action )
{
    const auto keys = ShortcutAction::shortcutKeys( action, Configuration::get().shortcuts() );
    REQUIRE_FALSE( keys.isEmpty() );

    for ( const auto& shortcut : shortcutsOf( *crawlerVisitor.crawler ) ) {
        if ( !shortcut.isNull() && shortcut->key() == keys.front() ) {
            Q_EMIT shortcut->activated();
            QCoreApplication::processEvents();
            return;
        }
    }
    FAIL( "no shortcut registered for " << action );
}

} // namespace

// Each visibility shortcut picks the mode of its name, not the entry at a fixed
// position of the visibility list (#594).
SCENARIO( "A visibility shortcut shows what its name says in the Filtered View", "[ui]" )
{
    using VisibilityFlags = LogFilteredData::VisibilityFlags;
    using Visibility = FilteredView::Visibility;

    QTemporaryFile file{ "crawler_visibility_XXXXXX" };
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };

    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );

    const auto [ action, shown ] = GENERATE( table<std::string, Visibility>( {
        { ShortcutAction::CrawlerChangeVisibilityToMarksAndMatches,
          VisibilityFlags::Marks | VisibilityFlags::Matches },
        { ShortcutAction::CrawlerChangeVisibilityToMarks, VisibilityFlags::Marks },
        { ShortcutAction::CrawlerChangeVisibilityToMatches, VisibilityFlags::Matches },
    } ) );

    GIVEN( "a Filtered View showing Marks, Matches and breadcrumbs, a mode no shortcut names" )
    {
        pressShortcut( crawlerVisitor, ShortcutAction::CrawlerChangeVisibilityForward );
        REQUIRE(
            crawlerVisitor.filteredView()->visibility()
            == ( VisibilityFlags::Marks | VisibilityFlags::Matches | VisibilityFlags::Context ) );

        DYNAMIC_SECTION( "When: the shortcut " << action << " is pressed" )
        {
            pressShortcut( crawlerVisitor, action );

            THEN( "the Filtered View shows the mode of its name" )
            {
                REQUIRE( crawlerVisitor.filteredView()->visibility() == shown );
            }
        }
    }
}

// A count and the Crawler Widget's digit shortcuts share the bare digits: a
// count starts with 0, and the digits after it go to the view, not to the
// shortcuts of 1 to 9 (#600, docs/adr/0016). The keys go through Qt's
// shortcut dispatch, with the default shortcuts in place.
SCENARIO( "A count typed after 0 moves the selection while a bare digit stays a shortcut", "[ui]" )
{
    using VisibilityFlags = LogFilteredData::VisibilityFlags;

    QTemporaryFile file{ "crawler_count_XXXXXX" };
    Session session{ testSettingsPolicies(), std::make_shared<LogFormatCatalog>() };

    CrawlerWidgetVisitor crawlerVisitor;
    openCrawler( session, file, crawlerVisitor );
    crawlerVisitor.crawler->activateWindow();
    REQUIRE( QTest::qWaitForWindowActive( crawlerVisitor.crawler.get() ) );

    auto* view = crawlerVisitor.textView();
    const auto viewPosition = [ view ]() {
        return AbstractLogView::access_by<CrawlerWidgetPrivate>::viewPosition( *view );
    };
    const auto typeKeys = [ view ]( std::initializer_list<Qt::Key> keys ) {
        for ( const auto key : keys ) {
            QTest::keyClick( view, key );
        }
        QCoreApplication::processEvents();
    };

    GIVEN( "the main view focused, with Log Line 20 selected" )
    {
        view->selectAndDisplayLine( 20_lnum );
        view->setFocus();
        QCoreApplication::processEvents();
        REQUIRE( QApplication::focusWidget() == view );

        const auto regexp = crawlerVisitor.useRegexpChecked();
        const auto visibility = crawlerVisitor.filteredView()->visibility();

        WHEN( "0, 5 and j are typed" )
        {
            typeKeys( { Qt::Key_0, Qt::Key_5, Qt::Key_J } );

            THEN( "the selection moves five lines down and no search button toggles" )
            {
                REQUIRE( viewPosition() == OptionalLineNumber{ 25_lnum } );
                REQUIRE( crawlerVisitor.useRegexpChecked() == regexp );
            }
        }

        WHEN( "0, 1, 2 and k are typed" )
        {
            typeKeys( { Qt::Key_0, Qt::Key_1, Qt::Key_2, Qt::Key_K } );

            THEN( "the selection moves twelve lines up and the visibility stays" )
            {
                REQUIRE( viewPosition() == OptionalLineNumber{ 8_lnum } );
                REQUIRE( crawlerVisitor.filteredView()->visibility() == visibility );
            }
        }

        WHEN( "5 is typed without a 0 before it" )
        {
            typeKeys( { Qt::Key_5 } );

            THEN( "Use regex toggles, as its shortcut says" )
            {
                REQUIRE( crawlerVisitor.useRegexpChecked() != regexp );
            }
        }

        WHEN( "a count moves the selection, then 2 is typed" )
        {
            typeKeys( { Qt::Key_0, Qt::Key_3, Qt::Key_J, Qt::Key_2 } );

            THEN( "the count is spent and 2 shows the Marks in the Filtered View" )
            {
                REQUIRE( viewPosition() == OptionalLineNumber{ 23_lnum } );
                REQUIRE( crawlerVisitor.filteredView()->visibility() == VisibilityFlags::Marks );
            }
        }
    }
}

// The Crawler Widget tells its Time Navigation what makes a time lookup stale
// (#636); the Time Navigation's own tests cover what it does then.
SCENARIO( "A reload or a forgotten Log Format cancels a time lookup under way",
          "[ui][timenavigation]" )
{
    QTemporaryFile file{ "crawler_time_test_XXXXXX" };
    REQUIRE( file.open() );
    for ( int i = 0; i < 300; ++i ) {
        const auto seconds = i * 10;
        file.write( QStringLiteral( "[2026-01-01 12:%1:%2.000] [crawler] [info] line %3\n" )
                        .arg( seconds / 60, 2, 10, QChar( '0' ) )
                        .arg( seconds % 60, 2, 10, QChar( '0' ) )
                        .arg( i )
                        .toUtf8() );
    }
    file.close();

    auto catalog = std::make_shared<LogFormatCatalog>();
    catalog->rebuild();
    auto policies = testSettingsPolicies();
    policies.recognition.enabled = true;
    Session session{ policies, catalog };
    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset(
        static_cast<CrawlerWidget*>( session.open( file.fileName(), buildCrawlerWidget ) ) );
    auto& crawler = *crawlerVisitor.crawler;
    REQUIRE( waitUiState(
        [ & ] {
            return crawlerVisitor.isLoadingFinished()
                   && crawler.state().goToTimestampUnavailable.isEmpty();
        },
        10000 ) );

    GIVEN( "a lookup of the Timestamp near the current Log Line under way" )
    {
        // Its answer is reported through the event loop only, which does not
        // run before the event: nothing can end it but a cancel.
        crawler.goToTimestamp();
        REQUIRE( crawlerVisitor.isLookingUpTime() );

        WHEN( "the Log File is reloaded" )
        {
            crawler.reload();
            THEN( "the lookup is cancelled" )
            {
                REQUIRE_FALSE( crawlerVisitor.isLookingUpTime() );
            }
        }

        // A Log File truncated is where its tab forgets the Log Format.
        WHEN( "the Log Format is forgotten as the Log File is truncated" )
        {
            crawlerVisitor.truncateForgettingLogFormat();
            THEN( "the lookup is cancelled" )
            {
                REQUIRE_FALSE( crawlerVisitor.isLookingUpTime() );
            }
        }
    }
}
