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

#include <QAction>
#include <QApplication>
#include <QLineEdit>
#include <QMenu>
#include <QMetaObject>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QVariant>

#include "filterspanel.h"
#include "groupexchange.h"
#include "grouplist.h"
#include "hiddenfiltergroups.h"
#include "persistentinfo.h"
#include "plugingroup.h"
#include "predefinedfilters.h"
#include "predefinedfiltersdialog.h"
#include "soloselection.h"

// Helper: locate the internal QTreeWidget inside a FiltersPanel.
static QTreeWidget* findTree( FiltersPanel* panel )
{
    return panel->findChild<QTreeWidget*>();
}

// Helper: the group items of every section, in tree order (#998).
static QList<QTreeWidgetItem*> groupItems( QTreeWidget* tree )
{
    QList<QTreeWidgetItem*> groups;
    for ( int s = 0; s < tree->topLevelItemCount(); ++s ) {
        auto* section = tree->topLevelItem( s );
        for ( int g = 0; g < section->childCount(); ++g ) {
            groups.append( section->child( g ) );
        }
    }
    return groups;
}

// Helper: find a group item by display name, in whichever section.
static QTreeWidgetItem* findGroup( QTreeWidget* tree, const QString& name )
{
    for ( auto* group : groupItems( tree ) ) {
        if ( group->text( 0 ) == name ) {
            return group;
        }
    }
    return nullptr;
}

// Helper: count how many leaf (filter) items are checked across all groups.
static int countChecked( QTreeWidget* tree )
{
    int count = 0;
    for ( const auto* group : groupItems( tree ) ) {
        for ( int c = 0; c < group->childCount(); ++c ) {
            if ( group->child( c )->checkState( 0 ) == Qt::Checked ) {
                ++count;
            }
        }
    }
    return count;
}

// Helper: invoke the private onItemDoubleClicked slot via Qt's meta-object system.
// This is necessary because the offscreen platform plugin does not support
// QTest::mouseDClick on QTreeWidget items.
static void invokeDoubleClick( FiltersPanel* panel, QTreeWidgetItem* item )
{
    const bool invoked = QMetaObject::invokeMethod(
        panel, "onItemDoubleClicked", Q_ARG( QTreeWidgetItem*, item ), Q_ARG( int, 0 ) );
    REQUIRE( invoked );
}

// Helper: set check states on leaf items without triggering onItemChanged.
// Prevents stale debounce timers that could fire on processEvents() and
// cause non-deterministic signal emissions.
static void setCheckedSilently( QTreeWidgetItem* group, Qt::CheckState state )
{
    auto* tree = group->treeWidget();
    tree->blockSignals( true );
    for ( int c = 0; c < group->childCount(); ++c ) {
        group->child( c )->setCheckState( 0, state );
    }
    tree->blockSignals( false );
}

// The index of a group in the Predefined Filters Collection, by name: the
// Collection puts its Default group before the others.
static qsizetype groupIndex( const QList<PredefinedFilterSet>& sets, const QString& name )
{
    for ( qsizetype i = 0; i < sets.size(); ++i ) {
        if ( sets[ i ].name() == name ) {
            return i;
        }
    }
    FAIL( "no group " << name.toStdString() );
    return -1;
}

// The Uncheck All button of the panel (#1001).
static QPushButton* uncheckAllButton( FiltersPanel& panel )
{
    for ( auto* button : panel.findChildren<QPushButton*>() ) {
        if ( button->text() == QStringLiteral( "Uncheck All" ) ) {
            return button;
        }
    }
    FAIL( "no button Uncheck All" );
    return nullptr;
}

class FiltersPanelTestStateGuard {
public:
    FiltersPanelTestStateGuard()
        : originalSets_( PredefinedFiltersCollection::getSynced().filterSets() )
    {
    }

    ~FiltersPanelTestStateGuard()
    {
        auto& collection = PredefinedFiltersCollection::getSynced();
        collection.setFilterSets( originalSets_ );
        collection.save();
    }

private:
    QList<PredefinedFilterSet> originalSets_;
};

// Set up two filter groups with known test data.
static void setupTestFilters()
{
    auto groupA = PredefinedFilterSet::createNewSet( "GroupA" );
    groupA.setFilters(
        { { "Error", "ERROR", true }, { "Warning", "WARN", true }, { "Info", "INFO", true } } );

    auto groupB = PredefinedFilterSet::createNewSet( "GroupB" );
    groupB.setFilters( { { "Debug", "DEBUG", true }, { "Trace", "TRACE", true } } );

    auto& collection = PredefinedFiltersCollection::getSynced();
    collection.setFilterSets( { groupA, groupB } );
    collection.save();
}

SCENARIO( "Double-click on a filter activates only that filter", "[filterspanel][doubleclick]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    REQUIRE( tree != nullptr );

    auto* groupA = findGroup( tree, "GroupA" );
    auto* groupB = findGroup( tree, "GroupB" );
    REQUIRE( groupA != nullptr );
    REQUIRE( groupB != nullptr );
    REQUIRE( groupA->childCount() == 3 );
    REQUIRE( groupB->childCount() == 2 );

    GIVEN( "no filters are checked initially" )
    {
        REQUIRE( countChecked( tree ) == 0 );

        WHEN( "double-clicking a child filter item" )
        {
            auto* warningItem = groupA->child( 1 );
            invokeDoubleClick( &panel, warningItem );

            THEN( "only that filter is checked" )
            {
                REQUIRE( countChecked( tree ) == 1 );
                REQUIRE( warningItem->checkState( 0 ) == Qt::Checked );
            }
        }
    }

    GIVEN( "multiple filters are already checked" )
    {
        setCheckedSilently( groupA, Qt::Checked );
        setCheckedSilently( groupB, Qt::Checked );
        REQUIRE( countChecked( tree ) == 5 );

        WHEN( "double-clicking a single filter" )
        {
            auto* traceItem = groupB->child( 1 );
            invokeDoubleClick( &panel, traceItem );

            THEN( "only the double-clicked filter remains checked" )
            {
                REQUIRE( countChecked( tree ) == 1 );
                REQUIRE( traceItem->checkState( 0 ) == Qt::Checked );
            }
        }
    }
}

