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

// "Show only this" of the sidebar's trees and the way back (#889): the
// SoloSelection the sidebar's tabs use. The Filters tab's are in
// filterspanel_test.cpp.

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QMenu>
#include <QMetaObject>
#include <QSignalSpy>
#include <QTreeWidget>
#include <QTreeWidgetItem>

#include "soloselection.h"

namespace {

// The key of an item of the trees below: its text, empty for a group with
// items under it.
QString textKey( const QTreeWidgetItem* item )
{
    return item->childCount() > 0 ? QString{} : item->text( 0 );
}

// Group A with the items a1 and a2, group B with b1, and the group C without
// items; all unchecked.
void fill( QTreeWidget& tree )
{
    const auto addGroup = [ &tree ]( const QString& name, const QStringList& items ) {
        auto* group = new QTreeWidgetItem( &tree, { name } );
        group->setFlags( group->flags() | Qt::ItemIsAutoTristate | Qt::ItemIsUserCheckable );
        group->setCheckState( 0, Qt::Unchecked );
        for ( const auto& text : items ) {
            auto* item = new QTreeWidgetItem( group, { text } );
            item->setFlags( item->flags() | Qt::ItemIsUserCheckable );
            item->setCheckState( 0, Qt::Unchecked );
        }
    };
    addGroup( QStringLiteral( "A" ), { QStringLiteral( "a1" ), QStringLiteral( "a2" ) } );
    addGroup( QStringLiteral( "B" ), { QStringLiteral( "b1" ) } );
    addGroup( QStringLiteral( "C" ), {} );
}

// The texts of the checked units, in tree order.
QStringList checked( const QTreeWidget& tree )
{
    QStringList texts;
    for ( int g = 0; g < tree.topLevelItemCount(); ++g ) {
        const auto* group = tree.topLevelItem( g );
        if ( group->childCount() == 0 && group->checkState( 0 ) == Qt::Checked ) {
            texts.append( group->text( 0 ) );
        }
        for ( int c = 0; c < group->childCount(); ++c ) {
            if ( group->child( c )->checkState( 0 ) == Qt::Checked ) {
                texts.append( group->child( c )->text( 0 ) );
            }
        }
    }
    return texts;
}

QTreeWidgetItem* itemNamed( QTreeWidget& tree, const QString& text )
{
    const auto found = tree.findItems( text, Qt::MatchExactly | Qt::MatchRecursive );
    REQUIRE( found.size() == 1 );
    return found.first();
}

QAction* actionOf( const QMenu& menu, const QString& text )
{
    for ( auto* action : menu.actions() ) {
        if ( action->text() == text ) {
            return action;
        }
    }
    return nullptr;
}

const QString ShowOnlyThis = QStringLiteral( "Show only this" );
const QString RestorePrevious = QStringLiteral( "Restore previous selection" );

} // namespace

SCENARIO( "Show only this checks one item or group and Restore brings the checks back",
          "[ui][soloselection]" )
{
    GIVEN( "a tree with a1, b1 and the group C checked" )
    {
        QTreeWidget tree;
        fill( tree );
        SoloSelection solo( &tree, textKey );
        QSignalSpy changed( &solo, &SoloSelection::checksChanged );
        QSignalSpy itemChanged( &tree, &QTreeWidget::itemChanged );
        for ( const auto* text : { "a1", "b1", "C" } ) {
            itemNamed( tree, QString::fromLatin1( text ) )->setCheckState( 0, Qt::Checked );
        }
        itemChanged.clear();

        THEN( "there is nothing to restore" )
        {
            REQUIRE_FALSE( solo.canRestore() );
        }

        WHEN( "a2 is shown only" )
        {
            solo.showOnly( itemNamed( tree, QStringLiteral( "a2" ) ) );

            THEN( "only a2 is checked, told once and not item by item" )
            {
                REQUIRE( checked( tree ) == QStringList{ QStringLiteral( "a2" ) } );
                REQUIRE( changed.count() == 1 );
                REQUIRE( itemChanged.isEmpty() );
                REQUIRE( solo.canRestore() );
            }

            AND_WHEN( "the previous selection is restored" )
            {
                solo.restore();

                THEN( "the checks from before are back, and there is nothing more to restore" )
                {
                    REQUIRE( checked( tree )
                             == QStringList{ QStringLiteral( "a1" ), QStringLiteral( "b1" ),
                                             QStringLiteral( "C" ) } );
                    REQUIRE( changed.count() == 2 );
                    REQUIRE_FALSE( solo.canRestore() );
                }
            }
        }

        WHEN( "the group A is shown only" )
        {
            solo.showOnly( itemNamed( tree, QStringLiteral( "A" ) ) );

            THEN( "its items are checked, nothing else" )
            {
                REQUIRE( checked( tree )
                         == QStringList{ QStringLiteral( "a1" ), QStringLiteral( "a2" ) } );
            }
        }

        WHEN( "the group C, without items, is shown only" )
        {
            solo.showOnly( itemNamed( tree, QStringLiteral( "C" ) ) );

            THEN( "it alone is checked" )
            {
                REQUIRE( checked( tree ) == QStringList{ QStringLiteral( "C" ) } );
            }
        }

        WHEN( "a2 and then b1 are shown only" )
        {
            solo.showOnly( itemNamed( tree, QStringLiteral( "a2" ) ) );
            solo.showOnly( itemNamed( tree, QStringLiteral( "b1" ) ) );
            solo.restore();

            THEN( "Restore brings back the checks from before the last one" )
            {
                REQUIRE( checked( tree ) == QStringList{ QStringLiteral( "a2" ) } );
            }
        }

        WHEN( "the tree is built again, with an item more, between Show only this and Restore" )
        {
            solo.showOnly( itemNamed( tree, QStringLiteral( "a2" ) ) );
            tree.clear();
            fill( tree );
            itemNamed( tree, QStringLiteral( "a2" ) )->setCheckState( 0, Qt::Checked );
            auto* added = new QTreeWidgetItem( itemNamed( tree, QStringLiteral( "B" ) ),
                                               { QStringLiteral( "b2" ) } );
            added->setFlags( added->flags() | Qt::ItemIsUserCheckable );
            added->setCheckState( 0, Qt::Checked );
            solo.restore();

            THEN( "the checks are restored by their keys, and the new item keeps its own" )
            {
                REQUIRE( checked( tree )
                         == QStringList{ QStringLiteral( "a1" ), QStringLiteral( "b1" ),
                                         QStringLiteral( "b2" ), QStringLiteral( "C" ) } );
            }
        }
    }
}

