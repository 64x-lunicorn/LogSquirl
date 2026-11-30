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

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <QCoreApplication>
#include <QString>
#include <QStringList>

#include "containers.h"
#include "linetypes.h"

class QMenu;
class QWidget;

// The context menu of a Presentation: the one place deciding which entries it
// offers, in which order, and when each is enabled. The Text View and the
// Table View both build theirs here, as does the Filtered View, which is drawn
// like the Text View.
//
// The menu is built from what the Presentation reports when it opens, and
// each entry calls back into the Presentation it was opened on.
//
// It is built in blocks, one per thing the user wants to do, separated from
// each other, and a new entry goes into one of them (#894, #994):
// - carry the selection on: copy it, send it to the scratchpad;
// - search: change the Search with the selection;
// - label Log Lines: Mark them, give them a Color Label;
// - make a lasting rule from the selection: a Predefined Filter, a
//   Highlighter, a Value Name;
// - how the view looks: its Highlighters, its Value Names (#997);
// - the More submenu: the entries used rarely;
// - the plugin block at the end: the entries plugins added.
// The top level keeps at most 15 entries, the plugins' not counted.
class PresentationMenu {
    // Its strings are translated under its name; lupdate finds them as
    // PresentationMenu::tr() (#911).
    Q_DECLARE_TR_FUNCTIONS( PresentationMenu )

public:
    // What the Presentation reports as its context menu opens.
    struct Report {
        // The Log Lines selected, whole or in part.
        logsquirl::vector<LineNumber> selectedLogLines;
        // Whether the selection is text within one Log Line, rather than
        // whole Log Lines.
        bool textWithinLogLine = false;
        // The selected text, as the Presentation shows it. Only looked at when
        // one Log Line or text within one is selected, so it need not be
        // reported for more.
        QString selectedText;
        // The Log Line under the cursor, if there is one.
        OptionalLineNumber logLineUnderCursor;
        // Whether any selected Log Line is not Marked.
        bool hasUnmarkedLogLines = false;
        // The words of each Color Label.
        std::vector<QStringList> colorLabels;
        // Whether a selection start has been set (see Entries).
        bool selectionStartSet = false;
        // Whether the Presentation is drawn like the Text View (the Text View
        // or the Filtered View). There Find next and Find previous have the
        // shortcuts * and /, and the Search Limits are set only while one
        // whole Log Line is selected; elsewhere they are set whenever there is
        // a Log Line under the cursor.
        bool drawnLikeTextView = false;
        // Whether the Presentation shows Value Names now: only then does Copy
        // as Shown copy anything the Copy entry does not (#647).
        bool showsValueNames = false;
        // Whether the tab's own switch, View -> Show Value Names, is on: the
        // Value Names submenu shows it checked (#997).
        bool valueNamesSwitchedOn = false;
        // The column of the Log Format whose cell is under the cursor, when
        // the cell shows a value of a field (the Table View, #798); empty
        // elsewhere, and the menu offers no Search this value in <column>.
        QString columnUnderCursor;
        // Whether the selection, or with no text selected the word under the
        // cursor, holds a value Name this value... names (#883), or one a
        // Naming Rule captures (#885).
        bool hasValueToName = false;
        // Whether the text selected within a Log Line is a number Chart this
        // value... charts (#898).
        bool selectionIsNumber = false;
        // A value a Naming Rule of an enabled Naming Group captures there
        // (#885): the menu offers Name <value> in <table>... for it, or for a
        // Named Value Rename <table> <value>..., instead of Name this value...
        struct CapturedValue {
            QString value;
            QString table;
            // Whether a row of the table names it.
            bool named = false;
            // Whether the rule is a Team group's, which is not changed here.
            bool teamGroup = false;
        };
        std::optional<CapturedValue> capturedValue;
    };

    // An entry a plugin added (#859).
    struct PluginEntry {
        // Slash-separated path of the submenus of the plugin section it goes
        // into; empty segments do not count, so an empty path is the section.
        QString menuPath;
        QString label;
        std::function<void()> choose;
    };

    // What each entry does, on the Presentation the menu was opened on.
    struct Entries {
        std::function<void()> highlightersChange;
        // The Value Names submenu (#997): the tab's switch set on or off, a
        // Naming Group's check changed and stored (the views are to be
        // told), the Value Names dialog asked for.
        std::function<void( bool )> showValueNames;
        std::function<void()> valueNamesChange;
        std::function<void()> editValueNames;
        std::function<void( size_t )> addColorLabel;
        std::function<void()> clearColorLabels;
        std::function<void()> mark;
        std::function<void()> copy;
        std::function<void()> copyWithLineNumbers;
        // Only for a Presentation that shows Value Names; left empty, the
        // menu offers no Copy as Shown (#647).
        std::function<void()> copyAsShown;
        std::function<void()> sendToScratchpad;
        std::function<void()> replaceScratchpad;
        // Find the next or previous Log Line matching the selected text.
        std::function<void()> findNext;
        std::function<void()> findPrevious;
        std::function<void()> replaceSearch;
        std::function<void()> addToSearch;
        std::function<void()> excludeFromSearch;
        // Narrow the Search to the Log Lines whose field, the column under
        // the cursor, has the value of the cell there (#798). Only for a
        // Presentation that reports columnUnderCursor; left empty, the menu
        // offers no such entry.
        std::function<void()> searchValueInColumn;
        // Set the Search Limits to start or end at a Log Line.
        std::function<void( LineNumber )> setSearchStart;
        std::function<void( LineNumber )> setSearchEnd;
        std::function<void()> clearSearchLimits;
        // Only for a Presentation that selects a range of Log Lines from a
        // start to an end; left empty, the menu offers neither entry.
        std::function<void()> setSelectionStart;
        std::function<void()> setSelectionEnd;
        std::function<void()> saveSplitterPosition;
        std::function<void()> saveToFile;
        std::function<void()> saveSelectedToFile;
        // Only for a Presentation that shows Log Lines split into the fields
        // of a Log Format; left empty, the menu offers no Export as CSV.
        std::function<void()> exportAsCsv;
        // Open the dialog naming the value of the selection or under the
        // cursor (#883), or the one Report::capturedValue is about (#885).
        // Only for a Presentation drawn like the Text View; left empty, the
        // menu offers no Name this value...
        std::function<void()> nameValue;
        // Open the dialog turning the text selected within a Log Line into a
        // Highlighter (#896), offered with the rules made from the selection. Only for a
        // Presentation drawn like the Text View; left empty, the menu offers
        // no Highlight this...
        std::function<void()> highlightThis;
        // Open the dialog turning the text selected within a Log Line into a
        // Predefined Filter (#897), offered first of the rules made from the
        // selection. Only for a Presentation drawn like the Text View; left
        // empty, the menu offers no Add as Predefined Filter...
        std::function<void()> addAsPredefinedFilter;
        // Open the Chart Series dialog proposing a series of the number
        // selected within a Log Line (#898), offered first under More. Only
        // for a Presentation drawn like the Text View; left empty, the menu
        // offers no Chart this value...
        std::function<void()> chartThisValue;
        // The plugins' entries, in their order, below a separator at the end
        // of the menu, always enabled; without any, there is no separator.
        std::vector<PluginEntry> plugins;
    };

    // The context menu for what report says, owned by the caller and a child
    // of parent.
    static std::unique_ptr<QMenu> create( QWidget* parent, const Report& report,
                                          const Entries& entries );
};
