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

#ifndef LOGSQUIRL_BUTTONBAR_H
#define LOGSQUIRL_BUTTONBAR_H

#include <array>

#include <QFrame>
#include <QSize>

class QAction;
class QHBoxLayout;
class QIcon;
class QMenu;
class QString;
class QToolButton;

// A Button Bar: the bar attached to the bottom of a list that holds the
// list's icon actions (new, delete, up, down, more) as bar buttons, in groups
// parted by thin separators (ADR 0030). The stylesheet template draws it from
// its buttonBar property: the list's border continues around it, it is filled
// with Panel and rounded only at the bottom, and its buttons have no frame.
// Every list gets the same one by building it here.
class ButtonBar : public QFrame {
public:
    // The size of a bar button.
    static constexpr QSize ButtonSize{ 28, 24 };

    explicit ButtonBar( QWidget* parent = nullptr );

    // A bar button, not yet in any layout: icon only, no frame, of the bar
    // button size, with text as its tooltip and accessible name. A bar uses
    // it for its own buttons; a bar button outside a Button Bar (Float and
    // Close beside the sidebar's tabs) takes it too and sets the barButton
    // property, so the stylesheet styles it as one inside a bar.
    static QToolButton* makeBarButton( const QIcon& icon, const QString& text, QWidget* parent );

    // Adds a bar button for an action: its icon only, with the action's text
    // as its tooltip and accessible name.
    QToolButton* addButton( const QIcon& icon, const QString& text );

    // Adds a bar button that triggers action: its icon only, enabled and
    // shown as the action is, with the action's text as its tooltip and
    // accessible name, also when the text changes. The same action can be in
    // a menu too, such as the list's context menu.
    QToolButton* addButton( QAction* action );

    // Adds the bar buttons of a list of a group's entries (the filters of a
    // Filter Group, the Highlighters of a Highlighter Set, the Naming Rules of
    // a Naming Group) for their actions: Add, separator, Remove, separator,
    // Move Up, Move Down, the same as under the Group List (#1004).
    std::array<QToolButton*, 4> addEntryButtons( QAction* add, QAction* remove, QAction* up,
                                                 QAction* down );

    // Adds the More button at the end of a bar: a bar button that opens menu,
    // with no arrow of its own, for the list's actions that have no bar
    // button.
    QToolButton* addMenuButton( const QIcon& icon, const QString& text, QMenu* menu );

    // The width of the arrow beside a bar button with variants.
    static constexpr int SplitArrowWidth = 14;

    // Gives a bar button the arrow beside its icon that opens menu, the
    // variants of its action (New / New Team ...), or takes it away for a
    // null menu. The button grows or shrinks by the arrow.
    static void setSplitMenu( QToolButton* button, QMenu* menu );

    // Adds a thin line between the buttons before it and those after it.
    void addSeparator();

    // Moves the buttons added after it to the right end of the bar.
    void addStretch();

    // A widget showing list with bar attached below it, no gap between the
    // two. It takes both as its children.
    static QWidget* attach( QWidget* list, ButtonBar* bar, QWidget* parent = nullptr );

private:
    QHBoxLayout* layout_ = nullptr;
};

#endif
