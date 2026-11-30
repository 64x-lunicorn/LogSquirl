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

#include <optional>

#include "abstractlogview.h"
#include "context_menu_entries.h"
#include "fake_log_data.h"
#include "logformatdefinition.h"
#include "logtablehighlightdelegate.h"
#include "logtableview.h"
#include "persistentinfo.h"
#include "quickfindmux.h"
#include "quickfindpattern.h"
#include "rowmapping.h"
#include "shown_widget.h"
#include "test_policies.h"
#include "valuenames_fixture.h"

#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFile>
#include <QHeaderView>
#include <QMenu>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

namespace {

// A Log Format of its own, so the column widths this test saves cannot meet
// any a real Log Format has saved.
LogFormatDefinition makeFormat()
{
    LogFormatDefinition format;
    format.setName( "logtableview_test_column_widths" );
    format.setTitle( "Table View column widths test" );

    QHash<QString, QString> regex;
    regex[ "basic" ] = R"(^(?<timestamp>\w{3}\s+\d+ \d{2}:\d{2}:\d{2}) (?<host>\S+) (?<body>.*)$)";
    format.setRegexPatterns( regex );
    format.setTimestampField( "timestamp" );
    format.setBodyField( "body" );

    QHash<QString, LogFormatValueDef> values;
    values[ "host" ] = LogFormatValueDef{ "string", true, false };
    format.setValueDefinitions( values );

    return format;
}

const QStringList Lines = {
    "Jan  1 12:00:00 host1 first message",
    "Jan  1 12:00:01 host2 second message",
};

constexpr int WidenedWidth = 321;

// Show the Log File in a Table View, and let its deferred column sizing run.
void open( LogTableView& view, const LogFormatDefinition& format, FakeLogData& logData )
{
    view.resize( 800, 400 );
    view.setLogFormat( &format, &logData );
    view.updateData( false );
    QTest::qWait( 20 );
}

} // namespace

SCENARIO( "Column widths saved for a Log Format are restored when its Log File is opened again",
          "[logtableview][columnwidths]" )
{
    const auto format = makeFormat();
    FakeLogData logData( Lines );
    const QString settingsGroup = "logformat/columns/" + format.name();
    PersistentInfo::getSettings( app_settings{} ).remove( settingsGroup );

    GIVEN( "a Table View in which the user widened the first column" )
    {
        {
            LogTableView view;
            open( view, format, logData );
            REQUIRE( view.columnWidth( 0 ) != WidenedWidth );

            view.horizontalHeader()->resizeSection( 0, WidenedWidth );
        }

        WHEN( "the Log File is opened again in a new Table View" )
        {
            LogTableView view;
            open( view, format, logData );

            THEN( "the first column has the width the user gave it" )
            {
                REQUIRE( view.columnWidth( 0 ) == WidenedWidth );
            }
        }
    }

    PersistentInfo::getSettings( app_settings{} ).remove( settingsGroup );
}

namespace {

// A Text View, to hold a selection of its own next to the Table View.
class TextView : public AbstractLogView {
public:
    TextView( const AbstractLogData* logData, const QuickFindPattern* quickFindPattern )
        : AbstractLogView( logData, quickFindPattern, false, nullptr )
    {
    }

    using AbstractLogView::createContextMenu;
};

const QStringList SaveLines = {
    "Jan  1 12:00:00 host1 first message", "Jan  1 12:00:01 host2 second message",
    "Jan  1 12:00:02 host3 third message", "Jan  1 12:00:03 host4 fourth message",
    "Jan  1 12:00:04 host5 fifth message",
};

void selectRows( LogTableView& view, std::initializer_list<int> rows )
{
    view.clearSelection();
    for ( const auto row : rows ) {
        view.selectionModel()->select( view.model()->index( row, 0 ),
                                       QItemSelectionModel::Select | QItemSelectionModel::Rows );
    }
}

QByteArray utf8File( std::initializer_list<QString> lines )
{
#if defined( Q_OS_WIN )
    const QByteArray lineEnding = "\n";
#else
    const QByteArray lineEnding = "\r\n";
#endif
    QByteArray bytes = "\xEF\xBB\xBF";
    for ( const auto& line : lines ) {
        bytes += line.toUtf8() + lineEnding;
    }
    return bytes;
}

QByteArray contentOf( const QString& fileName )
{
    QFile file{ fileName };
    REQUIRE( file.open( QIODevice::ReadOnly ) );
    return file.readAll();
}

} // namespace

SCENARIO( "Save selected to file in the Table View writes the Log Lines of the selected Rows",
          "[logtableview][save]" )
{
    const auto format = makeFormat();
    FakeLogData logData( SaveLines );
    LogTableView view;
    open( view, format, logData );

    const QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto fileName = dir.filePath( "logtableview_save_test.log" );

    GIVEN( "Rows selected in the Table View, not next to each other and out of order" )
    {
        selectRows( view, { 3, 1 } );

        WHEN( "the selection is saved" )
        {
            view.saveSelectedTo( fileName );

            THEN( "the file holds exactly the Log Lines of those Rows, in Log Line order" )
            {
                REQUIRE( contentOf( fileName ) == utf8File( { SaveLines[ 1 ], SaveLines[ 3 ] } ) );
            }
        }
    }

    GIVEN( "a Text View of the same Log File with every Log Line selected" )
    {
        QuickFindPattern quickFindPattern;
        TextView textView( &logData, &quickFindPattern );
        textView.selectAll();
        REQUIRE( !textView.getSelectedText().isEmpty() );

        AND_GIVEN( "one Row selected in the Table View" )
        {
            selectRows( view, { 2 } );

            WHEN( "the Table View's selection is saved" )
            {
                view.saveSelectedTo( fileName );

                THEN( "the file holds only the Log Line of that Row" )
                {
                    REQUIRE( contentOf( fileName ) == utf8File( { SaveLines[ 2 ] } ) );
                }
            }
        }

        AND_GIVEN( "no Row selected in the Table View" )
        {
            view.clearSelection();

            WHEN( "the Table View's selection is saved" )
            {
                view.saveSelectedTo( fileName );

                THEN( "no file is written" )
                {
                    REQUIRE( !QFile::exists( fileName ) );
                }
            }
        }
    }
}

SCENARIO( "Save selected to file in the Table View's context menu needs a selected Row",
          "[logtableview][save]" )
{
    const auto format = makeFormat();
    FakeLogData logData( SaveLines );
    LogTableView view;
    open( view, format, logData );
    showUntilExposed( view );
    QCoreApplication::processEvents();

    // Opens the context menu over the first Row, and tells whether its Save
    // selected to file entry is enabled; nullopt when there is no such entry.
    const auto openMenuForSaveSelectedEntry = [ &view ]() {
        std::optional<bool> entryEnabled;
        QTimer poll;
        QObject::connect( &poll, &QTimer::timeout, &poll, [ & ]() {
            auto* menu = qobject_cast<QMenu*>( QApplication::activePopupWidget() );
            if ( menu == nullptr ) {
                return;
            }
            poll.stop();
            if ( const auto* entry = contextMenuEntry( *menu, "Save selected to file" ) ) {
                entryEnabled = entry->isEnabled();
            }
            menu->close();
        } );
        poll.start( 10 );

        Q_EMIT view.customContextMenuRequested(
            view.visualRect( view.model()->index( 0, 0 ) ).center() );
        return entryEnabled;
    };

    GIVEN( "no Row selected" )
    {
        view.clearSelection();

        WHEN( "the context menu is opened" )
        {
            const auto entryEnabled = openMenuForSaveSelectedEntry();

            THEN( "Save selected to file is disabled" )
            {
                REQUIRE( entryEnabled == false );
            }
        }
    }

    GIVEN( "a Row selected" )
    {
        selectRows( view, { 1 } );

        WHEN( "the context menu is opened" )
        {
            const auto entryEnabled = openMenuForSaveSelectedEntry();

            THEN( "Save selected to file is enabled" )
            {
                REQUIRE( entryEnabled == true );
            }
        }
    }
}

