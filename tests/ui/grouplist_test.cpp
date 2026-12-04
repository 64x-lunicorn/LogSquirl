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

// The Group List the Predefined Filters, Highlighters and Value Names dialogs
// share (#893).

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAction>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QSplitter>
#include <QTest>
#include <QToolButton>
#include <QTreeWidget>

#include <algorithm>

#include "buttonbar.h"
#include "grouplist.h"
#include "highlightersdialog.h"
#include "modal_answers.h"
#include "predefinedfiltersdialog.h"
#include "shown_widget.h"
#include "valuenamesdialog.h"

using logsquirl::groupexchange::GroupKind;
using Section = GroupList::Section;

namespace {

// The kind's name, singular and plural, as the list spells it.
struct KindName {
    GroupKind kind;
    QString one;
    QString many;
};

// Every text the list shows: the titles of the sections and of the buttons,
// and their tooltips.
QStringList shownTexts( const GroupList& list )
{
    QStringList texts;
    const auto* tree = list.findChild<QTreeWidget*>( QStringLiteral( "groupList" ) );
    for ( int index = 0; index < tree->topLevelItemCount(); ++index ) {
        texts.append( tree->topLevelItem( index )->text( 0 ) );
    }
    const QList<const QAbstractButton*> buttons{ list.newButton(), list.deleteButton(),
                                                 list.upButton(), list.downButton(),
                                                 list.moreButton() };
    for ( const auto* button : buttons ) {
        texts.append( button->text() );
        texts.append( button->toolTip() );
        texts.append( button->accessibleName() );
    }
    for ( const auto* action : list.moreButton()->menu()->actions() ) {
        texts.append( action->text() );
        texts.append( action->statusTip() );
    }
    REQUIRE( list.newButton()->menu() != nullptr );
    for ( const auto* action : list.newButton()->menu()->actions() ) {
        texts.append( action->text() );
    }
    return texts;
}

// The Button Bars in widget, told by the property the stylesheet draws them
// by.
QList<QFrame*> barsOf( const QWidget& widget )
{
    QList<QFrame*> bars;
    for ( auto* frame : widget.findChildren<QFrame*>() ) {
        if ( frame->property( "buttonBar" ).toBool() ) {
            bars.append( frame );
        }
    }
    return bars;
}

// The texts with the kind's name taken out.
QStringList withoutKind( QStringList texts, const KindName& name )
{
    for ( auto& text : texts ) {
        text.replace( name.many, QStringLiteral( "<kinds>" ) );
        text.replace( name.one, QStringLiteral( "<kind>" ) );
    }
    return texts;
}

// A list with all three sections, the Team groups changeable.
void fill( GroupList& list )
{
    list.setOwnGroups( { "Default", "Mine", "Other" }, { 0 } );
    list.setTeamGroups( { "Shared" }, true );
    list.setPluginGroups( QList<PluginGroup<PredefinedFilterSet>>{
        { PredefinedFilterSet::createNewSet( "Crashes" ), "Shipping" } } );
}

} // namespace

