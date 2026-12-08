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

#include "commandpalette.h"
#include "configuration.h"
#include "keyboard_modifiers.h"
#include "logformatcatalog.h"
#include "mainwindow.h"
#include "session.h"
#include "shortcuts.h"
#include "shown_widget.h"
#include "test_policies.h"
#include "theme.h"

#include <QAction>
#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QFontMetrics>
#include <QImage>
#include <QKeySequence>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QTest>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstdlib>

// The Command Palette opens through a Tools menu action and its configurable
// shortcut (#484).

namespace {

QDialog* visiblePalette( MainWindow& window )
{
    for ( auto* dialog : window.findChildren<QDialog*>() ) {
        if ( dialog->inherits( "CommandPalette" ) && dialog->isVisible() ) {
            return dialog;
        }
    }
    return nullptr;
}

void hidePalette( MainWindow& window )
{
    if ( auto* palette = visiblePalette( window ) ) {
        palette->hide();
    }
    QTest::qWait( 50 );
}

QAction* toolsPaletteAction( MainWindow& window )
{
    for ( auto* top : window.menuBar()->actions() ) {
        if ( !top->menu() || top->text().remove( '&' ) != QStringLiteral( "Tools" ) ) {
            continue;
        }
        for ( auto* entry : top->menu()->actions() ) {
            if ( entry->text().startsWith( QStringLiteral( "Command Palette" ) ) ) {
                return entry;
            }
        }
    }
    return nullptr;
}

} // namespace

SCENARIO( "The Command Palette opens from the Tools menu and its shortcut",
          "[mainwindow][palette]" )
{
    auto session
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    MainWindow window( WindowSession{ session, "Main", 0 },
                       std::make_shared<logsquirl::plugins::ApplicationPlugins>() );
    window.resize( 900, 600 );
    window.show();
    window.activateWindow();
    REQUIRE( QTest::qWaitForWindowActive( &window ) );

    GIVEN( "the default shortcut" )
    {
        auto* action = toolsPaletteAction( window );
        REQUIRE( action != nullptr );

        THEN( "the Tools entry shows Ctrl+Shift+P" )
        {
            REQUIRE( action->shortcut() == QKeySequence( Qt::CTRL | Qt::SHIFT | Qt::Key_P ) );
        }

        WHEN( "the Tools action is triggered" )
        {
            action->trigger();
            QTest::qWait( 50 );

            THEN( "the palette is open" )
            {
                REQUIRE( visiblePalette( window ) != nullptr );
            }
        }

        WHEN( "the shortcut key is pressed" )
        {
            hidePalette( window );
            REQUIRE( visiblePalette( window ) == nullptr );
            QTest::keyClick( &window, Qt::Key_P, Qt::ControlModifier | Qt::ShiftModifier );
            keyboard_modifiers::release();
            QTest::qWait( 50 );

            THEN( "the palette is open" )
            {
                REQUIRE( visiblePalette( window ) != nullptr );
            }
        }
    }

    GIVEN( "the shortcut is rebound to Ctrl+Alt+K" )
    {
        auto& config = Configuration::get();
        const auto original = config.shortcuts();
        auto rebound = original;
        rebound[ ShortcutAction::MainWindowCommandPalette ]
            = QStringList{ QKeySequence( Qt::CTRL | Qt::ALT | Qt::Key_K ).toString() };
        config.setShortcuts( rebound );
        window.applySettingsChange();
        hidePalette( window );

        WHEN( "the old key is pressed" )
        {
            QTest::keyClick( &window, Qt::Key_P, Qt::ControlModifier | Qt::ShiftModifier );
            keyboard_modifiers::release();
            QTest::qWait( 50 );

            THEN( "nothing opens" )
            {
                REQUIRE( visiblePalette( window ) == nullptr );
            }
        }

        WHEN( "the new key is pressed" )
        {
            QTest::keyClick( &window, Qt::Key_K, Qt::ControlModifier | Qt::AltModifier );
            keyboard_modifiers::release();
            QTest::qWait( 50 );

            THEN( "the palette is open" )
            {
                REQUIRE( visiblePalette( window ) != nullptr );
            }
        }

        config.setShortcuts( original );
        window.applySettingsChange();
    }

    hidePalette( window );
    window.close();
}

namespace {

/// The names the shown palette lists, each with its category.
QStringList paletteEntries( QDialog& palette )
{
    QStringList entries;
    auto* list = palette.findChild<QListWidget*>();
    REQUIRE( list != nullptr );
    for ( int row = 0; row < list->count(); ++row ) {
        const auto* item = list->item( row );
        entries.append( item->data( Qt::UserRole + 1 ).toString() + u'/' + item->text() );
    }
    return entries;
}

} // namespace