namespace {

// Rows showing the Log File from Log Line 100 on: Row 0 is Log Line 100.
class RowsFromLogLine100 : public RowMapping {
public:
    static constexpr uint64_t FirstLogLine = 100;

    int rowCount( LinesCount logLines ) const override
    {
        return logLines.get() > FirstLogLine ? static_cast<int>( logLines.get() - FirstLogLine )
                                             : 0;
    }

    LineNumber logLineAt( int row ) const override
    {
        return LineNumber( FirstLogLine + static_cast<uint64_t>( row ) );
    }

    std::optional<int> rowOf( LineNumber logLine ) const override
    {
        if ( logLine.get() < FirstLogLine ) {
            return std::nullopt;
        }
        return static_cast<int>( logLine.get() - FirstLogLine );
    }
};

// 105 Log Lines; the ones from Log Line 100 on have the Log Format's shape.
QStringList offsetLines()
{
    QStringList lines;
    for ( int line = 0; line < 100; ++line ) {
        lines << QString( "noise %1" ).arg( line );
    }
    for ( int line = 100; line < 105; ++line ) {
        lines << QString( "Jan  1 12:00:%1 host%1 message %1" )
                     .arg( line - 100, 2, 10, QChar( '0' ) );
    }
    return lines;
}

// Opens the context menu over the first Row and triggers the entry with the
// given text.
void triggerContextMenuEntry( LogTableView& view, const QString& entry )
{
    QTimer poll;
    QObject::connect( &poll, &QTimer::timeout, &poll, [ & ]() {
        auto* menu = qobject_cast<QMenu*>( QApplication::activePopupWidget() );
        if ( menu == nullptr ) {
            return;
        }
        poll.stop();
        auto* found = contextMenuEntry( *menu, entry );
        menu->close();
        if ( found != nullptr ) {
            found->trigger();
        }
    } );
    poll.start( 10 );

    Q_EMIT view.customContextMenuRequested(
        view.visualRect( view.model()->index( 0, 0 ) ).center() );
}

} // namespace

SCENARIO( "A Table View whose Rows are not its Log Lines hands out Log Lines",
          "[logtableview][rowmapping]" )
{
    const auto format = makeFormat();
    const auto lines = offsetLines();
    FakeLogData logData( lines );
    LogTableView view( std::make_shared<RowsFromLogLine100>() );
    open( view, format, logData );
    view.setActive( true );
    showUntilExposed( view );
    QCoreApplication::processEvents();

    REQUIRE( view.model()->rowCount() == 5 );

    GIVEN( "the Rows 1 and 3 selected" )
    {
        QSignalSpy newSelection( &view, &LogTableView::newSelection );
        selectRows( view, { 1, 3 } );

        THEN( "the new selection is reported as the Log Line of the first Row" )
        {
            REQUIRE( !newSelection.isEmpty() );
            REQUIRE( newSelection.last().at( 0 ).value<LineNumber>() == 101_lnum );
        }

        WHEN( "they are marked" )
        {
            QSignalSpy markLines( &view, &LogTableView::markLines );
            QTest::keyClick( &view, Qt::Key_M );

            THEN( "their Log Lines are marked" )
            {
                REQUIRE( markLines.size() == 1 );
                REQUIRE( markLines.first().at( 0 ).value<logsquirl::vector<LineNumber>>()
                         == logsquirl::vector<LineNumber>{ 101_lnum, 103_lnum } );
            }
        }

        WHEN( "they are copied with line numbers" )
        {
            QApplication::clipboard()->clear();
            triggerContextMenuEntry( view, "Copy with line numbers" );

            THEN( "each is numbered with its Log Line, counted from 1" )
            {
                const auto copied = QApplication::clipboard()->text().split( '\n' );
                REQUIRE( copied.size() == 2 );
                REQUIRE( copied[ 0 ].startsWith( "102\t" ) );
                REQUIRE( copied[ 0 ].endsWith( "message 01" ) );
                REQUIRE( copied[ 1 ].startsWith( "104\t" ) );
                REQUIRE( copied[ 1 ].endsWith( "message 03" ) );
            }
        }

        WHEN( "they are saved" )
        {
            const QTemporaryDir dir;
            REQUIRE( dir.isValid() );
            const auto fileName = dir.filePath( "logtableview_rowmapping_test.log" );
            view.saveSelectedTo( fileName );

            THEN( "the file holds their Log Lines" )
            {
                REQUIRE( contentOf( fileName ) == utf8File( { lines[ 101 ], lines[ 103 ] } ) );
            }
        }
    }

    WHEN( "a Log Line is shown" )
    {
        view.showLogLine( 104_lnum );

        THEN( "the Row showing it is selected" )
        {
            REQUIRE( view.selectionModel()->isRowSelected( 4, {} ) );
            REQUIRE( view.selectedLogLines() == logsquirl::vector<LineNumber>{ 104_lnum } );
        }
    }

    THEN( "the Log Line at a point is the one its Row shows" )
    {
        const auto point = view.visualRect( view.model()->index( 2, 0 ) ).center();
        REQUIRE( view.logLineAt( point ) == OptionalLineNumber{ 102_lnum } );
    }
}

namespace {

// A Table View whose context menu can be looked at without opening it.
class InspectedTableView : public LogTableView {
public:
    using LogTableView::createContextMenu;
    using LogTableView::LogTableView;
};

// The window's QuickFind bar in front of one Table View: the mux it drives,
// with the QuickFind pattern the view searches, and the view as the one it
// searches. Find next and previous of the view's context menu go through it,
// as they do in the window.
class QuickFindBar : public QuickFindMuxSelectorInterface {
public:
    QuickFindBar( LogTableView& view, const QuickFindPolicy& policy )
        : view_( view )
    {
        view.setQuickFindPattern( pattern );
        mux.setQuickFindPolicy( policy );
        mux.registerSelector( this );
    }
    ~QuickFindBar() override
    {
        mux.registerSelector( nullptr );
    }
    QuickFindBar( const QuickFindBar& ) = delete;
    QuickFindBar& operator=( const QuickFindBar& ) = delete;

