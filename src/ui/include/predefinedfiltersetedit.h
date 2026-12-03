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

#include <QAbstractItemView>
#include <QWidget>

#include "predefinedfilters.h"
#include "regexlabwindow.h"
#include "ui_predefinedfiltersetedit.h"

class QAction;
class QCheckBox;
class QToolButton;

// Widget for editing a single PredefinedFilterSet (group name + filter table).
// Mirrors HighlighterSetEdit but uses a table for filter editing. A Button Bar
// under the table adds, removes and moves filters; Test... below it tests the
// selected filter's pattern.
class PredefinedFilterSetEdit : public QWidget, public Ui::PredefinedFilterSetEdit {
    Q_OBJECT

public:
    explicit PredefinedFilterSetEdit( QWidget* parent = nullptr );

    // Return the currently edited filter set.
    PredefinedFilterSet filterSet() const;

    // Populate the editor with the given set.
    void setFilterSet( PredefinedFilterSet set );

    // Clear all fields and disable editing controls.
    void reset();

    // Shows the set without letting it be changed: a Team group. Applies to
    // the set shown next.
    void setReadOnly( bool readOnly );

    // What Test... opens the Regex Lab with: the Search's engine, how the
    // Search Line reads a pattern, and the tab's sample (#660).
    void setRegexLabAccess( RegexLabAccess access );

    // The bar buttons under the filters (#1004): Add, Remove, Move Up and
    // Move Down, each following its action.
    QToolButton* addFilterButton = nullptr;
    QToolButton* removeFilterButton = nullptr;
    QToolButton* upFilterButton = nullptr;
    QToolButton* downFilterButton = nullptr;

Q_SIGNALS:
    // Emitted whenever the set name or any filter changes.
    void changed();

private Q_SLOTS:
    void setName( const QString& name );

    void addFilter();
    void removeFilter();

    void moveFilterUp();
    void moveFilterDown();

    void onCurrentCellChanged( int currentRow, int currentColumn, int previousRow,
                               int previousColumn );
    void onCellChanged( int row, int column );

private:
    void populateTable();
    void loadIcons();
    void syncTableToSet();
    void updateButtons( int currentRow );
    void keepRegexChoice( QCheckBox* regex );
    void testFilter();
    // Writes the Lab's pattern into the filter, and whether it is a regular
    // expression when the Lab offered that.
    void applyTestedFilter( int row, const RegularExpressionPattern& pattern, bool isRegexpKept );

    // What the bar buttons trigger.
    QAction* addFilterAction_ = nullptr;
    QAction* removeFilterAction_ = nullptr;
    QAction* upFilterAction_ = nullptr;
    QAction* downFilterAction_ = nullptr;

    PredefinedFilterSet filterSet_;
    bool updatingTable_{ false };
    bool readOnly_{ false };
    QAbstractItemView::EditTriggers editTriggers_;
    RegexLabAccess regexLabAccess_;
};