TEST_CASE( "The Group List shows the user's own, the Team and the Plugin groups as sections of "
           "one list",
           "[ui][grouplist]" )
{
    GroupList list( GroupKind::Filter );
    auto* tree = list.findChild<QTreeWidget*>( QStringLiteral( "groupList" ) );
    REQUIRE( tree != nullptr );

    // Only the user's own groups at first.
    REQUIRE( tree->topLevelItemCount() == 1 );
    CHECK( tree->topLevelItem( 0 )->text( 0 ) == "My Filter Groups" );
    CHECK_FALSE( list.hasSection( Section::Team ) );
    CHECK_FALSE( list.hasSection( Section::Plugin ) );

    // No Plugin section without a plugin's group.
    list.setPluginGroups( QList<PluginGroup<PredefinedFilterSet>>{} );
    CHECK_FALSE( list.hasSection( Section::Plugin ) );

    // The sections keep their order, whichever comes first.
    list.setPluginGroups( QList<PluginGroup<PredefinedFilterSet>>{
        { PredefinedFilterSet::createNewSet( "Crashes" ), "Shipping" } } );
    list.setTeamGroups( { "Shared", "Zeta" }, false );
    list.setOwnGroups( { "Default", "Mine" } );
    REQUIRE( tree->topLevelItemCount() == 3 );
    CHECK( tree->topLevelItem( 0 )->text( 0 ) == "My Filter Groups" );
    CHECK( tree->topLevelItem( 1 )->text( 0 ) == "Team Filter Groups" );
    CHECK( tree->topLevelItem( 2 )->text( 0 ) == "Plugin Filter Groups" );
    CHECK( list.count( Section::Own ) == 2 );
    CHECK( list.count( Section::Team ) == 2 );
    CHECK( list.count( Section::Plugin ) == 1 );
    CHECK( list.name( Section::Team, 1 ) == "Zeta" );
    // A plugin's group is listed with its Source.
    CHECK( list.name( Section::Plugin, 0 ) == pluginGroupShownName( "Crashes", "Shipping" ) );

    // A section title is never selected.
    CHECK_FALSE( tree->topLevelItem( 1 )->flags().testFlag( Qt::ItemIsSelectable ) );
    CHECK( tree->topLevelItem( 1 )->child( 0 )->flags().testFlag( Qt::ItemIsSelectable ) );
    CHECK( tree->topLevelItem( 1 )->child( 0 )->flags().testFlag( Qt::ItemIsEnabled ) );

    // The plugin's groups gone, the section goes.
    list.setPluginGroups( QList<PluginGroup<PredefinedFilterSet>>{} );
    CHECK_FALSE( list.hasSection( Section::Plugin ) );
}

TEST_CASE( "The Group List says the same for every kind of group, apart from the kind's name",
           "[ui][grouplist]" )
{
    const auto name
        = GENERATE( KindName{ GroupKind::Highlighter, "Highlighter Set", "Highlighter Sets" },
                    KindName{ GroupKind::ValueNames, "Naming Group", "Naming Groups" } );

    GroupList filters( GroupKind::Filter );
    fill( filters );
    GroupList other( name.kind );
    fill( other );

    const auto filterTexts = withoutKind( shownTexts( filters ),
                                          { GroupKind::Filter, "Filter Group", "Filter Groups" } );
    const auto otherTexts = withoutKind( shownTexts( other ), name );
    CHECK( filterTexts == otherTexts );

    // The buttons name the kind, and those that open a file dialog say so.
    CHECK( other.newButton()->text() == "New " + name.one );
    CHECK( other.deleteButton()->toolTip() == "Delete " + name.one );
    CHECK( other.upButton()->toolTip() == "Move " + name.one + " Up" );
    CHECK( other.downButton()->toolTip() == "Move " + name.one + " Down" );
    CHECK( other.exportAction()->text() == "Export..." );
    CHECK( other.importAction()->text() == "Import..." );
    CHECK( other.newTeamAction()->text() == "New Team " + name.one );
}