    std::shared_ptr<QuickFindPattern> pattern = std::make_shared<QuickFindPattern>();
    QuickFindMux mux{ pattern };

protected:
    SearchableWidgetInterface* doGetActiveSearchable() const override
    {
        return &view_;
    }
    std::vector<QObject*> doGetAllSearchables() const override
    {
        return { &view_ };
    }

private:
    LogTableView& view_;
};

// The shortcut shown with an entry of a context menu.
QKeySequence shortcutOf( const QMenu& menu, const QString& entry )
{
    if ( const auto* action = contextMenuEntry( menu, entry ) ) {
        return action->shortcut();
    }
    FAIL( "no entry " << entry.toStdString() );
    return {};
}

QPoint centerOfRow( const LogTableView& view, int row )
{
    return view.visualRect( view.model()->index( row, 0 ) ).center();
}

} // namespace

SCENARIO( "The Text View and the Table View offer one context menu", "[logtableview][contextmenu]" )
{
    const auto format = makeFormat();
    FakeLogData logData( SaveLines );

    GIVEN( "one Log Line selected in the Text View and one Row in the Table View" )
    {
        QuickFindPattern quickFindPattern;
        TextView textView( &logData, &quickFindPattern );
        textView.resize( 800, 400 );
        textView.selectAndDisplayLine( 0_lnum );

        InspectedTableView tableView;
        open( tableView, format, logData );
        selectRows( tableView, { 0 } );

        WHEN( "each context menu is opened over the selected Log Line" )
        {
            const auto textMenu = textView.createContextMenu( QPoint( 100, 2 ) );
            const auto tableMenu = tableView.createContextMenu( centerOfRow( tableView, 0 ) );

            THEN( "both group the entries by intent in the same blocks, in the same order: carry "
                  "the selection on, search, label Log Lines, make a lasting rule, how the view "
                  "looks, More; only the Text View copies as shown, makes a rule of the selection "
                  "and lets a selection start and end be set, and only the Table View searches a "
                  "cell's value in its column and exports as CSV (#994)" )
            {
                // The menu opened on the timestamp cell of the first Row (#798).
                const QList<QStringList> tableBlocks = {
                    { "&Copy this line", "Send to scratchpad", "Replace scratchpad" },
                    { "&Replace search", "&Add to search", "&Exclude from search",
                      "Search this value in timestamp" },
                    { "&Mark", "Color labels" },
                    { "Highlighters", "Value Names" },
                    { "More" },
                };
                const QList<QStringList> textBlocks = {
                    { "&Copy this line", "Copy as shown", "Send to scratchpad",
                      "Replace scratchpad" },
                    { "&Replace search", "&Add to search", "&Exclude from search" },
                    { "&Mark", "Color labels" },
                    { "Add as Predefined Filter...", "Highlight this...", "Name this value..." },
                    { "Highlighters", "Value Names" },
                    { "More" },
                };
                // More holds what it held before, but the scratchpad entries.
                const QStringList textMore = {
                    "Chart this value...", "Copy this line with line number",
                    "Find &next",          "Find &previous",
                    "Set search start",    "Set search end",
                    "Clear search limits", "Set selection start",
                    "Set selection end",   "Save selected to file",
                    "Save to file",        "Save splitter position",
                };
                auto tableMore = textMore;
                tableMore.removeAll( "Chart this value..." );
                tableMore.removeAll( "Set selection start" );
                tableMore.removeAll( "Set selection end" );
                tableMore.insert( tableMore.indexOf( "Save splitter position" ),
                                  "Export as CSV..." );

                REQUIRE( blocksOf( *tableMenu ) == tableBlocks );
                REQUIRE( moreEntriesOf( *tableMenu ) == tableMore );
                REQUIRE( blocksOf( *textMenu ) == textBlocks );
                REQUIRE( moreEntriesOf( *textMenu ) == textMore );
            }

            THEN( "each has at most 15 entries at its top level" )
            {
                REQUIRE( entriesOf( *textMenu ).size() <= MaxTopLevelEntries );
                REQUIRE( entriesOf( *tableMenu ).size() <= MaxTopLevelEntries );
            }

            THEN( "the Value Names submenu of each opens with the tab's switch, Show Value Names, "
                  "off as the tab has it (#997)" )
            {
                for ( const auto* menu : { textMenu.get(), tableMenu.get() } ) {
                    const auto* valueNames = contextMenuEntry( *menu, "Value Names" );
                    REQUIRE( valueNames != nullptr );
                    REQUIRE( valueNames->menu() != nullptr );
                    const auto* show = valueNames->menu()->actions().front();
                    REQUIRE( show->text() == QStringLiteral( "Show Value Names" ) );
                    REQUIRE( show->isCheckable() );
                    REQUIRE_FALSE( show->isChecked() );
                }
            }

            THEN( "each still offers every entry it offered before, at the top or under More" )
            {
                REQUIRE( unreachableEntries( *textMenu, textViewEntriesBefore894() ).isEmpty() );
                REQUIRE( unreachableEntries( *tableMenu, tableViewEntriesBefore894() ).isEmpty() );
            }

            THEN( "only the Text View, where * and / find, shows them as the shortcuts of Find "
                  "next and Find previous" )
            {
                REQUIRE( shortcutOf( *textMenu, "Find &next" ) == QKeySequence( "*" ) );
                REQUIRE( shortcutOf( *textMenu, "Find &previous" ) == QKeySequence( "/" ) );
                REQUIRE( shortcutOf( *tableMenu, "Find &next" ).isEmpty() );
                REQUIRE( shortcutOf( *tableMenu, "Find &previous" ).isEmpty() );
            }
        }
    }
}

namespace {

// Chooses the entry of a context menu, as if the user had.
void choose( const QMenu& menu, const QString& entry )
{
    auto* action = contextMenuEntry( menu, entry );
    if ( action == nullptr ) {
        FAIL( "no entry " << entry.toStdString() );
        return;
    }
    REQUIRE( action->isEnabled() );
    action->trigger();
}

// A Log Format whose body is the whole Log Line, so the characters of its
// cell are those of the Log Line.
LogFormatDefinition makeWholeLineFormat()
{
    LogFormatDefinition format;
    format.setName( "logtableview_test_whole_line" );
    format.setTitle( "Table View whole line test" );

    QHash<QString, QString> regex;
    regex[ "basic" ] = R"(^(?<body>.*)$)";
    format.setRegexPatterns( regex );
    format.setBodyField( "body" );

    return format;
}

// The column the Table View shows the body in; the two before it stay empty.
constexpr int BodyColumn = 2;

} // namespace

SCENARIO( "The Text View and the Table View copy a Log Line holding a null character alike",
          "[logtableview][copy]" )
{
    const auto format = makeWholeLineFormat();
    const QStringList lines = { QString( "before" ) + QChar( QChar::Null ) + QString( "after" ) };
    FakeLogData logData( lines );

    GIVEN( "the Log Line selected in the Text View, and in the Table View every character "
           "of the cell showing it" )
    {
        QuickFindPattern quickFindPattern;
        TextView textView( &logData, &quickFindPattern );
        textView.resize( 800, 400 );
        textView.selectAndDisplayLine( 0_lnum );

        InspectedTableView tableView;
        open( tableView, format, logData );
        tableView.setActive( true );
        showUntilExposed( tableView );
        QCoreApplication::processEvents();
        const auto cell = tableView.visualRect( tableView.model()->index( 0, BodyColumn ) );
        QTest::mousePress( tableView.viewport(), Qt::LeftButton, {},
                           QPoint( cell.left(), cell.center().y() ) );
        QTest::mouseMove( tableView.viewport(), QPoint( cell.right(), cell.center().y() ) );
        QTest::mouseRelease( tableView.viewport(), Qt::LeftButton, {},
                             QPoint( cell.right(), cell.center().y() ) );
        REQUIRE( tableView.selectedText().size() == lines[ 0 ].size() );

        WHEN( "each copies it from its context menu" )
        {
            QApplication::clipboard()->clear();
            choose( *textView.createContextMenu( QPoint( 100, 2 ) ), "&Copy this line" );
            const auto fromTextView = QApplication::clipboard()->text();

            QApplication::clipboard()->clear();
            choose( *tableView.createContextMenu( cell.center() ), "&Copy" );
            const auto fromTableView = QApplication::clipboard()->text();

            THEN( "both copy the same text, with a space for the null character" )
            {
                REQUIRE( fromTextView == "before after" );
                REQUIRE( fromTableView == fromTextView );
            }
        }
    }
}

