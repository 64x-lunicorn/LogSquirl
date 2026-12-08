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

// The View Set of a Log File, without the widget coordinating its panes and
// without the Search bar: what it is handed reaches every view in it, and a
// view added later -- a kept Search's Filtered View -- starts with all of it
// (#242).

#include "filteredview.h"
#include "logdata.h"
#include "logfileview.h"
#include "logfiltereddata.h"
#include "logpresentation.h"
#include "overview.h"
#include "quickfindpattern.h"
#include "regularexpressionpattern.h"
#include "test_policies.h"
#include "test_utils.h"
#include "viewset.h"

#include <QCoreApplication>
#include <QFont>
#include <QFontDatabase>
#include <QKeySequence>
#include <QPoint>
#include <QPointer>
#include <QShortcut>
#include <QString>
#include <QStringList>
#include <QTemporaryFile>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

struct ViewSetTest {};

template <>
struct AbstractLogView::access_by<ViewSetTest> {
    static const DecorationPolicy& decorationPolicy( const AbstractLogView& view )
    {
        return view.decorationSetup_.policy();
    }
    static const PresentationPolicy& presentationPolicy( const AbstractLogView& view )
    {
        return view.scrolling_.presentationPolicy();
    }
    static bool lineNumbersVisible( const AbstractLogView& view )
    {
        return view.lineNumbersVisible_;
    }
    static bool followAllowed( const AbstractLogView& view )
    {
        return view.scrolling_.followAllowed();
    }
    static const std::vector<QStringList>& colorLabels( const AbstractLogView& view )
    {
        return view.colorLabelWords_;
    }
    static std::pair<LineNumber, LineNumber> searchLimits( const AbstractLogView& view )
    {
        return { view.searchStart_, view.searchEnd_ };
    }
    static const QString& searchPattern( const AbstractLogView& view )
    {
        return view.searchPattern_.pattern;
    }
    // Counts each time the view was told to read the Log Lines it shows again.
    static uint64_t linesReadAgain( const AbstractLogView& view )
    {
        return view.viewportGeneration_;
    }
};

namespace {

using ViewAccess = AbstractLogView::access_by<ViewSetTest>;

// A Presentation that keeps what it was handed last, told as every view is.
class RecordingPresentation final : public LogFileView, public LogPresentation {
public:
    QString selectedText() const override
    {
        return {};
    }
    OptionalLineNumber logLineAt( const QPoint& ) const override
    {
        return {};
    }
    bool canShowLogLine( LineNumber ) const override
    {
        return true;
    }
    void showLogLine( LineNumber ) override {}
    void showLogLinePortion( LineNumber, LinesCount, LineColumn, LineLength ) override {}
    void updateDecorations() override
    {
        ++decorationUpdates;
    }
    void rereadLogLines() override
    {
        ++rereads;
    }
    void applyValueNamesChange() override
    {
        ++valueNamesChanges;
    }
    void updateFont( const QFont& newFont ) override
    {
        font = newFont;
    }
    void setDecorationPolicy( const DecorationPolicy& policy ) override
    {
        decorationPolicy = policy;
    }
    void setPresentationPolicy( const PresentationPolicy& policy ) override
    {
        presentationPolicy = policy;
    }
    void allowFollowMode( bool allow ) override
    {
        followAllowed = allow;
    }
    void followSet( bool follow ) override
    {
        follows = follow;
    }
    void setColorLabels( const std::vector<QStringList>& labels ) override
    {
        colorLabels = labels;
    }
    void setSearchLimits( LineNumber startLine, LineNumber endLine ) override
    {
        searchLimits = std::make_pair( startLine, endLine );
    }
    void setSearchPattern( const RegularExpressionPattern& pattern ) override
    {
        searchPattern = pattern.pattern;
    }
    void setCurrentSearch( const LogFilteredData* search ) override
    {
        currentSearch = search;
    }
    void saveSelectedTo( const QString& ) override {}
    void registerShortcuts() override
    {
        ++shortcutRegistrations;
    }