SCENARIO( "Double-click on a group activates all its filters exclusively",
          "[filterspanel][doubleclick]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    REQUIRE( tree != nullptr );

    auto* groupA = findGroup( tree, "GroupA" );
    auto* groupB = findGroup( tree, "GroupB" );
    REQUIRE( groupA != nullptr );
    REQUIRE( groupB != nullptr );

    GIVEN( "some filters are checked in GroupB" )
    {
        setCheckedSilently( groupB, Qt::Checked );
        REQUIRE( countChecked( tree ) == 2 );

        WHEN( "double-clicking GroupA's group item" )
        {
            invokeDoubleClick( &panel, groupA );

            THEN( "all GroupA filters are checked and GroupB filters are unchecked" )
            {
                REQUIRE( countChecked( tree ) == 3 );

                for ( int c = 0; c < groupA->childCount(); ++c ) {
                    REQUIRE( groupA->child( c )->checkState( 0 ) == Qt::Checked );
                }
                for ( int c = 0; c < groupB->childCount(); ++c ) {
                    REQUIRE( groupB->child( c )->checkState( 0 ) == Qt::Unchecked );
                }
            }
        }
    }
}

SCENARIO( "Double-click emits filtersChanged with correct selection",
          "[filterspanel][doubleclick]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    REQUIRE( tree != nullptr );

    auto* groupA = findGroup( tree, "GroupA" );
    REQUIRE( groupA != nullptr );
    REQUIRE( groupA->childCount() == 3 );

    QSignalSpy spy( &panel, &FiltersPanel::filtersChanged );

    GIVEN( "the panel is ready" )
    {
        WHEN( "double-clicking the Error filter" )
        {
            auto* errorItem = groupA->child( 0 );
            invokeDoubleClick( &panel, errorItem );

            THEN( "filtersChanged is emitted with exactly one filter" )
            {
                REQUIRE( spy.count() == 1 );
                const auto& emission = spy.at( 0 );
                const auto filters = emission.at( 0 ).value<QList<PredefinedFilter>>();
                REQUIRE( filters.size() == 1 );
                REQUIRE( filters[ 0 ].name == "Error" );
                REQUIRE( filters[ 0 ].pattern == "ERROR" );
            }
        }
    }
}

SCENARIO( "The Filters tab shows the checks of the tab in front without telling its Search",
          "[filterspanel][pertab]" )
{
    // #984: the checks belong to the tab they were made in; the window hands
    // the panel those of the tab that comes to the front.
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    REQUIRE( tree != nullptr );
    auto* errorItem = findGroup( tree, "GroupA" )->child( 0 );
    errorItem->setCheckState( 0, Qt::Checked );
    QCoreApplication::processEvents();
    const auto errorChecked = panel.checkedKeys();
    REQUIRE( errorChecked.size() == 1 );

    QSignalSpy spy( &panel, &FiltersPanel::filtersChanged );

    WHEN( "the checks of a tab without any are shown" )
    {
        panel.showChecks( {} );
        QCoreApplication::processEvents();

        THEN( "no filter is checked, the Search is not told, and Uncheck All is disabled" )
        {
            // As on the dashboard, which shows no checks (#1001).
            REQUIRE( countChecked( tree ) == 0 );
            REQUIRE( spy.isEmpty() );
            REQUIRE_FALSE( uncheckAllButton( panel )->isEnabled() );
        }

        AND_WHEN( "the checks of the first tab are shown again" )
        {
            panel.showChecks( errorChecked );
            QCoreApplication::processEvents();

            THEN( "Error is checked again, the Search is not told, and Uncheck All is enabled" )
            {
                tree = findTree( &panel );
                REQUIRE( countChecked( tree ) == 1 );
                REQUIRE( findGroup( tree, "GroupA" )->child( 0 )->checkState( 0 ) == Qt::Checked );
                REQUIRE( spy.isEmpty() );
                REQUIRE( uncheckAllButton( panel )->isEnabled() );
            }
        }

        AND_WHEN( "Debug is checked" )
        {
            findGroup( findTree( &panel ), "GroupB" )->child( 0 )->setCheckState( 0, Qt::Checked );
            QCoreApplication::processEvents();

            THEN( "the Search is told of Debug only" )
            {
                REQUIRE( spy.count() == 1 );
                const auto filters = spy.last().at( 0 ).value<QList<PredefinedFilter>>();
                REQUIRE( filters.size() == 1 );
                REQUIRE( filters[ 0 ].name == "Debug" );
            }
        }

        AND_WHEN( "the filter list is refreshed" )
        {
            panel.refreshFilters();

            THEN( "still no filter is checked, and the Search is not told" )
            {
                REQUIRE( countChecked( findTree( &panel ) ) == 0 );
                REQUIRE( spy.isEmpty() );
            }
        }
    }

    WHEN( "checks of a filter that no longer exists are shown" )
    {
        panel.showChecks( { QStringLiteral( "gone/Gone" ) } );

        THEN( "no filter is checked" )
        {
            REQUIRE( countChecked( findTree( &panel ) ) == 0 );
            REQUIRE( spy.isEmpty() );
        }
    }
}

SCENARIO( "Restore previous selection brings back no checks of another tab",
          "[filterspanel][pertab][soloselection]" )
{
    // #984: the checks from before "Show only this" are those of the tab it
    // was used in.
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    REQUIRE( tree != nullptr );
    findGroup( tree, "GroupA" )->setCheckState( 0, Qt::Checked );
    QCoreApplication::processEvents();
    invokeDoubleClick( &panel, findGroup( tree, "GroupB" )->child( 0 ) );
    auto* solo = panel.findChild<SoloSelection*>();
    REQUIRE( solo != nullptr );
    REQUIRE( solo->canRestore() );

    WHEN( "the checks of another tab are shown" )
    {
        panel.showChecks( {} );

        THEN( "there is nothing to restore" )
        {
            REQUIRE_FALSE( solo->canRestore() );
        }
    }
}

SCENARIO( "A new Filters tab checks nothing, whatever an older version kept in the settings",
          "[filterspanel][pertab]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();
    const auto errorKey = QStringLiteral( "%1/Error" )
                              .arg( PredefinedFiltersCollection::get().filterSets().front().id() );

    auto& settings = PersistentInfo::getSettings( app_settings{} );
    settings.beginGroup( "PinnedFilters" );
    settings.setValue( "count", 1 );
    settings.setValue( "filter0", errorKey );
    settings.endGroup();

    FiltersPanel panel;

    THEN( "no filter is checked" )
    {
        REQUIRE( countChecked( findTree( &panel ) ) == 0 );
    }

    settings.remove( "PinnedFilters" );
}