// The Table View shows no Value Names: its cells and its copy hold the raw
// text while the Text View beside it shows the names (#647).
SCENARIO( "The Table View shows the raw text of a Log Line the Text View shows with Value Names",
          "[logtableview][valuenames]" )
{
    const valuenamesfixture::ScopedValueNames valueNames;
    const auto format = makeWholeLineFormat();
    const QStringList lines = { QStringLiteral( "BAP << ECU 0x15 0x14 sonstiges" ) };
    FakeLogData logData( lines );

    GIVEN( "the Log Line selected in a Text View showing Value Names and in the Table View" )
    {
        QuickFindPattern quickFindPattern;
        TextView textView( &logData, &quickFindPattern );
        textView.resize( 800, 400 );
        textView.valueNamesShownSet( true );
        textView.selectAndDisplayLine( 0_lnum );

        InspectedTableView tableView;
        open( tableView, format, logData );
        tableView.applyValueNamesChange();

        THEN( "the Text View shows the names, and the Table View's cell the raw text" )
        {
            REQUIRE( textView.getSelectedTextAsShown()
                     == QStringLiteral( "BAP << ECU Beispiel(0x15) Sample(0x14) sonstiges" ) );
            REQUIRE( tableView.model()->index( 0, BodyColumn ).data().toString() == lines[ 0 ] );
        }
    }
}

SCENARIO( "Search Limits set from the Table View's context menu are those of the Log Line under "
          "the cursor",
          "[logtableview][contextmenu]" )
{
    const auto format = makeFormat();
    const auto lines = offsetLines();
    FakeLogData logData( lines );
    InspectedTableView view( std::make_shared<RowsFromLogLine100>() );
    open( view, format, logData );

    GIVEN( "the Rows showing Log Lines 101 and 103 selected, and the cursor over the Row showing "
           "Log Line 102" )
    {
        selectRows( view, { 1, 3 } );
        QSignalSpy changeSearchLimits( &view, &LogTableView::changeSearchLimits );
        const auto menu = view.createContextMenu( centerOfRow( view, 2 ) );

        WHEN( "Set search start is chosen" )
        {
            choose( *menu, "Set search start" );

            THEN( "the Search Limits start at Log Line 102 and end with the Log File" )
            {
                REQUIRE( changeSearchLimits.size() == 1 );
                REQUIRE( changeSearchLimits.first().at( 0 ).value<LineNumber>() == 102_lnum );
                REQUIRE( changeSearchLimits.first().at( 1 ).value<LineNumber>() == 105_lnum );
            }
        }

        WHEN( "Set search end is chosen" )
        {
            choose( *menu, "Set search end" );

            THEN( "the Search Limits start with the Log File and end after Log Line 102" )
            {
                REQUIRE( changeSearchLimits.size() == 1 );
                REQUIRE( changeSearchLimits.first().at( 0 ).value<LineNumber>() == 0_lnum );
                REQUIRE( changeSearchLimits.first().at( 1 ).value<LineNumber>() == 103_lnum );
            }
        }

        AND_GIVEN( "Search Limits from Log Line 101 to Log Line 104 already" )
        {
            view.setSearchLimits( 101_lnum, 104_lnum );

            WHEN( "Set search end is chosen" )
            {
                choose( *menu, "Set search end" );

                THEN( "the Search Limits keep their start" )
                {
                    REQUIRE( changeSearchLimits.size() == 1 );
                    REQUIRE( changeSearchLimits.first().at( 0 ).value<LineNumber>() == 101_lnum );
                    REQUIRE( changeSearchLimits.first().at( 1 ).value<LineNumber>() == 103_lnum );
                }
            }
        }
    }
}

namespace {

// 105 Log Lines; Log Line 99 mentions a needle, but only the ones from Log
// Line 100 on have the Log Format's shape, and there Log Lines 101 and 103 do.
QStringList needleLines()
{
    QStringList lines;
    for ( int line = 0; line < 99; ++line ) {
        lines << QString( "noise %1" ).arg( line );
    }
    lines << "noise needle";
    lines << "Jan  1 12:00:00 host0 alpha" << "Jan  1 12:00:01 host1 needle one"
          << "Jan  1 12:00:02 host2 beta" << "Jan  1 12:00:03 host3 needle two"
          << "Jan  1 12:00:04 host4 gamma";
    return lines;
}

// Double-clicks the first word of the cell of the Row whose text starts with it.
void doubleClickWord( LogTableView& view, int row, const QString& word )
{
    for ( int column = 0; column < view.model()->columnCount(); ++column ) {
        const auto index = view.model()->index( row, column );
        if ( index.data( Qt::DisplayRole ).toString().startsWith( word ) ) {
            const auto rect = view.visualRect( index );
            QTest::mouseDClick( view.viewport(), Qt::LeftButton, {},
                                QPoint( rect.left() + 6, rect.center().y() ) );
            return;
        }
    }
    FAIL( "no cell starting with " << word.toStdString() );
}

} // namespace

SCENARIO( "Find next and previous in the Table View's context menu select the Log Line matching "
          "the selected text",
          "[logtableview][contextmenu]" )
{
    const auto format = makeFormat();
    FakeLogData logData( needleLines() );
    InspectedTableView view( std::make_shared<RowsFromLogLine100>() );
    QuickFindBar quickFind( view, testSettingsPolicies().quickFind );
    open( view, format, logData );
    view.setActive( true );
    showUntilExposed( view );
    QCoreApplication::processEvents();

    QSignalSpy newSelection( &view, &LogTableView::newSelection );
    const auto selectedLogLineAfterChoosing = [ & ]( const QString& entry ) {
        newSelection.clear();
        const auto menu = view.createContextMenu( centerOfRow( view, 0 ) );
        choose( *menu, entry );
        REQUIRE( ( !newSelection.isEmpty() || newSelection.wait( 10000 ) ) );
        return newSelection.last().at( 0 ).value<LineNumber>();
    };

    GIVEN( "the word needle selected in the Row showing Log Line 101" )
    {
        doubleClickWord( view, 1, "needle" );
        REQUIRE( view.selectedText() == "needle" );

        WHEN( "Find next is chosen" )
        {
            const auto selected = selectedLogLineAfterChoosing( "Find &next" );

            THEN( "the next Log Line mentioning a needle is selected" )
            {
                REQUIRE( selected == 103_lnum );
                REQUIRE( view.selectedLogLines() == logsquirl::vector<LineNumber>{ 103_lnum } );
            }
        }
    }

    GIVEN( "the word needle selected in the Row showing Log Line 103" )
    {
        doubleClickWord( view, 3, "needle" );
        REQUIRE( view.selectedText() == "needle" );

        WHEN( "Find previous is chosen" )
        {
            const auto selected = selectedLogLineAfterChoosing( "Find &previous" );

            THEN( "the previous Log Line the Table View shows mentioning a needle is selected" )
            {
                REQUIRE( selected == 101_lnum );
                REQUIRE( view.selectedLogLines() == logsquirl::vector<LineNumber>{ 101_lnum } );
            }
        }
    }
}

