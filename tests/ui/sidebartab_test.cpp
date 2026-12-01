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

// The SidebarTab the sidebar's Filters tab is built on, as the Value Names
// tab was until #997 (#923): what it does with the sections, groups and checks
// a tab hands it (#998).

#include <catch2/catch_test_macros.hpp>

#include <memory>

#include <QAction>
#include <QCoreApplication>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMetaObject>
#include <QPushButton>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>

#include "plugingroup.h"
#include "shown_widget.h"
#include "sidebartab.h"
#include "soloselection.h"
#include "theme.h"

namespace {

using Entry = SidebarTab::Entry;
using Group = SidebarTab::Group;
using Section = SidebarTab::Section;

// The section "Mine" with Own, holding the entries "Error — ERROR" (checked)
// and "WARN", Empty without entries and no check, and Alone without entries,
// a check of its own; the section "Theirs" with the Team's Shared, holding
// "Debug — DEBUG" (checked); the section "Shipped" with the plugin's Crashes,
// holding "FATAL".
QList<Section> someSections()
{
    Group own{ .name = QStringLiteral( "Own" ) };
    own.entries = { { .key = QStringLiteral( "own/Error" ),
                      .name = QStringLiteral( "Error" ),
                      .pattern = QStringLiteral( "ERROR" ),
                      .checked = true },
                    { .key = QStringLiteral( "own/WARN" ),
                      .name = QStringLiteral( "WARN" ),
                      .pattern = QStringLiteral( "WARN" ) } };

    Group plugin{ .name = QStringLiteral( "Crashes" ),
                  .pluginName = QStringLiteral( "Android" ),
                  .kind = Group::Kind::Plugin };
    plugin.entries
        = { { .key = QStringLiteral( "crashes/FATAL" ), .pattern = QStringLiteral( "FATAL" ) } };

    Group team{ .name = QStringLiteral( "Shared" ), .kind = Group::Kind::Team };
    team.entries = { { .key = QStringLiteral( "shared/Debug" ),
                       .name = QStringLiteral( "Debug" ),
                       .pattern = QStringLiteral( "DEBUG" ),
                       .checked = true } };

    const Group empty{ .name = QStringLiteral( "Empty" ) };
    const Group alone{ .name = QStringLiteral( "Alone" ), .key = QStringLiteral( "alone" ) };

    return { { .title = QStringLiteral( "Mine" ), .groups = { own, empty, alone } },
             { .title = QStringLiteral( "Theirs" ), .groups = { team } },
             { .title = QStringLiteral( "Shipped" ), .groups = { plugin } } };
}

QTreeWidget* treeOf( SidebarTab& tab )
{
    auto* tree = tab.findChild<QTreeWidget*>();
    REQUIRE( tree != nullptr );
    return tree;
}

QTreeWidgetItem* sectionItem( SidebarTab& tab, int index )
{
    auto* item = treeOf( tab )->topLevelItem( index );
    REQUIRE( item != nullptr );
    return item;
}

// The group at index of the section at section.
QTreeWidgetItem* groupItem( SidebarTab& tab, int section, int index )
{
    auto* item = sectionItem( tab, section )->child( index );
    REQUIRE( item != nullptr );
    return item;
}

QPushButton* button( SidebarTab& tab, const QString& text )
{
    for ( auto* candidate : tab.findChildren<QPushButton*>() ) {
        if ( candidate->text() == text ) {
            return candidate;
        }
    }
    FAIL( "no button " << text.toStdString() );
    return nullptr;
}

// The texts of the item and the items under it that are shown, in tree
// order.
void appendShownTexts( const QTreeWidgetItem* item, QStringList& texts )
{
    if ( item->isHidden() ) {
        return;
    }
    texts.append( item->text( 0 ) );
    for ( int c = 0; c < item->childCount(); ++c ) {
        appendShownTexts( item->child( c ), texts );
    }
}

// The texts of the sections, groups and entries shown, in tree order.
QStringList shownTexts( SidebarTab& tab )
{
    QStringList texts;
    auto* tree = treeOf( tab );
    for ( int s = 0; s < tree->topLevelItemCount(); ++s ) {
        appendShownTexts( tree->topLevelItem( s ), texts );
    }
    return texts;
}

void doubleClick( SidebarTab& tab, QTreeWidgetItem* item )
{
    REQUIRE( QMetaObject::invokeMethod( &tab, "onItemDoubleClicked",
                                        Q_ARG( QTreeWidgetItem*, item ), Q_ARG( int, 0 ) ) );
}

const QString Dash = QStringLiteral( "  —  " );

} // namespace

