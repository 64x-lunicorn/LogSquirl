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
#include <QWidget>

class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QShowEvent;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;
class SoloSelection;

// A tab of the sidebar that shows groups of checks (#923): the Filters tab.
// It lays out and styles the search field, the tree of sections, groups and
// their checks and the buttons Uncheck All and Edit...; a tab
// built on it hands it the sections with their groups and checks
// (setSections()), reads the checks back (checkedKeys(), uncheckedKeys())
// when checksChanged() says the user changed them, and does Edit... when
// editRequested() asks.
//
// A section is a heading over groups, as in the dialog that edits them
// (#998): it has no check, is not part of its groups' tristate, and can be
// collapsed like a group.
//
// The search hides the entries whose group name, name and pattern do not
// contain it, and leaves their checks alone (#901); it hides a section whose
// groups it all hides. Uncheck All unchecks every check, those the search
// hides and those of collapsed groups too, and is enabled only while one is
// checked (#1001). A double-click on an entry or a group, or "Show only this"
// of its context menu, checks only it; "Restore previous selection" brings
// back the checks from before that or Uncheck All, once (#889). On a section
// both do nothing.
//
// A group is expanded when one of its entries is checked, and collapsed when
// none is; a section starts expanded (#999). What the user expands or
// collapses then stays so: the Expansion keeps it, which a tab built on this
// one keeps per Log File tab (expansion(), setExpansion()). Checking an entry
// of a collapsed group expands it; unchecking collapses nothing. While the
// search has text, every group and section it shows is expanded; clearing it
// brings back the Expansion from before.
//
// A group's context menu offers "Hide from sidebar", and that of a group in
// the hidden section "Show in sidebar" instead: the tab built on this one is
// asked (hideGroupRequested(), showGroupRequested()) and decides which
// groups it hands over in the hidden section (#1000). The hidden section
// starts collapsed, unless one of its groups has a checked entry; a group
// with a checked entry that comes into it while collapsed, or a check of one
// of its groups, expands it, so no check is out of sight. Another section
// expands for nothing but the user (#999).
class SidebarTab : public QWidget {
    Q_OBJECT

public:
    // One check of a sidebar tab: a Predefined Filter or a Naming Rule.
    struct Entry {
        // What the tab knows the check by: unique within the tab, never empty.
        QString key{};
        // Shown as "name  —  pattern", or as the pattern alone when the name is
        // empty or the pattern itself. The pattern is the tool tip.
        QString name{};
        QString pattern{};
        bool checked = false;
    };

    // A group of checks of a sidebar tab: a Filter Group or a Naming Group.
    struct Group {
        // Where the group comes from; a Plugin or Team group says so in its name
        // and tool tip.
        enum class Kind { Own, Plugin, Team };

        QString name{};
        // The Source of a Plugin group: the plugin's name.
        QString pluginName{};
        // A group without entries is a check of its own under this key; with
        // an empty key it is no check (the Filters tab's empty Filter Group).
        QString key{};
        QList<Entry> entries{};
        Kind kind = Kind::Own;
        // The check of a group without entries; that of one with entries is
        // theirs.
        bool checked = false;
        // What the Expansion knows the group by within its section, such as
        // a Filter Group's id; the name when empty.
        QString id{};
    };

    // A heading over groups of a sidebar tab, such as "My Filter Groups".
    struct Section {
        QString title{};
        QList<Group> groups{};
        // What the Expansion knows the section by; the title when empty.
        QString id{};
        // The section of the groups hidden from the sidebar (#1000): it
        // starts collapsed unless one of its groups has a checked entry, and
        // its groups offer "Show in sidebar" instead of "Hide from sidebar".
        bool hidden = false;
    };

    // Which groups and sections are expanded, by their place in the tree
    // (#999): kept while the app runs, never written. A group or section it
    // does not know follows the rule: a group is expanded when one of its
    // entries is checked, a section always, the hidden section when one of
    // its groups is (#1000).
    using Expansion = QHash<QString, bool>;

    explicit SidebarTab( const QString& searchPlaceholder, QWidget* parent = nullptr );

    // Shows these sections and their groups, in this order, with their
    // checks, and keeps the search and the Expansion: a group or section new
    // to it follows the rule. A section without groups is not shown. A
    // check changed and not yet told with checksChanged() is overtaken by
    // them.
    void setSections( const QList<Section>& sections );