namespace {

// Two Log Lines of the Log Format's shape: a body of two words, and a body
// whose first word is joined by connector punctuation (U+203F, UNDERTIE).
const QStringList WordLines = {
    "Jan  1 12:00:00 host1 needle one",
    QString( "Jan  1 12:00:01 host2 foo" ) + QChar( 0x203F ) + "bar baz",
};

// Double-clicks the character at charIndex of the cell of the Row whose text
// is text, just inside that character's left edge.
void doubleClickCharacter( LogTableView& view, int row, const QString& text, int charIndex )
{
    for ( int column = 0; column < view.model()->columnCount(); ++column ) {
        const auto index = view.model()->index( row, column );
        if ( index.data( Qt::DisplayRole ).toString() == text ) {
            const auto rect = view.visualRect( index );
            const auto x = rect.left() + LogTableHighlightDelegate::HorizontalTextPadding
                           + QFontMetrics( view.font() ).horizontalAdvance( text.left( charIndex ) )
                           + 1;
            QTest::mouseDClick( view.viewport(), Qt::LeftButton, {},
                                QPoint( x, rect.center().y() ) );
            return;
        }
    }
    FAIL( "no cell holding " << text.toStdString() );
}

// A Log Format of two fields, a and b, each a run of characters other than a
// space, apart by spaces or tabs. Its columns show them after the timestamp, the elapsed time and
// the level, which stay empty.
LogFormatDefinition makeTwoFieldFormat()
{
    LogFormatDefinition format;
    format.setName( "logtableview_test_two_fields" );
    format.setTitle( "Table View two fields test" );

    QHash<QString, QString> regex;
    regex[ "basic" ] = R"(^a=(?<a>\S+)\s+b=(?<b>\S+)$)";
    format.setRegexPatterns( regex );

    QHash<QString, LogFormatValueDef> values;
    values[ "a" ] = LogFormatValueDef{ "string", false, false };
    values[ "b" ] = LogFormatValueDef{ "string", false, false };
    format.setValueDefinitions( values );

    return format;
}

int columnOf( const LogTableView& view, const QString& field )
{
    for ( int column = 0; column < view.model()->columnCount(); ++column ) {
        if ( view.model()->headerData( column, Qt::Horizontal ).toString() == field ) {
            return column;
        }
    }
    FAIL( "no column " << field.toStdString() );
    return -1;
}

} // namespace

SCENARIO( "A QuickFind in the Table View starts from the selected characters and lands on the "
          "cell holding the match",
          "[logtableview][quickfind]" )
{
    const auto format = makeTwoFieldFormat();
    FakeLogData logData(
        QStringList{ "a=needle b=needle", "a=other b=needle", "a=foo b=bar", "a=tab\tb=needle" } );
    InspectedTableView view;
    QuickFindBar quickFind( view, testSettingsPolicies().quickFind );
    open( view, format, logData );
    view.setActive( true );
    showUntilExposed( view );
    QCoreApplication::processEvents();

    const auto columnA = columnOf( view, "a" );
    const auto columnB = columnOf( view, "b" );

    GIVEN( "needle selected in column a of the Row a=needle b=needle" )
    {
        doubleClickCharacter( view, 0, "needle", 0 );
        REQUIRE( view.selectedText() == "needle" );
        REQUIRE( view.selection().inCell().has_value() );
        REQUIRE( view.selection().inCell()->column == columnA );

        WHEN( "Find next is chosen" )
        {
            choose( *view.createContextMenu( centerOfRow( view, 0 ) ), "Find &next" );

            THEN( "needle in column b of the same Row is selected" )
            {
                REQUIRE( QTest::qWaitFor(
                    [ & ] {
                        const auto inCell = view.selection().inCell();
                        return inCell.has_value() && inCell->column == columnB;
                    },
                    10000 ) );
                REQUIRE( view.selection().inCell()->row == 0 );
                REQUIRE( view.selectedText() == "needle" );
                REQUIRE( view.selectedLogLines() == logsquirl::vector<LineNumber>{ 0_lnum } );
            }
        }
    }

    GIVEN( "the first Row selected" )
    {
        view.showLogLine( 0_lnum );
        QSignalSpy newSelection( &view, &LogTableView::newSelection );

        WHEN( "the next match of text spanning the fields a and b is found" )
        {
            quickFind.pattern->changeSearchPattern( "foo b=bar", false, false );
            view.searchForward();

            THEN( "its Row is selected, and no cell" )
            {
                REQUIRE( ( !newSelection.isEmpty() || newSelection.wait( 10000 ) ) );
                REQUIRE( view.selectedLogLines() == logsquirl::vector<LineNumber>{ 2_lnum } );
                REQUIRE_FALSE( view.selection().hasInCellSelection() );
            }
        }

        WHEN( "the next match of text no column shows is found" )
        {
            quickFind.pattern->changeSearchPattern( "b=", false, false );
            view.searchForward();

            THEN( "its Row is selected, and no cell" )
            {
                REQUIRE( ( !newSelection.isEmpty() || newSelection.wait( 10000 ) ) );
                REQUIRE( view.selectedLogLines() == logsquirl::vector<LineNumber>{ 1_lnum } );
                REQUIRE_FALSE( view.selection().hasInCellSelection() );
            }
        }
    }

    GIVEN( "the Row a=foo b=bar selected, before a Row whose fields a tab sets apart" )
    {
        view.showLogLine( 2_lnum );
        QSignalSpy newSelection( &view, &LogTableView::newSelection );

        WHEN( "the next needle is found, which QuickFind reads after the tab's expansion" )
        {
            quickFind.pattern->changeSearchPattern( "needle", false, false );
            view.searchForward();

            THEN( "needle is selected in column b of that Row" )
            {
                REQUIRE( ( !newSelection.isEmpty() || newSelection.wait( 10000 ) ) );
                REQUIRE( view.selectedLogLines() == logsquirl::vector<LineNumber>{ 3_lnum } );
                REQUIRE( view.selection().inCell().has_value() );
                REQUIRE( view.selection().inCell()->column == columnB );
                REQUIRE( view.selectedText() == "needle" );
            }
        }
    }
}