SCENARIO( "The settings migration removes the window-wide filter checks", "[filterspanel][pertab]" )
{
    GIVEN( "settings that hold the checks of an older version" )
    {
        QTemporaryDir directory;
        REQUIRE( directory.isValid() );
        QSettings appSettings( directory.filePath( QStringLiteral( "logsquirl.conf" ) ),
                               QSettings::IniFormat );
        QSettings sessionSettings( directory.filePath( QStringLiteral( "logsquirl_session.conf" ) ),
                                   QSettings::IniFormat );
        appSettings.setValue( QStringLiteral( "version" ), 1 );
        appSettings.setValue( QStringLiteral( "PinnedFilters/count" ), 1 );
        appSettings.setValue( QStringLiteral( "PinnedFilters/filter0" ), QStringLiteral( "a/b" ) );
        appSettings.setValue( QStringLiteral( "geometry" ), QStringLiteral( "kept" ) );

        WHEN( "the settings are migrated" )
        {
            PersistentInfo::updateSettings( appSettings, sessionSettings );

            THEN( "the checks are gone, and the rest is kept" )
            {
                REQUIRE( appSettings.childGroups().count( QStringLiteral( "PinnedFilters" ) )
                         == 0 );
                REQUIRE( appSettings.value( QStringLiteral( "geometry" ) )
                         == QStringLiteral( "kept" ) );
            }
        }
    }
}

SCENARIO( "The search of the Filters tab keeps the checks of the filters it hides",
          "[filterspanel][search]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    GIVEN( "the filters Error and Debug checked" )
    {
        FiltersPanel panel;
        auto* tree = findTree( &panel );
        REQUIRE( tree != nullptr );
        invokeDoubleClick( &panel, findGroup( tree, "GroupA" )->child( 0 ) );
        findGroup( tree, "GroupB" )->child( 0 )->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();
        REQUIRE( countChecked( tree ) == 2 );

        QSignalSpy spy( &panel, &FiltersPanel::filtersChanged );
        auto* searchBox = panel.findChild<QLineEdit*>();
        REQUIRE( searchBox != nullptr );

        WHEN( "the search shows Debug only" )
        {
            searchBox->setText( QStringLiteral( "debu" ) );
            searchBox->setText( QStringLiteral( "debug" ) );
            QCoreApplication::processEvents();

            THEN( "the Search is not handed the same filters again, key by key" )
            {
                // #928: every key re-set the Search pattern, and with the
                // Search run on a change of it restarted the Search.
                REQUIRE( spy.isEmpty() );
                REQUIRE( countChecked( tree ) == 2 );
            }

            AND_WHEN( "Debug, shown, is unchecked" )
            {
                findGroup( tree, "GroupB" )->child( 0 )->setCheckState( 0, Qt::Unchecked );
                QCoreApplication::processEvents();

                THEN( "the Search is told at once of Error, which the search hides" )
                {
                    REQUIRE( spy.count() == 1 );
                    const auto filters = spy.last().at( 0 ).value<QList<PredefinedFilter>>();
                    REQUIRE( filters.size() == 1 );
                    REQUIRE( filters[ 0 ].name == "Error" );
                }

                AND_WHEN( "it is checked again" )
                {
                    findGroup( tree, "GroupB" )->child( 0 )->setCheckState( 0, Qt::Checked );
                    QCoreApplication::processEvents();

                    THEN( "the Search is told at once of both" )
                    {
                        REQUIRE( spy.count() == 2 );
                        REQUIRE( spy.last().at( 0 ).value<QList<PredefinedFilter>>().size() == 2 );
                    }
                }
            }

            AND_WHEN( "Uncheck All is clicked" )
            {
                // #1001: Error, which the search hides, is unchecked too.
                auto* uncheckAll = uncheckAllButton( panel );
                REQUIRE( uncheckAll->isEnabled() );
                uncheckAll->click();
                QCoreApplication::processEvents();

                THEN( "no filter is checked, and the Search is told once, of no filter" )
                {
                    REQUIRE( countChecked( tree ) == 0 );
                    REQUIRE( panel.keptChecks().isEmpty() );
                    REQUIRE( spy.count() == 1 );
                    REQUIRE( spy.last().at( 0 ).value<QList<PredefinedFilter>>().isEmpty() );
                    REQUIRE_FALSE( uncheckAll->isEnabled() );
                }

                AND_WHEN( "Restore previous selection is chosen and the search cleared" )
                {
                    auto* solo = panel.findChild<SoloSelection*>();
                    REQUIRE( solo != nullptr );
                    REQUIRE( solo->canRestore() );
                    solo->restore();
                    searchBox->clear();
                    QCoreApplication::processEvents();

                    THEN( "Error and Debug are checked again, and the Search is told of both" )
                    {
                        REQUIRE( countChecked( tree ) == 2 );
                        REQUIRE( findGroup( tree, "GroupA" )->child( 0 )->checkState( 0 )
                                 == Qt::Checked );
                        REQUIRE( findGroup( tree, "GroupB" )->child( 0 )->checkState( 0 )
                                 == Qt::Checked );
                        REQUIRE( spy.count() == 2 );
                        REQUIRE( spy.last().at( 0 ).value<QList<PredefinedFilter>>().size() == 2 );
                    }
                }
            }
        }
    }
}

// The action of a context menu with this text, nullptr when there is none.
static QAction* menuAction( const QMenu& menu, const QString& text )
{
    for ( auto* action : menu.actions() ) {
        if ( action->text() == text ) {
            return action;
        }
    }
    return nullptr;
}