SCENARIO( "A sidebar tab shows the groups and entries a tab hands it", "[ui][sidebartab]" )
{
    SidebarTab tab( QStringLiteral( "Search things..." ) );
    tab.setSections( someSections() );

    THEN( "the search field shows the tab's placeholder, and the buttons are there" )
    {
        REQUIRE( tab.findChild<QLineEdit*>()->placeholderText() == "Search things..." );
        // #1001: Uncheck All at the left, Edit... at the right, and no
        // other button.
        QStringList texts;
        for ( const auto* candidate : tab.findChildren<QPushButton*>() ) {
            texts.append( candidate->text() );
        }
        texts.sort();
        REQUIRE( texts == QStringList{ "Edit...", "Uncheck All" } );
    }

    THEN( "the sections hold their groups, in the order handed over; an entry shows its name "
          "and pattern, or its pattern alone, a plugin's group its Source, and a Team group "
          "its name alone" )
    {
        REQUIRE( treeOf( tab )->topLevelItemCount() == 3 );
        REQUIRE( shownTexts( tab )
                 == QStringList{ "Mine", "Own", "Error" + Dash + "ERROR", "WARN", "Empty", "Alone",
                                 "Theirs", "Shared", "Debug" + Dash + "DEBUG", "Shipped",
                                 pluginGroupShownName( "Crashes", "Android" ), "FATAL" } );
    }

    THEN( "the tool tips name the pattern, the Source or the Team, and the double-click" )
    {
        const auto hint = SoloSelection::doubleClickHint();
        REQUIRE( groupItem( tab, 0, 0 )->toolTip( 0 ) == hint );
        REQUIRE( groupItem( tab, 0, 0 )->child( 0 )->toolTip( 0 )
                 == SoloSelection::toolTipWithHint( "ERROR" ) );
        REQUIRE( groupItem( tab, 1, 0 )->toolTip( 0 ).contains( "Team Folder" ) );
        REQUIRE( groupItem( tab, 1, 0 )->toolTip( 0 ).contains( hint ) );
        REQUIRE( groupItem( tab, 2, 0 )->toolTip( 0 ).contains( "Android" ) );
        REQUIRE( groupItem( tab, 2, 0 )->toolTip( 0 ).contains( hint ) );
    }

    THEN( "the checks are those handed over; a group without entries has one only with a key" )
    {
        REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "shared/Debug" } );
        REQUIRE( tab.uncheckedKeys() == QStringList{ "own/WARN", "alone", "crashes/FATAL" } );
        REQUIRE( groupItem( tab, 0, 1 )->data( 0, Qt::CheckStateRole ).isNull() );
        REQUIRE( groupItem( tab, 0, 2 )->checkState( 0 ) == Qt::Unchecked );
    }

    THEN( "a section is a heading: no check, not checkable, and not selectable" )
    {
        for ( int s = 0; s < 3; ++s ) {
            const auto* section = sectionItem( tab, s );
            REQUIRE( section->data( 0, Qt::CheckStateRole ).isNull() );
            REQUIRE_FALSE( section->flags().testFlag( Qt::ItemIsUserCheckable ) );
            REQUIRE_FALSE( section->flags().testFlag( Qt::ItemIsAutoTristate ) );
            REQUIRE_FALSE( section->flags().testFlag( Qt::ItemIsSelectable ) );
            REQUIRE( section->flags().testFlag( Qt::ItemIsEnabled ) );
        }
    }

    THEN( "the sections are expanded, and the groups with a checked entry" )
    {
        REQUIRE( sectionItem( tab, 0 )->isExpanded() );
        REQUIRE( groupItem( tab, 0, 0 )->isExpanded() );
        REQUIRE( groupItem( tab, 1, 0 )->isExpanded() );
        REQUIRE_FALSE( groupItem( tab, 2, 0 )->isExpanded() );
    }

    WHEN( "a section is collapsed and the sections are set again" )
    {
        sectionItem( tab, 1 )->setExpanded( false );
        tab.setSections( someSections() );

        THEN( "it stays collapsed, and the others expanded" )
        {
            REQUIRE_FALSE( sectionItem( tab, 1 )->isExpanded() );
            REQUIRE( sectionItem( tab, 0 )->isExpanded() );
            REQUIRE( sectionItem( tab, 2 )->isExpanded() );
        }
    }

    WHEN( "a section is collapsed and expanded" )
    {
        sectionItem( tab, 1 )->setExpanded( false );
        REQUIRE_FALSE( sectionItem( tab, 1 )->isExpanded() );
        sectionItem( tab, 1 )->setExpanded( true );

        THEN( "it shows its groups again" )
        {
            REQUIRE( sectionItem( tab, 1 )->isExpanded() );
            REQUIRE( shownTexts( tab ).contains( "Shared" ) );
        }
    }
}

// What is expanded (#999): a group with a checked entry, every section; then
// what the user expands or collapses, kept per tab in the Expansion.
SCENARIO( "A sidebar tab expands only the groups with a checked entry",
          "[ui][sidebartab][expansion]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    QSignalSpy expansionChanged( &tab, &SidebarTab::expansionChanged );

    GIVEN( "nothing is checked" )
    {
        auto sections = someSections();
        sections[ 0 ].groups[ 0 ].entries[ 0 ].checked = false;
        sections[ 1 ].groups[ 0 ].entries[ 0 ].checked = false;
        tab.setSections( sections );

        THEN( "every group is collapsed, every section expanded" )
        {
            for ( int s = 0; s < 3; ++s ) {
                REQUIRE( sectionItem( tab, s )->isExpanded() );
                for ( int g = 0; g < sectionItem( tab, s )->childCount(); ++g ) {
                    REQUIRE_FALSE( groupItem( tab, s, g )->isExpanded() );
                }
            }
        }

        THEN( "the Expansion knows every group and section, and says so once" )
        {
            REQUIRE( tab.expansion().size() == 3 + 5 );
            REQUIRE( expansionChanged.count() == 1 );
        }

        AND_WHEN( "the same sections are set again" )
        {
            expansionChanged.clear();
            tab.setSections( sections );

            THEN( "the Expansion is unchanged and not told" )
            {
                REQUIRE( expansionChanged.isEmpty() );
            }
        }
    }

    GIVEN( "Error of Own and Debug of Shared are checked" )
    {
        tab.setSections( someSections() );

        THEN( "Own and Shared are expanded, the others collapsed" )
        {
            REQUIRE( groupItem( tab, 0, 0 )->isExpanded() );
            REQUIRE( groupItem( tab, 1, 0 )->isExpanded() );
            REQUIRE_FALSE( groupItem( tab, 2, 0 )->isExpanded() );
        }
    }
}