// The Text View's word rule, which both Presentations follow (#546).
SCENARIO( "A double-click in the Table View selects a word as the Text View does",
          "[logtableview][word]" )
{
    const auto format = makeFormat();
    FakeLogData logData( WordLines );
    LogTableView view;
    open( view, format, logData );
    view.setActive( true );
    showUntilExposed( view );
    QCoreApplication::processEvents();

    WHEN( "a word joined by connector punctuation is double-clicked" )
    {
        const auto body = QString( "foo" ) + QChar( 0x203F ) + "bar baz";
        doubleClickCharacter( view, 1, body, 0 );

        THEN( "the whole word is selected, the connector punctuation included" )
        {
            REQUIRE( view.selectedText() == QString( "foo" ) + QChar( 0x203F ) + "bar" );
        }
    }

    WHEN( "the space between two words is double-clicked" )
    {
        doubleClickCharacter( view, 0, "needle one", 6 );

        THEN( "no character is selected" )
        {
            REQUIRE_FALSE( view.selection().hasInCellSelection() );
        }
    }

    // The Text View takes a click right of a Log Line's text for its last
    // character.
    WHEN( "the cell is double-clicked right of its text" )
    {
        doubleClickCharacter( view, 0, "needle one", 10 );

        THEN( "the last word is selected, as the Text View selects it" )
        {
            REQUIRE( view.selectedText() == "one" );
        }
    }
}

namespace {

// 103 Log Lines, the last three of the Log Format's shape. The body of the Row
// showing Log Line 101 is a lone regexp metacharacter, so dragging across its
// cell selects that character alone -- whatever the font. The Row after it
// holds that character too, so that a QuickFind for it finds a match and
// finishes.
QStringList metacharacterLines()
{
    QStringList lines;
    for ( int line = 0; line < 100; ++line ) {
        lines << QString( "noise %1" ).arg( line );
    }
    lines << "Jan  1 12:00:00 host0 alpha" << "Jan  1 12:00:01 host1 ."
          << "Jan  1 12:00:02 host2 beta.";
    return lines;
}

// Drags across the whole cell of the Row whose text is exactly text.
void selectCell( LogTableView& view, int row, const QString& text )
{
    for ( int column = 0; column < view.model()->columnCount(); ++column ) {
        const auto index = view.model()->index( row, column );
        if ( index.data( Qt::DisplayRole ).toString() == text ) {
            const auto cell = view.visualRect( index );
            QTest::mousePress( view.viewport(), Qt::LeftButton, {},
                               QPoint( cell.left(), cell.center().y() ) );
            QTest::mouseMove( view.viewport(), QPoint( cell.right(), cell.center().y() ) );
            QTest::mouseRelease( view.viewport(), Qt::LeftButton, {},
                                 QPoint( cell.right(), cell.center().y() ) );
            return;
        }
    }
    FAIL( "no cell holding " << text.toStdString() );
}

} // namespace

SCENARIO( "The text chosen in the Table View for a QuickFind is read the way the QuickFind "
          "Policy says",
          "[logtableview][quickfindpolicy]" )
{
    // No settings store takes part: the Policy is a literal, and how the
    // selected text is read follows from it alone. The Table View hands the
    // text to the window's QuickFind bar, which reads it under the Policy.
    const auto format = makeFormat();
    FakeLogData logData( metacharacterLines() );
    InspectedTableView view( std::make_shared<RowsFromLogLine100>() );
    auto policy = testSettingsPolicies().quickFind;
    QuickFindBar quickFind( view, policy );
    const auto& quickFindPattern = quickFind.pattern;
    open( view, format, logData );
    view.setActive( true );
    showUntilExposed( view );
    QCoreApplication::processEvents();

    // Chooses an entry of the context menu over the Row holding the lone
    // metacharacter, and lets the QuickFind it starts finish: the search runs
    // off the UI thread, and none of it may outlive the view.
    const auto chooseAndLetTheQuickFindFinish = [ & ]( const QString& entry ) {
        const auto menu = view.createContextMenu( centerOfRow( view, 1 ) );
        QSignalSpy newSelection( &view, &LogTableView::newSelection );
        choose( *menu, entry );
        REQUIRE( ( !newSelection.isEmpty() || newSelection.wait( 10000 ) ) );
    };

    GIVEN( "the lone metacharacter of a Row selected" )
    {
        selectCell( view, 1, "." );
        REQUIRE( view.selectedText() == "." );

        WHEN( "Find next is chosen under a Policy reading a pattern as an extended regexp" )
        {
            policy.quickFindRegexpType = SearchRegexpType::ExtendedRegexp;
            quickFind.mux.setQuickFindPolicy( policy );

            chooseAndLetTheQuickFindFinish( "Find &next" );

            THEN( "the QuickFind pattern is the selected text escaped, standing for itself "
                  "rather than for any character" )
            {
                REQUIRE( quickFindPattern->getPattern() == QRegularExpression::escape( "." ) );
            }
        }

        WHEN( "Find next is chosen under a Policy reading a pattern as a fixed string" )
        {
            policy.quickFindRegexpType = SearchRegexpType::FixedString;
            quickFind.mux.setQuickFindPolicy( policy );

            chooseAndLetTheQuickFindFinish( "Find &next" );

            THEN( "the QuickFind pattern is the selected text as it stands" )
            {
                REQUIRE( quickFindPattern->getPattern() == "." );
            }
        }
    }
}

namespace {

// Records the region of every paint event a widget receives.
class PaintedRegions : public QObject {
public:
    explicit PaintedRegions( QWidget* widget )
    {
        widget->installEventFilter( this );
    }

    QRegion painted;

protected:
    bool eventFilter( QObject* watched, QEvent* event ) override
    {
        if ( event->type() == QEvent::Paint ) {
            painted += static_cast<QPaintEvent*>( event )->region();
        }
        return QObject::eventFilter( watched, event );
    }
};

void moveMouseTo( LogTableView& view, const QPoint& position )
{
    QMouseEvent move( QEvent::MouseMove, position, view.viewport()->mapToGlobal( position ),
                      Qt::NoButton, Qt::NoButton, Qt::NoModifier );
    QCoreApplication::sendEvent( view.viewport(), &move );
}

// Where a Row is drawn in the viewport, across its whole width.
QRect rowRect( const LogTableView& view, int row )
{
    return QRect( 0, view.rowViewportPosition( row ), view.viewport()->width(),
                  view.rowHeight( row ) );
}

} // namespace

SCENARIO( "Moving the mouse to another Row of the Table View repaints only the two Rows",
          "[logtableview][hover]" )
{
    const auto format = makeFormat();
    FakeLogData logData( SaveLines );
    LogTableView view;
    open( view, format, logData );
    view.setActive( true );
    view.show();
    REQUIRE( QTest::qWaitForWindowExposed( &view ) );
    REQUIRE( view.model()->rowCount() == 5 );

    GIVEN( "the mouse over Row 1" )
    {
        moveMouseTo( view, centerOfRow( view, 1 ) );
        QTest::qWait( 20 );
        PaintedRegions regions( view.viewport() );

        WHEN( "the mouse moves to Row 3" )
        {
            moveMouseTo( view, centerOfRow( view, 3 ) );
            QTest::qWait( 20 );

            THEN( "Rows 1 and 3 are repainted, and no other Row" )
            {
                REQUIRE( regions.painted.intersects( rowRect( view, 1 ) ) );
                REQUIRE( regions.painted.intersects( rowRect( view, 3 ) ) );
                REQUIRE( ( regions.painted - rowRect( view, 1 ) - rowRect( view, 3 ) ).isEmpty() );
            }
        }

        WHEN( "the mouse leaves the Table View" )
        {
            QEvent leave( QEvent::Leave );
            QCoreApplication::sendEvent( view.viewport(), &leave );
            QTest::qWait( 20 );

            THEN( "only Row 1 is repainted" )
            {
                REQUIRE( regions.painted.intersects( rowRect( view, 1 ) ) );
                REQUIRE( ( regions.painted - rowRect( view, 1 ) ).isEmpty() );
            }
        }
    }
}