SCENARIO( "The Filters tab shows only one filter from its context menu and restores the checks",
          "[filterspanel][soloselection]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    GIVEN( "the filters of GroupA checked" )
    {
        FiltersPanel panel;
        auto* tree = findTree( &panel );
        REQUIRE( tree != nullptr );
        auto* groupA = findGroup( tree, "GroupA" );
        auto* groupB = findGroup( tree, "GroupB" );
        groupA->setCheckState( 0, Qt::Checked );
        QCoreApplication::processEvents();
        REQUIRE( countChecked( tree ) == 3 );

        auto* solo = panel.findChild<SoloSelection*>();
        REQUIRE( solo != nullptr );
        QSignalSpy spy( &panel, &FiltersPanel::filtersChanged );
        const auto showOnlyThis = QStringLiteral( "Show only this" );
        const auto restorePrevious = QStringLiteral( "Restore previous selection" );

        THEN( "the tool tips of the filters and the groups name the double-click" )
        {
            const auto hint = SoloSelection::doubleClickHint();
            REQUIRE( groupB->child( 1 )->toolTip( 0 ).contains( hint ) );
            REQUIRE( groupB->child( 1 )->toolTip( 0 ).contains( QStringLiteral( "TRACE" ) ) );
            REQUIRE( groupA->toolTip( 0 ).contains( hint ) );
        }

        THEN( "the context menu of a filter offers Show only this, and Restore disabled" )
        {
            const auto menu = solo->contextMenu( groupB->child( 1 ) );
            REQUIRE( menuAction( *menu, showOnlyThis ) != nullptr );
            REQUIRE( menuAction( *menu, restorePrevious ) != nullptr );
            REQUIRE_FALSE( menuAction( *menu, restorePrevious )->isEnabled() );
        }

        WHEN( "Show only this of Trace's context menu is triggered" )
        {
            menuAction( *solo->contextMenu( groupB->child( 1 ) ), showOnlyThis )->trigger();

            THEN( "only Trace is checked and active, as by the double-click" )
            {
                REQUIRE( countChecked( tree ) == 1 );
                REQUIRE( groupB->child( 1 )->checkState( 0 ) == Qt::Checked );
                REQUIRE( spy.count() == 1 );
                const auto filters = spy.last().at( 0 ).value<QList<PredefinedFilter>>();
                REQUIRE( filters.size() == 1 );
                REQUIRE( filters[ 0 ].name == "Trace" );
            }

            AND_WHEN( "Restore previous selection is triggered" )
            {
                const auto menu = solo->contextMenu( groupB->child( 0 ) );
                REQUIRE( menuAction( *menu, restorePrevious )->isEnabled() );
                menuAction( *menu, restorePrevious )->trigger();

                THEN( "the filters of GroupA are checked and active again" )
                {
                    REQUIRE( countChecked( tree ) == 3 );
                    REQUIRE( groupA->checkState( 0 ) == Qt::Checked );
                    REQUIRE( spy.last().at( 0 ).value<QList<PredefinedFilter>>().size() == 3 );
                    REQUIRE_FALSE( solo->canRestore() );
                }
            }
        }

        WHEN( "a filter is double-clicked and the search changes before the restore" )
        {
            invokeDoubleClick( &panel, groupB->child( 0 ) );
            panel.findChild<QLineEdit*>()->setText( QStringLiteral( "trace" ) );
            REQUIRE( solo->canRestore() );
            solo->restore();
            panel.findChild<QLineEdit*>()->clear();

            THEN( "the checks from before the double-click are back" )
            {
                tree = findTree( &panel );
                REQUIRE( countChecked( tree ) == 3 );
                REQUIRE( findGroup( tree, "GroupA" )->checkState( 0 ) == Qt::Checked );
            }
        }
    }
}

SCENARIO( "Refreshing the Filters tab tells the Search of the checked filters only when there are "
          "some",
          "[filterspanel][refresh]" )
{
    // #914: a refresh with no filter checked replaced the Search pattern with
    // an empty one.
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    REQUIRE( tree != nullptr );

    GIVEN( "no filter checked" )
    {
        REQUIRE( countChecked( tree ) == 0 );
        QSignalSpy spy( &panel, &FiltersPanel::filtersChanged );

        WHEN( "the panel is refreshed" )
        {
            panel.refreshFilters();

            THEN( "filtersChanged is not emitted" )
            {
                REQUIRE( spy.isEmpty() );
            }
        }
    }

    GIVEN( "a filter checked" )
    {
        auto* groupA = findGroup( tree, "GroupA" );
        REQUIRE( groupA != nullptr );
        invokeDoubleClick( &panel, groupA->child( 0 ) ); // "Error"
        QSignalSpy spy( &panel, &FiltersPanel::filtersChanged );

        WHEN( "the panel is refreshed with the filter unchanged" )
        {
            panel.refreshFilters();

            THEN( "the Search is not told: it already is what the check built (#985)" )
            {
                REQUIRE( spy.isEmpty() );
                REQUIRE( countChecked( findTree( &panel ) ) == 1 );
            }
        }

        WHEN( "its pattern was changed" )
        {
            auto& collection = PredefinedFiltersCollection::getSynced();
            auto sets = collection.filterSets();
            sets[ groupIndex( sets, "GroupA" ) ].setFilters(
                { { "Error", "FATAL|ERROR", true }, { "Warning", "WARN", true } } );
            collection.setFilterSets( sets );
            collection.save();
            panel.refreshFilters();

            THEN( "filtersChanged is emitted with the new pattern" )
            {
                REQUIRE( spy.count() == 1 );
                const auto filters = spy.at( 0 ).at( 0 ).value<QList<PredefinedFilter>>();
                REQUIRE( filters.size() == 1 );
                REQUIRE( filters[ 0 ].pattern == "FATAL|ERROR" );
            }
        }

        WHEN( "it was deleted" )
        {
            auto& collection = PredefinedFiltersCollection::getSynced();
            auto sets = collection.filterSets();
            sets[ groupIndex( sets, "GroupA" ) ].setFilters( { { "Warning", "WARN", true } } );
            collection.setFilterSets( sets );
            collection.save();
            panel.refreshFilters();

            THEN( "filtersChanged is emitted without it" )
            {
                REQUIRE( spy.count() == 1 );
                REQUIRE( spy.at( 0 ).at( 0 ).value<QList<PredefinedFilter>>().isEmpty() );
                REQUIRE( panel.checkedKeys().isEmpty() );
            }
        }
    }
}