SCENARIO( "A sidebar tab keeps what the user expands and collapses", "[ui][sidebartab][expansion]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    tab.setSections( someSections() );
    QSignalSpy expansionChanged( &tab, &SidebarTab::expansionChanged );

    WHEN( "Crashes is expanded and Own, with a checked entry, collapsed by hand" )
    {
        groupItem( tab, 2, 0 )->setExpanded( true );
        groupItem( tab, 0, 0 )->setExpanded( false );

        THEN( "the Expansion is told of each" )
        {
            REQUIRE( expansionChanged.count() == 2 );
        }

        AND_WHEN( "the sections are set again, as by a refresh" )
        {
            tab.setSections( someSections() );

            THEN( "both stay as the user left them" )
            {
                REQUIRE( groupItem( tab, 2, 0 )->isExpanded() );
                REQUIRE_FALSE( groupItem( tab, 0, 0 )->isExpanded() );
                REQUIRE( groupItem( tab, 1, 0 )->isExpanded() );
            }
        }

        AND_WHEN( "a refresh brings a new group with a checked entry and one without" )
        {
            auto sections = someSections();
            Group fresh{ .name = QStringLiteral( "Fresh" ) };
            fresh.entries = { { .key = QStringLiteral( "fresh/A" ),
                                .pattern = QStringLiteral( "A" ),
                                .checked = true } };
            Group idle{ .name = QStringLiteral( "Idle" ) };
            idle.entries
                = { { .key = QStringLiteral( "idle/B" ), .pattern = QStringLiteral( "B" ) } };
            sections[ 0 ].groups.append( { fresh, idle } );
            tab.setSections( sections );

            THEN( "the new groups follow the rule, the others keep their state" )
            {
                REQUIRE( groupItem( tab, 0, 3 )->isExpanded() );
                REQUIRE_FALSE( groupItem( tab, 0, 4 )->isExpanded() );
                REQUIRE( groupItem( tab, 2, 0 )->isExpanded() );
                REQUIRE_FALSE( groupItem( tab, 0, 0 )->isExpanded() );
            }
        }

        AND_WHEN( "another tab's Expansion is shown, then this one's again" )
        {
            const auto mine = tab.expansion();
            auto sections = someSections();
            sections[ 0 ].groups[ 0 ].entries[ 0 ].checked = false;
            tab.setExpansion( {} );
            tab.setSections( sections );

            THEN( "the other tab, shown for the first time, follows the rule" )
            {
                REQUIRE_FALSE( groupItem( tab, 0, 0 )->isExpanded() );
                REQUIRE( groupItem( tab, 1, 0 )->isExpanded() );
                REQUIRE_FALSE( groupItem( tab, 2, 0 )->isExpanded() );
            }

            AND_WHEN( "the first tab comes back" )
            {
                tab.setExpansion( mine );
                tab.setSections( someSections() );

                THEN( "it is as the user left it" )
                {
                    REQUIRE( groupItem( tab, 2, 0 )->isExpanded() );
                    REQUIRE_FALSE( groupItem( tab, 0, 0 )->isExpanded() );
                    REQUIRE( tab.expansion() == mine );
                }
            }
        }
    }

    WHEN( "the Expansion is set" )
    {
        expansionChanged.clear();
        tab.setExpansion( {} );

        THEN( "it is not told" )
        {
            REQUIRE( expansionChanged.isEmpty() );
        }
    }
}