    // Shows this Expansion instead of the one shown, that of another tab, or
    // an empty one for a tab shown for the first time: the groups and
    // sections it does not know follow the rule. Not told with
    // expansionChanged().
    void setExpansion( const Expansion& expansion );
    // What is expanded and collapsed, the search aside: every group and
    // section shown since setExpansion().
    Expansion expansion() const;

    // The line shown below the tree while it has no groups; none when empty,
    // as by default.
    void setEmptyHint( const QString& hint );

    // The keys of the checked entries and groups, in tree order, shown by the
    // search or not.
    QStringList checkedKeys() const;
    // The keys of the unchecked entries and groups, in tree order.
    QStringList uncheckedKeys() const;

Q_SIGNALS:
    // The user changed checks: by a click (one signal for all the entries a
    // group's check changes), Uncheck All, Show only this or Restore previous
    // selection. Not for setSections().
    void checksChanged();

    // The search changed which entries are shown; their checks are as they
    // were.
    void searchChanged();

    // Edit... was clicked.
    void editRequested();

    // The Expansion changed: the user expanded or collapsed a group or
    // section outside a search, a check expanded a group, or a group or
    // section new to it came with setSections(). Not for setExpansion().
    void expansionChanged();

    // "Hide from sidebar" of a group outside the hidden section was chosen:
    // the group's id, or its name when it has none (#1000).
    void hideGroupRequested( const QString& groupId );

    // "Show in sidebar" of a group in the hidden section was chosen.
    void showGroupRequested( const QString& groupId );

protected:
    void showEvent( QShowEvent* event ) override;

    // Forgets what "Restore previous selection" would bring back: the checks
    // shown are of something else now (#984).
    void forgetPreviousSelection();

    // Uncheck All is about to uncheck every check of the tree: a tab built on
    // this one unchecks those it keeps outside it too, and remembers them
    // (#1001). Before checksChanged().
    virtual void uncheckAllKept() {}
    // "Restore previous selection" undoes Uncheck All: a tab built on this
    // one brings back what uncheckAllKept() unchecked. Before
    // checksChanged().
    virtual void restoreKept() {}

private Q_SLOTS:
    void onItemChanged( QTreeWidgetItem* item, int column );
    void onItemDoubleClicked( QTreeWidgetItem* item, int column );
    void onSearchTextChanged( const QString& text );
    void uncheckAll();

private:
    // The items of the groups, of every section, in tree order.
    QList<QTreeWidgetItem*> groupItems() const;
    void applySearch();
    // Whether the search box has text.
    bool isSearching() const;
    // Expands what the search shows while it has text, else what the
    // Expansion says.
    void applyExpansion();
    // Gives every group and section shown that the Expansion does not know
    // what the rule says; true when there was one.
    bool learnNewItems();
    // Expands the groups in which an entry got checked since the last call,
    // and remembers the checks for the next; true when one was expanded.
    bool expandNewlyChecked();
    QSet<QString> checkedEntryKeys() const;
    // The user expanded or collapsed the item: outside a search, the
    // Expansion keeps it.
    void rememberExpanded( QTreeWidgetItem* item, bool expanded );
    // Adds "Hide from sidebar" or "Show in sidebar" to the context menu of a
    // group.
    void addHideAction( QMenu& menu, const QTreeWidgetItem* item );
    // Uncheck All is enabled while something is checked.
    void updateUncheckAllEnabled();
    QStringList keysWithCheck( bool checked ) const;
    void tellChecksChanged();

    QLineEdit* searchBox_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    // "Show only this" and the way back.
    SoloSelection* solo_ = nullptr;
    QLabel* emptyHint_ = nullptr;
    QPushButton* uncheckAllButton_ = nullptr;
    QPushButton* editButton_ = nullptr;

    // Gathers the itemChanged() a group's check gives for every entry into
    // one checksChanged().
    QTimer* checksTimer_ = nullptr;

    // Set while the tree is changed from here: its itemChanged(),
    // itemExpanded() and itemCollapsed() are not the user's.
    bool updatingTree_ = false;

    Expansion expansion_;
    // The checked entries as last seen: one checked since is newly checked.
    QSet<QString> checkedSeen_;
};