// A restored tab's checks may be of a Plugin's or a Team group, which the
// panel gets only after the restore: they check nothing until it comes, and
// then are checked without a Search, which the restore already ran (#985).
SCENARIO( "Checks of a group that comes after them are checked when it comes, without a Search",
          "[filterspanel][refresh][session]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    auto lateGroup = PredefinedFilterSet::createNewSet( "Late" );
    lateGroup.setFilters( { { "Late", "LATE", false } } );
    const auto lateKey = lateGroup.id() + QStringLiteral( "/Late" );

    FiltersPanel panel;
    const auto sets = PredefinedFiltersCollection::getSynced().filterSets();
    const auto errorKey = sets[ groupIndex( sets, "GroupA" ) ].id() + QStringLiteral( "/Error" );
    panel.showChecks( { errorKey, lateKey } );
    QCoreApplication::processEvents();
    REQUIRE( panel.checkedKeys() == QStringList{ errorKey } );

    QSignalSpy spy( &panel, &FiltersPanel::filtersChanged );

    WHEN( "the group comes" )
    {
        panel.setTeamGroups( { lateGroup } );
        QCoreApplication::processEvents();

        THEN( "both are checked, and the Search is not told" )
        {
            REQUIRE( spy.isEmpty() );
            auto checked = panel.checkedKeys();
            checked.sort();
            auto expected = QStringList{ errorKey, lateKey };
            expected.sort();
            REQUIRE( checked == expected );
        }
    }
}

// Uncheck All unchecks every check of the tab in front, those of a group that
// has not come yet too; Restore previous selection brings them back (#1001).
SCENARIO( "Uncheck All unchecks the checks of a group that comes after them",
          "[filterspanel][refresh][session][uncheckall]" )
{
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();

    auto lateGroup = PredefinedFilterSet::createNewSet( "Late" );
    lateGroup.setFilters( { { "Late", "LATE", false } } );
    const auto lateKey = lateGroup.id() + QStringLiteral( "/Late" );

    FiltersPanel panel;
    const auto sets = PredefinedFiltersCollection::getSynced().filterSets();
    const auto errorKey = sets[ groupIndex( sets, "GroupA" ) ].id() + QStringLiteral( "/Error" );
    auto both = QStringList{ errorKey, lateKey };
    both.sort();
    panel.showChecks( both );
    QCoreApplication::processEvents();
    REQUIRE( panel.keptChecks() == both );

    WHEN( "Uncheck All is clicked" )
    {
        uncheckAllButton( panel )->click();
        QCoreApplication::processEvents();

        THEN( "the tab keeps no check" )
        {
            REQUIRE( panel.keptChecks().isEmpty() );
        }

        AND_WHEN( "the group comes" )
        {
            panel.setTeamGroups( { lateGroup } );
            QCoreApplication::processEvents();

            THEN( "its filter is not checked" )
            {
                REQUIRE( panel.checkedKeys().isEmpty() );
            }
        }

        AND_WHEN( "Restore previous selection is chosen and then the group comes" )
        {
            panel.findChild<SoloSelection*>()->restore();
            QCoreApplication::processEvents();
            REQUIRE( panel.keptChecks() == both );
            panel.setTeamGroups( { lateGroup } );
            QCoreApplication::processEvents();

            THEN( "both are checked" )
            {
                auto checked = panel.checkedKeys();
                checked.sort();
                REQUIRE( checked == both );
            }
        }
    }
}

SCENARIO( "The Filters tab groups its Filter Groups as the Edit dialog does",
          "[filterspanel][sections]" )
{
    // #998: under My, Team and Plugin Filter Groups, in that order, with the
    // titles of the dialog's GroupList.
    using logsquirl::groupexchange::GroupKind;
    FiltersPanelTestStateGuard stateGuard;
    setupTestFilters();
    auto& collection = PredefinedFiltersCollection::getSynced();
    collection.setPluginFilterGroups( {} );
    // The plugin groups go again, whatever the test ends with.
    struct NoPluginGroupsAfter {
        ~NoPluginGroupsAfter()
        {
            PredefinedFiltersCollection::getSynced().setPluginFilterGroups( {} );
        }
    } noPluginGroupsAfter;

    const auto title = []( GroupList::Section section ) {
        return GroupList::sectionTitle( GroupKind::Filter, section );
    };
    const auto sectionTitles = []( QTreeWidget* tree ) {
        QStringList titles;
        for ( int s = 0; s < tree->topLevelItemCount(); ++s ) {
            if ( !tree->topLevelItem( s )->isHidden() ) {
                titles.append( tree->topLevelItem( s )->text( 0 ) );
            }
        }
        return titles;
    };
    const auto groupsOf = []( QTreeWidgetItem* section ) {
        QStringList names;
        for ( int g = 0; g < section->childCount(); ++g ) {
            names.append( section->child( g )->text( 0 ) );
        }
        return names;
    };

    GIVEN( "no Team Folder and no plugin groups" )
    {
        FiltersPanel panel;
        auto* tree = findTree( &panel );

        THEN( "only My Filter Groups is shown, with the user's own groups" )
        {
            REQUIRE( sectionTitles( tree ) == QStringList{ title( GroupList::Section::Own ) } );
            const auto own = groupsOf( tree->topLevelItem( 0 ) );
            // The Default Filter Group may come first.
            REQUIRE( own.mid( own.size() - 2 ) == QStringList{ "GroupA", "GroupB" } );
        }
    }

    GIVEN( "own, Team and plugin groups" )
    {
        auto shipped = PredefinedFilterSet::createNewSet( "Crashes" );
        shipped.setFilters( { { "Fatal", "FATAL", true } } );
        auto other = PredefinedFilterSet::createNewSet( "Network" );
        other.setFilters( { { "Timeout", "TIMEOUT", true } } );
        collection.setPluginFilterGroups(
            { { shipped, QStringLiteral( "Android" ) }, { other, QStringLiteral( "Net" ) } } );

        auto alpha = PredefinedFilterSet::createNewSet( "Alpha" );
        alpha.setFilters( { { "Shared", "SHARED", true } } );
        auto beta = PredefinedFilterSet::createNewSet( "Beta" );
        beta.setFilters( { { "Common", "COMMON", true } } );

        FiltersPanel panel;
        panel.setTeamGroups( { alpha, beta } );
        auto* tree = findTree( &panel );

        THEN( "three sections show, My, Team and Plugin, each with its groups in their order" )
        {
            REQUIRE( sectionTitles( tree )
                     == QStringList{ title( GroupList::Section::Own ),
                                     title( GroupList::Section::Team ),
                                     title( GroupList::Section::Plugin ) } );
            const auto own = groupsOf( tree->topLevelItem( 0 ) );
            REQUIRE( own.mid( own.size() - 2 ) == QStringList{ "GroupA", "GroupB" } );
            REQUIRE( groupsOf( tree->topLevelItem( 1 ) ) == QStringList{ "Alpha", "Beta" } );
            REQUIRE( groupsOf( tree->topLevelItem( 2 ) )
                     == QStringList{ pluginGroupShownName( "Crashes", "Android" ),
                                     pluginGroupShownName( "Network", "Net" ) } );
        }

        THEN( "a Team group has no (Team) suffix but keeps its tool tip" )
        {
            auto* alphaItem = findGroup( tree, QStringLiteral( "Alpha" ) );
            REQUIRE( alphaItem != nullptr );
            REQUIRE( alphaItem->toolTip( 0 ).contains( "Team Folder" ) );
            REQUIRE( findGroup( tree, QStringLiteral( "Alpha (Team)" ) ) == nullptr );
        }

        THEN( "no section has a check" )
        {
            for ( int s = 0; s < tree->topLevelItemCount(); ++s ) {
                REQUIRE( tree->topLevelItem( s )->data( 0, Qt::CheckStateRole ).isNull() );
            }
        }

        WHEN( "every group of the Team section is checked" )
        {
            QSignalSpy changed( &panel, &FiltersPanel::filtersChanged );
            findGroup( tree, QStringLiteral( "Alpha" ) )->setCheckState( 0, Qt::Checked );
            findGroup( tree, QStringLiteral( "Beta" ) )->setCheckState( 0, Qt::Checked );
            QApplication::processEvents();

            THEN( "the filters apply and the section still has no check" )
            {
                REQUIRE( changed.count() == 1 );
                REQUIRE( changed.first().first().value<QList<PredefinedFilter>>().size() == 2 );
                REQUIRE( tree->topLevelItem( 1 )->data( 0, Qt::CheckStateRole ).isNull() );
            }
        }

        WHEN( "the search matches a filter of the Plugin section only" )
        {
            panel.findChild<QLineEdit*>()->setText( QStringLiteral( "fatal" ) );

            THEN( "the other sections are hidden" )
            {
                REQUIRE( sectionTitles( tree )
                         == QStringList{ title( GroupList::Section::Plugin ) } );
            }
        }

        WHEN( "a section heading is double-clicked" )
        {
            QSignalSpy changed( &panel, &FiltersPanel::filtersChanged );
            invokeDoubleClick( &panel, tree->topLevelItem( 1 ) );
            QApplication::processEvents();

            THEN( "no check changes and no Search starts" )
            {
                REQUIRE( changed.isEmpty() );
                REQUIRE( countChecked( tree ) == 0 );
            }
        }

        WHEN( "a group of the Plugin section is shown alone, then the checks restored" )
        {
            findGroup( tree, QStringLiteral( "Alpha" ) )->setCheckState( 0, Qt::Checked );
            QApplication::processEvents();
            auto* solo = panel.findChild<SoloSelection*>();
            invokeDoubleClick( &panel,
                               findGroup( tree, pluginGroupShownName( "Crashes", "Android" ) ) );

            THEN( "only its filter is checked across all sections, and the restore brings "
                  "back the Team's" )
            {
                REQUIRE( panel.checkedKeys().size() == 1 );
                REQUIRE( panel.checkedKeys().first().endsWith( "/Fatal" ) );
                solo->restore();
                REQUIRE( panel.checkedKeys().size() == 1 );
                REQUIRE( panel.checkedKeys().first().endsWith( "/Shared" ) );
            }
        }
    }
}

