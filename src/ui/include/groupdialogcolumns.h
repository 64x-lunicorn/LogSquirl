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

#ifndef LOGSQUIRL_GROUPDIALOGCOLUMNS_H
#define LOGSQUIRL_GROUPDIALOGCOLUMNS_H

#include <QList>
#include <QString>

class QFrame;
class QLabel;
class QLineEdit;
class QSplitter;
class QWidget;

// The three columns of a group dialog (#1013), left to right: the Group List;
// the selected group's name above its Entry List, the list with its Button
// Bar; and the Entry Editor of the selected entry in a framed panel. The
// Predefined Filters, Highlighters and Value Names dialogs share them.
namespace GroupDialogColumns {

// The parts of the editor of the selected group.
struct Group {
    // The label above the name field, "Set name:".
    QLabel* nameLabel = nullptr;
    QLineEdit* nameEdit = nullptr;
    // What the Entry List lists, "Highlighters".
    QString entryListTitle;
    // The Entry List with its Button Bar attached (ButtonBar::attach).
    QWidget* entryList = nullptr;
    QWidget* entryEditor = nullptr;
};

// One of the Entry Lists of a group that has more than one kind of entry, as
// a Naming Group has Naming Rules and Name Tables (#1015).
struct EntryList {
    QString title;
    // The list with its Button Bar attached.
    QWidget* list = nullptr;
    // Its share of the middle column's height.
    int stretch = 1;
};

// Lays out groupWidget, the editor of the selected group, as the middle and
// the right column, and returns the framed panel of the Entry Editor. The
// Entry Editor takes the width the Entry List leaves.
QFrame* layOutGroup( QWidget& groupWidget, const Group& group );

// The same for a group with several Entry Lists, one above the other under
// the group's name, and one Entry Editor for the entry selected in any of
// them.
QFrame* layOutGroup( QWidget& groupWidget, QLabel* nameLabel, QLineEdit* nameEdit,
                     const QList<EntryList>& entryLists, QWidget* entryEditor );

// Puts groupList and groupWidget side by side in splitter, the Group List on
// the left; neither collapses, and the group's columns take the width the
// list leaves.
void layOutDialog( QSplitter& splitter, QWidget& groupList, QWidget& groupWidget );

// Enter in field, a line edit or spin box of an Entry Editor, ends the typing
// and nothing more (#1053): the field takes it as it always does, but it does
// not reach the dialog, whose OK it would press.
void endTypingOnEnter( QWidget& field );

} // namespace GroupDialogColumns

#endif