TEST_CASE( "The Group List has one Button Bar under its list and no other buttons",
           "[ui][grouplist]" )
{
    GroupList list( GroupKind::Highlighter );
    fill( list );
    showUntilExposed( list );

    const auto bars = barsOf( list );
    REQUIRE( bars.size() == 1 );
    auto* bar = bars.front();
    CHECK( list.findChildren<QPushButton*>().isEmpty() );

    // Attached right below the list, as wide as it.
    auto* tree = list.findChild<QTreeWidget*>( QStringLiteral( "groupList" ) );
    REQUIRE( tree->parentWidget() == bar->parentWidget() );
    CHECK( bar->geometry().top() == tree->geometry().bottom() + 1 );
    CHECK( bar->width() == tree->width() );

    // New, Delete, Move Up, Move Down, More, left to right; the More button
    // at the right end.
    const QList<QToolButton*> buttons{ list.newButton(), list.deleteButton(), list.upButton(),
                                       list.downButton(), list.moreButton() };
    CHECK( bar->findChildren<QToolButton*>().size() == buttons.size() );
    for ( int index = 0; index < buttons.size(); ++index ) {
        INFO( "button " << index );
        REQUIRE( buttons[ index ] != nullptr );
        CHECK( buttons[ index ]->parentWidget() == bar );
        if ( index > 0 ) {
            CHECK( buttons[ index ]->x() > buttons[ index - 1 ]->x() );
        }
    }
    CHECK( list.moreButton()->geometry().right() >= bar->width() - 8 );
    // Parted by a separator after New and after Delete.
    const auto frames = bar->findChildren<QFrame*>();
    CHECK( std::count_if( frames.begin(), frames.end(),
                          []( const QFrame* frame ) {
                              return frame->property( "buttonBarSeparator" ).toBool();
                          } )
           == 2 );

    // Each with a tooltip and an accessible name, the kind's words.
    CHECK( list.newButton()->toolTip() == "New Highlighter Set" );
    CHECK( list.deleteButton()->toolTip() == "Delete Highlighter Set" );
    CHECK( list.upButton()->toolTip() == "Move Highlighter Set Up" );
    CHECK( list.downButton()->toolTip() == "Move Highlighter Set Down" );
    CHECK( list.moreButton()->toolTip() == "More" );
    for ( const auto* button : buttons ) {
        INFO( button->objectName().toStdString() );
        CHECK_FALSE( button->toolTip().isEmpty() );
        CHECK( button->accessibleName() == button->toolTip() );
        CHECK( button->toolButtonStyle() == Qt::ToolButtonIconOnly );
    }

    // The names the tests find them by.
    CHECK( list.newButton()->objectName() == "groupNew" );
    CHECK( list.deleteButton()->objectName() == "groupDelete" );
    CHECK( list.upButton()->objectName() == "groupUp" );
    CHECK( list.downButton()->objectName() == "groupDown" );
    CHECK( list.newTeamAction()->objectName() == "teamAdd" );
}

TEST_CASE( "The Group List's More menu holds Share with team, Copy to my groups, Export... and "
           "Import...",
           "[ui][grouplist]" )
{
    GroupList list( GroupKind::Filter );
    fill( list );

    auto* menu = list.moreButton()->menu();
    REQUIRE( menu != nullptr );
    CHECK( list.moreButton()->popupMode() == QToolButton::InstantPopup );
    const auto actions = menu->actions();
    REQUIRE( actions.size() == 5 );
    CHECK( actions[ 0 ] == list.shareAction() );
    CHECK( actions[ 1 ] == list.copyAction() );
    CHECK( actions[ 2 ]->isSeparator() );
    CHECK( actions[ 3 ] == list.exportAction() );
    CHECK( actions[ 4 ] == list.importAction() );

    CHECK( list.shareAction()->objectName() == "teamShare" );
    CHECK( list.copyAction()->objectName() == "groupCopy" );
    CHECK( list.exportAction()->objectName() == "exportGroup" );
    CHECK( list.importAction()->objectName() == "importGroups" );

    CHECK( list.shareAction()->text() == "Share with team" );
    CHECK( list.copyAction()->text() == "Copy to my groups" );
    CHECK( list.exportAction()->text() == "Export..." );
    CHECK( list.importAction()->text() == "Import..." );

    // What the buttons said in their tooltips the items say as status tips.
    CHECK( list.shareAction()->statusTip()
           == "Adds a Team copy of the selected group of your own." );
    CHECK( list.copyAction()->statusTip() == "Adds a copy of the selected group to your own." );
    CHECK( list.exportAction()->statusTip()
           == "Writes the selected Filter Group to a file of its own." );
    CHECK( list.importAction()->statusTip() == "Adds the Filter Groups of files to your own." );
}