// The palette names its entries as the Shortcuts list names its commands:
// without the mnemonic, however a translation writes it, and without the
// dots of an entry that opens a dialog (#937).
SCENARIO( "The Command Palette names its entries without mnemonic leftovers",
          "[mainwindow][palette]" )
{
    auto session
        = std::make_shared<Session>( testSettingsPolicies(), std::make_shared<LogFormatCatalog>() );
    MainWindow window( WindowSession{ session, "Main", 0 },
                       std::make_shared<logsquirl::plugins::ApplicationPlugins>() );
    window.resize( 900, 600 );
    window.show();
    window.activateWindow();
    REQUIRE( QTest::qWaitForWindowActive( &window ) );

    GIVEN( "Tools entries written as a Chinese translation and with a doubled ampersand" )
    {
        auto* palette = toolsPaletteAction( window );
        REQUIRE( palette != nullptr );
        QMenu* tools = nullptr;
        for ( auto* top : window.menuBar()->actions() ) {
            if ( top->menu() && top->text().remove( '&' ) == QStringLiteral( "Tools" ) ) {
                tools = top->menu();
            }
        }
        REQUIRE( tools != nullptr );
        auto* chinese = tools->addAction( QStringLiteral( "关闭(&C)..." ) );
        auto* ampersand = tools->addAction( QStringLiteral( "Save && &Reload" ) );

        WHEN( "the palette opens" )
        {
            palette->trigger();
            QTest::qWait( 50 );
            auto* shown = visiblePalette( window );
            REQUIRE( shown != nullptr );
            const auto entries = paletteEntries( *shown );

            THEN( "each is named without its mnemonic and dots, the ampersand kept" )
            {
                CHECK( entries.contains( QStringLiteral( "Tools/关闭" ) ) );
                CHECK( entries.contains( QStringLiteral( "Tools/Save & Reload" ) ) );
                CHECK( entries.contains( QStringLiteral( "Tools/Preferences" ) ) );
                for ( const auto& entry : entries ) {
                    INFO( entry.toStdString() );
                    if ( entry != QStringLiteral( "Tools/Save & Reload" ) ) {
                        CHECK_FALSE( entry.contains( u'&' ) );
                    }
                    CHECK_FALSE( entry.endsWith( QStringLiteral( "..." ) ) );
                }
            }
        }

        hidePalette( window );
        tools->removeAction( chinese );
        tools->removeAction( ampersand );
        delete chinese;
        delete ampersand;
    }

    window.close();
}

namespace {

/// The list of a shown palette as it is seen: its grab over the Theme's menu
/// fill, since the list may be transparent over the palette's frame.
QImage paintedList( QListWidget& list )
{
    const auto grabbed = list.viewport()->grab().toImage();
    QImage image( grabbed.size(), QImage::Format_RGB32 );
    image.fill( Theme::active().color( ColorToken::Menu ) );
    QPainter painter( &image );
    painter.drawImage( QPoint( 0, 0 ), grabbed );
    return image;
}

/// Where the delegate puts the parts of a row: the shortcut, in the secondary
/// text role (#1012), right-aligned 8px from the row's edge, the badge 16px left of
/// it, and the name's end 16px left of the leftmost of the two.
struct RowParts {
    QRect badge;
    int shortcutLeft = 0;
    int nameEnd = 0;
};

RowParts expectedParts( const QListWidget& /*list*/, const QRect& rect, const QString& category,
                        const QString& shortcut )
{
    RowParts parts;
    const int anchor = rect.right() + 1 - 8;
    const auto shortcutFont = Theme::textRoleFont( TextRole::Secondary, QApplication::font() );
    parts.shortcutLeft = anchor - QFontMetrics( shortcutFont ).horizontalAdvance( shortcut );
    int left = parts.shortcutLeft;
    if ( !category.isEmpty() ) {
        const QFontMetrics badgeMetrics( shortcutFont );
        const int width = badgeMetrics.boundingRect( category ).width() + 8;
        const int height = badgeMetrics.height() + 2;
        parts.badge = QRect( parts.shortcutLeft - 16 - width,
                             rect.top() + ( rect.height() - height ) / 2, width, height );
        left = parts.badge.left();
    }
    parts.nameEnd = left - 16;
    return parts;
}

/// The pixels in columns [left, right) of a row that differ visibly from the
/// row's background. Antialiased text hits no exact color, so a pixel counts
/// by its distance to the background, which holds for any font and platform.
int inkPixels( const QImage& image, const QRect& row, int left, int right )
{
    const auto background = image.pixelColor( row.right() - 2, row.center().y() );
    int count = 0;
    for ( int y = row.top() + 3; y <= row.bottom() - 3; ++y ) {
        for ( int x = std::max( left, 0 ); x < std::min( right, image.width() ); ++x ) {
            const auto pixel = image.pixelColor( x, y );
            const int distance = std::max( { std::abs( pixel.red() - background.red() ),
                                             std::abs( pixel.green() - background.green() ),
                                             std::abs( pixel.blue() - background.blue() ) } );
            if ( distance > 40 ) {
                ++count;
            }
        }
    }
    return count;
}

/// The item delegate the palette had before it drew badge and shortcut: the
/// name alone, in rows as high as the palette's.
class PlainDelegate : public QStyledItemDelegate {
public:
    QSize sizeHint( const QStyleOptionViewItem& option, const QModelIndex& index ) const override
    {
        auto hint = QStyledItemDelegate::sizeHint( option, index );
        hint.setHeight( std::max( hint.height(), 32 ) );
        return hint;
    }
};

} // namespace