    int valueNamesChanges = 0;
    std::optional<DecorationPolicy> decorationPolicy;
    std::optional<PresentationPolicy> presentationPolicy;
    std::optional<bool> followAllowed;
    std::optional<bool> follows;
    std::optional<QFont> font;
    std::optional<std::vector<QStringList>> colorLabels;
    std::optional<std::pair<LineNumber, LineNumber>> searchLimits;
    std::optional<QString> searchPattern;
    std::optional<const LogFilteredData*> currentSearch;
    int decorationUpdates = 0;
    int rereads = 0;
    int shortcutRegistrations = 0;
};

// What a Log File's views are shown under, none of it what a view starts with.
DecorationPolicy handedDecorationPolicy()
{
    return DecorationPolicy{ .mainSearchHighlight = true,
                             .variateMainSearchHighlight = true,
                             .mainSearchBackColor = QColor{ 0x12, 0x34, 0x56 },
                             .quickFindBackColor = QColor{ 0x65, 0x43, 0x21 } };
}

PresentationPolicy handedPresentationPolicy()
{
    auto policy = testSettingsPolicies().presentation;
    policy.fastScrollEnabled = true;
    policy.fastScrollMultiplier = 7;
    policy.mainLineNumbersVisible = false;
    policy.filteredLineNumbersVisible = true;
    return policy;
}

QFont handedFont()
{
    auto font = QFontDatabase::systemFont( QFontDatabase::FixedFont );
    font.setPointSize( 23 );
    return font;
}

ViewSet::ColorLabels handedColorLabels()
{
    auto labels = ViewSet::ColorLabels( ViewSet::ColorLabelCount );
    labels[ 0 ] << QStringLiteral( "warning" );
    labels[ 4 ] << QStringLiteral( "timeout" ) << QStringLiteral( "retry" );
    return labels;
}

const std::pair<LineNumber, LineNumber> HandedSearchLimits{ 3_lnum, 8_lnum };

// Hands every piece of state to the View Set.
void handEverything( ViewSet& viewSet )
{
    viewSet.setDecorationPolicy( handedDecorationPolicy() );
    viewSet.setPresentationPolicy( handedPresentationPolicy() );
    viewSet.setFollowAllowed( false );
    viewSet.setFont( handedFont() );
    viewSet.setColorLabels( handedColorLabels() );
    viewSet.setSearchLimits( HandedSearchLimits.first, HandedSearchLimits.second );
}

// The Log File every Filtered View here shows the Matches of.
struct LogFile {
    SettingsPolicies policies = testSettingsPolicies();
    LogData logData{ policies.indexing, policies.search, policies.fileAccess, policies.decoding };
    QuickFindPattern quickFindPattern;

    // What a kept Search adds: a Filtered View of Matches of its own.
    struct Search {
        std::unique_ptr<LogFilteredData> matches;
        std::unique_ptr<FilteredView> view;
    };

    Search newSearch()
    {
        Search search;
        search.matches = logData.getNewFilteredData();
        search.view
            = std::make_unique<FilteredView>( search.matches.get(), &quickFindPattern, false );
        return search;
    }
};

// The shortcuts a view answers to now.
//
// A shortcut released is only deleted later, and is counted until then: a key
// listed twice for the view -- the platform's standard bindings can repeat a
// key the defaults list explicitly, as they do on Linux -- releases the
// shortcut registered for it first. So the shortcuts released are deleted
// before they are counted.
std::vector<QPointer<QShortcut>> shortcutsOf( const QObject& view )
{
    QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );

    std::vector<QPointer<QShortcut>> shortcuts;
    for ( auto* shortcut : view.findChildren<QShortcut*>() ) {
        shortcuts.emplace_back( shortcut );
    }
    return shortcuts;
}

// The key sequences of the shortcuts a view answers to now, sorted.
QStringList shortcutKeysOf( const QObject& view )
{
    QStringList keys;
    for ( const auto& shortcut : shortcutsOf( view ) ) {
        keys.append( shortcut->key().toString() );
    }
    keys.sort();
    return keys;
}

