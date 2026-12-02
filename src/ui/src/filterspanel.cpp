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

#include "filterspanel.h"

#include "containers.h"
#include "grouplist.h"
#include "hiddenfiltergroups.h"

// The key of a filter's check: "groupId/filterName".
static QString checkKey( const QString& groupId, const QString& filterName )
{
    return groupId + QStringLiteral( "/" ) + filterName;
}

// What the HiddenFilterGroups setting and the tab know a Filter Group by: its
// id, or its name when it has none, as one read from a hand-edited settings
// file may (#1000).
static QString groupKey( const PredefinedFilterSet& set )
{
    return set.id().isEmpty() ? set.name() : set.id();
}

FiltersPanel::FiltersPanel( QWidget* parent )
    : SidebarTab( tr( "Search filters..." ), parent )
{
    // A check the user changed: the Search's filters follow.
    // The search of the tab only shows other filters and keeps the checks:
    // the Search is not told again, which re-set its pattern on every key
    // (#928).
    connect( this, &SidebarTab::checksChanged, this, &FiltersPanel::emitCurrentSelection );
    connect( this, &SidebarTab::editRequested, this, &FiltersPanel::editFiltersRequested );
    connect( this, &SidebarTab::hideGroupRequested, this, &FiltersPanel::hideGroup );
    connect( this, &SidebarTab::showGroupRequested, this, &FiltersPanel::showGroup );

    refreshFilters();
}

void FiltersPanel::refreshFilters()
{
    // The checked filters the Search of the tab in front was built with.
    const auto checkedBefore = checkedFilters();

    auto& collection = PredefinedFiltersCollection::getSynced();
    allFilterSets_ = collection.filterSets();
    pluginFilterGroups_ = collection.pluginFilterGroups();
    for ( const auto& group : logsquirl::as_const( pluginFilterGroups_ ) ) {
        allFilterSets_.append( group.group );
    }
    allFilterSets_.append( teamFilterSets_ );
    rebuildFilterIndex();
    // Another window may have hidden or shown a group since (#1000).
    HiddenFilterGroups::getSynced();
    setSections( shownSections() );

    // The Search of the tab in front hears of its checked filters only when
    // one of them has changed or gone, never with none checked (#897). A
    // check whose Plugin group or Team group came only now was in the
    // restored Search already (#985). The other tabs hear nothing (#984).
    const auto checkedAfter = checkedFilters();
    for ( auto it = checkedBefore.cbegin(); it != checkedBefore.cend(); ++it ) {
        const auto after = checkedAfter.constFind( it.key() );
        if ( after == checkedAfter.cend() || !after->searchesAs( *it ) ) {
            emitCurrentSelection();
            return;
        }
    }
}

QHash<QString, PredefinedFilter> FiltersPanel::checkedFilters() const
{
    QHash<QString, PredefinedFilter> checked;
    for ( const auto& key : checkedFilterKeys_ ) {
        const auto it = filterIndex_.constFind( key );
        if ( it != filterIndex_.cend() ) {
            checked.insert( key, *it );
        }
    }
    return checked;
}

void FiltersPanel::showChecks( const QStringList& keys, const Expansion& expansion )
{
    checkedFilterKeys_ = QSet<QString>( keys.cbegin(), keys.cend() );
    // Before the sections: the groups new to the tab's Expansion follow the
    // rule with the tab's checks, not with those of the tab shown before.
    setExpansion( expansion );
    setSections( shownSections() );
    // What Restore previous selection brought back was of the tab shown before.
    forgetPreviousSelection();
    uncheckedKeptKeys_.clear();
}

QStringList FiltersPanel::keptChecks() const
{
    QStringList keys( checkedFilterKeys_.cbegin(), checkedFilterKeys_.cend() );
    keys.sort();
    return keys;
}

void FiltersPanel::uncheckAllKept()
{
    uncheckedKeptKeys_.clear();
    for ( auto it = checkedFilterKeys_.begin(); it != checkedFilterKeys_.end(); ) {
        if ( filterIndex_.contains( *it ) ) {
            ++it;
        }
        else {
            uncheckedKeptKeys_.insert( *it );
            it = checkedFilterKeys_.erase( it );
        }
    }
}

void FiltersPanel::restoreKept()
{
    checkedFilterKeys_.unite( uncheckedKeptKeys_ );
    uncheckedKeptKeys_.clear();
}

void FiltersPanel::setTeamGroups( const QList<PredefinedFilterSet>& groups )
{
    teamFilterSets_ = groups;
    refreshFilters();
}

