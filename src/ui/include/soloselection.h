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

#include <functional>
#include <memory>

#include <QHash>
#include <QObject>
#include <QPoint>
#include <QString>

class QMenu;
class QTreeWidget;
class QTreeWidgetItem;

// "Show only this" of a sidebar tab's tree of groups and their checks, the
// Filters tab's and the Value Names tab's (#889), and the way back.
//
// The tree's checks are those of its units: an item the unit key names, a
// Predefined Filter or a Naming Rule, or a group of its own when it has no
// items under it. showOnly() checks the units of an item, a unit or a whole
// group, and unchecks every other unit across all groups, shown by the
// search or not; it remembers the checks from before, which restore() then
// brings back. uncheckAll() unchecks every unit and remembers them as well
// (#1001). A double-click and the context menu's "Show only this" both
// end in showOnly().
//
// The groups may be held under headings, such as the Filters tab's sections
// (#998): a heading is no unit, and showOnly() of a heading does nothing.
//
// The checks are remembered by their unit keys, so that they outlive the
// tree being built again. A unit not there at the time of the last
// showOnly() keeps its check on restore().
//
// The tree's own signals are blocked while showOnly() and restore() change
// the checks; checksChanged() follows, for the panel to take them over.
class SoloSelection : public QObject {
    Q_OBJECT

public:
    // The key of the unit an item is, empty when the item is no unit: a group
    // with items under it.
    using UnitKey = std::function<QString( const QTreeWidgetItem* )>;
    // Whether an item is a heading over groups; none is when not given.
    using IsHeading = std::function<bool( const QTreeWidgetItem* )>;
    // Adds what else the context menu of an item offers, after the actions of
    // its own; `item` is nullptr off the items.
    using MenuExtension = std::function<void( QMenu& menu, QTreeWidgetItem* item )>;

    SoloSelection( QTreeWidget* tree, UnitKey unitKey, IsHeading isHeading = {} );

    // Checks the units of `item` and unchecks every other one; remembers the
    // checks from before, those of the last showOnly(). Does nothing for a
    // heading.
    void showOnly( QTreeWidgetItem* item );

    // Unchecks every unit, shown by the search or not and in collapsed
    // groups too (#1001); remembers the checks from before, as showOnly()
    // does.
    void uncheckAll();

    // Whether showOnly() or uncheckAll() left checks restore() can bring
    // back.
    bool canRestore() const;

    // Brings back the checks from before the last showOnly() or uncheckAll(),
    // once.
    void restore();

    // Forgets the checks from before the last showOnly() or uncheckAll():
    // the tree shows checks of something else now, such as another tab
    // (#984).
    void forget();

    // The context menu for `item`, which is nullptr off the items: "Show only
    // this" for an item, disabled for a heading, and "Restore previous
    // selection", enabled while canRestore(); then what the MenuExtension
    // adds.
    std::unique_ptr<QMenu> contextMenu( QTreeWidgetItem* item );

    // What the context menu offers after its own actions, such as the
    // Filters tab's "Hide from sidebar" (#1000).
    void setMenuExtension( MenuExtension extension );

    // The tool tip line that names the double-click.
    static QString doubleClickHint();

    // A tool tip of `text`, shown literally, followed by doubleClickHint().
    static QString toolTipWithHint( const QString& text );

Q_SIGNALS:
    // showOnly() or restore() changed the checks of the tree.
    void checksChanged();

    // restore() is about to bring back the checks from before uncheckAll(),
    // for the panel to bring back those it keeps outside the tree too
    // (#1001). Before the checks of the tree change and checksChanged().
    void uncheckAllUndone();

private:
    // Calls `visit` with every unit of the tree and its key, at any depth.
    void forEachUnit( const std::function<void( QTreeWidgetItem*, const QString& )>& visit ) const;
    bool isHeading( const QTreeWidgetItem* item ) const;
    // Checks the units `checked` says, remembering the checks from before
    // for restore(), and tells checksChanged().
    void checkOnly( const std::function<bool( const QTreeWidgetItem* )>& checked );
    void showContextMenu( const QPoint& position );

    QTreeWidget* tree_;
    UnitKey unitKey_;
    IsHeading isHeading_;
    MenuExtension menuExtension_;
    // Unit key to whether it was checked, before the last showOnly() or
    // uncheckAll().
    QHash<QString, bool> checksBefore_;
    bool canRestore_ = false;
    // Whether checksBefore_ are from before uncheckAll().
    bool restoresUncheckAll_ = false;
};
