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

#include "fake_file_watch.h"
#include "formatrecognition.h"
#include "logdata.h"
#include "logfiltereddata.h"
#include "logformatcatalog.h"
#include "logformatdefinition.h"
#include "openlogfile.h"
#include "test_policies.h"
#include "test_utils.h"

#include "textencoding.h"
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QList>
#include <QMetaType>
#include <QTemporaryDir>

#include <memory>
#include <tuple>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

// What a Log File changing on disk means is decided by the Open Log File;
// these tests follow real Log Files on disk without any widget. It hears of a
// change through the File Watch Port it is built with (#249): here a fake one,
// which reports the change at once, so no test waits on a watcher.

#ifndef Q_OS_WIN
#include <sys/stat.h>
#endif

namespace {

using Phase = SearchSession::Phase;
using AutoRefreshState = SearchAutoRefresh::State;

constexpr auto FirstLineCount = 30;

// Log Lines numbered from firstNumber; every third one says "fizz".
QByteArray logLines( int count, int firstNumber = 0 )
{
    QByteArray lines;
    for ( auto number = firstNumber; number < firstNumber + count; ++number ) {
        lines += QString( "SOURCE line %1 %2\n" )
                     .arg( number, 6, 10, QChar( '0' ) )
                     .arg( number % 3 == 0 ? "fizz" : "buzz" )
                     .toUtf8();
    }
    return lines;
}

// Lines that match no Log Format of the Catalog below, such as a header at
// the start of a Log File.
QByteArray headerLines( int count, int firstNumber = 0 )
{
    QByteArray lines;
    for ( auto number = firstNumber; number < firstNumber + count; ++number ) {
        lines += QString( "HEADER line %1\n" ).arg( number ).toUtf8();
    }
    return lines;
}

bool writeFile( const QString& path, const QByteArray& content )
{
    QFile file( path );
    if ( !file.open( QIODevice::WriteOnly | QIODevice::Truncate ) ) {
        return false;
    }
    return file.write( content ) == content.size();
}

bool writeLogFile( const QString& path, int count )
{
    return writeFile( path, logLines( count ) );
}

// How many of the first count Log Lines say "fizz".
LinesCount fizzCount( int count )
{
    return LinesCount( static_cast<LinesCount::UnderlyingType>( ( count + 2 ) / 3 ) );
}

// A Catalog whose one Log Format every Log Line written above matches.
std::shared_ptr<LogFormatCatalog> catalogRecognizingTheLogLines()
{
    LogFormatDefinition format;
    format.setName( "openlogfile_test" );
    format.setTitle( "Open Log File test" );
    QHash<QString, QString> regex;
    regex[ "basic" ] = R"(^(?<source>SOURCE)\s+(?<body>.*)$)";
    format.setRegexPatterns( regex );
    format.setBodyField( "body" );

    auto catalog = std::make_shared<LogFormatCatalog>();
    catalog->addFormat( format );
    return catalog;
}

// Follows everything an Open Log File tells about a Log File.
struct Observer {
    explicit Observer( OpenLogFile& openLogFile )
    {
        QObject::connect(
            &openLogFile, &OpenLogFile::loadingFinished,
            [ this ]( const OpenLogFile::LoadFinished& load ) { loads.push_back( load ); } );
        QObject::connect( &openLogFile, &OpenLogFile::truncated,
                          [ this ]( const QString& ) { ++truncations; } );
        QObject::connect(
            &openLogFile, &OpenLogFile::searchUpdated,
            [ this ]( const SearchSession::State& state ) { searchStates.push_back( state ); } );
        QObject::connect( &openLogFile, &OpenLogFile::searchLimitsChanged,
                          [ this ]( LineNumber startLine, LineNumber endLine ) {
                              searchLimits.emplace_back( startLine, endLine );
                          } );
    }

    bool waitLoads( size_t count )
    {
        return waitUiState( [ this, count ] { return loads.size() >= count; }, 30000 );
    }

    std::vector<OpenLogFile::LoadFinished> loads;
    int truncations = 0;
    std::vector<SearchSession::State> searchStates;
    std::vector<std::pair<LineNumber, LineNumber>> searchLimits;
};

struct OpenedLogFile {
    OpenedLogFile( const QString& path, const logsquirl::vector<LineNumber>& savedMarks = {} )
        : openLogFile( policies.indexing, policies.search, policies.fileAccess, policies.decoding,
                       RecognitionPolicy{ .enabled = true }, catalogRecognizingTheLogLines(),
                       fileWatch )
        , observer( openLogFile )
    {
        openLogFile.restoreMarks( savedMarks );
        openLogFile.open( path );
    }

    LinesCount nbLines() const
    {
        return openLogFile.logData()->getNbLine();
    }

    SearchSession::State searchState() const
    {
        return openLogFile.filteredData()->searchState();
    }

    bool waitSearchSettled()
    {
        return waitUiState(
            [ this ] {
                const auto phase = searchState().phase;
                return phase == Phase::Complete || phase == Phase::Failed;
            },
            30000 );
    }

    QList<LineNumber> marks() const
    {
        return openLogFile.filteredData()->getMarks();
    }

    SettingsPolicies policies = testSettingsPolicies();
    std::shared_ptr<FakeFileWatch> fileWatch = std::make_shared<FakeFileWatch>();
    OpenLogFile openLogFile;
    Observer observer;
};

} // namespace

SCENARIO( "The auto-refresh state machine decides whether a Search follows the Log File",
          "[openlogfile][autorefresh]" )
{
    SearchAutoRefresh autoRefresh;

    THEN( "no Search is active at first, and none is followed" )
    {
        REQUIRE( autoRefresh.state() == AutoRefreshState::NoSearch );
        REQUIRE_FALSE( autoRefresh.isAutoRefreshAllowed() );
        REQUIRE_FALSE( autoRefresh.isFileTruncated() );
    }

    WHEN( "a Search starts without auto-refresh asked for" )
    {
        autoRefresh.startSearch();

        THEN( "it is static" )
        {
            REQUIRE( autoRefresh.state() == AutoRefreshState::Static );
            REQUIRE_FALSE( autoRefresh.isAutoRefreshAllowed() );
        }

        AND_WHEN( "auto-refresh is asked for" )
        {
            autoRefresh.setAutoRefresh( true );

            THEN( "the Search is refreshed" )
            {
                REQUIRE( autoRefresh.state() == AutoRefreshState::Autorefreshing );
                REQUIRE( autoRefresh.isAutoRefreshAllowed() );
            }
        }

        AND_WHEN( "the Log File is truncated" )
        {
            autoRefresh.truncateFile();

            THEN( "it is truncated and not refreshed" )
            {
                REQUIRE( autoRefresh.state() == AutoRefreshState::FileTruncated );
                REQUIRE( autoRefresh.isFileTruncated() );
                REQUIRE_FALSE( autoRefresh.isAutoRefreshAllowed() );
            }

            AND_WHEN( "auto-refresh is asked for afterwards" )
            {
                autoRefresh.setAutoRefresh( true );

                THEN( "only a new Search follows the Log File again" )
                {
                    REQUIRE( autoRefresh.state() == AutoRefreshState::FileTruncated );

                    autoRefresh.startSearch();
                    REQUIRE( autoRefresh.state() == AutoRefreshState::Autorefreshing );
                }
            }
        }
    }

    WHEN( "a Search starts with auto-refresh asked for" )
    {
        autoRefresh.setAutoRefresh( true );
        REQUIRE( autoRefresh.state() == AutoRefreshState::NoSearch );
        autoRefresh.startSearch();

        THEN( "it is refreshed" )
        {
            REQUIRE( autoRefresh.state() == AutoRefreshState::Autorefreshing );
            REQUIRE( autoRefresh.isAutoRefreshRequested() );
        }

        AND_WHEN( "the pattern is changed" )
        {
            autoRefresh.changeExpression();

            THEN( "auto-refresh is suspended until the next Search" )
            {
                REQUIRE( autoRefresh.state() == AutoRefreshState::Static );
                autoRefresh.startSearch();
                REQUIRE( autoRefresh.state() == AutoRefreshState::Autorefreshing );
            }
        }

        AND_WHEN( "the Search is stopped" )
        {
            autoRefresh.stopSearch();

            THEN( "auto-refresh is suspended" )
            {
                REQUIRE( autoRefresh.state() == AutoRefreshState::Static );
            }
        }

        AND_WHEN( "the Log File is truncated" )
        {
            autoRefresh.truncateFile();

            THEN( "the Search is to start again once it has loaded" )
            {
                REQUIRE( autoRefresh.state() == AutoRefreshState::TruncatedAutorefreshing );
                REQUIRE( autoRefresh.isAutoRefreshAllowed() );
                REQUIRE( autoRefresh.isFileTruncated() );
            }

            AND_WHEN( "it is truncated once more" )
            {
                autoRefresh.truncateFile();

                THEN( "it still is" )
                {
                    REQUIRE( autoRefresh.state() == AutoRefreshState::TruncatedAutorefreshing );
                }
            }

            AND_WHEN( "auto-refresh is no longer asked for" )
            {
                autoRefresh.setAutoRefresh( false );

                THEN( "it is only truncated" )
                {
                    REQUIRE( autoRefresh.state() == AutoRefreshState::FileTruncated );
                }
            }

            AND_WHEN( "the pattern is changed" )
            {
                autoRefresh.changeExpression();

                THEN( "the Search still starts again" )
                {
                    REQUIRE( autoRefresh.state() == AutoRefreshState::TruncatedAutorefreshing );
                }
            }
        }

        AND_WHEN( "auto-refresh is no longer asked for" )
        {
            autoRefresh.setAutoRefresh( false );

            THEN( "the Search is static" )
            {
                REQUIRE( autoRefresh.state() == AutoRefreshState::Static );
            }
        }

        AND_WHEN( "the state is reset" )
        {
            autoRefresh.resetState();

            THEN( "no Search is active, and auto-refresh stays asked for" )
            {
                REQUIRE( autoRefresh.state() == AutoRefreshState::NoSearch );
                REQUIRE( autoRefresh.isAutoRefreshRequested() );
            }
        }
    }
}