// Whether a Filtered View shows the font, as it would draw in it.
bool drawsIn( const FilteredView& view, const QFont& font )
{
    return view.font().pointSize() == font.pointSize();
}

} // namespace

SCENARIO( "A Filtered View added to the View Set starts with everything it holds", "[viewset]" )
{
    LogFile logFile;
    ViewSet viewSet;

    GIVEN( "a View Set handed every piece of state, with a Filtered View already in it" )
    {
        auto first = logFile.newSearch();
        viewSet.addFilteredView( first.view.get() );
        handEverything( viewSet );

        WHEN( "a Search is kept and its Filtered View added" )
        {
            auto kept = logFile.newSearch();
            REQUIRE_FALSE( ViewAccess::decorationPolicy( *kept.view ) == handedDecorationPolicy() );
            viewSet.addFilteredView( kept.view.get() );

            THEN( "it starts with the Decoration Policy" )
            {
                REQUIRE( ViewAccess::decorationPolicy( *kept.view ) == handedDecorationPolicy() );
            }

            THEN( "it starts with the Presentation Policy, and the Filtered View's line numbers" )
            {
                REQUIRE( ViewAccess::presentationPolicy( *kept.view )
                         == handedPresentationPolicy() );
                REQUIRE( ViewAccess::lineNumbersVisible( *kept.view ) );
            }

            THEN( "it starts with the font" )
            {
                REQUIRE( drawsIn( *kept.view, handedFont() ) );
            }

            THEN( "it starts with following not allowed" )
            {
                REQUIRE_FALSE( ViewAccess::followAllowed( *kept.view ) );
            }

            THEN( "it starts with the Color Labels" )
            {
                REQUIRE( ViewAccess::colorLabels( *kept.view ) == handedColorLabels() );
            }

            THEN( "it starts with the Search Limits" )
            {
                REQUIRE( ViewAccess::searchLimits( *kept.view ) == HandedSearchLimits );
            }
        }
    }
}

SCENARIO( "A Presentation added to the View Set starts with everything it holds", "[viewset]" )
{
    ViewSet viewSet;

    GIVEN( "a View Set handed every piece of state" )
    {
        handEverything( viewSet );

        WHEN( "a Presentation is added" )
        {
            RecordingPresentation presentation;
            viewSet.addPresentation( &presentation );

            THEN( "it starts with all of it" )
            {
                REQUIRE( presentation.decorationPolicy == handedDecorationPolicy() );
                REQUIRE( presentation.presentationPolicy == handedPresentationPolicy() );
                REQUIRE( presentation.followAllowed == false );
                REQUIRE( presentation.font == handedFont() );
                REQUIRE( presentation.colorLabels == handedColorLabels() );
                REQUIRE( presentation.searchLimits == HandedSearchLimits );
            }
        }
    }

    GIVEN( "a View Set handed no font and no Search Limits" )
    {
        WHEN( "a Presentation is added" )
        {
            RecordingPresentation presentation;
            viewSet.addPresentation( &presentation );

            THEN( "it keeps its own font and Search Limits, and may follow" )
            {
                REQUIRE_FALSE( presentation.font.has_value() );
                REQUIRE_FALSE( presentation.searchLimits.has_value() );
                REQUIRE( presentation.followAllowed == true );
            }
        }
    }
}