QList<SidebarTab::Section> FiltersPanel::shownSections() const
{
    using logsquirl::groupexchange::GroupKind;
    using Kind = SidebarTab::Group::Kind;

    // allFilterSets_ holds the user's own groups, the plugins' and the Team
    // groups, in that order; the sections are those of the dialog: My, Team,
    // Plugin (#998).
    const auto ownCount
        = allFilterSets_.size() - pluginFilterGroups_.size() - teamFilterSets_.size();
    const auto titled = []( GroupList::Section section ) {
        return SidebarTab::Section{ .title
                                    = GroupList::sectionTitle( GroupKind::Filter, section ) };
    };

    // A hidden group goes to the Hidden section at the bottom, in the order
    // of its usual place, and keeps its checks: they are in the tree, for
    // Uncheck All and the search to find (#1000).
    const auto& hiddenGroups = HiddenFilterGroups::get();
    SidebarTab::Section hidden;
    hidden.id = QStringLiteral( "hidden" );
    hidden.hidden = true;
    const auto place
        = [ &hiddenGroups, &hidden ]( SidebarTab::Section& section, SidebarTab::Group group ) {
              auto& in = hiddenGroups.isHidden( group.id ) ? hidden : section;
              in.groups.append( std::move( group ) );
          };

    auto own = titled( GroupList::Section::Own );
    for ( qsizetype index = 0; index < ownCount; ++index ) {
        place( own, shownGroup( allFilterSets_[ index ] ) );
    }

    auto team = titled( GroupList::Section::Team );
    for ( const auto& set : teamFilterSets_ ) {
        auto group = shownGroup( set );
        group.kind = Kind::Team;
        place( team, std::move( group ) );
    }

    auto plugin = titled( GroupList::Section::Plugin );
    for ( const auto& pluginGroup : pluginFilterGroups_ ) {
        auto group = shownGroup( pluginGroup.group );
        group.kind = Kind::Plugin;
        group.pluginName = pluginGroup.pluginName;
        place( plugin, std::move( group ) );
    }

    hidden.title = tr( "Hidden (%1)" ).arg( hidden.groups.size() );
    return { std::move( own ), std::move( team ), std::move( plugin ), std::move( hidden ) };
}

SidebarTab::Group FiltersPanel::shownGroup( const PredefinedFilterSet& set ) const
{
    SidebarTab::Group group;
    group.name = set.name();
    group.id = groupKey( set );
    // A Filter Group without filters is no check of its own: no key.
    for ( const auto& filter : set.filters() ) {
        const auto key = checkKey( set.id(), filter.name );
        group.entries.append( { .key = key,
                                .name = filter.name,
                                .pattern = filter.pattern,
                                .checked = checkedFilterKeys_.contains( key ) } );
    }
    return group;
}

void FiltersPanel::hideGroup( const QString& groupId )
{
    HiddenFilterGroups::hide( groupId );
    // The checks stay those of the tab in front: the Search is not told.
    setSections( shownSections() );
}

void FiltersPanel::showGroup( const QString& groupId )
{
    HiddenFilterGroups::show( groupId );
    setSections( shownSections() );
}

void FiltersPanel::dropHiddenGroupsGone()
{
    QSet<QString> ids;
    for ( const auto& set : logsquirl::as_const( allFilterSets_ ) ) {
        ids.insert( groupKey( set ) );
    }
    HiddenFilterGroups::keepOnly( ids );
}

void FiltersPanel::rebuildFilterIndex()
{
    filterIndex_.clear();
    filterIndex_.reserve( 64 );
    for ( const auto& set : allFilterSets_ ) {
        for ( const auto& filter : set.filters() ) {
            filterIndex_.insert( checkKey( set.id(), filter.name ), filter );
        }
    }
}

void FiltersPanel::emitCurrentSelection()
{
    QList<PredefinedFilter> selected;
    QSet<QString> checkedKeys;

    // The checks of filters the panel has not are kept: their Plugin group or
    // Team group may come later (#985).
    for ( const auto& key : logsquirl::as_const( checkedFilterKeys_ ) ) {
        if ( !filterIndex_.contains( key ) ) {
            checkedKeys.insert( key );
        }
    }
    for ( const auto& key : SidebarTab::checkedKeys() ) {
        checkedKeys.insert( key );

        // O(1) lookup via pre-built index.
        const auto it = filterIndex_.constFind( key );
        if ( it != filterIndex_.constEnd() ) {
            selected.append( it.value() );
        }
    }

    checkedFilterKeys_ = std::move( checkedKeys );

    Q_EMIT filtersChanged( selected );
}