SCENARIO( "The context menu of a sidebar tree offers Show only this and Restore",
          "[ui][soloselection]" )
{
    GIVEN( "a tree with a1 checked" )
    {
        QTreeWidget tree;
        fill( tree );
        SoloSelection solo( &tree, textKey );
        itemNamed( tree, QStringLiteral( "a1" ) )->setCheckState( 0, Qt::Checked );

        THEN( "the menu of an item offers Show only this, and a disabled Restore" )
        {
            const auto menu = solo.contextMenu( itemNamed( tree, QStringLiteral( "b1" ) ) );
            REQUIRE( menu->actions().size() == 2 );
            REQUIRE( actionOf( *menu, ShowOnlyThis ) != nullptr );
            REQUIRE( actionOf( *menu, RestorePrevious ) != nullptr );
            REQUIRE_FALSE( actionOf( *menu, RestorePrevious )->isEnabled() );
        }

        THEN( "the menu off the items offers Restore alone" )
        {
            const auto menu = solo.contextMenu( nullptr );
            REQUIRE( menu->actions().size() == 1 );
            REQUIRE( actionOf( *menu, RestorePrevious ) != nullptr );
        }

        WHEN( "Show only this of b1's menu is triggered" )
        {
            const auto menu = solo.contextMenu( itemNamed( tree, QStringLiteral( "b1" ) ) );
            actionOf( *menu, ShowOnlyThis )->trigger();

            THEN( "b1 alone is checked" )
            {
                REQUIRE( checked( tree ) == QStringList{ QStringLiteral( "b1" ) } );
            }

            AND_WHEN( "Restore of the next menu is triggered" )
            {
                const auto next = solo.contextMenu( itemNamed( tree, QStringLiteral( "a2" ) ) );
                REQUIRE( actionOf( *next, RestorePrevious )->isEnabled() );
                actionOf( *next, RestorePrevious )->trigger();

                THEN( "a1 is checked again" )
                {
                    REQUIRE( checked( tree ) == QStringList{ QStringLiteral( "a1" ) } );
                }
            }
        }

        WHEN( "the tree is built again while the menu of b1 is open" )
        {
            const auto menu = solo.contextMenu( itemNamed( tree, QStringLiteral( "b1" ) ) );
            tree.clear();
            fill( tree );
            actionOf( *menu, ShowOnlyThis )->trigger();

            THEN( "Show only this does nothing" )
            {
                REQUIRE( checked( tree ).isEmpty() );
                REQUIRE_FALSE( solo.canRestore() );
            }
        }
    }
}