SCENARIO( "What the View Set is handed reaches every view in it", "[viewset]" )
{
    LogFile logFile;
    ViewSet viewSet;

    GIVEN( "a View Set with both Presentations and the Filtered Views of two Searches" )
    {
        RecordingPresentation textView;
        RecordingPresentation tableView;
        auto current = logFile.newSearch();
        auto kept = logFile.newSearch();
        viewSet.addPresentation( &textView );
        viewSet.addPresentation( &tableView );
        viewSet.addFilteredView( kept.view.get() );
        viewSet.addFilteredView( current.view.get() );

        WHEN( "every piece of state is handed to it" )
        {
            handEverything( viewSet );

            THEN( "both Presentations show all of it" )
            {
                for ( const auto* presentation : { &textView, &tableView } ) {
                    REQUIRE( presentation->decorationPolicy == handedDecorationPolicy() );
                    REQUIRE( presentation->presentationPolicy == handedPresentationPolicy() );
                    REQUIRE( presentation->followAllowed == false );
                    REQUIRE( presentation->font == handedFont() );
                    REQUIRE( presentation->colorLabels == handedColorLabels() );
                    REQUIRE( presentation->searchLimits == HandedSearchLimits );
                }
            }

            THEN( "both Filtered Views show all of it, the kept Search's included" )
            {
                for ( const auto* view : { kept.view.get(), current.view.get() } ) {
                    REQUIRE( ViewAccess::decorationPolicy( *view ) == handedDecorationPolicy() );
                    REQUIRE( ViewAccess::presentationPolicy( *view )
                             == handedPresentationPolicy() );
                    REQUIRE( ViewAccess::lineNumbersVisible( *view ) );
                    REQUIRE_FALSE( ViewAccess::followAllowed( *view ) );
                    REQUIRE( drawsIn( *view, handedFont() ) );
                    REQUIRE( ViewAccess::colorLabels( *view ) == handedColorLabels() );
                    REQUIRE( ViewAccess::searchLimits( *view ) == HandedSearchLimits );
                }
            }
        }

        WHEN( "the Highlighter Sets change" )
        {
            viewSet.setColorLabels( handedColorLabels() );
            textView.colorLabels.reset();
            viewSet.applyHighlighterSetChange();

            THEN( "the Presentations repaint, handed the Color Labels again" )
            {
                REQUIRE( textView.decorationUpdates == 1 );
                REQUIRE( tableView.decorationUpdates == 1 );
                REQUIRE( textView.colorLabels == handedColorLabels() );
            }
        }

        WHEN( "the Value Names changed" )
        {
            viewSet.applyValueNamesChange();

            THEN( "both Presentations are told" )
            {
                REQUIRE( textView.valueNamesChanges == 1 );
                REQUIRE( tableView.valueNamesChanges == 1 );
            }
        }

        WHEN( "the Log File's Decoding Policy is replaced" )
        {
            viewSet.rereadLogLines();

            THEN( "both Presentations read their Log Lines again" )
            {
                REQUIRE( textView.rereads == 1 );
                REQUIRE( tableView.rereads == 1 );
            }
        }

        WHEN( "the shortcuts are registered anew" )
        {
            viewSet.registerShortcuts();
            const auto keptShortcuts = shortcutsOf( *kept.view );
            const auto keptShortcutKeys = shortcutKeysOf( *kept.view );
            const auto currentShortcuts = shortcutsOf( *current.view );

            THEN( "both Presentations register theirs" )
            {
                REQUIRE( textView.shortcutRegistrations == 1 );
                REQUIRE( tableView.shortcutRegistrations == 1 );
            }

            THEN( "both Filtered Views answer to them, the kept Search's included" )
            {
                REQUIRE_FALSE( keptShortcuts.empty() );
                REQUIRE_FALSE( currentShortcuts.empty() );
            }

            AND_WHEN( "they are registered anew once more" )
            {
                viewSet.registerShortcuts();
                const auto keptShortcutKeysAgain = shortcutKeysOf( *kept.view );

                THEN( "the kept Search's Filtered View let the ones before go, and answers to "
                      "the same keys" )
                {
                    REQUIRE(
                        std::none_of( keptShortcuts.cbegin(), keptShortcuts.cend(),
                                      []( const auto& shortcut ) { return !shortcut.isNull(); } ) );
                    REQUIRE( keptShortcutKeysAgain == keptShortcutKeys );
                    // One shortcut for each key: none registered twice is left.
                    REQUIRE( std::adjacent_find( keptShortcutKeysAgain.cbegin(),
                                                 keptShortcutKeysAgain.cend() )
                             == keptShortcutKeysAgain.cend() );
                }
            }
        }

        WHEN( "the kept Search's tab is closed and state is handed on" )
        {
            kept.view.reset();
            viewSet.setSearchLimits( HandedSearchLimits.first, HandedSearchLimits.second );
            viewSet.setFont( handedFont() );

            THEN( "the Filtered View left still shows it" )
            {
                REQUIRE( ViewAccess::searchLimits( *current.view ) == HandedSearchLimits );
                REQUIRE( drawsIn( *current.view, handedFont() ) );
            }

            AND_WHEN( "another Search is kept" )
            {
                auto another = logFile.newSearch();
                viewSet.addFilteredView( another.view.get() );

                THEN( "its Filtered View starts with the Search Limits too" )
                {
                    REQUIRE( ViewAccess::searchLimits( *another.view ) == HandedSearchLimits );
                }
            }
        }
    }
}

