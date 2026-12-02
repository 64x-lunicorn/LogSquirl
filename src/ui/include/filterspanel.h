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

#pragma once

#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include "plugingroup.h"
#include "predefinedfilters.h"
#include "sidebartab.h"

// The sidebar's Filters tab: all Predefined Filters grouped into expandable
// tree items, built on the SidebarTab (#923). The Filter Groups are under the
// sections of the Edit Predefined Filters dialog: My, Team and Plugin Filter
// Groups, in that order (#998). Users can check/uncheck
// individual filters or entire groups (tri-state). The checks are those of
// the tab in front, which the window hands over with showChecks() as a tab
// comes to the front (#984). Selected filters are emitted via signal.
// A double-click on a filter or group, or "Show only this" of its context
// menu, checks only it; "Restore previous selection" brings back the checks
// from before that or Uncheck All, which unchecks every filter of the tab
// in front (#889, #1001). A Filter Group is expanded when one of its filters is
// checked; what the user expands is kept per tab beside its checks, which the
// window hands over with them (#999).
// A Filter Group can be hidden from the tab and shown again from its context
// menu: hidden groups are listed in a section "Hidden (n)" at the bottom,
// which is there only while one is hidden. They keep their checks and are
// found by the search; which groups are hidden is the HiddenFilterGroups
// setting of this user (#1000).
class FiltersPanel : public SidebarTab {
    Q_OBJECT

public:
    explicit FiltersPanel( QWidget* parent = nullptr );

    ~FiltersPanel() override = default;
    FiltersPanel( const FiltersPanel& ) = delete;
    FiltersPanel& operator=( const FiltersPanel& ) = delete;

    // Reload filter sets from PredefinedFiltersCollection and re-populate the tree.
    // The Filter Groups the enabled plugins ship, as the collection holds
    // them, are listed in their own section, each with its Source, and are
    // usable like the user's own (#865). The Search of the tab in front is
    // told only when one of its checked filters has changed or gone (#985).
    void refreshFilters();

    // The Team groups to list in their own section, between the user's own
    // groups and the plugins' groups, alphabetically as the Team Folder hands
    // them over. Usable like the user's own: checked and searched the same
    // way.
    void setTeamGroups( const QList<PredefinedFilterSet>& groups );

    // Shows these checks, the keys checkedKeys() gave in the tab now in
    // front, and tells its Search nothing: the Search already is what they
    // built. Keys of filters that are gone check nothing (#984). Shows the
    // groups expanded as expansion() gave them in that tab; those it does not
    // know follow the rule (#999).
    void showChecks( const QStringList& keys, const Expansion& expansion = {} );

    // The checks of the tab in front: those checkedKeys() gives, and those of
    // filters the panel has not, whose Plugin group or Team group may come
    // later (#985). Those of a filter gone in a refresh are among them too.
    QStringList keptChecks() const;

    // Drops from the HiddenFilterGroups setting the ids of the groups the
    // panel has not (#1000). Called by the window once every Filter Group
    // is there: the plugins' groups and the Team groups come after the panel
    // is built.
    void dropHiddenGroupsGone();

Q_SIGNALS:
    // Emitted when the set of checked (active) filters changes.
    void filtersChanged( const QList<PredefinedFilter>& selectedFilters );

    // Emitted when the user clicks the "Edit Filters" button.
    void editFiltersRequested();

protected:
    // Uncheck All unchecks the checks of filters the panel has not too, and
    // Restore previous selection brings them back (#1001).
    void uncheckAllKept() override;
    void restoreKept() override;

private:
    // The groups of allFilterSets_ in the sections the SidebarTab shows, with
    // the checks of the tab in front.
    QList<SidebarTab::Section> shownSections() const;
    SidebarTab::Group shownGroup( const PredefinedFilterSet& set ) const;
    // Hides the group from the tab or shows it again, keeping every check
    // and telling no Search (#1000).
    void hideGroup( const QString& groupId );
    void showGroup( const QString& groupId );
    void rebuildFilterIndex();
    // The checks of the tab in front whose filters the panel has, by key.
    QHash<QString, PredefinedFilter> checkedFilters() const;
    void emitCurrentSelection();

    QList<PredefinedFilterSet> allFilterSets_;
    QList<PredefinedFilterSet> teamFilterSets_;
    // The plugins' groups, between the user's own and the Team groups in
    // allFilterSets_: the Predefined Filters Collection holds them (#865).
    QList<PluginGroup<PredefinedFilterSet>> pluginFilterGroups_;
    // See keptChecks(): they are checked once their filter comes (#985).
    QSet<QString> checkedFilterKeys_;
    // The checks of filters the panel has not that Uncheck All unchecked,
    // for Restore previous selection.
    QSet<QString> uncheckedKeptKeys_;

    // Fast lookup: checkKey(groupId, filterName) → PredefinedFilter.
    QHash<QString, PredefinedFilter> filterIndex_;
};