SCENARIO( "A check expands its group in a sidebar tab, an uncheck collapses nothing",
          "[ui][sidebartab][expansion]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    tab.setSections( someSections() );
    QSignalSpy expansionChanged( &tab, &SidebarTab::expansionChanged );
    auto* crashes = groupItem( tab, 2, 0 );
    REQUIRE_FALSE( crashes->isExpanded() );

    WHEN( "FATAL of the collapsed Crashes is checked" )
    {
        crashes->child( 0 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();

        THEN( "Crashes is expanded, and the Expansion is told" )
        {
            REQUIRE( crashes->isExpanded() );
            REQUIRE( expansionChanged.count() == 1 );
        }

        AND_WHEN( "it is unchecked and the sections set again" )
        {
            crashes->child( 0 )->setCheckState( 0, Qt::Unchecked );
            QCoreApplication::processEvents();
            tab.setSections( someSections() );

            THEN( "Crashes stays expanded" )
            {
                REQUIRE( groupItem( tab, 2, 0 )->isExpanded() );
            }
        }
    }

    WHEN( "Own, with a checked entry, is collapsed and a filter of another group checked" )
    {
        groupItem( tab, 0, 0 )->setExpanded( false );
        crashes->child( 0 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();

        THEN( "Own stays collapsed" )
        {
            REQUIRE_FALSE( groupItem( tab, 0, 0 )->isExpanded() );
            REQUIRE( crashes->isExpanded() );
        }
    }

    WHEN( "FATAL is shown alone" )
    {
        doubleClick( tab, crashes->child( 0 ) );

        THEN( "Crashes is expanded" )
        {
            REQUIRE( crashes->isExpanded() );
        }
    }

    WHEN( "a check is handed over with the sections" )
    {
        auto sections = someSections();
        groupItem( tab, 1, 0 )->setExpanded( false );
        sections[ 1 ].groups[ 0 ].entries[ 0 ].checked = true;
        sections[ 2 ].groups[ 0 ].entries[ 0 ].checked = true;
        tab.setSections( sections );
        QCoreApplication::processEvents();

        THEN( "it expands no group the Expansion knows collapsed" )
        {
            REQUIRE_FALSE( groupItem( tab, 1, 0 )->isExpanded() );
            REQUIRE_FALSE( groupItem( tab, 2, 0 )->isExpanded() );
        }
    }
}

SCENARIO( "The search of a sidebar tab expands what it shows, and clearing it brings back "
          "the Expansion",
          "[ui][sidebartab][expansion][search]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    tab.setSections( someSections() );
    auto* search = tab.findChild<QLineEdit*>();
    groupItem( tab, 0, 0 )->setExpanded( false );
    sectionItem( tab, 1 )->setExpanded( false );
    const auto before = tab.expansion();
    QSignalSpy expansionChanged( &tab, &SidebarTab::expansionChanged );

    WHEN( "the search shows FATAL of the collapsed Crashes" )
    {
        search->setText( QStringLiteral( "FATAL" ) );

        THEN( "Crashes and its section are expanded, the Expansion unchanged" )
        {
            REQUIRE( groupItem( tab, 2, 0 )->isExpanded() );
            REQUIRE( sectionItem( tab, 2 )->isExpanded() );
            REQUIRE( tab.expansion() == before );
            REQUIRE( expansionChanged.isEmpty() );
        }

        AND_WHEN( "the search is cleared" )
        {
            search->clear();

            THEN( "Crashes is collapsed again" )
            {
                REQUIRE_FALSE( groupItem( tab, 2, 0 )->isExpanded() );
            }
        }
    }

    WHEN( "the search shows entries of the collapsed Own and the collapsed section" )
    {
        search->setText( QStringLiteral( "R" ) );
        REQUIRE( groupItem( tab, 0, 0 )->isExpanded() );
        REQUIRE( sectionItem( tab, 1 )->isExpanded() );

        AND_WHEN( "the user collapses Crashes while searching, and the search is cleared" )
        {
            groupItem( tab, 2, 0 )->setExpanded( false );
            search->clear();

            THEN( "everything is as before the search" )
            {
                REQUIRE_FALSE( groupItem( tab, 0, 0 )->isExpanded() );
                REQUIRE_FALSE( sectionItem( tab, 1 )->isExpanded() );
                REQUIRE( groupItem( tab, 1, 0 )->isExpanded() );
                REQUIRE( tab.expansion() == before );
            }
        }

        AND_WHEN( "the sections are set again while searching, then the search is cleared" )
        {
            tab.setSections( someSections() );
            REQUIRE( groupItem( tab, 0, 0 )->isExpanded() );
            search->clear();

            THEN( "Own is collapsed again" )
            {
                REQUIRE_FALSE( groupItem( tab, 0, 0 )->isExpanded() );
            }
        }
    }

    WHEN( "FATAL is checked while the search shows it, and the search is cleared" )
    {
        search->setText( QStringLiteral( "FATAL" ) );
        groupItem( tab, 2, 0 )->child( 0 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();
        search->clear();

        THEN( "Crashes stays expanded" )
        {
            REQUIRE( groupItem( tab, 2, 0 )->isExpanded() );
        }
    }
}

SCENARIO( "A sidebar tab shows no section without groups", "[ui][sidebartab]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    auto sections = someSections();
    sections[ 1 ].groups.clear();
    sections[ 2 ].groups.clear();
    tab.setSections( sections );

    THEN( "only the section with groups is there" )
    {
        REQUIRE( treeOf( tab )->topLevelItemCount() == 1 );
        REQUIRE( sectionItem( tab, 0 )->text( 0 ) == "Mine" );
    }
}

SCENARIO( "A sidebar tab tells the tab of the checks the user changes", "[ui][sidebartab]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    QSignalSpy changed( &tab, &SidebarTab::checksChanged );
    tab.setSections( someSections() );
    QCoreApplication::processEvents();

    THEN( "setting the groups is no change of the user's" )
    {
        REQUIRE( changed.isEmpty() );
    }

    WHEN( "a group's check is clicked" )
    {
        groupItem( tab, 0, 0 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();

        THEN( "all its entries are checked, and the tab is told once" )
        {
            REQUIRE( changed.count() == 1 );
            REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "own/WARN", "shared/Debug" } );
        }
    }

    WHEN( "every group of a section is checked" )
    {
        groupItem( tab, 0, 0 )->setCheckState( 0, Qt::Checked );
        groupItem( tab, 0, 2 )->setCheckState( 0, Qt::Checked );
        groupItem( tab, 2, 0 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();

        THEN( "their sections still have no check" )
        {
            REQUIRE( tab.checkedKeys()
                     == QStringList{ "own/Error", "own/WARN", "alone", "shared/Debug",
                                     "crashes/FATAL" } );
            for ( int s = 0; s < 3; ++s ) {
                REQUIRE( sectionItem( tab, s )->data( 0, Qt::CheckStateRole ).isNull() );
            }
        }
    }

    WHEN( "the groups are set again while a click is not yet told" )
    {
        groupItem( tab, 0, 0 )->child( 1 )->setCheckState( 0, Qt::Checked );
        tab.setSections( someSections() );
        QCoreApplication::processEvents();

        THEN( "the groups set overtake it" )
        {
            REQUIRE( changed.isEmpty() );
            REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "shared/Debug" } );
        }
    }

    WHEN( "Edit... is clicked" )
    {
        QSignalSpy edit( &tab, &SidebarTab::editRequested );
        button( tab, QStringLiteral( "Edit..." ) )->click();

        THEN( "the tab is asked to edit" )
        {
            REQUIRE( edit.count() == 1 );
            REQUIRE( changed.isEmpty() );
        }
    }
}

SCENARIO( "The search of a sidebar tab hides entries and keeps their checks",
          "[ui][sidebartab][search]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    tab.setSections( someSections() );
    QSignalSpy changed( &tab, &SidebarTab::checksChanged );
    QSignalSpy searched( &tab, &SidebarTab::searchChanged );
    auto* search = tab.findChild<QLineEdit*>();

    WHEN( "the search matches a pattern" )
    {
        search->setText( QStringLiteral( "debug" ) );

        THEN( "only that entry, its group and its section show, and every check stays" )
        {
            REQUIRE( shownTexts( tab )
                     == QStringList{ "Theirs", "Shared", "Debug" + Dash + "DEBUG" } );
            REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "shared/Debug" } );
            REQUIRE( searched.count() == 1 );
            REQUIRE( changed.isEmpty() );
        }

        AND_WHEN( "Uncheck All is clicked and the search is cleared" )
        {
            button( tab, QStringLiteral( "Uncheck All" ) )->click();
            search->clear();

            THEN( "the entry the search hid was unchecked too, told once" )
            {
                // #1001: all is every check of the tab, not what the search
                // shows (#901).
                REQUIRE( changed.count() == 1 );
                REQUIRE( tab.checkedKeys().isEmpty() );
                REQUIRE( shownTexts( tab ).size() == 12 );
            }
        }
    }

    WHEN( "the search matches a group's name" )
    {
        search->setText( QStringLiteral( " own " ) );

        THEN( "the group shows with all its entries" )
        {
            REQUIRE( shownTexts( tab )
                     == QStringList{ "Mine", "Own", "Error" + Dash + "ERROR", "WARN" } );
        }
    }

    WHEN( "the search matches the names of groups without entries" )
    {
        search->setText( QStringLiteral( "e" ) );

        THEN( "one with a check of its own shows, one without does not" )
        {
            const auto shown = shownTexts( tab );
            REQUIRE( shown.contains( "Alone" ) );
            REQUIRE_FALSE( shown.contains( "Empty" ) );
        }
    }

    WHEN( "the search matches a section's title only" )
    {
        search->setText( QStringLiteral( "theirs" ) );

        THEN( "nothing shows: a section is no group" )
        {
            REQUIRE( shownTexts( tab ).isEmpty() );
        }
    }

    WHEN( "the search is cleared again" )
    {
        search->setText( QStringLiteral( "fatal" ) );
        search->clear();

        THEN( "every section shows again" )
        {
            REQUIRE( shownTexts( tab ).size() == 12 );
        }
    }

    WHEN( "the groups are set again while searching" )
    {
        search->setText( QStringLiteral( "fatal" ) );
        tab.setSections( someSections() );

        THEN( "the search applies to them" )
        {
            REQUIRE( shownTexts( tab )
                     == QStringList{ "Shipped", pluginGroupShownName( "Crashes", "Android" ),
                                     "FATAL" } );
        }
    }
}