SCENARIO( "The View Set owns follow for every view of the Log File", "[viewset][follow]" )
{
    LogFile logFile;
    ViewSet viewSet;

    GIVEN( "a View Set with both Presentations and the Filtered Views of two Searches" )
    {
        RecordingPresentation textView;
        RecordingPresentation tableView;
        auto current = logFile.newSearch();
        auto kept = logFile.newSearch();
        viewSet.addPresentation( &textView );
        viewSet.addPresentation( &tableView );
        viewSet.addFilteredView( kept.view.get() );
        viewSet.addFilteredView( current.view.get() );

        THEN( "the Log File is not followed, and no view is told it is" )
        {
            REQUIRE_FALSE( viewSet.follows() );
            REQUIRE_FALSE( textView.follows.has_value() );
            REQUIRE_FALSE( current.view->isFollowEnabled() );
        }

        WHEN( "follow is engaged" )
        {
            viewSet.setFollow( true );

            THEN( "every view follows, the kept Search's included" )
            {
                REQUIRE( viewSet.follows() );
                REQUIRE( textView.follows == true );
                REQUIRE( tableView.follows == true );
                REQUIRE( kept.view->isFollowEnabled() );
                REQUIRE( current.view->isFollowEnabled() );
            }

            THEN( "a Filtered View added afterwards follows too" )
            {
                auto another = logFile.newSearch();
                viewSet.addFilteredView( another.view.get() );
                REQUIRE( another.view->isFollowEnabled() );
            }

            AND_WHEN( "it is left" )
            {
                viewSet.setFollow( false );

                THEN( "no view follows" )
                {
                    REQUIRE_FALSE( viewSet.follows() );
                    REQUIRE( textView.follows == false );
                    REQUIRE( tableView.follows == false );
                    REQUIRE_FALSE( kept.view->isFollowEnabled() );
                    REQUIRE_FALSE( current.view->isFollowEnabled() );
                }
            }

            AND_WHEN( "follow is no longer allowed" )
            {
                viewSet.setFollowAllowed( false );

                THEN( "it is left in every view" )
                {
                    REQUIRE_FALSE( viewSet.follows() );
                    REQUIRE( textView.follows == false );
                    REQUIRE_FALSE( current.view->isFollowEnabled() );
                }
            }
        }

        WHEN( "follow is not allowed, and is asked for" )
        {
            viewSet.setFollowAllowed( false );
            viewSet.setFollow( true );

            THEN( "it is refused" )
            {
                REQUIRE_FALSE( viewSet.follows() );
                REQUIRE_FALSE( textView.follows.value_or( false ) );
                REQUIRE_FALSE( current.view->isFollowEnabled() );
            }
        }
    }
}

