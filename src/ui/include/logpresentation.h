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

#include "linetypes.h"

class LogFilteredData;
class QPoint;
class QString;

// A Presentation, as whoever coordinates a Log File's panes asks it things
// and shows Log Lines in it: the Text View or the Table View. See ADR 0003.
// What every view of the Log File shows alike, a Presentation is told as
// every view is, by the View Set, through LogFileView.
//
// This is half of what a Presentation is. The other half is the set of
// signals the Text View emits (newSelection, markLines, addToSearch,
// excludeFromSearch, replaceSearch, changeSearchLimits, clearSearchLimits,
// addColorLabel, clearColorLabels, sendSelectionToScratchpad,
// replaceScratchpadWithSelection, ...): every Presentation emits the same
// ones, with the same arguments and meaning, and the coordinator connects
// each Presentation to the same slots. Nothing but convention keeps the two
// halves in step, so a signal added to one Presentation is added to all.
// What only the Text View does (turning following on, zooming with the
// wheel, the exit-view shortcut) signals outside the set, and only the Text
// View declares it; leaving following, both do (#543).
//
// Everything a Presentation hands out, or is handed, is a Log Line, never a
// position in its own widget.
class LogPresentation {
public:
    // The selected text, as the Presentation shows it.
    virtual QString selectedText() const = 0;

    // The Log Line shown at pos, in the coordinates of the Presentation's
    // viewport; nothing where no Log Line is shown.
    virtual OptionalLineNumber logLineAt( const QPoint& pos ) const = 0;

    // Whether showLogLine would select the Log Line, which the Log File has:
    // not when the Presentation has no place for it, as the Table View has
    // no Row for a Log Line that is no Match under Matches Only (#1061).
    // Asks only; nothing changes.
    virtual bool canShowLogLine( LineNumber line ) const = 0;

    // Select the Log Line and bring it into view.
    virtual void showLogLine( LineNumber line ) = 0;
    // Select nSymbols characters from startCol of the Log Line, and bring it
    // into view. A Presentation that cannot select characters there selects
    // the whole Log Line.
    virtual void showLogLinePortion( LineNumber line, LinesCount nLines, LineColumn startCol,
                                     LineLength nSymbols ) = 0;

    // The current Search, whose Marks and Matches the Presentation shows,
    // and repaints with. Not owned: another is handed over before it goes.
    virtual void setCurrentSearch( const LogFilteredData* search ) = 0;

    // Save the selected Log Lines to filename, behind a progress dialog.
    // Nothing is saved without a selection.
    virtual void saveSelectedTo( const QString& filename ) = 0;

protected:
    // A Presentation is a widget, owned and destroyed as one; never through
    // this interface.
    ~LogPresentation() = default;
};