SCENARIO( "A sidebar tab shows only one entry or group and restores the checks",
          "[ui][sidebartab][soloselection]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    tab.setSections( someSections() );
    QSignalSpy changed( &tab, &SidebarTab::checksChanged );
    auto* solo = tab.findChild<SoloSelection*>();
    REQUIRE( solo != nullptr );

    WHEN( "an entry is double-clicked" )
    {
        doubleClick( tab, groupItem( tab, 2, 0 )->child( 0 ) );

        THEN( "only it is checked, and the tab is told at once" )
        {
            REQUIRE( tab.checkedKeys() == QStringList{ "crashes/FATAL" } );
            REQUIRE( changed.count() == 1 );
        }

        AND_WHEN( "Restore previous selection is chosen" )
        {
            REQUIRE( solo->canRestore() );
            solo->restore();

            THEN( "the checks from before are back" )
            {
                REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "shared/Debug" } );
                REQUIRE( changed.count() == 2 );
            }
        }
    }

    WHEN( "a group is double-clicked while the search hides some of the checked entries" )
    {
        tab.findChild<QLineEdit*>()->setText( QStringLiteral( "warn" ) );
        doubleClick( tab, groupItem( tab, 0, 0 ) );

        THEN( "all its entries, and nothing else, are checked" )
        {
            REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "own/WARN" } );
        }
    }

    WHEN( "a group without entries that is a check of its own is double-clicked" )
    {
        doubleClick( tab, groupItem( tab, 0, 2 ) );

        THEN( "only it is checked" )
        {
            REQUIRE( tab.checkedKeys() == QStringList{ "alone" } );
        }
    }
}