SCENARIO( "The search pattern reaches every Presentation and the Filtered View of the current "
          "Search",
          "[viewset]" )
{
    LogFile logFile;
    ViewSet viewSet;

    GIVEN( "a View Set with both Presentations, a kept Search's Filtered View and the current "
           "one" )
    {
        RecordingPresentation textView;
        RecordingPresentation tableView;
        auto kept = logFile.newSearch();
        auto current = logFile.newSearch();
        viewSet.addPresentation( &textView );
        viewSet.addPresentation( &tableView );
        viewSet.addFilteredView( kept.view.get() );
        viewSet.addFilteredView( current.view.get() );
        viewSet.setSearchPattern( RegularExpressionPattern( QStringLiteral( "kept" ) ) );
        REQUIRE( ViewAccess::searchPattern( *current.view ) == QStringLiteral( "kept" ) );

        WHEN( "a new search pattern is handed to it" )
        {
            viewSet.setSearchPattern( RegularExpressionPattern( QStringLiteral( "needle" ) ) );

            THEN( "both Presentations and the current Search's Filtered View color it" )
            {
                REQUIRE( textView.searchPattern == QStringLiteral( "needle" ) );
                REQUIRE( tableView.searchPattern == QStringLiteral( "needle" ) );
                REQUIRE( ViewAccess::searchPattern( *current.view ) == QStringLiteral( "needle" ) );
            }

            AND_WHEN( "another Search is kept and its Filtered View added" )
            {
                auto another = logFile.newSearch();
                viewSet.addFilteredView( another.view.get() );

                THEN( "it starts with the current pattern" )
                {
                    REQUIRE( ViewAccess::searchPattern( *another.view )
                             == QStringLiteral( "needle" ) );
                }
            }
        }

        WHEN( "the kept Search's tab is made current and a pattern handed over" )
        {
            // Not a Search of its own: the pattern the kept Search ran with
            // stays its own until it is searched again.
            viewSet.makeSearchCurrent( kept.view.get(), kept.matches.get() );
            viewSet.setSearchPattern( RegularExpressionPattern( QStringLiteral( "needle" ) ) );

            THEN( "the kept Search's Filtered View colors it, and the other keeps its own" )
            {
                REQUIRE( ViewAccess::searchPattern( *kept.view ) == QStringLiteral( "needle" ) );
                REQUIRE( ViewAccess::searchPattern( *current.view ) == QStringLiteral( "kept" ) );
            }
        }
    }
}

SCENARIO( "New Matches and Marks are shown by one call on the View Set", "[viewset]" )
{
    LogFile logFile;
    ViewSet viewSet;

    GIVEN( "a View Set with both Presentations, a kept Search's Filtered View, the current one "
           "and the Overview" )
    {
        RecordingPresentation textView;
        RecordingPresentation tableView;
        auto kept = logFile.newSearch();
        auto current = logFile.newSearch();
        Overview overview;
        overview.setVisible( true );
        viewSet.addPresentation( &textView );
        viewSet.addPresentation( &tableView );
        viewSet.addFilteredView( kept.view.get() );
        viewSet.addFilteredView( current.view.get() );
        viewSet.setOverview( &overview );

        const auto keptReads = ViewAccess::linesReadAgain( *kept.view );
        const auto currentReads = ViewAccess::linesReadAgain( *current.view );

        WHEN( "it is told the Matches or Marks changed in a Log File of 100 Log Lines" )
        {
            viewSet.refreshMatchesAndMarks( 100_lcount );

            THEN( "both Presentations repaint their decorations" )
            {
                REQUIRE( textView.decorationUpdates == 1 );
                REQUIRE( tableView.decorationUpdates == 1 );
            }

            THEN( "the current Search's Filtered View reads what it shows again, the kept "
                  "Search's does not" )
            {
                REQUIRE( ViewAccess::linesReadAgain( *current.view ) > currentReads );
                REQUIRE( ViewAccess::linesReadAgain( *kept.view ) == keptReads );
            }

            THEN( "the Overview counts the Log File's Log Lines" )
            {
                overview.updateView( 100 );
                overview.updateCurrentPosition( 0_lnum, 50_lnum );
                REQUIRE( overview.getViewLines() == std::make_pair( 0, 50 ) );
            }
        }
    }
}

namespace {

// A Log File of ten Log Lines, loaded, so that its Searches hold Marks.
struct LoadedLogFile : LogFile {
    LoadedLogFile()
    {
        REQUIRE( file.open() );
        for ( int line = 0; line < 10; ++line ) {
            file.write( QStringLiteral( "this is line %1\n" ).arg( line ).toLatin1() );
        }
        file.flush();

        SafeQSignalSpy loadEndSpy( &logData, SIGNAL( loadingFinished( LoadingStatus ) ) );
        logData.attachFile( file.fileName() );
        REQUIRE( loadEndSpy.safeWait( 10000 ) );
    }