SCENARIO( "The Group List's New has its arrow and More its Share with team only with Team groups "
          "that can be changed",
          "[ui][grouplist]" )
{
    GroupList list( GroupKind::Filter );
    list.setOwnGroups( { "Default", "Mine" }, { 0 } );

    WHEN( "the Team Folder is off" )
    {
        THEN( "New has no arrow, and More offers no Share with team nor Copy to my groups" )
        {
            CHECK( list.newButton()->menu() == nullptr );
            CHECK( list.newButton()->popupMode() != QToolButton::MenuButtonPopup );
            CHECK( list.newButton()->width() == ButtonBar::ButtonSize.width() );
            CHECK_FALSE( list.newTeamAction()->isVisible() );
            CHECK_FALSE( list.shareAction()->isVisible() );
            CHECK_FALSE( list.copyAction()->isVisible() );
            CHECK( list.exportAction()->isVisible() );
            CHECK( list.importAction()->isVisible() );
        }
    }

    WHEN( "the Team groups can be changed" )
    {
        list.setTeamGroups( { "Shared" }, true );

        THEN( "the arrow beside New offers New Team, and More offers Share with team" )
        {
            REQUIRE( list.newButton()->menu() != nullptr );
            CHECK( list.newButton()->popupMode() == QToolButton::MenuButtonPopup );
            CHECK( list.newButton()->width()
                   == ButtonBar::ButtonSize.width() + ButtonBar::SplitArrowWidth );
            CHECK( list.newButton()->menu()->actions().contains( list.newTeamAction() ) );
            CHECK( list.newTeamAction()->isVisible() );
            CHECK( list.shareAction()->isVisible() );
            CHECK( list.copyAction()->isVisible() );
        }

        AND_WHEN( "they become read-only" )
        {
            list.setTeamGroups( { "Shared" }, false );

            THEN( "the arrow and Share with team go, Copy to my groups stays" )
            {
                CHECK( list.newButton()->menu() == nullptr );
                CHECK( list.newButton()->width() == ButtonBar::ButtonSize.width() );
                CHECK_FALSE( list.shareAction()->isVisible() );
                CHECK( list.copyAction()->isVisible() );
            }
        }
    }
}

namespace {

// The texts of the visible items of menu, separators as "-", those at the
// ends and doubled ones left out, as QMenu shows them.
QStringList shownItems( const QMenu& menu )
{
    QStringList items;
    for ( const auto* action : menu.actions() ) {
        if ( !action->isVisible() ) {
            continue;
        }
        if ( action->isSeparator() ) {
            if ( !items.isEmpty() && items.last() != "-" ) {
                items.append( QStringLiteral( "-" ) );
            }
            continue;
        }
        items.append( action->text() );
    }
    if ( !items.isEmpty() && items.last() == "-" ) {
        items.removeLast();
    }
    return items;
}

} // namespace

SCENARIO( "The Group List's context menu offers what the bar and More offer", "[ui][grouplist]" )
{
    GroupList list( GroupKind::Filter );
    fill( list );
    list.resize( 300, 400 );
    showUntilExposed( list );
    auto* tree = list.findChild<QTreeWidget*>( QStringLiteral( "groupList" ) );
    QSignalSpy current( &list, &GroupList::currentChanged );

    WHEN( "a group of the user's own is right-clicked" )
    {
        const auto* item = tree->topLevelItem( 0 )->child( 1 );
        const auto menu = list.contextMenuAt( tree->visualItemRect( item ).center() );

        THEN( "it is selected, and the menu holds New, Delete, Move Up and Down, then More's "
              "items" )
        {
            CHECK( list.currentSection() == Section::Own );
            CHECK( list.currentRow() == 1 );
            CHECK( current.count() == 1 );
            REQUIRE( menu != nullptr );
            CHECK( shownItems( *menu )
                   == QStringList{ "New Filter Group", "New Team Filter Group", "-",
                                   "Delete Filter Group", "-", "Move Filter Group Up",
                                   "Move Filter Group Down", "-", "Share with team",
                                   "Copy to my groups", "-", "Export...", "Import..." } );
        }

        THEN( "its items are enabled as the bar's and More's are" )
        {
            for ( const auto* action : menu->actions() ) {
                if ( action->text() == "Delete Filter Group" ) {
                    CHECK( action->isEnabled() == list.deleteButton()->isEnabled() );
                }
            }
            CHECK( menu->actions().contains( list.shareAction() ) );
            CHECK( menu->actions().contains( list.exportAction() ) );
            CHECK( list.shareAction()->isEnabled() );
            CHECK_FALSE( list.copyAction()->isEnabled() );
        }

        AND_WHEN( "Move Filter Group Down is chosen in it" )
        {
            QSignalSpy moved( &list, &GroupList::moveRequested );
            for ( auto* action : menu->actions() ) {
                if ( action->text() == "Move Filter Group Down" ) {
                    action->trigger();
                }
            }

            THEN( "the move is asked for, as with the bar button" )
            {
                REQUIRE( moved.count() == 1 );
                CHECK( moved.at( 0 ) == QVariantList{ 1, 1 } );
            }
        }
    }

    WHEN( "a section's title is right-clicked, or the list below the groups" )
    {
        const auto onTitle
            = list.contextMenuAt( tree->visualItemRect( tree->topLevelItem( 1 ) ).center() );
        const auto below = list.contextMenuAt( QPoint( 10, tree->viewport()->height() - 2 ) );

        THEN( "only New and Import... are offered" )
        {
            const QStringList offGroups{ "New Filter Group", "New Team Filter Group", "-",
                                         "Import..." };
            REQUIRE( onTitle != nullptr );
            REQUIRE( below != nullptr );
            CHECK( shownItems( *onTitle ) == offGroups );
            CHECK( shownItems( *below ) == offGroups );
        }
    }

    WHEN( "the Team Folder is off and the list is right-clicked off the groups" )
    {
        GroupList own( GroupKind::Filter );
        own.setOwnGroups( { "Default" }, { 0 } );
        const auto menu = own.contextMenuAt( QPoint( 2, 2 ) );

        THEN( "it offers no New Team" )
        {
            CHECK( shownItems( *menu ) == QStringList{ "New Filter Group", "-", "Import..." } );
        }
    }

    WHEN( "the list asks for its context menu" )
    {
        THEN( "it shows the Group List's" )
        {
            CHECK( tree->contextMenuPolicy() == Qt::CustomContextMenu );
        }
    }
}