SCENARIO( "Uncheck All of a sidebar tab is enabled only while something is checked",
          "[ui][sidebartab][uncheckall]" )
{
    // #1001
    SidebarTab tab( QStringLiteral( "Search..." ) );
    auto unchecked = someSections();
    unchecked[ 0 ].groups[ 0 ].entries[ 0 ].checked = false;
    unchecked[ 1 ].groups[ 0 ].entries[ 0 ].checked = false;
    tab.setSections( unchecked );
    QCoreApplication::processEvents();
    auto* uncheckAll = button( tab, QStringLiteral( "Uncheck All" ) );

    THEN( "with nothing checked it is disabled" )
    {
        REQUIRE( tab.checkedKeys().isEmpty() );
        REQUIRE_FALSE( uncheckAll->isEnabled() );
    }

    WHEN( "an entry is checked" )
    {
        groupItem( tab, 2, 0 )->child( 0 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();

        THEN( "it is enabled" )
        {
            REQUIRE( uncheckAll->isEnabled() );
        }

        AND_WHEN( "it is unchecked again" )
        {
            groupItem( tab, 2, 0 )->child( 0 )->setCheckState( 0, Qt::Unchecked );
            QCoreApplication::processEvents();

            THEN( "it is disabled" )
            {
                REQUIRE_FALSE( uncheckAll->isEnabled() );
            }
        }
    }

    WHEN( "a group without entries that is a check of its own is checked" )
    {
        groupItem( tab, 0, 2 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();

        THEN( "it is enabled" )
        {
            REQUIRE( uncheckAll->isEnabled() );
        }
    }

    WHEN( "sections with checks are set" )
    {
        tab.setSections( someSections() );

        THEN( "it is enabled" )
        {
            REQUIRE( uncheckAll->isEnabled() );
        }

        AND_WHEN( "sections without checks are set again" )
        {
            tab.setSections( unchecked );

            THEN( "it is disabled" )
            {
                REQUIRE_FALSE( uncheckAll->isEnabled() );
            }
        }
    }
}

SCENARIO( "Uncheck All of a sidebar tab unchecks every check and Restore brings them back",
          "[ui][sidebartab][uncheckall][soloselection]" )
{
    // #1001: the checks of collapsed groups (#999) and of those the search
    // hides go too.
    SidebarTab tab( QStringLiteral( "Search..." ) );
    auto sections = someSections();
    sections[ 0 ].groups[ 2 ].checked = true;
    tab.setSections( sections );
    QCoreApplication::processEvents();
    QSignalSpy changed( &tab, &SidebarTab::checksChanged );
    auto* solo = tab.findChild<SoloSelection*>();
    REQUIRE( solo != nullptr );
    auto* uncheckAll = button( tab, QStringLiteral( "Uncheck All" ) );
    REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "alone", "shared/Debug" } );

    WHEN( "Own is collapsed, the search shows FATAL only, and Uncheck All is clicked" )
    {
        groupItem( tab, 0, 0 )->setExpanded( false );
        tab.findChild<QLineEdit*>()->setText( QStringLiteral( "fatal" ) );
        uncheckAll->click();

        THEN( "nothing is checked, the tab is told once, and Uncheck All is disabled" )
        {
            REQUIRE( tab.checkedKeys().isEmpty() );
            REQUIRE( changed.count() == 1 );
            REQUIRE_FALSE( uncheckAll->isEnabled() );
        }

        AND_WHEN( "Restore previous selection is chosen" )
        {
            const auto menu = solo->contextMenu( nullptr );
            QAction* restore = nullptr;
            for ( auto* action : menu->actions() ) {
                if ( action->text() == QStringLiteral( "Restore previous selection" ) ) {
                    restore = action;
                }
            }
            REQUIRE( restore != nullptr );
            REQUIRE( restore->isEnabled() );
            restore->trigger();

            THEN( "every check is back, the tab is told, and Uncheck All is enabled" )
            {
                REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "alone", "shared/Debug" } );
                REQUIRE( changed.count() == 2 );
                REQUIRE( uncheckAll->isEnabled() );
                REQUIRE_FALSE( solo->canRestore() );
            }
        }
    }
}

SCENARIO( "A sidebar tab's section is no check to show alone", "[ui][sidebartab][soloselection]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    tab.setSections( someSections() );
    QSignalSpy changed( &tab, &SidebarTab::checksChanged );
    QSignalSpy searched( &tab, &SidebarTab::searchChanged );
    auto* solo = tab.findChild<SoloSelection*>();
    REQUIRE( solo != nullptr );

    WHEN( "a section is double-clicked" )
    {
        doubleClick( tab, sectionItem( tab, 0 ) );

        THEN( "no check changes, the tab is told nothing, and there is nothing to restore" )
        {
            REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "shared/Debug" } );
            REQUIRE( changed.isEmpty() );
            REQUIRE( searched.isEmpty() );
            REQUIRE_FALSE( solo->canRestore() );
        }
    }

    WHEN( "the context menu of a section is opened" )
    {
        const auto menu = solo->contextMenu( sectionItem( tab, 1 ) );

        THEN( "Show only this is there but disabled" )
        {
            const auto actions = menu->actions();
            REQUIRE( actions.size() == 2 );
            REQUIRE( actions.at( 0 )->text() == "Show only this" );
            REQUIRE_FALSE( actions.at( 0 )->isEnabled() );
        }

        AND_WHEN( "it is triggered all the same" )
        {
            menu->actions().at( 0 )->trigger();

            THEN( "no check changes" )
            {
                REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "shared/Debug" } );
                REQUIRE( changed.isEmpty() );
            }
        }
    }
}