    QTemporaryFile file{ "viewset_test_XXXXXX" };
};

// The rows of the Overview, one per Log Line, that draw a Mark.
std::vector<int> markRows( Overview& overview )
{
    overview.updateData( 10_lcount );
    overview.updateView( 10 );
    std::vector<int> rows;
    for ( const auto& line : *overview.getMarkLines() ) {
        rows.push_back( line.position() );
    }
    return rows;
}

} // namespace

// Which Search is current reaches every view through the View Set, as the
// Kept Searches make one current (#518).
SCENARIO( "Making a kept Search current reaches every view in the View Set", "[viewset]" )
{
    LoadedLogFile logFile;
    ViewSet viewSet;

    GIVEN( "a View Set with both Presentations, the Overview, a kept Search marking Log Line 5 "
           "and the current one marking Log Line 1" )
    {
        RecordingPresentation textView;
        RecordingPresentation tableView;
        Overview overview;
        overview.setVisible( true );
        auto kept = logFile.newSearch();
        auto current = logFile.newSearch();
        kept.matches->addMark( 5_lnum );
        current.matches->addMark( 1_lnum );

        viewSet.addPresentation( &textView );
        viewSet.addPresentation( &tableView );
        viewSet.setOverview( &overview );
        viewSet.addFilteredView( kept.view.get() );
        viewSet.makeSearchCurrent( kept.view.get(), kept.matches.get() );
        viewSet.addFilteredView( current.view.get() );
        viewSet.makeSearchCurrent( current.view.get(), current.matches.get() );
        REQUIRE( textView.currentSearch == current.matches.get() );
        REQUIRE( markRows( overview ) == std::vector<int>{ 1 } );

        const auto keptReads = ViewAccess::linesReadAgain( *kept.view );
        const auto currentReads = ViewAccess::linesReadAgain( *current.view );

        WHEN( "the kept Search is made current" )
        {
            viewSet.makeSearchCurrent( kept.view.get(), kept.matches.get() );

            THEN( "both Presentations show its Marks and Matches" )
            {
                REQUIRE( textView.currentSearch == kept.matches.get() );
                REQUIRE( tableView.currentSearch == kept.matches.get() );
                REQUIRE( viewSet.currentSearch() == kept.matches.get() );
            }

            THEN( "the Overview draws its Marks" )
            {
                REQUIRE( markRows( overview ) == std::vector<int>{ 5 } );
            }

            THEN( "new Matches and Marks reach its Filtered View, not the other one" )
            {
                viewSet.refreshMatchesAndMarks( 10_lcount );
                REQUIRE( ViewAccess::linesReadAgain( *kept.view ) > keptReads );
                REQUIRE( ViewAccess::linesReadAgain( *current.view ) == currentReads );
            }

            AND_WHEN( "a Presentation is added afterwards" )
            {
                RecordingPresentation later;
                viewSet.addPresentation( &later );

                THEN( "it starts with the kept Search" )
                {
                    REQUIRE( later.currentSearch == kept.matches.get() );
                }
            }

            AND_WHEN( "the Overview is handed over afterwards" )
            {
                Overview laterOverview;
                laterOverview.setVisible( true );
                viewSet.setOverview( &laterOverview );

                THEN( "it starts with the kept Search's Marks" )
                {
                    REQUIRE( markRows( laterOverview ) == std::vector<int>{ 5 } );
                }
            }
        }
    }

    GIVEN( "a View Set no Search was made current in" )
    {
        WHEN( "a Presentation is added" )
        {
            RecordingPresentation presentation;
            viewSet.addPresentation( &presentation );

            THEN( "it is handed no Search" )
            {
                REQUIRE_FALSE( presentation.currentSearch.has_value() );
            }
        }
    }
}