namespace {

// Hides no Filter Group from the sidebar, in memory and in the settings
// store, before and after the test (#1000).
class NoHiddenFilterGroups {
public:
    NoHiddenFilterGroups()
    {
        forget();
    }
    ~NoHiddenFilterGroups()
    {
        forget();
    }
    NoHiddenFilterGroups( const NoHiddenFilterGroups& ) = delete;
    NoHiddenFilterGroups& operator=( const NoHiddenFilterGroups& ) = delete;
    NoHiddenFilterGroups( NoHiddenFilterGroups&& ) = delete;
    NoHiddenFilterGroups& operator=( NoHiddenFilterGroups&& ) = delete;

private:
    static void forget()
    {
        auto& hidden = HiddenFilterGroups::getSynced();
        hidden.setIds( {} );
        hidden.save();
    }
};

const QString HideFromSidebar = QStringLiteral( "Hide from sidebar" );
const QString ShowInSidebar = QStringLiteral( "Show in sidebar" );

// Triggers the action of the item's context menu with this text.
void triggerMenuAction( FiltersPanel& panel, QTreeWidgetItem* item, const QString& text )
{
    REQUIRE( item != nullptr );
    auto* solo = panel.findChild<SoloSelection*>();
    REQUIRE( solo != nullptr );
    const auto menu = solo->contextMenu( item );
    auto* action = menuAction( *menu, text );
    REQUIRE( action != nullptr );
    action->trigger();
}

// The titles of the sections shown, in tree order.
QStringList shownSectionTitles( QTreeWidget* tree )
{
    QStringList titles;
    for ( int s = 0; s < tree->topLevelItemCount(); ++s ) {
        if ( !tree->topLevelItem( s )->isHidden() ) {
            titles.append( tree->topLevelItem( s )->text( 0 ) );
        }
    }
    return titles;
}

// The names of the groups of a section, in tree order.
QStringList groupNamesOf( const QTreeWidgetItem* section )
{
    QStringList names;
    for ( int g = 0; g < section->childCount(); ++g ) {
        names.append( section->child( g )->text( 0 ) );
    }
    return names;
}

QString groupId( const QString& name )
{
    const auto sets = PredefinedFiltersCollection::getSynced().filterSets();
    return sets[ groupIndex( sets, name ) ].id();
}

} // namespace