SCENARIO( "An Open Log File follows a Log File that grows", "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "growing.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );
    REQUIRE( logFile.nbLines() == LinesCount( FirstLineCount ) );

    THEN( "the first load is loaded from its start and recognizes the Log Format" )
    {
        const auto& load = logFile.observer.loads.front();
        REQUIRE( load.status == LoadingStatus::Successful );
        REQUIRE( load.fromStart );
        REQUIRE_FALSE( load.onlyAppended );
        REQUIRE( load.formatRecognized );
        REQUIRE_FALSE( load.searchRestarted );
        REQUIRE( logFile.openLogFile.formatRecognitionCount() == 1 );
        REQUIRE( logFile.openLogFile.logFormat() != nullptr );
        REQUIRE( logFile.openLogFile.logFormat()->name() == "openlogfile_test" );
    }

    THEN( "the Search Limits are the whole Log File" )
    {
        REQUIRE( logFile.openLogFile.searchStartLine() == 0_lnum );
        REQUIRE( logFile.openLogFile.searchEndLine() == LineNumber( FirstLineCount ) );
    }

    GIVEN( "an auto-refreshed Search and a Mark" )
    {
        logFile.openLogFile.setAutoRefresh( true );
        const auto requested
            = logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( requested.phase != Phase::InvalidPattern );
        REQUIRE( logFile.waitSearchSettled() );
        REQUIRE( logFile.searchState().matchCount == fizzCount( FirstLineCount ) );
        REQUIRE( logFile.openLogFile.searchAutoRefresh().state()
                 == AutoRefreshState::Autorefreshing );
        REQUIRE( waitUiState( [ & ] { return !logFile.observer.searchStates.empty(); } ) );

        logFile.openLogFile.filteredData()->addMark( 1_lnum );

        WHEN( "Log Lines are added to the Log File" )
        {
            REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE( logFile.nbLines() == LinesCount( 2 * FirstLineCount ) );
            REQUIRE( logFile.waitSearchSettled() );

            THEN( "the Search continues over the added Log Lines" )
            {
                const auto state = logFile.searchState();
                REQUIRE( state.isContinuation );
                REQUIRE( state.startLine == 0_lnum );
                REQUIRE( state.endLine == LineNumber( 2 * FirstLineCount ) );
                REQUIRE( state.matchCount == fizzCount( 2 * FirstLineCount ) );
                REQUIRE_FALSE( logFile.observer.loads.back().searchRestarted );
            }

            THEN( "the load is not from the start, and the Marks are kept" )
            {
                REQUIRE_FALSE( logFile.observer.loads.back().fromStart );
                REQUIRE( logFile.observer.loads.back().onlyAppended );
                REQUIRE( logFile.marks() == QList<LineNumber>{ 1_lnum } );
                REQUIRE( logFile.observer.truncations == 0 );
            }

            THEN( "Format Recognition is not taken again" )
            {
                REQUIRE_FALSE( logFile.observer.loads.back().formatRecognized );
                REQUIRE( logFile.openLogFile.formatRecognitionCount() == 1 );
                REQUIRE( logFile.openLogFile.logFormat() != nullptr );
            }

            THEN( "the Search Limits, which were the whole Log File, follow its end" )
            {
                REQUIRE( logFile.openLogFile.searchStartLine() == 0_lnum );
                REQUIRE( logFile.openLogFile.searchEndLine() == LineNumber( 2 * FirstLineCount ) );
            }
        }
    }

    GIVEN( "narrowed Search Limits and an auto-refreshed Search over them" )
    {
        const auto LimitsStart = LineNumber( 5 );
        const auto LimitsEnd = LineNumber( 20 );
        logFile.openLogFile.setSearchLimits( LimitsStart, LimitsEnd );
        logFile.openLogFile.setAutoRefresh( true );
        const auto requested
            = logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( requested.phase != Phase::InvalidPattern );
        REQUIRE( logFile.waitSearchSettled() );
        // Lines 6, 9, 12, 15 and 18 say "fizz".
        const auto MatchesWithinLimits = LinesCount( 5 );
        REQUIRE( logFile.searchState().matchCount == MatchesWithinLimits );

        WHEN( "Log Lines are added to the Log File" )
        {
            REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE( logFile.nbLines() == LinesCount( 2 * FirstLineCount ) );
            REQUIRE( logFile.waitSearchSettled() );

            THEN( "the Search Limits stay as they were set" )
            {
                REQUIRE( logFile.openLogFile.searchStartLine() == LimitsStart );
                REQUIRE( logFile.openLogFile.searchEndLine() == LimitsEnd );
            }

            THEN( "the Search stays bounded by them" )
            {
                const auto state = logFile.searchState();
                REQUIRE( state.startLine == LimitsStart );
                REQUIRE( state.endLine == LimitsEnd );
                REQUIRE( state.matchCount == MatchesWithinLimits );
            }

            AND_WHEN( "a Search is requested again" )
            {
                logFile.openLogFile.requestSearch( RegularExpressionPattern( "buzz" ) );
                REQUIRE( logFile.waitSearchSettled() );

                THEN( "it runs over the Search Limits only" )
                {
                    const auto state = logFile.searchState();
                    REQUIRE( state.startLine == LimitsStart );
                    REQUIRE( state.endLine == LimitsEnd );
                    REQUIRE( state.matchCount == LinesCount( 10 ) );
                }
            }
        }
    }

    GIVEN( "a Search that is not auto-refreshed" )
    {
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );

        WHEN( "Log Lines are added to the Log File" )
        {
            REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "the Search stays over the Log Lines it ran over" )
            {
                const auto state = logFile.searchState();
                REQUIRE( state.endLine == LineNumber( FirstLineCount ) );
                REQUIRE( state.matchCount == fizzCount( FirstLineCount ) );
            }
        }
    }
}