SCENARIO( "The Group List enables what can be done with the group selected", "[ui][grouplist]" )
{
    GroupList list( GroupKind::Filter );
    fill( list );
    QSignalSpy current( &list, &GroupList::currentChanged );

    WHEN( "nothing is selected" )
    {
        THEN( "only a new group and Import... are offered" )
        {
            CHECK( list.currentRow() == -1 );
            CHECK( list.newButton()->isEnabled() );
            CHECK( list.importAction()->isEnabled() );
            CHECK_FALSE( list.deleteButton()->isEnabled() );
            CHECK_FALSE( list.upButton()->isEnabled() );
            CHECK_FALSE( list.downButton()->isEnabled() );
            CHECK_FALSE( list.shareAction()->isEnabled() );
            CHECK_FALSE( list.copyAction()->isEnabled() );
            CHECK_FALSE( list.exportAction()->isEnabled() );
        }
    }

    WHEN( "a group of the user's own is selected in the list" )
    {
        auto* tree = list.findChild<QTreeWidget*>( QStringLiteral( "groupList" ) );
        showUntilExposed( list );
        const auto* item = tree->topLevelItem( 0 )->child( 1 );
        QTest::mouseClick( tree->viewport(), Qt::LeftButton, {},
                           tree->visualItemRect( item ).center() );

        THEN( "the list says so, and it can be moved, deleted, shared and exported" )
        {
            REQUIRE( current.count() == 1 );
            CHECK( current.last().at( 0 ).value<Section>() == Section::Own );
            CHECK( current.last().at( 1 ).toInt() == 1 );
            CHECK( list.currentSection() == Section::Own );
            CHECK( list.currentRow() == 1 );
            CHECK( list.deleteButton()->isEnabled() );
            CHECK( list.upButton()->isEnabled() );
            CHECK( list.downButton()->isEnabled() );
            CHECK( list.shareAction()->isEnabled() );
            CHECK_FALSE( list.copyAction()->isEnabled() );
            CHECK( list.exportAction()->isEnabled() );
        }
    }

    WHEN( "the first and the last group of the user's own are selected" )
    {
        list.setCurrent( Section::Own, 0 );
        const bool firstUp = list.upButton()->isEnabled();
        const bool firstDeletable = list.deleteButton()->isEnabled();
        list.setCurrent( Section::Own, 2 );

        THEN( "the first does not move up, the last not down, an undeletable one is kept" )
        {
            CHECK_FALSE( firstUp );
            CHECK_FALSE( firstDeletable );
            CHECK( list.upButton()->isEnabled() );
            CHECK_FALSE( list.downButton()->isEnabled() );
            CHECK( list.deleteButton()->isEnabled() );
        }
    }

    WHEN( "a Team group is selected" )
    {
        list.setCurrent( Section::Team, 0 );

        THEN( "it is copied, deleted and exported, not moved or shared" )
        {
            CHECK( list.copyAction()->isEnabled() );
            CHECK( list.deleteButton()->isEnabled() );
            CHECK( list.exportAction()->isEnabled() );
            CHECK_FALSE( list.upButton()->isEnabled() );
            CHECK_FALSE( list.downButton()->isEnabled() );
            CHECK_FALSE( list.shareAction()->isEnabled() );
        }

        AND_WHEN( "the Team groups are read-only" )
        {
            list.setTeamGroups( { "Shared" }, false );
            list.setCurrent( Section::Team, 0 );

            THEN( "it is only copied and exported; no Team group is added or shared into" )
            {
                CHECK( list.copyAction()->isEnabled() );
                CHECK( list.exportAction()->isEnabled() );
                CHECK_FALSE( list.deleteButton()->isEnabled() );
                CHECK( !list.shareAction()->isVisible() );
                CHECK_FALSE( list.newTeamAction()->isVisible() );
            }
        }
    }

    WHEN( "a plugin's group is selected" )
    {
        list.setCurrent( Section::Plugin, 0 );

        THEN( "it is only copied and exported" )
        {
            CHECK( list.copyAction()->isEnabled() );
            CHECK( list.exportAction()->isEnabled() );
            CHECK_FALSE( list.deleteButton()->isEnabled() );
            CHECK_FALSE( list.upButton()->isEnabled() );
            CHECK_FALSE( list.shareAction()->isEnabled() );
        }
    }

    WHEN( "the section of the group selected is listed anew" )
    {
        list.setCurrent( Section::Team, 0 );
        current.clear();
        list.setOwnGroups( { "Default", "Mine" }, { 0 } );
        const auto afterOther = current.count();
        list.setTeamGroups( { "Shared", "New" }, true );

        THEN( "nothing is selected any more, and the list says so; another section leaves it" )
        {
            CHECK( afterOther == 0 );
            REQUIRE( current.count() == 1 );
            CHECK( current.last().at( 1 ).toInt() == -1 );
            CHECK( list.currentRow() == -1 );
        }
    }
}