SCENARIO( "A Filter Group is hidden from the Filters tab and shown again",
          "[filterspanel][hidden]" )
{
    using logsquirl::groupexchange::GroupKind;
    FiltersPanelTestStateGuard stateGuard;
    const NoHiddenFilterGroups noHidden;
    setupTestFilters();
    const auto own = GroupList::sectionTitle( GroupKind::Filter, GroupList::Section::Own );

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    const auto groupsBefore = groupNamesOf( tree->topLevelItem( 0 ) );
    QSignalSpy changed( &panel, &FiltersPanel::filtersChanged );

    THEN( "there is no Hidden section while no group is hidden" )
    {
        REQUIRE( shownSectionTitles( tree ) == QStringList{ own } );
    }

    WHEN( "Hide from sidebar of GroupA is triggered" )
    {
        triggerMenuAction( panel, findGroup( tree, "GroupA" ), HideFromSidebar );
        tree = findTree( &panel );

        THEN( "GroupA is gone from its section and listed in a collapsed Hidden (1) section "
              "at the bottom" )
        {
            REQUIRE( shownSectionTitles( tree ) == QStringList{ own, "Hidden (1)" } );
            REQUIRE_FALSE( groupNamesOf( tree->topLevelItem( 0 ) ).contains( "GroupA" ) );
            REQUIRE( groupNamesOf( tree->topLevelItem( 1 ) ) == QStringList{ "GroupA" } );
            REQUIRE_FALSE( tree->topLevelItem( 1 )->isExpanded() );
        }

        THEN( "the setting holds its id, and the Filter Groups are unchanged" )
        {
            REQUIRE( HiddenFilterGroups::getSynced().ids() == QStringList{ groupId( "GroupA" ) } );
            const auto sets = PredefinedFiltersCollection::getSynced().filterSets();
            REQUIRE( sets[ groupIndex( sets, "GroupA" ) ].filters().size() == 3 );
        }

        THEN( "no filter change is told" )
        {
            REQUIRE( changed.isEmpty() );
        }

        AND_WHEN( "Show in sidebar of GroupA is triggered" )
        {
            triggerMenuAction( panel, findGroup( tree, "GroupA" ), ShowInSidebar );
            tree = findTree( &panel );

            THEN( "GroupA is back in its old place and the Hidden section is gone" )
            {
                REQUIRE( shownSectionTitles( tree ) == QStringList{ own } );
                REQUIRE( groupNamesOf( tree->topLevelItem( 0 ) ) == groupsBefore );
                REQUIRE( HiddenFilterGroups::getSynced().ids().isEmpty() );
                REQUIRE( changed.isEmpty() );
            }
        }

        AND_WHEN( "the app starts again" )
        {
            // The setting is read from the store, as at a start.
            HiddenFilterGroups::getSynced();
            FiltersPanel restarted;

            THEN( "GroupA is still hidden" )
            {
                auto* restartedTree = findTree( &restarted );
                REQUIRE( shownSectionTitles( restartedTree ) == QStringList{ own, "Hidden (1)" } );
                REQUIRE( groupNamesOf( restartedTree->topLevelItem( 1 ) )
                         == QStringList{ "GroupA" } );
            }
        }

        AND_WHEN( "GroupB is hidden too" )
        {
            triggerMenuAction( panel, findGroup( tree, "GroupB" ), HideFromSidebar );
            tree = findTree( &panel );

            THEN( "the Hidden section counts both, in their usual order" )
            {
                REQUIRE( shownSectionTitles( tree ).last() == "Hidden (2)" );
                REQUIRE( groupNamesOf( tree->topLevelItem( 1 ) )
                         == QStringList{ "GroupA", "GroupB" } );
            }
        }
    }
}

SCENARIO( "Hiding a Filter Group keeps its checks and starts no Search", "[filterspanel][hidden]" )
{
    FiltersPanelTestStateGuard stateGuard;
    const NoHiddenFilterGroups noHidden;
    setupTestFilters();

    FiltersPanel panel;
    auto* tree = findTree( &panel );
    findGroup( tree, "GroupA" )->child( 0 )->setCheckState( 0, Qt::Checked );
    QCoreApplication::processEvents();
    const auto checked = panel.checkedKeys();
    REQUIRE( checked.size() == 1 );
    QSignalSpy changed( &panel, &FiltersPanel::filtersChanged );

    WHEN( "GroupA, with its checked Error, is hidden" )
    {
        triggerMenuAction( panel, findGroup( tree, "GroupA" ), HideFromSidebar );
        QCoreApplication::processEvents();
        tree = findTree( &panel );

        THEN( "Error stays checked, no Search is told, and the Hidden section is expanded" )
        {
            REQUIRE( panel.checkedKeys() == checked );
            REQUIRE( panel.keptChecks() == checked );
            REQUIRE( changed.isEmpty() );
            auto* hiddenSection = tree->topLevelItem( 1 );
            REQUIRE( hiddenSection->text( 0 ) == "Hidden (1)" );
            REQUIRE( hiddenSection->isExpanded() );
            REQUIRE( hiddenSection->child( 0 )->isExpanded() );
        }

        THEN( "another tab without checks shows the Hidden section collapsed" )
        {
            panel.showChecks( {} );
            REQUIRE_FALSE( findTree( &panel )->topLevelItem( 1 )->isExpanded() );
            AND_THEN( "the first tab's checks show it expanded again" )
            {
                panel.showChecks( checked );
                REQUIRE( findTree( &panel )->topLevelItem( 1 )->isExpanded() );
                REQUIRE( changed.isEmpty() );
            }
        }

        AND_WHEN( "Uncheck All is clicked" )
        {
            uncheckAllButton( panel )->click();

            THEN( "the filter of the hidden group is unchecked too" )
            {
                REQUIRE( panel.checkedKeys().isEmpty() );
                REQUIRE( changed.count() == 1 );
                REQUIRE( changed.last().at( 0 ).value<QList<PredefinedFilter>>().isEmpty() );
            }
        }

        AND_WHEN( "the search matches Error of the hidden group" )
        {
            panel.findChild<QLineEdit*>()->setText( QStringLiteral( "error" ) );

            THEN( "Error shows under Hidden" )
            {
                REQUIRE( shownSectionTitles( tree ) == QStringList{ "Hidden (1)" } );
                auto* group = tree->topLevelItem( 1 )->child( 0 );
                REQUIRE( group->text( 0 ) == "GroupA" );
                REQUIRE_FALSE( group->child( 0 )->isHidden() );
                REQUIRE( group->child( 1 )->isHidden() );
            }
        }
    }
}