SCENARIO( "A Log File too short to recognize a Log Format from is recognized as it grows",
          "[openlogfile][formatrecognition]" )
{
    // Format Recognition recognizes nothing from a Log File of fewer Log
    // Lines than it looks at while none of them matches, so it is taken
    // again after each load that brings more, until a Log Format is
    // recognized or the Log File has as many as it looks at (#794).
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "short.log" );

    GIVEN( "a Log File of one header line, which matches no Log Format" )
    {
        REQUIRE( writeFile( path, headerLines( 1 ) ) );
        OpenedLogFile logFile( path );
        REQUIRE( logFile.observer.waitLoads( 1 ) );
        REQUIRE( logFile.nbLines() == 1_lcount );

        THEN( "the first load took Format Recognition, which recognized nothing" )
        {
            REQUIRE( logFile.observer.loads.front().formatRecognized );
            REQUIRE( logFile.openLogFile.formatRecognitionCount() == 1 );
            REQUIRE( logFile.openLogFile.logFormat() == nullptr );
        }

        WHEN( "Log Lines matching a Log Format of the Catalog are added" )
        {
            REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE( logFile.nbLines() == LinesCount( FirstLineCount + 1 ) );

            THEN( "the load that brought them recognized the Log Format" )
            {
                REQUIRE( logFile.observer.loads.back().formatRecognized );
                REQUIRE( logFile.openLogFile.formatRecognitionCount() == 2 );
                REQUIRE( logFile.openLogFile.logFormat() != nullptr );
                REQUIRE( logFile.openLogFile.logFormat()->name() == "openlogfile_test" );
            }

            AND_WHEN( "the Log File grows further" )
            {
                REQUIRE(
                    logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
                REQUIRE( logFile.observer.waitLoads( 3 ) );

                THEN( "the Log Format stays, without Format Recognition taken again" )
                {
                    REQUIRE_FALSE( logFile.observer.loads.back().formatRecognized );
                    REQUIRE( logFile.openLogFile.formatRecognitionCount() == 2 );
                    REQUIRE( logFile.openLogFile.logFormat() != nullptr );
                    REQUIRE( logFile.openLogFile.logFormat()->name() == "openlogfile_test" );
                }
            }
        }

        WHEN( "more header lines are added, fewer than Format Recognition looks at" )
        {
            REQUIRE( logFile.fileWatch->grow( path, headerLines( 9, 1 ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE( logFile.nbLines() == 10_lcount );

            THEN( "Format Recognition was taken again and recognized nothing" )
            {
                REQUIRE( logFile.observer.loads.back().formatRecognized );
                REQUIRE( logFile.openLogFile.formatRecognitionCount() == 2 );
                REQUIRE( logFile.openLogFile.logFormat() == nullptr );
            }
        }
    }

    GIVEN( "a Log File of as many header lines as Format Recognition looks at" )
    {
        REQUIRE( writeFile( path, headerLines( FormatRecognition::SampleDepth ) ) );
        OpenedLogFile logFile( path );
        REQUIRE( logFile.observer.waitLoads( 1 ) );
        REQUIRE( logFile.nbLines() == LinesCount( FormatRecognition::SampleDepth ) );
        REQUIRE( logFile.observer.loads.front().formatRecognized );
        REQUIRE( logFile.openLogFile.formatRecognitionCount() == 1 );
        REQUIRE( logFile.openLogFile.logFormat() == nullptr );

        WHEN( "Log Lines matching a Log Format of the Catalog are added" )
        {
            REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE( logFile.nbLines()
                     == LinesCount( FormatRecognition::SampleDepth + FirstLineCount ) );

            THEN( "Format Recognition is not taken again: the Log Lines it looks at are the same" )
            {
                REQUIRE_FALSE( logFile.observer.loads.back().formatRecognized );
                REQUIRE( logFile.openLogFile.formatRecognitionCount() == 1 );
                REQUIRE( logFile.openLogFile.logFormat() == nullptr );
            }
        }
    }
}

SCENARIO( "An Open Log File follows a Log File that is truncated", "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "truncated.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    GIVEN( "an auto-refreshed Search and Marks" )
    {
        logFile.openLogFile.setAutoRefresh( true );
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );
        logFile.openLogFile.filteredData()->addMark( 1_lnum );
        logFile.openLogFile.filteredData()->addMark( 4_lnum );

        // What the Open Log File holds when it tells of the truncation: the
        // Log File may have loaded again by the time the test looks.
        struct {
            bool told = false;
            bool marksCleared = false;
            bool logFormatForgotten = false;
            bool fileTruncated = false;
            Phase searchPhase = Phase::Running;
        } whenTruncated;
        // Gone before whenTruncated is, and the connection with it.
        QObject connectionContext;
        QObject::connect( &logFile.openLogFile, &OpenLogFile::truncated, &connectionContext,
                          [ & ]( const QString& ) {
                              whenTruncated.told = true;
                              whenTruncated.marksCleared = logFile.marks().isEmpty();
                              whenTruncated.logFormatForgotten
                                  = logFile.openLogFile.logFormat() == nullptr;
                              whenTruncated.fileTruncated
                                  = logFile.openLogFile.searchAutoRefresh().isFileTruncated();
                              whenTruncated.searchPhase = logFile.searchState().phase;
                          } );

        WHEN( "the Log File is truncated to fewer Log Lines" )
        {
            constexpr auto TruncatedLineCount = 10;
            REQUIRE( logFile.fileWatch->truncate( path, logLines( TruncatedLineCount ) ) );
            REQUIRE( waitUiState( [ & ] { return whenTruncated.told; }, 30000 ) );

            THEN( "the Marks are cleared, the Search dropped and the Log Format forgotten at once" )
            {
                REQUIRE( whenTruncated.marksCleared );
                REQUIRE( whenTruncated.logFormatForgotten );
                REQUIRE( whenTruncated.fileTruncated );
                REQUIRE( whenTruncated.searchPhase == Phase::Idle );
            }

            AND_WHEN( "it has loaded again" )
            {
                REQUIRE( waitUiState(
                    [ & ] {
                        return !logFile.observer.loads.empty()
                               && logFile.observer.loads.back().searchRestarted;
                    },
                    30000 ) );
                REQUIRE( logFile.nbLines() == LinesCount( TruncatedLineCount ) );
                REQUIRE( logFile.waitSearchSettled() );

                THEN( "the Search started again over the whole Log File" )
                {
                    const auto state = logFile.searchState();
                    REQUIRE_FALSE( state.isContinuation );
                    REQUIRE_FALSE( state.fromCache );
                    REQUIRE( state.pattern.pattern == "fizz" );
                    REQUIRE( state.startLine == 0_lnum );
                    REQUIRE( state.endLine == LineNumber( TruncatedLineCount ) );
                    REQUIRE( state.matchCount == fizzCount( TruncatedLineCount ) );
                    REQUIRE( logFile.openLogFile.searchAutoRefresh().state()
                             == AutoRefreshState::Autorefreshing );
                }

                THEN( "Format Recognition was taken again" )
                {
                    REQUIRE_FALSE( logFile.observer.loads.back().onlyAppended );
                    REQUIRE( logFile.observer.loads.back().formatRecognized );
                    REQUIRE( logFile.openLogFile.formatRecognitionCount() == 2 );
                    REQUIRE( logFile.openLogFile.logFormat() != nullptr );
                }

                THEN( "the Marks stay cleared" )
                {
                    REQUIRE( logFile.marks().isEmpty() );
                }
            }
        }
    }

    GIVEN( "no Search" )
    {
        WHEN( "the Log File is truncated" )
        {
            REQUIRE( logFile.fileWatch->truncate( path, logLines( 10 ) ) );
            REQUIRE( waitUiState( [ & ] { return logFile.observer.truncations > 0; }, 30000 ) );

            THEN( "no Search is active still" )
            {
                REQUIRE( logFile.openLogFile.searchAutoRefresh().state()
                         == AutoRefreshState::NoSearch );
            }
        }
    }

    // Narrowed Search Limits and an auto-refreshed Search over them; the Log
    // File is then truncated to TruncatedLineCount Log Lines.
    constexpr auto TruncatedLineCount = 10;
    const auto truncateUnderLimits = [ & ]( LineNumber limitsStart ) {
        logFile.openLogFile.setSearchLimits( limitsStart, LineNumber( 20 ) );
        logFile.openLogFile.setAutoRefresh( true );
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );

        REQUIRE( logFile.fileWatch->truncate( path, logLines( TruncatedLineCount ) ) );
        REQUIRE( waitUiState(
            [ & ] {
                return !logFile.observer.loads.empty()
                       && logFile.observer.loads.back().searchRestarted;
            },
            30000 ) );
        REQUIRE( logFile.nbLines() == LinesCount( TruncatedLineCount ) );
        REQUIRE( logFile.waitSearchSettled() );
    };

    GIVEN( "narrowed Search Limits that start before the Log File's new end" )
    {
        const auto LimitsStart = LineNumber( 5 );

        WHEN( "the Log File is truncated below their end" )
        {
            truncateUnderLimits( LimitsStart );

            THEN( "they keep their start and end at the Log File's new end" )
            {
                REQUIRE( logFile.openLogFile.searchStartLine() == LimitsStart );
                REQUIRE( logFile.openLogFile.searchEndLine() == LineNumber( TruncatedLineCount ) );
            }

            THEN( "the Search started again over them" )
            {
                const auto state = logFile.searchState();
                REQUIRE( state.startLine == LimitsStart );
                REQUIRE( state.endLine == LineNumber( TruncatedLineCount ) );
                // Lines 6 and 9 say "fizz".
                REQUIRE( state.matchCount == LinesCount( 2 ) );
            }
        }
    }

    GIVEN( "narrowed Search Limits that start at or after the Log File's new end" )
    {
        WHEN( "the Log File is truncated below their start" )
        {
            truncateUnderLimits( LineNumber( 15 ) );

            THEN( "nothing of them is left: they are the whole Log File" )
            {
                REQUIRE( logFile.openLogFile.searchStartLine() == 0_lnum );
                REQUIRE( logFile.openLogFile.searchEndLine() == LineNumber( TruncatedLineCount ) );
            }

            THEN( "the Search started again over the whole Log File" )
            {
                const auto state = logFile.searchState();
                REQUIRE( state.startLine == 0_lnum );
                REQUIRE( state.endLine == LineNumber( TruncatedLineCount ) );
                REQUIRE( state.matchCount == fizzCount( TruncatedLineCount ) );
            }
        }
    }
}

SCENARIO( "An Open Log File reloaded by hand starts over", "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "reloaded.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    GIVEN( "an auto-refreshed Search and a Mark" )
    {
        logFile.openLogFile.setAutoRefresh( true );
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );
        logFile.openLogFile.filteredData()->addMark( 2_lnum );

        WHEN( "the Log File is reloaded" )
        {
            logFile.openLogFile.reload();

            THEN( "the Search is dropped and the Marks are cleared at once" )
            {
                REQUIRE( logFile.searchState().phase == Phase::Idle );
                REQUIRE( logFile.openLogFile.searchAutoRefresh().state()
                         == AutoRefreshState::NoSearch );
                REQUIRE( logFile.marks().isEmpty() );
            }

            AND_WHEN( "it has loaded" )
            {
                REQUIRE( logFile.observer.waitLoads( 2 ) );

                THEN( "it was loaded from its start and recognized again" )
                {
                    const auto& load = logFile.observer.loads.back();
                    REQUIRE( load.fromStart );
                    REQUIRE_FALSE( load.onlyAppended );
                    REQUIRE( load.formatRecognized );
                    REQUIRE_FALSE( load.searchRestarted );
                    REQUIRE( logFile.openLogFile.formatRecognitionCount() == 2 );
                }

                THEN( "no Search runs and no Mark is back" )
                {
                    REQUIRE( logFile.searchState().phase == Phase::Idle );
                    REQUIRE( logFile.marks().isEmpty() );
                }
            }
        }
    }

    GIVEN( "narrowed Search Limits" )
    {
        const auto LimitsStart = LineNumber( 5 );
        const auto LimitsEnd = LineNumber( 20 );
        logFile.openLogFile.setSearchLimits( LimitsStart, LimitsEnd );

        WHEN( "the Log File is reloaded and has loaded" )
        {
            logFile.openLogFile.reload();
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "the Search Limits stay as they were set" )
            {
                REQUIRE( logFile.openLogFile.searchStartLine() == LimitsStart );
                REQUIRE( logFile.openLogFile.searchEndLine() == LimitsEnd );
            }
        }
    }
}