SCENARIO( "Show only this reaches the groups under headings and leaves the headings alone",
          "[ui][soloselection]" )
{
    // #998: the Filters tab holds its groups under the headings of their
    // sections.
    GIVEN( "a tree whose heading H holds the group A with a1 and a2 and the group C without "
           "items, and whose heading K holds the group B with b1; a1 and b1 checked" )
    {
        QTreeWidget tree;
        const auto addHeading = [ &tree ]( const QString& name ) {
            auto* heading = new QTreeWidgetItem( &tree, { name } );
            heading->setFlags( Qt::ItemIsEnabled );
            return heading;
        };
        const auto addGroup = []( QTreeWidgetItem* heading, const QString& name,
                                  const QStringList& items ) {
            auto* group = new QTreeWidgetItem( heading, { name } );
            group->setFlags( group->flags() | Qt::ItemIsAutoTristate | Qt::ItemIsUserCheckable );
            group->setCheckState( 0, Qt::Unchecked );
            for ( const auto& text : items ) {
                auto* item = new QTreeWidgetItem( group, { text } );
                item->setFlags( item->flags() | Qt::ItemIsUserCheckable );
                item->setCheckState( 0, Qt::Unchecked );
            }
        };
        auto* h = addHeading( QStringLiteral( "H" ) );
        addGroup( h, QStringLiteral( "A" ), { QStringLiteral( "a1" ), QStringLiteral( "a2" ) } );
        addGroup( h, QStringLiteral( "C" ), {} );
        auto* k = addHeading( QStringLiteral( "K" ) );
        addGroup( k, QStringLiteral( "B" ), { QStringLiteral( "b1" ) } );

        const auto isHeading
            = []( const QTreeWidgetItem* item ) { return item->parent() == nullptr; };
        // A heading is no unit: the key of a group with items under it.
        const auto key = []( const QTreeWidgetItem* item ) {
            return item->parent() == nullptr ? QString{} : textKey( item );
        };
        SoloSelection solo( &tree, key, isHeading );
        QSignalSpy changed( &solo, &SoloSelection::checksChanged );
        itemNamed( tree, QStringLiteral( "a1" ) )->setCheckState( 0, Qt::Checked );
        itemNamed( tree, QStringLiteral( "b1" ) )->setCheckState( 0, Qt::Checked );

        const auto checkedUnits = [ &tree ] {
            QStringList texts;
            const auto all
                = tree.findItems( QStringLiteral( "*" ), Qt::MatchWildcard | Qt::MatchRecursive );
            for ( const auto* item : all ) {
                if ( item->parent() != nullptr && item->childCount() == 0
                     && item->checkState( 0 ) == Qt::Checked ) {
                    texts.append( item->text( 0 ) );
                }
            }
            return texts;
        };

        WHEN( "a group under a heading is shown alone" )
        {
            solo.showOnly( itemNamed( tree, QStringLiteral( "B" ) ) );

            THEN( "only its items are checked, under every heading" )
            {
                REQUIRE( checkedUnits() == QStringList{ "b1" } );
            }

            AND_WHEN( "the checks are restored" )
            {
                solo.restore();

                THEN( "those of every heading are back" )
                {
                    REQUIRE( checkedUnits() == QStringList{ "a1", "b1" } );
                }
            }
        }

        WHEN( "the group without items is shown alone" )
        {
            solo.showOnly( itemNamed( tree, QStringLiteral( "C" ) ) );

            THEN( "only it is checked" )
            {
                REQUIRE( checkedUnits() == QStringList{ "C" } );
            }
        }

        WHEN( "a heading is shown alone" )
        {
            solo.showOnly( h );

            THEN( "nothing changes and there is nothing to restore" )
            {
                REQUIRE( checkedUnits() == QStringList{ "a1", "b1" } );
                REQUIRE( changed.isEmpty() );
                REQUIRE_FALSE( solo.canRestore() );
            }
        }

        WHEN( "the context menu of a heading is opened" )
        {
            const auto menu = solo.contextMenu( k );

            THEN( "Show only this is disabled" )
            {
                REQUIRE( actionOf( *menu, ShowOnlyThis ) != nullptr );
                REQUIRE_FALSE( actionOf( *menu, ShowOnlyThis )->isEnabled() );
            }
        }
    }
}

SCENARIO( "Uncheck All unchecks every unit of a sidebar tree and Restore brings the checks back",
          "[ui][soloselection][uncheckall]" )
{
    // #1001: Uncheck All clears every check, those of hidden and collapsed
    // groups too, and can be undone as Show only this can.
    GIVEN( "a tree with a1, b1 and the group C checked, and the group B hidden and A collapsed" )
    {
        QTreeWidget tree;
        fill( tree );
        SoloSelection solo( &tree, textKey );
        QSignalSpy changed( &solo, &SoloSelection::checksChanged );
        QSignalSpy itemChanged( &tree, &QTreeWidget::itemChanged );
        for ( const auto* text : { "a1", "b1", "C" } ) {
            itemNamed( tree, QString::fromLatin1( text ) )->setCheckState( 0, Qt::Checked );
        }
        itemNamed( tree, QStringLiteral( "B" ) )->setHidden( true );
        itemNamed( tree, QStringLiteral( "A" ) )->setExpanded( false );
        itemChanged.clear();

        WHEN( "every unit is unchecked" )
        {
            solo.uncheckAll();

            THEN( "nothing is checked, told once and not item by item" )
            {
                REQUIRE( checked( tree ).isEmpty() );
                REQUIRE( changed.count() == 1 );
                REQUIRE( itemChanged.isEmpty() );
                REQUIRE( solo.canRestore() );
            }

            AND_WHEN( "the previous selection is restored" )
            {
                solo.restore();

                THEN( "the checks from before are back, once" )
                {
                    REQUIRE( checked( tree )
                             == QStringList{ QStringLiteral( "a1" ), QStringLiteral( "b1" ),
                                             QStringLiteral( "C" ) } );
                    REQUIRE( changed.count() == 2 );
                    REQUIRE_FALSE( solo.canRestore() );
                }
            }
        }
    }
}