SCENARIO( "Team and plugin Filter Groups are hidden as the user's own", "[filterspanel][hidden]" )
{
    FiltersPanelTestStateGuard stateGuard;
    const NoHiddenFilterGroups noHidden;
    setupTestFilters();
    auto& collection = PredefinedFiltersCollection::getSynced();
    struct NoPluginGroupsAfter {
        ~NoPluginGroupsAfter()
        {
            PredefinedFiltersCollection::getSynced().setPluginFilterGroups( {} );
        }
    } noPluginGroupsAfter;

    auto shipped = PredefinedFilterSet::createNewSet( "Crashes" );
    shipped.setFilters( { { "Fatal", "FATAL", true } } );
    collection.setPluginFilterGroups( { { shipped, QStringLiteral( "Android" ) } } );
    auto team = PredefinedFilterSet::createNewSet( "Shared" );
    team.setFilters( { { "Common", "COMMON", true } } );
    const auto ownSets = collection.filterSets();

    FiltersPanel panel;
    panel.setTeamGroups( { team } );
    auto* tree = findTree( &panel );
    const auto pluginShown = pluginGroupShownName( "Crashes", "Android" );

    WHEN( "the Team group and the plugin's group are hidden" )
    {
        triggerMenuAction( panel, findGroup( tree, "Shared" ), HideFromSidebar );
        triggerMenuAction( panel, findGroup( findTree( &panel ), pluginShown ), HideFromSidebar );
        tree = findTree( &panel );

        THEN( "both are under Hidden, as they are shown elsewhere, and only the setting "
              "changed: no group of the collection, the plugin or the Team" )
        {
            REQUIRE( shownSectionTitles( tree ).last() == "Hidden (2)" );
            auto* hiddenSection = tree->topLevelItem( tree->topLevelItemCount() - 1 );
            REQUIRE( groupNamesOf( hiddenSection ) == QStringList{ "Shared", pluginShown } );
            REQUIRE( hiddenSection->child( 0 )->toolTip( 0 ).contains( "Team Folder" ) );

            auto ids = HiddenFilterGroups::getSynced().ids();
            ids.sort();
            auto expected = QStringList{ team.id(), shipped.id() };
            expected.sort();
            REQUIRE( ids == expected );
            REQUIRE( collection.filterSets().size() == ownSets.size() );
            REQUIRE( collection.pluginFilterGroups().size() == 1 );
            REQUIRE( collection.pluginFilterGroups().first().group.name() == "Crashes" );
        }
    }
}

SCENARIO( "A hidden Filter Group that is gone is dropped from the setting silently",
          "[filterspanel][hidden]" )
{
    FiltersPanelTestStateGuard stateGuard;
    const NoHiddenFilterGroups noHidden;
    setupTestFilters();
    const auto stale = QStringLiteral( "{no-such-group}" );
    {
        auto& hidden = HiddenFilterGroups::getSynced();
        hidden.setIds( { stale, groupId( "GroupB" ) } );
        hidden.save();
    }

    FiltersPanel panel;
    auto* tree = findTree( &panel );

    THEN( "the Hidden section counts only the group there is" )
    {
        REQUIRE( shownSectionTitles( tree ).last() == "Hidden (1)" );
        REQUIRE( groupNamesOf( tree->topLevelItem( 1 ) ) == QStringList{ "GroupB" } );
    }

    WHEN( "the window says every Filter Group is known" )
    {
        panel.dropHiddenGroupsGone();

        THEN( "the stale id is dropped from the setting, the other kept" )
        {
            REQUIRE( HiddenFilterGroups::getSynced().ids() == QStringList{ groupId( "GroupB" ) } );
        }
    }

    WHEN( "the hidden group is deleted and every Filter Group is known" )
    {
        auto& collection = PredefinedFiltersCollection::getSynced();
        auto sets = collection.filterSets();
        sets.removeAt( groupIndex( sets, "GroupB" ) );
        collection.setFilterSets( sets );
        collection.save();
        panel.refreshFilters();
        panel.dropHiddenGroupsGone();

        THEN( "the setting is empty and the Hidden section gone" )
        {
            REQUIRE( HiddenFilterGroups::getSynced().ids().isEmpty() );
            REQUIRE_FALSE( shownSectionTitles( findTree( &panel ) ).last().startsWith( "Hidden" ) );
        }
    }
}

// A Filter Group read from settings without an id, as by a hand-edited
// file, is hidden and kept by its name (#1000).
SCENARIO( "A Filter Group without an id is hidden by its name and stays hidden",
          "[filterspanel][hidden]" )
{
    FiltersPanelTestStateGuard stateGuard;
    const NoHiddenFilterGroups noHidden;
    setupTestFilters();
    {
        auto& collection = PredefinedFiltersCollection::getSynced();
        auto sets = collection.filterSets();
        auto nameless = PredefinedFilterSet::createNewSet( "NoId" ).withId( QString{} );
        nameless.setFilters( { { "Fatal", "FATAL", true } } );
        sets.append( nameless );
        collection.setFilterSets( sets );
        collection.save();
    }

    FiltersPanel panel;
    auto* tree = findTree( &panel );

    WHEN( "Hide from sidebar of it is triggered" )
    {
        triggerMenuAction( panel, findGroup( tree, "NoId" ), HideFromSidebar );
        tree = findTree( &panel );

        THEN( "it is listed in the Hidden section" )
        {
            REQUIRE( shownSectionTitles( tree ).last() == "Hidden (1)" );
            REQUIRE( groupNamesOf( tree->topLevelItem( 1 ) ) == QStringList{ "NoId" } );
        }

        AND_WHEN( "the window says every Filter Group is known" )
        {
            panel.dropHiddenGroupsGone();
            panel.refreshFilters();

            THEN( "it stays hidden" )
            {
                REQUIRE( HiddenFilterGroups::getSynced().ids() == QStringList{ "NoId" } );
                REQUIRE( shownSectionTitles( findTree( &panel ) ).last() == "Hidden (1)" );
            }
        }
    }
}

SCENARIO( "The Edit dialog lists hidden Filter Groups", "[filterspanel][hidden]" )
{
    FiltersPanelTestStateGuard stateGuard;
    const NoHiddenFilterGroups noHidden;
    setupTestFilters();
    {
        auto& hidden = HiddenFilterGroups::getSynced();
        hidden.setIds( { groupId( "GroupA" ) } );
        hidden.save();
    }

    THEN( "the Edit Predefined Filters dialog lists GroupA" )
    {
        PredefinedFiltersDialog dialog;
        auto* list = dialog.groupList();
        QStringList names;
        for ( int row = 0; row < list->count( GroupList::Section::Own ); ++row ) {
            names.append( list->name( GroupList::Section::Own, row ) );
        }
        REQUIRE( names.contains( "GroupA" ) );
    }
}