namespace {

// What the Table View tells the accessibility clients of its Rows, while it
// lives: QAccessible hands every event to this handler in place of the
// platform.
class AccessibilityEvents {
public:
    explicit AccessibilityEvents( const QObject* view )
    {
        view_ = view;
        received_.clear();
        QAccessible::setActive( true );
        QAccessible::installUpdateHandler( &record );
    }
    ~AccessibilityEvents()
    {
        QAccessible::installUpdateHandler( nullptr );
        view_ = nullptr;
    }
    AccessibilityEvents( const AccessibilityEvents& ) = delete;
    AccessibilityEvents& operator=( const AccessibilityEvents& ) = delete;

    // The selection and focus events the Table View sent.
    std::vector<QAccessible::Event> received() const
    {
        return received_;
    }

private:
    static void record( QAccessibleEvent* event )
    {
        if ( event->object() != view_ ) {
            return;
        }
        switch ( event->type() ) {
        case QAccessible::Focus:
        case QAccessible::Selection:
        case QAccessible::SelectionAdd:
        case QAccessible::SelectionRemove:
        case QAccessible::SelectionWithin:
            received_.push_back( event->type() );
            break;
        default:
            break;
        }
    }

    static inline const QObject* view_ = nullptr;
    static inline std::vector<QAccessible::Event> received_;
};

} // namespace

// On macOS, Qt answers a selection or focus event of a table by building an
// accessibility element for every Row of it anew: seconds for a Log File of
// millions of Log Lines, on every click in any view of it, since every view
// keeps the Table View on its Log Line.
SCENARIO( "Selecting a Row of the Table View tells the accessibility clients nothing",
          "[logtableview][accessibility]" )
{
    const auto format = makeFormat();
    FakeLogData logData( SaveLines );
    LogTableView view;
    open( view, format, logData );
    view.show();
    REQUIRE( QTest::qWaitForWindowExposed( &view ) );
    REQUIRE( view.model()->rowCount() == 5 );

    AccessibilityEvents events( &view );
    REQUIRE( QAccessible::isActive() );

    WHEN( "another view shows a Log Line in the Table View" )
    {
        view.showLogLine( 3_lnum );

        THEN( "its Row is selected, and no selection or focus event is sent" )
        {
            REQUIRE( view.selectionModel()->isRowSelected( 3 ) );
            REQUIRE( events.received().empty() );
        }
    }

    WHEN( "a Row is clicked" )
    {
        const auto row = QRect( 0, view.rowViewportPosition( 1 ), view.viewport()->width(),
                                view.rowHeight( 1 ) );
        QTest::mouseClick( view.viewport(), Qt::LeftButton, Qt::NoModifier, row.center() );

        THEN( "its Row is selected, and no selection or focus event is sent" )
        {
            REQUIRE( view.selectionModel()->isRowSelected( 1 ) );
            REQUIRE( events.received().empty() );
        }
    }
}

namespace {

QStringList manyLines( int count )
{
    QStringList lines;
    for ( int line = 0; line < count; ++line ) {
        lines.append( QString( "Jan  1 12:00:00 host%1 message %1" ).arg( line ) );
    }
    return lines;
}

bool isAtBottom( const LogTableView& view )
{
    const auto* scrollBar = view.verticalScrollBar();
    return scrollBar->maximum() > 0 && scrollBar->value() == scrollBar->maximum();
}

} // namespace

// Following, the Table View stays on its last Row as the Text View does when
// its viewport changes, and leaves follow only when the user moves the Rows
// away from the bottom (#543).
SCENARIO( "A followed Table View stays at the bottom when its viewport shrinks",
          "[logtableview][follow]" )
{
    const auto format = makeFormat();
    FakeLogData logData( manyLines( 200 ) );
    LogTableView view;
    open( view, format, logData );
    view.setActive( true );
    view.show();
    REQUIRE( QTest::qWaitForWindowExposed( &view ) );
    view.followSet( true );
    QCoreApplication::processEvents();
    REQUIRE( isAtBottom( view ) );
    QSignalSpy followChanged( &view, &LogTableView::followModeChanged );

    WHEN( "the Table View is made shorter" )
    {
        view.resize( view.width(), view.height() / 2 );
        QCoreApplication::processEvents();

        THEN( "it is still at the bottom" )
        {
            REQUIRE( isAtBottom( view ) );
        }

        AND_WHEN( "Shift is pressed" )
        {
            view.setFocus();
            QTest::keyClick( &view, Qt::Key_Shift );

            THEN( "follow stays on" )
            {
                REQUIRE( followChanged.isEmpty() );
            }
        }
    }

    WHEN( "the font grows" )
    {
        auto font = view.font();
        font.setPointSize( font.pointSize() * 2 );
        view.updateFont( font );
        QCoreApplication::processEvents();

        THEN( "it is still at the bottom, and follow stays on" )
        {
            REQUIRE( isAtBottom( view ) );
            REQUIRE( followChanged.isEmpty() );
        }
    }

    WHEN( "Page Up is pressed on the last Row" )
    {
        view.selectionModel()->setCurrentIndex( view.model()->index( 199, 0 ),
                                                QItemSelectionModel::NoUpdate );
        view.setFocus();
        QTest::keyClick( &view, Qt::Key_PageUp );

        THEN( "follow is off" )
        {
            REQUIRE_FALSE( isAtBottom( view ) );
            REQUIRE( followChanged.count() == 1 );
            REQUIRE( followChanged.front().front().toBool() == false );
        }
    }
}

namespace {

// The Log Lines of RowsFromLogLine100 as a Table View shows them, with a quote
// and a separator in a message.
QStringList csvLines()
{
    auto lines = offsetLines();
    lines[ 102 ] = R"(Jan  1 12:00:02 host2 said "hi", then left)";
    return lines;
}

QByteArray csvFile( std::initializer_list<QByteArray> lines )
{
    QByteArray bytes = "\xEF\xBB\xBF";
    for ( const auto& line : lines ) {
        bytes += line + "\r\n";
    }
    return bytes;
}

} // namespace