SCENARIO( "The Group List says what the user asked for", "[ui][grouplist]" )
{
    GroupList list( GroupKind::Highlighter );
    fill( list );

    WHEN( "New is clicked, and New Team is chosen beside it" )
    {
        QSignalSpy added( &list, &GroupList::newRequested );
        list.newButton()->click();
        REQUIRE( list.newTeamAction()->isVisible() );
        list.newTeamAction()->trigger();

        THEN( "a group of the user's own, then a Team group is asked for" )
        {
            REQUIRE( added.count() == 2 );
            CHECK( added.at( 0 ).at( 0 ).value<Section>() == Section::Own );
            CHECK( added.at( 1 ).at( 0 ).value<Section>() == Section::Team );
        }
    }

    WHEN( "a group of the user's own is moved, shared, exported and deleted" )
    {
        QSignalSpy moved( &list, &GroupList::moveRequested );
        QSignalSpy shared( &list, &GroupList::shareRequested );
        QSignalSpy exported( &list, &GroupList::exportRequested );
        QSignalSpy deleted( &list, &GroupList::deleteRequested );
        list.setCurrent( Section::Own, 1 );
        list.upButton()->click();
        list.downButton()->click();
        list.shareAction()->trigger();
        list.exportAction()->trigger();
        list.deleteButton()->click();

        THEN( "each is asked for that group; the list changes no group itself" )
        {
            REQUIRE( moved.count() == 2 );
            CHECK( moved.at( 0 ) == QVariantList{ 1, -1 } );
            CHECK( moved.at( 1 ) == QVariantList{ 1, 1 } );
            REQUIRE( shared.count() == 1 );
            CHECK( shared.at( 0 ).at( 0 ).toInt() == 1 );
            REQUIRE( exported.count() == 1 );
            CHECK( exported.at( 0 ).at( 0 ).value<Section>() == Section::Own );
            REQUIRE( deleted.count() == 1 );
            CHECK( deleted.at( 0 ).at( 1 ).toInt() == 1 );
            CHECK( list.count( Section::Own ) == 3 );
        }
    }

    WHEN( "a Team group and a plugin's group are copied" )
    {
        QSignalSpy copied( &list, &GroupList::copyRequested );
        list.setCurrent( Section::Team, 0 );
        list.copyAction()->trigger();
        list.setCurrent( Section::Plugin, 0 );
        list.copyAction()->trigger();

        THEN( "a copy of each among the user's own is asked for" )
        {
            REQUIRE( copied.count() == 2 );
            CHECK( copied.at( 0 ).at( 0 ).value<Section>() == Section::Team );
            CHECK( copied.at( 1 ).at( 0 ).value<Section>() == Section::Plugin );
        }
    }

    WHEN( "Import... is clicked" )
    {
        QSignalSpy imported( &list, &GroupList::importRequested );
        list.importAction()->trigger();

        THEN( "an import is asked for" )
        {
            CHECK( imported.count() == 1 );
        }
    }

    WHEN( "a Team group is deleted" )
    {
        QSignalSpy deleted( &list, &GroupList::deleteRequested );
        list.setCurrent( Section::Team, 0 );
        ModalAnswers modals;
        const auto answer = GENERATE( QMessageBox::No, QMessageBox::Yes );
        modals.click( answer );
        list.deleteButton()->click();

        THEN( "the user is asked first, and only Yes deletes it for the whole team" )
        {
            CHECK( modals.unanswered() == 0 );
            REQUIRE( modals.messages().size() == 1 );
            CHECK( modals.messages().front() == "This deletes the group for the whole team." );
            CHECK( deleted.count() == ( answer == QMessageBox::Yes ? 1 : 0 ) );
        }
    }
}