SCENARIO( "A sidebar tab shows its empty hint while it has no groups", "[ui][sidebartab]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    auto* hint = tab.findChild<QLabel*>();
    REQUIRE( hint != nullptr );

    GIVEN( "no hint" )
    {
        tab.setSections( {} );

        THEN( "none shows" )
        {
            REQUIRE( hint->isHidden() );
        }
    }

    GIVEN( "a hint" )
    {
        tab.setEmptyHint( QStringLiteral( "Nothing yet" ) );

        THEN( "it shows while there are no groups, and not with some" )
        {
            REQUIRE_FALSE( hint->isHidden() );
            REQUIRE( hint->text() == "Nothing yet" );
            tab.setSections( someSections() );
            REQUIRE( hint->isHidden() );
            tab.setSections( {} );
            REQUIRE_FALSE( hint->isHidden() );
        }
    }
}

SCENARIO( "A sidebar tab's rows are as tall whenever its groups were set",
          "[ui][sidebartab][look]" )
{
    // #924: the Value Names tab (gone since #997), filled before the window placed it in the
    // sidebar, showed its entries without the rows' padding of the Theme.
    Theme::apply( Theme::defaultTheme() );
    const auto sections = someSections();

    // The heights of the rows of the tab placed behind another in a tab
    // widget, then brought to the front; its groups set before it was placed
    // or after.
    const auto rowHeights = [ &sections ]( bool setBeforePlaced ) {
        auto* tab = new SidebarTab( QStringLiteral( "Search..." ) );
        if ( setBeforePlaced ) {
            tab->setSections( sections );
        }
        QTabWidget tabs;
        tabs.addTab( new SidebarTab( QStringLiteral( "Search..." ) ), QStringLiteral( "front" ) );
        tabs.addTab( tab, QStringLiteral( "back" ) );
        if ( !setBeforePlaced ) {
            tab->setSections( sections );
        }
        tabs.resize( 300, 400 );
        showUntilExposed( tabs );
        tabs.setCurrentWidget( tab );
        QCoreApplication::processEvents();

        QList<int> heights;
        auto* tree = treeOf( *tab );
        for ( auto* item = tree->topLevelItem( 0 ); item != nullptr;
              item = tree->itemBelow( item ) ) {
            heights.append( tree->visualItemRect( item ).height() );
        }
        return heights;
    };

    REQUIRE( rowHeights( true ) == rowHeights( false ) );
}

namespace {

// The action of the context menu of item with this text, nullptr when there
// is none.
QAction* contextAction( SidebarTab& tab, QTreeWidgetItem* item, const QString& text,
                        std::unique_ptr<QMenu>& menu )
{
    auto* solo = tab.findChild<SoloSelection*>();
    REQUIRE( solo != nullptr );
    menu = solo->contextMenu( item );
    for ( auto* action : menu->actions() ) {
        if ( action->text() == text ) {
            return action;
        }
    }
    return nullptr;
}

const QString HideFromSidebar = QStringLiteral( "Hide from sidebar" );
const QString ShowInSidebar = QStringLiteral( "Show in sidebar" );

} // namespace

