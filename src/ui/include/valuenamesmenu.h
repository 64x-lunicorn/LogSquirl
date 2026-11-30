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

#include <QMenu>

class QAction;

// The "Value Names" submenu of the context menu of the Log Lines and of the
// Tools menu (#997), as the Highlighters submenu is for the Highlighter Sets:
//
//   Show Value Names
//   ----
//   one check per Naming Group of the user's own
//   ----
//   one check per Team group
//   ----
//   Edit Value Names...
//
// "Show Value Names" is the tab's own switch, an action the caller owns and
// keeps checked as the tab is: in the Tools menu, View -> Show Value Names
// itself; in the context menu, one made for it from what the view reports.
//
// The checks are those of ValueNamesCollection: global for every tab, kept
// across restarts. A check changed here is written to the collection and
// stored at once; valueNamesChanged() then asks for the views to be told
// (Changed::ValueNames). The menu shows the groups the collection holds as it
// opens, so a group added, imported or shared by the team shows without a
// restart.
class ValueNamesMenu : public QMenu {
    Q_OBJECT

public:
    ValueNamesMenu( const QString& title, QAction* showValueNames, QWidget* parent = nullptr );

    // Shows the groups and checks the collection holds now. Done as the menu
    // is about to show.
    void populate();

Q_SIGNALS:
    // A check was changed here and stored: the views are to be told.
    void valueNamesChanged();
    // Edit Value Names... was chosen: the Value Names dialog is to open.
    void editRequested();

private:
    // Checks or unchecks the group the key names, and stores the checks.
    void setGroupChecked( const QString& checkKey, bool checked );

    QAction* showValueNames_;
};