TEST_CASE( "The three dialogs list their groups in the Group List", "[ui][grouplist]" )
{
    PredefinedFiltersDialog filters;
    HighlightersDialog highlighters;
    ValueNamesDialog valueNames;

    CHECK( filters.findChildren<GroupList*>() == QList<GroupList*>{ filters.groupList() } );
    CHECK( highlighters.findChildren<GroupList*>()
           == QList<GroupList*>{ highlighters.groupList() } );
    CHECK( valueNames.findChildren<GroupList*>() == QList<GroupList*>{ valueNames.groupList() } );
    CHECK( filters.groupList()->newButton()->text() == "New Filter Group" );
    CHECK( highlighters.groupList()->newButton()->text() == "New Highlighter Set" );
    CHECK( valueNames.groupList()->newButton()->text() == "New Naming Group" );

    // Each the same bar under its list and no other rows of buttons; OK,
    // Cancel and Apply in the dialog's button box, OK the default button.
    const QList<QDialog*> dialogs{ &filters, &highlighters, &valueNames };
    const QList<GroupList*> lists{ filters.groupList(), highlighters.groupList(),
                                   valueNames.groupList() };
    for ( int index = 0; index < dialogs.size(); ++index ) {
        INFO( "dialog " << index );
        CHECK( barsOf( *lists[ index ] ).size() == 1 );
        CHECK( lists[ index ]->findChildren<QPushButton*>().isEmpty() );
        auto* box = dialogs[ index ]->findChild<QDialogButtonBox*>();
        REQUIRE( box != nullptr );
        CHECK( box->button( QDialogButtonBox::Ok ) != nullptr );
        CHECK( box->button( QDialogButtonBox::Cancel ) != nullptr );
        CHECK( box->button( QDialogButtonBox::Apply ) != nullptr );
        showUntilExposed( *dialogs[ index ] );
        CHECK( box->button( QDialogButtonBox::Ok )->isDefault() );
        dialogs[ index ]->hide();
    }

    // The Team groups are a section of the same list.
    filters.showTeamGroups( { PredefinedFilterSet::createNewSet( "Theirs" ) }, true );
    CHECK( filters.groupList()->count( Section::Team ) == 1 );
    QCoreApplication::processEvents();
}