// A long name ends, elided, before the category badge and the shortcut, with
// the gap that lies between those two; a short one is drawn as the plain item
// delegate draws it (#1042).
SCENARIO( "The Command Palette elides a long name before its badge and shortcut", "[ui][palette]" )
{
    const auto longName = QStringLiteral(
        "Show every line of the current file that a long running plugin search has found "
        "in all of the opened files, including the ones that were closed since then" );

    for ( const auto& themeName : { Theme::defaultTheme(), QString( Theme::DarkKey ) } ) {
        GIVEN( "a palette in the " + themeName.toStdString()
               + " Theme listing a long name with and without a category, and a short one" )
        {
            Theme::apply( themeName );
            CommandPalette palette;
            palette.setCommands( {
                { longName,
                  QStringLiteral( "Plugin: Search" ),
                  QStringLiteral( "Ctrl+Shift+F" ),
                  {} },
                { longName, QString(), QStringLiteral( "Ctrl+Shift+F" ), {} },
                { QStringLiteral( "Find" ),
                  QStringLiteral( "Edit" ),
                  QStringLiteral( "Ctrl+F" ),
                  {} },
            } );
            showUntilExposed( palette );
            QTest::qWait( 20 );
            auto* list = palette.findChild<QListWidget*>();
            REQUIRE( list != nullptr );
            REQUIRE( list->count() == 3 );

            for ( int selected = 0; selected < list->count(); ++selected ) {
                list->setCurrentRow( selected );
                QCoreApplication::processEvents();
                const auto image = paintedList( *list );

                // The same rows drawn by the plain delegate: the name alone, as
                // the palette drew it before badge and shortcut were added.
                auto* delegate = list->itemDelegate();
                PlainDelegate plain;
                list->setItemDelegate( &plain );
                const auto plainImage = paintedList( *list );
                list->setItemDelegate( delegate );
                REQUIRE( plainImage.size() == image.size() );

                for ( int row = 0; row < list->count(); ++row ) {
                    const auto* item = list->item( row );
                    // A long name's item is wider than the list, but the list paints
                    // every row as wide as its viewport.
                    const auto rect
                        = list->visualItemRect( item ).intersected( list->viewport()->rect() );
                    const auto category = item->data( Qt::UserRole + 1 ).toString();
                    const auto shortcut = item->data( Qt::UserRole + 2 ).toString();
                    const auto parts = expectedParts( *list, rect, category, shortcut );
                    INFO( "row " << row << ( row == selected ? " selected" : " unselected" ) );
                    REQUIRE( rect.width() > 300 );

                    if ( !category.isEmpty() ) {
                        INFO( "the badge is where it is expected" );
                        REQUIRE(
                            image.pixelColor( parts.badge.right() - 1, parts.badge.center().y() )
                                .rgb()
                            == Theme::active().color( ColorToken::BadgeBackground ).rgb() );
                    }

                    // Plain checks rather than THEN sections: a section met again in
                    // a later round of these loops would be skipped by Catch2.
                    if ( row == 0 ) {
                        INFO( "the long name leaves the gap before the badge and the gap "
                              "between badge and shortcut empty, and reaches up to its end" );
                        CHECK( inkPixels( image, rect, parts.nameEnd, parts.badge.left() ) == 0 );
                        CHECK( inkPixels( image, rect, parts.badge.right() + 1, parts.shortcutLeft )
                               == 0 );
                        CHECK( inkPixels( image, rect, parts.nameEnd - 24, parts.nameEnd ) > 0 );
                    }
                    else if ( row == 1 ) {
                        INFO( "the long name without a category leaves the gap before the "
                              "shortcut empty, and reaches up to its end" );
                        CHECK( inkPixels( image, rect, parts.nameEnd, parts.shortcutLeft ) == 0 );
                        CHECK( inkPixels( image, rect, parts.nameEnd - 24, parts.nameEnd ) > 0 );
                    }
                    else {
                        INFO( "the short name is drawn as the plain delegate draws it" );
                        const QRect nameArea( rect.left(), rect.top(), parts.nameEnd - rect.left(),
                                              rect.height() );
                        CHECK( image.copy( nameArea ) == plainImage.copy( nameArea ) );
                    }
                }
            }

            Theme::apply( Theme::defaultTheme() );
        }
    }
}