SCENARIO( "Export as CSV in the Table View writes the chosen Rows and columns",
          "[logtableview][csvexport]" )
{
    const auto format = makeFormat();
    FakeLogData logData( csvLines() );
    LogTableView view( std::make_shared<RowsFromLogLine100>() );
    open( view, format, logData );
    view.setLogFilePath( "/logs/app.log" );

    const QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    CsvExportDialog::Choices choices;
    choices.fileName = dir.filePath( "export.csv" );

    GIVEN( "a Row selected" )
    {
        selectRows( view, { 3 } );

        WHEN( "the dialog is set up" )
        {
            const auto setup = view.csvExportSetup();

            THEN( "it offers the selected Rows, the Line column unchecked and every column of "
                  "the table checked, and proposes the Log File's name" )
            {
                REQUIRE( setup.hasSelection );
                QStringList names;
                std::vector<bool> checked;
                for ( const auto& column : setup.columns ) {
                    names << column.name;
                    checked.push_back( column.checked );
                }
                REQUIRE( names
                         == QStringList{ "Line", "timestamp", "Δt", "level", "host", "body" } );
                REQUIRE( checked == std::vector<bool>{ false, true, true, true, true, true } );
                REQUIRE( setup.proposedFileName == "/logs/app.log.csv" );
            }
        }
    }

    GIVEN( "no Row selected" )
    {
        view.clearSelection();

        THEN( "the dialog does not offer the selected Rows" )
        {
            REQUIRE( !view.csvExportSetup().hasSelection );
        }
    }

    GIVEN( "every Row, with the Line column and a header row" )
    {
        choices.columns = { 0, 1, 5 };
        choices.header = true;

        WHEN( "the Table View exports" )
        {
            view.exportCsvTo( choices );

            THEN( "the file holds every Row in the table's order, each Log Line numbered from 1" )
            {
                REQUIRE( contentOf( choices.fileName )
                         == csvFile( { "Line,timestamp,body", "101,Jan  1 12:00:00,message 00",
                                       "102,Jan  1 12:00:01,message 01",
                                       R"(103,Jan  1 12:00:02,"said ""hi"", then left")",
                                       "104,Jan  1 12:00:03,message 03",
                                       "105,Jan  1 12:00:04,message 04" } ) );
            }
        }
    }

    GIVEN( "Rows selected out of order, separated by tabs, without a header row" )
    {
        selectRows( view, { 4, 2 } );
        choices.selectedRowsOnly = true;
        choices.columns = { 4, 5 };
        choices.separator = '\t';
        choices.header = false;

        WHEN( "the Table View exports" )
        {
            view.exportCsvTo( choices );

            THEN( "the file holds only those Rows, in Log Line order" )
            {
                REQUIRE( contentOf( choices.fileName )
                         == csvFile( { R"(host2)"
                                       "\t"
                                       R"("said ""hi"", then left")",
                                       "host04\tmessage 04" } ) );
            }
        }
    }
}

SCENARIO( "Exclude from search in the context menu needs text selected within a Log Line, as "
          "Replace search and Add to search do",
          "[logtableview][contextmenu]" )
{
    const auto format = makeFormat();
    FakeLogData logData( SaveLines );

    GIVEN( "a Text View" )
    {
        QuickFindPattern quickFindPattern;
        quickFindPattern.changeSearchPattern( QStringLiteral( "host2" ),
                                              /* useExtendedRegexp */ false );
        TextView view( &logData, &quickFindPattern );
        view.resize( 800, 400 );

        WHEN( "the context menu is opened without a selection" )
        {
            const auto menu = view.createContextMenu( QPoint( 100, 2 ) );

            THEN( "the three search entries are disabled (#995)" )
            {
                REQUIRE( enabledEntries( *menu, searchEntries() ).isEmpty() );
            }
        }

        WHEN( "the context menu is opened with one whole Log Line selected" )
        {
            view.selectAndDisplayLine( 0_lnum );
            const auto menu = view.createContextMenu( QPoint( 100, 2 ) );

            THEN( "the three search entries are disabled (#995)" )
            {
                REQUIRE( enabledEntries( *menu, searchEntries() ).isEmpty() );
            }
        }

        AND_GIVEN( "the text host2 selected within a Log Line" )
        {
            QSignalSpy selected( &view, &AbstractLogView::newSelection );
            view.selectAndDisplayLine( 0_lnum );
            selected.clear();
            view.searchForward();
            REQUIRE( ( !selected.isEmpty() || selected.wait( 10000 ) ) );
            REQUIRE( view.getSelectedText() == "host2" );

            WHEN( "the context menu is opened and Exclude from search chosen" )
            {
                QSignalSpy excluded(
                    &view, qOverload<const QString&>( &AbstractLogView::excludeFromSearch ) );
                const auto menu = view.createContextMenu( QPoint( 100, 2 ) );
                const auto enabled = enabledEntries( *menu, searchEntries() );
                choose( *menu, "&Exclude from search" );

                THEN( "the three search entries are enabled, and the selection is excluded from "
                      "the search (#995)" )
                {
                    REQUIRE( enabled == searchEntries() );
                    REQUIRE( excluded.count() == 1 );
                    REQUIRE( excluded.at( 0 ).at( 0 ).toString() == "host2" );
                }
            }
        }
    }

    GIVEN( "a Table View" )
    {
        InspectedTableView view;
        open( view, format, logData );
        view.setActive( true );
        showUntilExposed( view );
        QCoreApplication::processEvents();

        WHEN( "the context menu is opened without a selection" )
        {
            view.clearSelection();
            const auto menu = view.createContextMenu( centerOfRow( view, 0 ) );

            THEN( "the three search entries are disabled (#995)" )
            {
                REQUIRE( enabledEntries( *menu, searchEntries() ).isEmpty() );
            }
        }

        WHEN( "the context menu is opened with one whole Row selected" )
        {
            selectRows( view, { 0 } );
            const auto menu = view.createContextMenu( centerOfRow( view, 0 ) );

            THEN( "the three search entries are disabled (#995)" )
            {
                REQUIRE( enabledEntries( *menu, searchEntries() ).isEmpty() );
            }
        }

        AND_GIVEN( "the word host2 selected within its cell" )
        {
            doubleClickWord( view, 1, "host2" );
            REQUIRE( view.selectedText() == "host2" );

            WHEN( "the context menu is opened and Exclude from search chosen" )
            {
                QSignalSpy excluded( &view, &LogTableView::excludeFromSearch );
                const auto menu = view.createContextMenu( centerOfRow( view, 1 ) );
                const auto enabled = enabledEntries( *menu, searchEntries() );
                choose( *menu, "&Exclude from search" );

                THEN( "the three search entries are enabled, and the selection is excluded from "
                      "the search (#995)" )
                {
                    REQUIRE( enabled == searchEntries() );
                    REQUIRE( excluded.count() == 1 );
                    REQUIRE( excluded.at( 0 ).at( 0 ).toString() == "host2" );
                }
            }
        }
    }
}

SCENARIO( "The Value Names submenu of the Table View switches the tab's Value Names",
          "[logtableview][contextmenu][valuenames]" )
{
    const auto format = makeFormat();
    FakeLogData logData( SaveLines );
    InspectedTableView tableView;
    open( tableView, format, logData );
    QSignalSpy requested( &tableView, &LogTableView::showValueNamesRequested );

    GIVEN( "the tab showing Value Names" )
    {
        tableView.valueNamesShownSet( true );
        const auto menu = tableView.createContextMenu( centerOfRow( tableView, 0 ) );
        auto* show = contextMenuEntry( *menu, "Value Names" )->menu()->actions().front();

        THEN( "Show Value Names is checked" )
        {
            REQUIRE( show->isChecked() );
        }

        WHEN( "it is chosen" )
        {
            show->trigger();

            THEN( "the Table View asks for the tab's Value Names switched off" )
            {
                REQUIRE( requested.count() == 1 );
                REQUIRE_FALSE( requested.front().front().toBool() );
            }
        }
    }
}