namespace {

// The Group List of a shown dialog, all its buttons shown, is narrow at its
// narrowest with every button whole, and the selected group's side gets the
// rest of the dialog's default width (#922).
void checkNarrowGroupList( QDialog& dialog, GroupList& list )
{
    // Every button shown: changeable Team groups and a plugin's group.
    list.setTeamGroups( { "Shared" }, true );
    list.setPluginGroups( QList<PluginGroup<PredefinedFilterSet>>{
        { PredefinedFilterSet::createNewSet( "Crashes" ), "Shipping" } } );

    QSplitter* splitter = nullptr;
    QWidget* listSide = &list;
    while ( listSide->parentWidget() != nullptr ) {
        splitter = qobject_cast<QSplitter*>( listSide->parentWidget() );
        if ( splitter != nullptr ) {
            break;
        }
        listSide = listSide->parentWidget();
    }
    REQUIRE( splitter != nullptr );
    REQUIRE( splitter->indexOf( listSide ) == 0 );
    auto* groupSide = splitter->widget( 1 );
    REQUIRE( groupSide != nullptr );

    showUntilExposed( dialog );
    QCoreApplication::processEvents();

    // At the default size the selected group's side is the wider one and
    // shows its fields uncut.
    INFO( "list side " << listSide->width() << " px, group side " << groupSide->width() << " px" );
    CHECK( groupSide->width() > listSide->width() );
    CHECK( groupSide->width() >= groupSide->minimumSizeHint().width() );
    CHECK( listSide->width() <= 400 );

    // The list can be made narrow.
    INFO( "minimum width of the list " << list.minimumSizeHint().width()
                                       << " px, of its side of the splitter "
                                       << listSide->minimumSizeHint().width() << " px" );
    CHECK( list.minimumSizeHint().width() <= 300 );
    CHECK( listSide->minimumSizeHint().width() <= 320 );

    // The splitter pushed all the way left stops at the list's minimum
    // width: the list never collapses (#926).
    const auto narrowest = listSide->minimumSizeHint().width();
    splitter->setSizes( { 0, splitter->width() } );
    QCoreApplication::processEvents();
    CHECK_FALSE( splitter->childrenCollapsible() );
    CHECK( list.isVisible() );
    CHECK( listSide->width() >= narrowest );
    CHECK( listSide->width() <= 320 );

    // At its narrowest, every bar button is shown whole, at the bar button's
    // fixed size, inside the list; none overlaps the next.
    const QList<QAbstractButton*> buttons{ list.newButton(), list.deleteButton(), list.upButton(),
                                           list.downButton(), list.moreButton() };
    for ( int index = 0; index < buttons.size(); ++index ) {
        auto* button = buttons[ index ];
        INFO( button->objectName().toStdString()
              << ": " << button->width() << " px wide, at x " << button->x() );
        CHECK( button->isVisible() );
        CHECK( button->width() >= ButtonBar::ButtonSize.width() );
        CHECK( button->height() == ButtonBar::ButtonSize.height() );
        const auto box = QRect( button->mapTo( &list, QPoint( 0, 0 ) ), button->size() );
        CHECK( box.left() >= 0 );
        CHECK( box.right() < list.width() );
        if ( index > 0 ) {
            CHECK( button->x() > buttons[ index - 1 ]->geometry().right() );
        }
    }
}

} // namespace

TEST_CASE( "The Group List is narrow in every dialog, its buttons whole", "[ui][grouplist]" )
{
    SECTION( "Predefined Filters" )
    {
        PredefinedFiltersDialog dialog;
        checkNarrowGroupList( dialog, *dialog.groupList() );
    }
    SECTION( "Highlighters" )
    {
        HighlightersDialog dialog;
        checkNarrowGroupList( dialog, *dialog.groupList() );
    }
    SECTION( "Value Names" )
    {
        ValueNamesDialog dialog;
        checkNarrowGroupList( dialog, *dialog.groupList() );
    }
}