SCENARIO( "A sidebar tab asks to hide a group and to show a hidden one again",
          "[ui][sidebartab][hidden]" )
{
    // #1000: the tab built on it decides which groups are hidden; the tab
    // only asks, by the group's id.
    SidebarTab tab( QStringLiteral( "Search..." ) );
    auto sections = someSections();
    sections[ 0 ].groups[ 0 ].id = QStringLiteral( "own-id" );
    QSignalSpy hide( &tab, &SidebarTab::hideGroupRequested );
    QSignalSpy show( &tab, &SidebarTab::showGroupRequested );

    GIVEN( "no hidden section" )
    {
        tab.setSections( sections );
        std::unique_ptr<QMenu> menu;

        THEN( "a group offers Hide from sidebar, a filter and a section do not" )
        {
            REQUIRE( contextAction( tab, groupItem( tab, 0, 0 ), HideFromSidebar, menu )
                     != nullptr );
            REQUIRE( contextAction( tab, groupItem( tab, 0, 0 ), ShowInSidebar, menu ) == nullptr );
            REQUIRE( contextAction( tab, groupItem( tab, 0, 0 )->child( 0 ), HideFromSidebar, menu )
                     == nullptr );
            REQUIRE( contextAction( tab, sectionItem( tab, 0 ), HideFromSidebar, menu )
                     == nullptr );
        }

        WHEN( "Hide from sidebar of a group is triggered" )
        {
            contextAction( tab, groupItem( tab, 0, 0 ), HideFromSidebar, menu )->trigger();
            contextAction( tab, groupItem( tab, 1, 0 ), HideFromSidebar, menu )->trigger();

            THEN( "the tab is asked by the group's id, or its name without one, and no "
                  "check changes" )
            {
                REQUIRE( hide.count() == 2 );
                REQUIRE( hide.at( 0 ).at( 0 ).toString() == "own-id" );
                REQUIRE( hide.at( 1 ).at( 0 ).toString() == "Shared" );
                REQUIRE( show.isEmpty() );
                REQUIRE( tab.checkedKeys() == QStringList{ "own/Error", "shared/Debug" } );
            }
        }
    }

    GIVEN( "a hidden section after the others, holding the plugin's group" )
    {
        auto hidden = Section{ .title = QStringLiteral( "Hidden (1)" ),
                               .groups = { sections[ 2 ].groups[ 0 ] } };
        hidden.id = QStringLiteral( "hidden" );
        hidden.hidden = true;
        sections[ 2 ].groups.clear();
        sections.append( hidden );
        tab.setSections( sections );
        auto* hiddenSection = sectionItem( tab, 2 );
        REQUIRE( hiddenSection->text( 0 ) == "Hidden (1)" );
        std::unique_ptr<QMenu> menu;

        THEN( "it is collapsed while none of its filters is checked" )
        {
            REQUIRE_FALSE( hiddenSection->isExpanded() );
            REQUIRE( sectionItem( tab, 0 )->isExpanded() );
        }

        THEN( "its group offers Show in sidebar, not Hide from sidebar" )
        {
            REQUIRE( contextAction( tab, hiddenSection->child( 0 ), ShowInSidebar, menu )
                     != nullptr );
            REQUIRE( contextAction( tab, hiddenSection->child( 0 ), HideFromSidebar, menu )
                     == nullptr );
        }

        WHEN( "Show in sidebar is triggered" )
        {
            contextAction( tab, hiddenSection->child( 0 ), ShowInSidebar, menu )->trigger();

            THEN( "the tab is asked to show the group" )
            {
                REQUIRE( show.count() == 1 );
                REQUIRE( show.at( 0 ).at( 0 ).toString() == "Crashes" );
                REQUIRE( hide.isEmpty() );
            }
        }

        WHEN( "Own, with its checked filter, is hidden too" )
        {
            sections[ 3 ].groups.prepend( sections[ 0 ].groups.takeFirst() );
            sections[ 3 ].title = QStringLiteral( "Hidden (2)" );
            tab.setSections( sections );
            hiddenSection = sectionItem( tab, 2 );

            THEN( "the hidden section and Own in it are expanded: no check is out of sight" )
            {
                REQUIRE( hiddenSection->text( 0 ) == "Hidden (2)" );
                REQUIRE( hiddenSection->isExpanded() );
                REQUIRE( hiddenSection->child( 0 )->isExpanded() );
                REQUIRE_FALSE( hiddenSection->child( 1 )->isExpanded() );
            }
        }
    }
}

SCENARIO( "A sidebar tab expands a hidden section shown first with a checked filter",
          "[ui][sidebartab][hidden][expansion]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    auto sections = someSections();
    auto hidden = Section{ .title = QStringLiteral( "Hidden (1)" ),
                           .groups = { sections[ 0 ].groups.takeFirst() } };
    hidden.id = QStringLiteral( "hidden" );
    hidden.hidden = true;
    sections.append( hidden );
    tab.setSections( sections );

    THEN( "it is expanded, as its group with the checked filter" )
    {
        REQUIRE( sectionItem( tab, 3 )->text( 0 ) == "Hidden (1)" );
        REQUIRE( sectionItem( tab, 3 )->isExpanded() );
        REQUIRE( groupItem( tab, 3, 0 )->isExpanded() );
    }

    THEN( "the Expansion knows it by its id, not by its title with the count" )
    {
        REQUIRE( tab.expansion().contains( QStringLiteral( "hidden" ) ) );
        REQUIRE_FALSE( tab.expansion().contains( QStringLiteral( "Hidden (1)" ) ) );
    }
}

// A section heading the user collapsed stays so: a check expands its group,
// never its section, but for the hidden section (#999, #1000).
SCENARIO( "A sidebar tab keeps a section collapsed by hand when a check comes into it",
          "[ui][sidebartab][expansion]" )
{
    SidebarTab tab( QStringLiteral( "Search..." ) );
    tab.setSections( someSections() );
    QCoreApplication::processEvents();
    sectionItem( tab, 0 )->setExpanded( false );
    REQUIRE_FALSE( sectionItem( tab, 0 )->isExpanded() );

    WHEN( "Uncheck All is clicked and Restore previous selection chosen" )
    {
        button( tab, QStringLiteral( "Uncheck All" ) )->click();
        tab.findChild<SoloSelection*>()->restore();
        QCoreApplication::processEvents();

        THEN( "Mine stays collapsed, and its group with the checked entry is expanded" )
        {
            REQUIRE( tab.checkedKeys().contains( QStringLiteral( "own/Error" ) ) );
            REQUIRE_FALSE( sectionItem( tab, 0 )->isExpanded() );
            REQUIRE( tab.expansion().value( QStringLiteral( "Mine" ) ) == false );
            REQUIRE( groupItem( tab, 0, 0 )->isExpanded() );
        }
    }

    WHEN( "a refresh brings a new group with a checked entry into Mine" )
    {
        auto sections = someSections();
        Group fresh{ .name = QStringLiteral( "Fresh" ) };
        fresh.entries = { { .key = QStringLiteral( "fresh/A" ),
                            .pattern = QStringLiteral( "A" ),
                            .checked = true } };
        sections[ 0 ].groups.append( fresh );
        tab.setSections( sections );

        THEN( "Mine stays collapsed" )
        {
            REQUIRE_FALSE( sectionItem( tab, 0 )->isExpanded() );
            REQUIRE( tab.expansion().value( QStringLiteral( "Mine" ) ) == false );
        }
    }
}