SCENARIO( "The Marks saved with the Session are applied once, after the first load",
          "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "marks.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    GIVEN( "a Log File opened with saved Marks" )
    {
        OpenedLogFile logFile( path, { 3_lnum, 7_lnum } );

        THEN( "they are applied once it has loaded" )
        {
            REQUIRE( logFile.marks().isEmpty() );
            REQUIRE( logFile.observer.waitLoads( 1 ) );
            REQUIRE( logFile.marks() == QList<LineNumber>{ 3_lnum, 7_lnum } );
        }

        THEN( "until then, they are the Marks saving the Session again keeps" )
        {
            REQUIRE( logFile.openLogFile.marks() == QList<LineNumber>{ 3_lnum, 7_lnum } );
            REQUIRE( logFile.observer.waitLoads( 1 ) );
            logFile.openLogFile.toggleMark( 3_lnum );
            REQUIRE( logFile.openLogFile.marks() == QList<LineNumber>{ 7_lnum } );
        }

        WHEN( "a Mark is removed and Log Lines are added" )
        {
            REQUIRE( logFile.observer.waitLoads( 1 ) );
            logFile.openLogFile.toggleMark( 3_lnum );
            REQUIRE( logFile.fileWatch->grow( path, logLines( 5, FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "the saved Marks are not applied again" )
            {
                REQUIRE( logFile.marks() == QList<LineNumber>{ 7_lnum } );
            }
        }

        WHEN( "the Log File is reloaded" )
        {
            REQUIRE( logFile.observer.waitLoads( 1 ) );
            logFile.openLogFile.reload();
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "the saved Marks are not applied again" )
            {
                REQUIRE( logFile.observer.loads.back().fromStart );
                REQUIRE( logFile.marks().isEmpty() );
            }
        }
    }
}

SCENARIO( "An Open Log File keeps Searches and follows the current one", "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "searches.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
    REQUIRE( logFile.waitSearchSettled() );
    const auto first = logFile.openLogFile.filteredData();

    WHEN( "another Search is started" )
    {
        const auto second = logFile.openLogFile.startAnotherSearch();

        THEN( "it is current and the first one keeps its results" )
        {
            REQUIRE( logFile.openLogFile.filteredData() == second );
            REQUIRE( second != first );
            REQUIRE( second->searchState().phase == Phase::Idle );
            REQUIRE( first->searchState().matchCount == fizzCount( FirstLineCount ) );
        }

        AND_WHEN( "the second one is requested" )
        {
            logFile.observer.searchStates.clear();
            logFile.openLogFile.requestSearch( RegularExpressionPattern( "buzz" ) );
            REQUIRE( logFile.waitSearchSettled() );
            REQUIRE( waitUiState( [ & ] {
                return !logFile.observer.searchStates.empty()
                       && logFile.observer.searchStates.back().phase == Phase::Complete;
            } ) );

            THEN( "its updates are the ones told" )
            {
                REQUIRE( logFile.observer.searchStates.back().pattern.pattern == "buzz" );
            }

            AND_WHEN( "the first one is made current again" )
            {
                logFile.openLogFile.makeSearchCurrent( first );

                THEN( "it is the current Search" )
                {
                    REQUIRE( logFile.openLogFile.filteredData() == first );
                }
            }
        }
    }
}

SCENARIO( "Each Search of an Open Log File keeps its own auto-refresh",
          "[openlogfile][autorefresh][keptsearches]" )
{
    // The wish for auto-refresh -- the Search Line's one button -- is the Log
    // File's; whether a Search is followed, suspended or truncated under is
    // the Search's own (#954).
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "kept.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );
    auto& openLogFile = logFile.openLogFile;

    constexpr auto TruncatedLineCount = 10;

    GIVEN( "an auto-refreshed Search, and another one started and current, never requested" )
    {
        openLogFile.setAutoRefresh( true );
        openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );
        const auto first = openLogFile.filteredData();
        const auto second = openLogFile.startAnotherSearch();

        THEN( "no Search is active in the current one, which still wishes for auto-refresh" )
        {
            REQUIRE( openLogFile.searchAutoRefresh().state() == AutoRefreshState::NoSearch );
            REQUIRE( openLogFile.searchAutoRefresh().isAutoRefreshRequested() );
        }

        WHEN( "Log Lines are added to the Log File" )
        {
            REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "the current Search is not requested and stays idle" )
            {
                REQUIRE( openLogFile.filteredData() == second );
                REQUIRE( second->searchState().phase == Phase::Idle );
                REQUIRE( openLogFile.searchAutoRefresh().state() == AutoRefreshState::NoSearch );
            }
        }

        WHEN( "the Log File is truncated" )
        {
            REQUIRE( logFile.fileWatch->truncate( path, logLines( TruncatedLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE( logFile.nbLines() == LinesCount( TruncatedLineCount ) );

            THEN( "the current Search is not requested and stays idle" )
            {
                REQUIRE_FALSE( logFile.observer.loads.back().searchRestarted );
                REQUIRE( second->searchState().phase == Phase::Idle );
                REQUIRE( openLogFile.searchAutoRefresh().state() == AutoRefreshState::NoSearch );
            }

            AND_WHEN( "the first one is made current again, and the Log File grows" )
            {
                openLogFile.makeSearchCurrent( first );
                REQUIRE( openLogFile.searchAutoRefresh().state()
                         == AutoRefreshState::TruncatedAutorefreshing );
                REQUIRE( logFile.fileWatch->grow( path, logLines( 5, TruncatedLineCount ) ) );
                REQUIRE( logFile.observer.waitLoads( 3 ) );
                REQUIRE( logFile.waitSearchSettled() );

                THEN( "it starts again over the truncated Log File, auto-refreshed" )
                {
                    REQUIRE( logFile.observer.loads.back().searchRestarted );
                    const auto state = first->searchState();
                    REQUIRE_FALSE( state.isContinuation );
                    REQUIRE( state.pattern.pattern == "fizz" );
                    REQUIRE( state.startLine == 0_lnum );
                    REQUIRE( state.endLine == LineNumber( TruncatedLineCount + 5 ) );
                    REQUIRE( state.matchCount == fizzCount( TruncatedLineCount + 5 ) );
                    REQUIRE( openLogFile.searchAutoRefresh().state()
                             == AutoRefreshState::Autorefreshing );
                }
            }
        }

        WHEN( "the Log File is truncated, and the first one is made current again before it has "
              "loaded" )
        {
            QObject connectionContext;
            QObject::connect( &openLogFile, &OpenLogFile::truncated, &connectionContext,
                              [ & ]( const QString& ) { openLogFile.makeSearchCurrent( first ); } );
            REQUIRE( logFile.fileWatch->truncate( path, logLines( TruncatedLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE( logFile.waitSearchSettled() );

            THEN( "it starts again over the truncated Log File once it has loaded" )
            {
                REQUIRE( openLogFile.filteredData() == first );
                REQUIRE( logFile.observer.loads.back().searchRestarted );
                const auto state = first->searchState();
                REQUIRE_FALSE( state.isContinuation );
                REQUIRE( state.pattern.pattern == "fizz" );
                REQUIRE( state.endLine == LineNumber( TruncatedLineCount ) );
                REQUIRE( state.matchCount == fizzCount( TruncatedLineCount ) );
                REQUIRE( openLogFile.searchAutoRefresh().state()
                         == AutoRefreshState::Autorefreshing );
            }

            THEN( "the one current before is not requested" )
            {
                REQUIRE( second->searchState().phase == Phase::Idle );
            }
        }
    }

    GIVEN( "a Search stopped by the user, and another one requested with auto-refresh" )
    {
        openLogFile.setAutoRefresh( true );
        openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );
        openLogFile.stopSearch();
        REQUIRE( openLogFile.searchAutoRefresh().state() == AutoRefreshState::Static );
        const auto first = openLogFile.filteredData();

        const auto second = openLogFile.startAnotherSearch();
        openLogFile.requestSearch( RegularExpressionPattern( "buzz" ) );
        REQUIRE( logFile.waitSearchSettled() );
        REQUIRE( openLogFile.searchAutoRefresh().state() == AutoRefreshState::Autorefreshing );

        WHEN( "the stopped one is made current again" )
        {
            openLogFile.makeSearchCurrent( first );

            THEN( "its auto-refresh is still suspended" )
            {
                REQUIRE( openLogFile.searchAutoRefresh().state() == AutoRefreshState::Static );
                REQUIRE( openLogFile.searchAutoRefresh().isAutoRefreshRequested() );
            }

            AND_WHEN( "Log Lines are added to the Log File" )
            {
                REQUIRE(
                    logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
                REQUIRE( logFile.observer.waitLoads( 2 ) );

                THEN( "it does not continue over them" )
                {
                    const auto state = first->searchState();
                    REQUIRE_FALSE( state.isContinuation );
                    REQUIRE( state.endLine == LineNumber( FirstLineCount ) );
                    REQUIRE( state.matchCount == fizzCount( FirstLineCount ) );
                }
            }

            AND_WHEN( "the other one is made current again" )
            {
                openLogFile.makeSearchCurrent( second );

                THEN( "it is auto-refreshed still" )
                {
                    REQUIRE( openLogFile.searchAutoRefresh().state()
                             == AutoRefreshState::Autorefreshing );
                }
            }
        }
    }

    GIVEN( "two Searches that have run" )
    {
        openLogFile.setAutoRefresh( true );
        openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );
        const auto first = openLogFile.filteredData();
        const auto second = openLogFile.startAnotherSearch();
        openLogFile.requestSearch( RegularExpressionPattern( "buzz" ) );
        REQUIRE( logFile.waitSearchSettled() );

        // What a Search found, and over which Log Lines.
        const auto found = []( const std::shared_ptr<LogFilteredData>& search ) {
            const auto state = search->searchState();
            return std::tuple( state.phase, state.pattern.pattern, state.startLine, state.endLine,
                               state.matchCount, state.isContinuation );
        };
        const auto firstFound = found( first );
        const auto secondFound = found( second );

        WHEN( "they are made current in turn, the Log File unchanged" )
        {
            openLogFile.makeSearchCurrent( first );
            openLogFile.makeSearchCurrent( second );
            openLogFile.makeSearchCurrent( first );
            REQUIRE_FALSE(
                waitUiState( [ & ] { return logFile.observer.loads.size() > 1; }, 100 ) );

            THEN( "neither is requested, and both keep what they found" )
            {
                REQUIRE( found( first ) == firstFound );
                REQUIRE( found( second ) == secondFound );
                REQUIRE( openLogFile.searchAutoRefresh().state()
                         == AutoRefreshState::Autorefreshing );
            }
        }

        WHEN( "the Log File is reloaded, and the kept one is made current" )
        {
            openLogFile.reload();
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            openLogFile.makeSearchCurrent( first );

            THEN( "no Search is followed: a reload left none active, kept or current" )
            {
                REQUIRE( openLogFile.searchAutoRefresh().state() == AutoRefreshState::NoSearch );
                REQUIRE( openLogFile.searchAutoRefresh().isAutoRefreshRequested() );
            }

            AND_WHEN( "Log Lines are added to the Log File" )
            {
                REQUIRE(
                    logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
                REQUIRE( logFile.observer.waitLoads( 3 ) );

                THEN( "it does not continue over the reloaded Log File" )
                {
                    REQUIRE_FALSE( logFile.observer.loads.back().searchRestarted );
                    REQUIRE_FALSE( first->searchState().isContinuation );
                    REQUIRE( first->searchState().endLine == LineNumber( FirstLineCount ) );
                }
            }
        }
    }
}

SCENARIO( "Marks are put on a Log File through its Open Log File", "[openlogfile][marks]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "marks.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    using LineTypeFlags = AbstractLogData::LineTypeFlags;

    THEN( "no Log Line is marked at first" )
    {
        REQUIRE( logFile.openLogFile.marks().isEmpty() );
        REQUIRE_FALSE( logFile.openLogFile.lineType( 3_lnum ).testFlag( LineTypeFlags::Mark ) );
    }

    WHEN( "a Mark is added" )
    {
        logFile.openLogFile.addMark( 3_lnum );

        THEN( "the Log Line is marked" )
        {
            REQUIRE( logFile.openLogFile.marks() == QList<LineNumber>{ 3_lnum } );
            REQUIRE( logFile.openLogFile.lineType( 3_lnum ).testFlag( LineTypeFlags::Mark ) );
        }

        AND_WHEN( "it is toggled, and another Log Line too" )
        {
            logFile.openLogFile.toggleMark( 3_lnum );
            logFile.openLogFile.toggleMark( 7_lnum );

            THEN( "the first is no longer marked, the other is" )
            {
                REQUIRE( logFile.openLogFile.marks() == QList<LineNumber>{ 7_lnum } );
                REQUIRE_FALSE(
                    logFile.openLogFile.lineType( 3_lnum ).testFlag( LineTypeFlags::Mark ) );
            }
        }

        AND_WHEN( "the Marks are cleared" )
        {
            logFile.openLogFile.clearMarks();

            THEN( "no Log Line is marked" )
            {
                REQUIRE( logFile.openLogFile.marks().isEmpty() );
            }
        }
    }

    WHEN( "a Search found its Matches" )
    {
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );

        THEN( "the line type tells a Match from a Log Line that did not match" )
        {
            REQUIRE( logFile.openLogFile.lineType( 3_lnum ).testFlag( LineTypeFlags::Match ) );
            REQUIRE_FALSE(
                logFile.openLogFile.lineType( 4_lnum ).testFlag( LineTypeFlags::Match ) );
            REQUIRE( logFile.openLogFile.matchCount() == fizzCount( FirstLineCount ) );
            REQUIRE( logFile.openLogFile.displayedLineCount() == fizzCount( FirstLineCount ) );
        }
    }
}

SCENARIO( "An Open Log File tells when its Search Limits change", "[openlogfile][limits]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "limits.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    using Limits = std::pair<LineNumber, LineNumber>;

    THEN( "the first load tells them as the whole Log File" )
    {
        REQUIRE( logFile.observer.searchLimits
                 == std::vector{ Limits{ 0_lnum, LineNumber( FirstLineCount ) } } );
    }

    WHEN( "they are narrowed, and set the same once more" )
    {
        logFile.openLogFile.setSearchLimits( 5_lnum, 20_lnum );
        logFile.openLogFile.setSearchLimits( 5_lnum, 20_lnum );

        THEN( "the narrowed Limits are told once" )
        {
            REQUIRE( logFile.observer.searchLimits
                     == std::vector{ Limits{ 0_lnum, LineNumber( FirstLineCount ) },
                                     Limits{ 5_lnum, 20_lnum } } );
        }

        AND_WHEN( "Log Lines are added to the Log File" )
        {
            REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "nothing more is told: they stay as set" )
            {
                REQUIRE( logFile.observer.searchLimits.size() == 2 );
            }
        }
    }

    WHEN( "Log Lines are added to the Log File while the Limits are the whole of it" )
    {
        REQUIRE( logFile.fileWatch->grow( path, logLines( FirstLineCount, FirstLineCount ) ) );
        REQUIRE( logFile.observer.waitLoads( 2 ) );

        THEN( "the Limits that follow its end are told" )
        {
            REQUIRE( logFile.observer.searchLimits.back()
                     == Limits{ 0_lnum, LineNumber( 2 * FirstLineCount ) } );
        }
    }
}

SCENARIO( "An Open Log File tells the facts of its Log File", "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "facts.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    THEN( "its Log Lines, its size and when it was last written" )
    {
        const QFileInfo info( path );
        REQUIRE( logFile.openLogFile.lineCount() == LinesCount( FirstLineCount ) );
        REQUIRE( logFile.openLogFile.fileSize() == info.size() );
        REQUIRE( logFile.openLogFile.lastModified() == info.lastModified() );
    }
}

SCENARIO( "An Open Log File follows a Log File replaced under its name", "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "rotated.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );
    logFile.openLogFile.filteredData()->addMark( 1_lnum );

    WHEN( "another Log File is put under its name" )
    {
        constexpr auto ReplacementLineCount = 10;
        constexpr auto ReplacementFirstNumber = 1000;
        REQUIRE( logFile.fileWatch->replace(
            path, logLines( ReplacementLineCount, ReplacementFirstNumber ) ) );
        REQUIRE( waitUiState( [ & ] { return logFile.observer.truncations > 0; }, 30000 ) );
        REQUIRE( waitUiState(
            [ & ] {
                return logFile.observer.loads.size() >= 2
                       && logFile.nbLines() == LinesCount( ReplacementLineCount );
            },
            30000 ) );

        THEN( "it is taken as truncated and the new Log File is loaded" )
        {
            REQUIRE( logFile.marks().isEmpty() );
            REQUIRE(
                logFile.openLogFile.logData()->getLineString( 0_lnum ).contains( "line 001000" ) );
        }

        AND_WHEN( "the new Log File grows" )
        {
            const auto loadsBefore = logFile.observer.loads.size();
            REQUIRE( logFile.fileWatch->grow(
                path, logLines( 5, ReplacementFirstNumber + ReplacementLineCount ) ) );
            REQUIRE( logFile.observer.waitLoads( loadsBefore + 1 ) );

            THEN( "the Log Lines added to it are loaded" )
            {
                REQUIRE( logFile.nbLines() == LinesCount( ReplacementLineCount + 5 ) );
                REQUIRE( logFile.openLogFile.logData()->getLineString( 14_lnum ).contains(
                    "line 001014" ) );
            }
        }
    }
}

#ifndef Q_OS_WIN
// Named pipes live in the file system on these platforms (#1086). Nothing
// writes to them here: opening one to read would block for good.
SCENARIO( "An Open Log File refuses what is not seekable without opening it", "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "app.log" );

    GIVEN( "a named pipe nothing writes to, a link to one, a folder and a device" )
    {
        const auto pipe = directory.filePath( "pipe" );
        REQUIRE( ::mkfifo( QFile::encodeName( pipe ).constData(), 0600 ) == 0 );
        const auto link = directory.filePath( "link" );
        REQUIRE( QFile::link( pipe, link ) );

        for ( const auto& notSeekable :
              { pipe, link, directory.path(), QStringLiteral( "/dev/null" ) } ) {
            CAPTURE( notSeekable.toStdString() );
            OpenedLogFile logFile( notSeekable );
            REQUIRE( logFile.observer.waitLoads( 1 ) );

            const auto& load = logFile.observer.loads.front();
            CHECK( load.status == LoadingStatus::NotSeekable );
            CHECK( load.failure.contains( notSeekable ) );
            CHECK( load.failure.contains( "not a regular file" ) );
            CHECK( logFile.nbLines() == 0_lcount );
        }
    }

    GIVEN( "an open Log File whose name a named pipe took" )
    {
        REQUIRE( writeLogFile( path, FirstLineCount ) );
        OpenedLogFile logFile( path );
        REQUIRE( logFile.observer.waitLoads( 1 ) );
        REQUIRE( logFile.observer.loads.front().status == LoadingStatus::Successful );
        REQUIRE( QFile::remove( path ) );
        REQUIRE( ::mkfifo( QFile::encodeName( path ).constData(), 0600 ) == 0 );

        WHEN( "it is reloaded" )
        {
            logFile.openLogFile.reload();
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "the load tells so" )
            {
                CHECK( logFile.observer.loads.back().status == LoadingStatus::NotSeekable );
            }
        }

        WHEN( "the change on disk is noticed" )
        {
            Q_EMIT logFile.fileWatch->fileChanged( path );
            REQUIRE( logFile.observer.waitLoads( 2 ) );

            THEN( "the load tells so" )
            {
                CHECK( logFile.observer.loads.back().status == LoadingStatus::NotSeekable );
            }
        }
    }
}
#endif

SCENARIO( "An Open Log File has its Log File watched from its first load until it is closed",
          "[openlogfile][filewatch]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "watched.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    const auto policies = testSettingsPolicies();
    const auto fileWatch = std::make_shared<FakeFileWatch>();
    auto openLogFile = std::make_unique<OpenLogFile>(
        policies.indexing, policies.search, policies.fileAccess, policies.decoding,
        RecognitionPolicy{ .enabled = true }, catalogRecognizingTheLogLines(), fileWatch );
    Observer observer( *openLogFile );

    THEN( "nothing is watched before it has loaded" )
    {
        openLogFile->open( path );
        REQUIRE( fileWatch->watchedFiles().empty() );
    }

    GIVEN( "it has loaded" )
    {
        openLogFile->open( path );
        REQUIRE( observer.waitLoads( 1 ) );

        THEN( "its Log File is watched" )
        {
            REQUIRE( fileWatch->watchedFiles() == std::vector<QString>{ path } );
        }

        WHEN( "it is closed" )
        {
            openLogFile.reset();

            THEN( "its Log File is no longer watched" )
            {
                REQUIRE( fileWatch->watchedFiles().empty() );
            }
        }

        WHEN( "it is closed while a change it was told of is still on its way" )
        {
            REQUIRE( fileWatch->grow( path, logLines( 5, FirstLineCount ) ) );
            openLogFile.reset();

            THEN( "the change reaches nothing, and its Log File is no longer watched" )
            {
                QCoreApplication::processEvents();
                REQUIRE_FALSE( waitUiState( [ & ] { return observer.loads.size() > 1; }, 500 ) );
                REQUIRE( fileWatch->watchedFiles().empty() );
            }
        }

        WHEN( "a change to another watched file is reported" )
        {
            const auto otherPath = directory.filePath( "other.log" );
            REQUIRE( writeLogFile( otherPath, 5 ) );
            fileWatch->addFile( otherPath );
            REQUIRE( fileWatch->reportChange( otherPath ) );

            THEN( "its Log File is not loaded again" )
            {
                REQUIRE_FALSE( waitUiState( [ & ] { return observer.loads.size() > 1; }, 500 ) );
                REQUIRE( openLogFile->logData()->getNbLine() == LinesCount( FirstLineCount ) );
            }
        }
    }
}

// A Log File written to while its first load runs, before it is watched, is
// checked once it is: no watcher reports that change (#629).
SCENARIO( "An Open Log File loads what was written to its Log File before it was watched",
          "[openlogfile][filewatch]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "written_while_loading.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    logFile.fileWatch->whenFirstAdded = []( const QString& fileName ) {
        QFile file( fileName );
        REQUIRE( file.open( QIODevice::WriteOnly | QIODevice::Append ) );
        const auto added = logLines( 5, FirstLineCount );
        REQUIRE( file.write( added ) == added.size() );
    };

    REQUIRE( logFile.observer.waitLoads( 1 ) );
    REQUIRE( waitUiState(
        [ & ] {
            return logFile.openLogFile.logData()->getNbLine() == LinesCount( FirstLineCount + 5 );
        },
        10'000 ) );
}

// The check once it is watched finds nothing to load then (#629).
SCENARIO( "An Open Log File does not load again a Log File that did not change before it was "
          "watched",
          "[openlogfile][filewatch]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "unchanged_while_loading.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    int unchangedChecks = 0;
    QObject::connect( logFile.openLogFile.logData().get(), &LogData::fileUnchanged,
                      [ &unchangedChecks ] { ++unchangedChecks; } );

    REQUIRE( logFile.observer.waitLoads( 1 ) );
    // The Log File was checked once it was watched, and found as it was.
    REQUIRE( waitUiState( [ & ] { return unchangedChecks >= 1; }, 10'000 ) );
    REQUIRE_FALSE( waitUiState( [ & ] { return logFile.observer.loads.size() > 1; }, 500 ) );
    REQUIRE( logFile.nbLines() == LinesCount( FirstLineCount ) );
}

// A Log File whose writer has ended -- a command's output, standard input --
// grows no more: it is loaded as it is and no longer watched (#575).
SCENARIO( "An Open Log File stops watching its Log File once what it holds is loaded",
          "[openlogfile][filewatch]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "ended.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    int stops = 0;
    QObject::connect( &logFile.openLogFile, &OpenLogFile::watchingStopped,
                      [ &stops ] { ++stops; } );

    const auto appendUnreported = [ &path ]( int count, int firstNumber ) {
        QFile file( path );
        REQUIRE( file.open( QIODevice::WriteOnly | QIODevice::Append ) );
        const auto added = logLines( count, firstNumber );
        REQUIRE( file.write( added ) == added.size() );
    };

    GIVEN( "it has loaded, and its last Log Lines were written without a change heard of" )
    {
        REQUIRE( logFile.observer.waitLoads( 1 ) );
        REQUIRE( waitUiState( [ & ] { return logFile.fileWatch->isWatched( path ); }, 10'000 ) );
        appendUnreported( 5, FirstLineCount );

        WHEN( "it is told to stop watching" )
        {
            logFile.openLogFile.stopWatching();

            THEN( "the last Log Lines are loaded, then it says it stopped, and nothing watches" )
            {
                REQUIRE( waitUiState( [ & ] { return stops == 1; }, 10'000 ) );
                REQUIRE( logFile.nbLines() == LinesCount( FirstLineCount + 5 ) );
                REQUIRE( logFile.fileWatch->watchedFiles().empty() );

                AND_THEN( "it is not watched again, and says it only once" )
                {
                    logFile.openLogFile.stopWatching();
                    logFile.openLogFile.reload();
                    REQUIRE( logFile.observer.waitLoads( logFile.observer.loads.size() + 1 ) );
                    QCoreApplication::processEvents();
                    REQUIRE( logFile.fileWatch->watchedFiles().empty() );
                    REQUIRE( stops == 1 );
                }
            }
        }
    }

    GIVEN( "it is told to stop watching before its first load has finished" )
    {
        logFile.openLogFile.stopWatching();

        THEN( "it loads the Log File, says it stopped, and never watches it" )
        {
            REQUIRE( waitUiState( [ & ] { return stops == 1; }, 10'000 ) );
            REQUIRE( logFile.nbLines() == LinesCount( FirstLineCount ) );
            REQUIRE( logFile.fileWatch->watchedFiles().empty() );
        }
    }
}

// What the Search Set decides for the Searches waiting for the first load --
// which wait, which are held and released, which are dropped, which one runs
// as the current Search -- searchset_test.cpp checks with fake Searches. The
// cases below wire each of those decisions once to a Log File that loads.

SCENARIO( "A Search requested while the Log File loads runs once it has loaded",
          "[openlogfile][pendingsearch]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "loading.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    // Opened here, and the Search requested right after: nothing has been
    // loaded yet, as a load is only followed from the event loop.
    OpenedLogFile logFile( path );

    GIVEN( "a Search requested before the first load has finished" )
    {
        const auto requested
            = logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );

        THEN( "it is not run over the Log Lines not loaded yet" )
        {
            REQUIRE( requested.phase != Phase::InvalidPattern );
            REQUIRE( logFile.observer.searchStates.empty() );
            REQUIRE( logFile.searchState().phase == Phase::Idle );
        }

        WHEN( "the Log File has loaded" )
        {
            REQUIRE( logFile.observer.waitLoads( 1 ) );
            REQUIRE( logFile.waitSearchSettled() );

            THEN( "the Search ran over the whole Log File" )
            {
                const auto state = logFile.searchState();
                REQUIRE( state.phase == Phase::Complete );
                REQUIRE( state.startLine == 0_lnum );
                REQUIRE( state.endLine == LineNumber( FirstLineCount ) );
                REQUIRE( state.matchCount == fizzCount( FirstLineCount ) );
                REQUIRE( waitUiState( [ & ] {
                    return !logFile.observer.searchStates.empty()
                           && logFile.observer.searchStates.back().phase == Phase::Complete;
                } ) );
            }
        }
    }

    GIVEN( "an invalid pattern requested before the first load has finished" )
    {
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "(" ) );

        WHEN( "the Log File has loaded" )
        {
            REQUIRE( logFile.observer.waitLoads( 1 ) );

            THEN( "the invalid pattern is told, and no Search is active" )
            {
                REQUIRE( waitUiState( [ & ] {
                    return !logFile.observer.searchStates.empty()
                           && logFile.observer.searchStates.back().phase == Phase::InvalidPattern;
                } ) );
                REQUIRE_FALSE( logFile.observer.searchStates.back().errorString.isEmpty() );
                REQUIRE( logFile.openLogFile.searchAutoRefresh().state()
                         == AutoRefreshState::NoSearch );
            }
        }
    }

    GIVEN( "a Search requested before the first load, another one started, and the first one "
           "made current again" )
    {
        const auto first = logFile.openLogFile.filteredData();
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        logFile.openLogFile.startAnotherSearch();
        logFile.openLogFile.makeSearchCurrent( first );

        WHEN( "the Log File has loaded" )
        {
            REQUIRE( logFile.observer.waitLoads( 1 ) );

            THEN( "it runs as the current Search, followed by auto-refresh" )
            {
                REQUIRE( logFile.openLogFile.filteredData() == first );
                REQUIRE( logFile.waitSearchSettled() );
                REQUIRE( first->searchState().matchCount == fizzCount( FirstLineCount ) );
                REQUIRE( logFile.openLogFile.searchAutoRefresh().state()
                         != AutoRefreshState::NoSearch );
            }
        }
    }
}

SCENARIO( "The Searches waiting for the first load can be held beyond it until released",
          "[openlogfile][pendingsearch][session]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "held.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    auto& openLogFile = logFile.openLogFile;

    int heldChanges = 0;
    QObject::connect( &openLogFile, &OpenLogFile::searchesHeldNoLonger,
                      [ &heldChanges ] { ++heldChanges; } );

    const auto settled = []( const std::shared_ptr<LogFilteredData>& search ) {
        return waitUiState( [ & ] { return search->searchState().phase == Phase::Complete; },
                            30000 );
    };
    // Long enough for a Search over 30 Log Lines to have run, had it started.
    const auto staysIdle = []( const std::shared_ptr<LogFilteredData>& search ) {
        return !waitUiState( [ & ] { return search->searchState().phase != Phase::Idle; }, 300 );
    };

    GIVEN( "three Searches, as a restored Session rebuilds them, the second one current, held" )
    {
        const auto fizz = openLogFile.filteredData();
        const auto buzz = openLogFile.startAnotherSearch();
        const auto line = openLogFile.startAnotherSearch();
        openLogFile.makeSearchCurrent( buzz );
        openLogFile.requestKeptSearch( fizz, RegularExpressionPattern( "fizz" ) );
        openLogFile.requestKeptSearch( line, RegularExpressionPattern( "line 00001" ) );
        openLogFile.requestSearch( RegularExpressionPattern( "buzz" ) );

        openLogFile.holdWaitingSearches();

        WHEN( "the Log File has loaded" )
        {
            REQUIRE( logFile.observer.waitLoads( 1 ) );

            THEN( "none runs, and each one is still held" )
            {
                REQUIRE( staysIdle( fizz ) );
                REQUIRE( staysIdle( buzz ) );
                REQUIRE( staysIdle( line ) );
                REQUIRE( openLogFile.holdsSearches() );
                REQUIRE( openLogFile.isSearchHeld( fizz ) );
                REQUIRE( openLogFile.isSearchHeld( buzz ) );
                REQUIRE( openLogFile.isSearchHeld( line ) );
            }

            AND_WHEN( "they are released" )
            {
                heldChanges = 0;
                openLogFile.releaseHeldSearches();

                THEN( "every one runs over the whole Log File, the second one still current" )
                {
                    REQUIRE( heldChanges == 1 );
                    REQUIRE( settled( fizz ) );
                    REQUIRE( settled( buzz ) );
                    REQUIRE( settled( line ) );
                    REQUIRE( fizz->searchState().matchCount == fizzCount( FirstLineCount ) );
                    REQUIRE( buzz->searchState().matchCount
                             == LinesCount( FirstLineCount ) - fizzCount( FirstLineCount ) );
                    REQUIRE( line->searchState().matchCount == 10_lcount );
                    REQUIRE( openLogFile.filteredData() == buzz );
                    REQUIRE( openLogFile.searchAutoRefresh().state()
                             != AutoRefreshState::NoSearch );
                    REQUIRE_FALSE( openLogFile.isSearchHeld( fizz ) );
                    REQUIRE_FALSE( openLogFile.isSearchHeld( buzz ) );
                    REQUIRE_FALSE( openLogFile.isSearchHeld( line ) );
                    REQUIRE_FALSE( openLogFile.holdsSearches() );
                }
            }
        }
    }
}

namespace {

// Log Lines with non-ASCII text, written as UTF-8: read as UTF-8 they say
// "Grüße", read as ISO-8859-1 they do not. Every other one says "hit".
constexpr auto EncodedLineCount = 40;

QString encodedLine( int number )
{
    return QString( "%1: Grüße aus München, line %2" )
        .arg( number % 2 == 0 ? "hit" : "miss" )
        .arg( number, 6, 10, QChar( '0' ) );
}

bool writeUtf8LogFile( const QString& path )
{
    QFile file( path );
    if ( !file.open( QIODevice::WriteOnly | QIODevice::Truncate ) ) {
        return false;
    }
    QByteArray lines;
    for ( auto number = 0; number < EncodedLineCount; ++number ) {
        lines += encodedLine( number ).toUtf8() + '\n';
    }
    return file.write( lines ) == lines.size();
}

int mibOf( const char* encoding )
{
    return TextEncoding::forName( encoding )->mibEnum();
}

// The first Log Line as it reads in ISO-8859-1.
QString firstLineAsLatin1()
{
    return QString::fromLatin1( encodedLine( 0 ).toUtf8() );
}

struct EncodingObserver {
    explicit EncodingObserver( OpenLogFile& openLogFile )
    {
        QObject::connect( &openLogFile, &OpenLogFile::encodingChanged, [ this ] { ++changes; } );
    }

    int changes = 0;
};

} // namespace

SCENARIO( "An Open Log File reads its Log File in the Encoding detected unless one is chosen",
          "[openlogfile][encoding]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "encoded.log" );
    REQUIRE( writeUtf8LogFile( path ) );

    GIVEN( "no Encoding forced by the settings" )
    {
        OpenedLogFile logFile( path );
        EncodingObserver encoding( logFile.openLogFile );

        THEN( "none is chosen" )
        {
            REQUIRE_FALSE( logFile.openLogFile.chosenEncoding().has_value() );
        }

        WHEN( "the Log File has loaded" )
        {
            REQUIRE( logFile.observer.waitLoads( 1 ) );

            THEN( "it is read in the Encoding detected" )
            {
                REQUIRE( logFile.openLogFile.logData()->getDetectedEncoding() != nullptr );
                REQUIRE( logFile.openLogFile.encoding()->mibEnum()
                         == logFile.openLogFile.logData()->getDetectedEncoding()->mibEnum() );
                REQUIRE( logFile.openLogFile.encoding()->mibEnum() == mibOf( "UTF-8" ) );
                REQUIRE( logFile.openLogFile.logData()->getDisplayEncoding()->mibEnum()
                         == mibOf( "UTF-8" ) );
                REQUIRE( logFile.openLogFile.logData()->getLineString( 0_lnum )
                         == encodedLine( 0 ) );
                REQUIRE( encoding.changes == 1 );
            }

            AND_WHEN( "an Encoding is chosen" )
            {
                logFile.openLogFile.setEncoding( mibOf( "ISO-8859-1" ) );

                THEN( "it overrides the one detected" )
                {
                    REQUIRE( logFile.openLogFile.chosenEncoding() == mibOf( "ISO-8859-1" ) );
                    REQUIRE( logFile.openLogFile.encoding()->mibEnum() == mibOf( "ISO-8859-1" ) );
                    REQUIRE( logFile.openLogFile.logData()->getLineString( 0_lnum )
                             == firstLineAsLatin1() );
                    REQUIRE( encoding.changes == 2 );
                }

                AND_WHEN( "the one detected is asked for again" )
                {
                    logFile.openLogFile.setEncoding( std::nullopt );

                    THEN( "the Log File reads as it was detected" )
                    {
                        REQUIRE_FALSE( logFile.openLogFile.chosenEncoding().has_value() );
                        REQUIRE( logFile.openLogFile.logData()->getLineString( 0_lnum )
                                 == encodedLine( 0 ) );
                        REQUIRE( encoding.changes == 3 );
                    }
                }
            }

            AND_WHEN( "the Encoding it is read in already is chosen" )
            {
                logFile.openLogFile.setEncoding( mibOf( "UTF-8" ) );

                THEN( "nothing reads differently, and nothing is told" )
                {
                    REQUIRE( logFile.openLogFile.chosenEncoding() == mibOf( "UTF-8" ) );
                    REQUIRE( encoding.changes == 1 );
                }
            }
        }
    }

    GIVEN( "an Encoding forced by the settings" )
    {
        auto policies = testSettingsPolicies();
        policies.fileAccess.defaultEncodingMib = mibOf( "ISO-8859-1" );
        OpenLogFile openLogFile( policies.indexing, policies.search, policies.fileAccess,
                                 policies.decoding, RecognitionPolicy{}, nullptr, nullptr );
        Observer observer( openLogFile );
        openLogFile.open( path );

        THEN( "it is the one chosen from the start" )
        {
            REQUIRE( openLogFile.chosenEncoding() == mibOf( "ISO-8859-1" ) );
        }

        WHEN( "a Search is requested before the Log File has loaded" )
        {
            // "Grü" as it reads in ISO-8859-1; read as UTF-8, no Log Line has it.
            const auto pattern = "^hit: " + QString::fromLatin1( QString( "Grü" ).toUtf8() );
            openLogFile.requestSearch( RegularExpressionPattern( pattern ) );
            REQUIRE( observer.waitLoads( 1 ) );

            THEN( "it is reported once the Log File has loaded, over its Log Lines as they read in "
                  "the Encoding forced" )
            {
                REQUIRE( waitUiState( [ & ] {
                    return !observer.searchStates.empty()
                           && observer.searchStates.back().phase == Phase::Complete;
                } ) );
                const auto& state = observer.searchStates.back();
                REQUIRE( state.startLine == 0_lnum );
                REQUIRE( state.endLine == LineNumber( EncodedLineCount ) );
                REQUIRE( state.matchCount == LinesCount( EncodedLineCount / 2 ) );
            }
        }

        WHEN( "the Log File has loaded" )
        {
            REQUIRE( observer.waitLoads( 1 ) );

            THEN( "it is read in the Encoding forced, not in the one detected" )
            {
                REQUIRE( openLogFile.encoding()->mibEnum() == mibOf( "ISO-8859-1" ) );
                REQUIRE( openLogFile.logData()->getLineString( 0_lnum ) == firstLineAsLatin1() );
            }
        }
    }
}

namespace {

const auto Groesse = QStringLiteral( "Gr\u00f6\u00dfe" );

// German Log Lines ending in one that says "Größe", in ISO-8859-1: enough of
// them for the detector to tell a Latin encoding.
QByteArray latin1Lines()
{
    return QStringLiteral( "Die Gr\u00f6\u00dfe der \u00dcbertragung betr\u00e4gt 1024 Bytes\n"
                           "Gr\u00fc\u00dfe aus M\u00fcnchen, sch\u00f6ne Gr\u00fc\u00dfe\n"
                           "Der B\u00e4cker \u00f6ffnet um f\u00fcnf, die Stra\u00dfe ist "
                           "gro\u00df\n"
                           "Gr\u00f6\u00dfe\n" )
        .toLatin1();
}

} // namespace

SCENARIO( "An Open Log File of ASCII Log Lines reads what goes beyond ASCII as detected then",
          "[openlogfile][encoding]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "ascii.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    EncodingObserver encoding( logFile.openLogFile );
    REQUIRE( logFile.observer.waitLoads( 1 ) );
    REQUIRE( logFile.openLogFile.encoding()->mibEnum() == mibOf( "UTF-8" ) );
    const auto lastLine = [ &logFile ] {
        return logFile.openLogFile.logData()->getLineString(
            LineNumber( logFile.nbLines().get() - 1 ) );
    };

    WHEN( "Log Lines in ISO-8859-1 are added" )
    {
        REQUIRE( logFile.fileWatch->grow( path, latin1Lines() ) );
        REQUIRE( logFile.observer.waitLoads( 2 ) );

        THEN( "it reads them in the Encoding detected from them, and tells it changed" )
        {
            const auto* detected = logFile.openLogFile.encoding();
            INFO( "detected " << detected->name().toStdString() );
            REQUIRE( detected->mibEnum() != mibOf( "UTF-8" ) );
            REQUIRE( detected->mibEnum()
                     == logFile.openLogFile.logData()->getDetectedEncoding()->mibEnum() );
            REQUIRE( logFile.openLogFile.logData()->getDisplayEncoding()->mibEnum()
                     == detected->mibEnum() );
            REQUIRE_FALSE( logFile.openLogFile.chosenEncoding().has_value() );
            REQUIRE( lastLine() == Groesse );
            REQUIRE( encoding.changes == 2 );
        }
    }

    WHEN( "an Encoding is chosen, then a Log Line in UTF-8 is added" )
    {
        logFile.openLogFile.setEncoding( mibOf( "ISO-8859-1" ) );
        REQUIRE( logFile.fileWatch->grow( path, Groesse.toUtf8() + "\n" ) );
        REQUIRE( logFile.observer.waitLoads( 2 ) );

        THEN( "it is still read in the Encoding chosen" )
        {
            REQUIRE( logFile.openLogFile.chosenEncoding() == mibOf( "ISO-8859-1" ) );
            REQUIRE( logFile.openLogFile.encoding()->mibEnum() == mibOf( "ISO-8859-1" ) );
            REQUIRE( lastLine() == QString::fromLatin1( Groesse.toUtf8() ) );
        }
    }
}

SCENARIO( "Choosing another Encoding while a Search is shown reads its Log Lines anew",
          "[openlogfile][encoding]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "searched.log" );
    REQUIRE( writeUtf8LogFile( path ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );
    EncodingObserver encoding( logFile.openLogFile );

    logFile.openLogFile.requestSearch( RegularExpressionPattern( "^hit" ) );
    REQUIRE( logFile.waitSearchSettled() );
    REQUIRE( logFile.searchState().matchCount == LinesCount( EncodedLineCount / 2 ) );
    REQUIRE( logFile.openLogFile.filteredData()->getLineString( 0_lnum ) == encodedLine( 0 ) );

    WHEN( "another Encoding is chosen" )
    {
        logFile.openLogFile.setEncoding( mibOf( "ISO-8859-1" ) );

        THEN( "the Search's Log Lines read in it, and that they read differently is told" )
        {
            REQUIRE( logFile.openLogFile.filteredData()->getLineString( 0_lnum )
                     == firstLineAsLatin1() );
            REQUIRE( encoding.changes == 1 );
        }
    }

    WHEN( "the Search is kept, another one made current, and another Encoding chosen" )
    {
        const auto kept = logFile.openLogFile.filteredData();
        logFile.openLogFile.startAnotherSearch();
        logFile.openLogFile.setEncoding( mibOf( "ISO-8859-1" ) );

        THEN( "the kept Search's Log Lines read in it too" )
        {
            REQUIRE( kept->getLineString( 0_lnum ) == firstLineAsLatin1() );
            REQUIRE( encoding.changes == 1 );
        }
    }
}

SCENARIO( "After another Encoding is chosen, the same Search finds the Matches of the new reading",
          "[openlogfile][encoding]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "searched.log" );
    REQUIRE( writeUtf8LogFile( path ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    // Every Log Line says it in UTF-8; none does once read in ISO-8859-1.
    const RegularExpressionPattern greetings( "Grüße" );
    logFile.openLogFile.requestSearch( greetings );
    REQUIRE( logFile.waitSearchSettled() );
    REQUIRE( logFile.searchState().matchCount == LinesCount( EncodedLineCount ) );

    WHEN( "another Encoding is chosen and the same Search repeated" )
    {
        logFile.openLogFile.setEncoding( mibOf( "ISO-8859-1" ) );
        const auto requested = logFile.openLogFile.requestSearch( greetings );
        REQUIRE( logFile.waitSearchSettled() );

        THEN( "it runs again and finds the Log Lines as they read now" )
        {
            REQUIRE_FALSE( requested.fromCache );
            REQUIRE( logFile.searchState().matchCount == 0_lcount );
        }
    }

    WHEN( "the Search is kept, another Encoding chosen, and the kept Search repeated" )
    {
        const auto kept = logFile.openLogFile.filteredData();
        logFile.openLogFile.startAnotherSearch();
        logFile.openLogFile.setEncoding( mibOf( "ISO-8859-1" ) );
        logFile.openLogFile.makeSearchCurrent( kept );
        const auto requested = logFile.openLogFile.requestSearch( greetings );
        REQUIRE( logFile.waitSearchSettled() );

        THEN( "it runs again and finds the Log Lines as they read now" )
        {
            REQUIRE_FALSE( requested.fromCache );
            REQUIRE( kept->searchState().matchCount == 0_lcount );
        }
    }

    WHEN( "the same Search is repeated in the same Encoding" )
    {
        const auto requested = logFile.openLogFile.requestSearch( greetings );

        THEN( "it is served from the cache" )
        {
            REQUIRE( requested.fromCache );
            REQUIRE( logFile.searchState().matchCount == LinesCount( EncodedLineCount ) );
        }
    }
}

SCENARIO( "Search Limits stay as set when another Encoding has the Log File loaded anew",
          "[openlogfile][encoding]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "utf16.log" );
    {
        // Written as UTF-16LE with a byte order mark: read as UTF-8, its Log
        // Lines end elsewhere, so choosing UTF-8 loads it anew.
        QFile file( path );
        REQUIRE( file.open( QIODevice::WriteOnly | QIODevice::Truncate ) );
        const auto text = QString::fromUtf8( logLines( FirstLineCount ) );
        auto bytes = QByteArray( "\xFF\xFE", 2 );
        bytes += QByteArray( reinterpret_cast<const char*>( text.utf16() ),
                             text.size() * static_cast<qsizetype>( sizeof( char16_t ) ) );
        REQUIRE( file.write( bytes ) == bytes.size() );
    }

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );
    REQUIRE( logFile.openLogFile.encoding()->mibEnum() == TextEncoding::Utf16LEMib );
    REQUIRE( logFile.nbLines() == LinesCount( FirstLineCount ) );

    GIVEN( "narrowed Search Limits" )
    {
        const auto LimitsStart = LineNumber( 5 );
        const auto LimitsEnd = LineNumber( 20 );
        logFile.openLogFile.setSearchLimits( LimitsStart, LimitsEnd );

        WHEN( "an Encoding that splits the Log File into Log Lines differently is chosen" )
        {
            logFile.openLogFile.setEncoding( TextEncoding::Utf8Mib );
            REQUIRE( logFile.observer.waitLoads( 2 ) );
            REQUIRE_FALSE( logFile.observer.loads.back().onlyAppended );

            THEN( "the Search Limits stay as they were set" )
            {
                REQUIRE( logFile.openLogFile.searchStartLine() == LimitsStart );
                REQUIRE( logFile.openLogFile.searchEndLine() == LimitsEnd );
            }
        }
    }
}

SCENARIO( "A Log File truncated and written again to as many Log Lines is searched anew",
          "[openlogfile]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "rewritten.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );
    REQUIRE( logFile.observer.waitLoads( 1 ) );

    GIVEN( "an auto-refreshed Search" )
    {
        logFile.openLogFile.setAutoRefresh( true );
        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );
        REQUIRE( logFile.waitSearchSettled() );
        REQUIRE( logFile.searchState().matchCount == fizzCount( FirstLineCount ) );

        WHEN( "the Log File is cut short and written again with as many, shorter Log Lines, "
              "only the first of which says fizz" )
        {
            QByteArray lines = "fizz\n";
            for ( auto number = 1; number < FirstLineCount; ++number ) {
                lines += "buzz\n";
            }
            REQUIRE( logFile.fileWatch->truncate( path, lines ) );
            REQUIRE( waitUiState(
                [ & ] {
                    return !logFile.observer.loads.empty()
                           && logFile.observer.loads.back().searchRestarted;
                },
                30000 ) );
            REQUIRE( logFile.nbLines() == LinesCount( FirstLineCount ) );
            REQUIRE( logFile.waitSearchSettled() );

            THEN( "the Search starts again over what is there now, not from the cache" )
            {
                const auto state = logFile.searchState();
                REQUIRE_FALSE( state.fromCache );
                REQUIRE( state.endLine == LineNumber( FirstLineCount ) );
                REQUIRE( state.matchCount == 1_lcount );
            }
        }
    }
}

SCENARIO( "An Open Log File is heard by a host that registers no meta types",
          "[openlogfile][metatypes]" )
{
    // This runner registers none of the types the Open Log File and its log
    // data carry through their queued signals: the library does (#394).
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "unregistered.log" );
    REQUIRE( writeLogFile( path, FirstLineCount ) );

    OpenedLogFile logFile( path );

    THEN( "the types those signals carry are known to the meta type system by name" )
    {
        for ( const auto* name :
              { "LoadingStatus", "MonitoredFileStatus", "LinesCount", "LineNumber", "LineLength",
                "SearchId", "SearchSession::State", "OpenLogFile::LoadFinished" } ) {
            INFO( name );
            REQUIRE( QMetaType::fromName( name ).isValid() );
        }
    }

    WHEN( "the Log File has loaded and a Search runs over it" )
    {
        REQUIRE( logFile.observer.waitLoads( 1 ) );
        REQUIRE( logFile.observer.loads.front().status == LoadingStatus::Successful );

        logFile.openLogFile.requestSearch( RegularExpressionPattern( "fizz" ) );

        THEN( "the Search's progress is heard until it is complete" )
        {
            REQUIRE( waitUiState(
                [ & ] {
                    return !logFile.observer.searchStates.empty()
                           && logFile.observer.searchStates.back().phase == Phase::Complete;
                },
                30000 ) );
            const auto& complete = logFile.observer.searchStates.back();
            REQUIRE( complete.progress == 100 );
            REQUIRE( complete.matchCount == fizzCount( FirstLineCount ) );
        }
    }
}
