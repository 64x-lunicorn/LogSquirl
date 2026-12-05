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

#include <QWidget>

#include "predefinedfilters.h"
#include "regexlabwindow.h"
#include "ui_predefinedfiltersetedit.h"

class EntryListDelegate;
class QAction;
class QToolButton;

// Widget for editing a single PredefinedFilterSet, laid out as the middle and
// the right column of a group dialog (#1014): the Filter Group's name above
// its Entry List of filters, a Button Bar under it to add, remove and move
// them, and the Entry Editor of the selected filter on the right, with its
// name, its pattern with Test... beside it, and whether it is a regular
// expression.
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

    // The Log Font, which a filter's pattern is shown in, in its row and its
    // field.
    void setLogFont( const QFont& font );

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

private:
    bool eventFilter( QObject* watched, QEvent* event ) override;
    void populateList();
    void loadIcons();
    // Shows the selected filter in the Entry Editor, or none.
    void showSelectedFilter();
    void updateButtons();
    // Writes what the Entry Editor shows into the selected filter and its row.
    void takeEditedFilter();
    void updateRow( int row );
    void testFilter();
    // Writes the Lab's pattern into the filter, and whether it is a regular
    // expression when the Lab offered that.
    void applyTestedFilter( int row, const RegularExpressionPattern& pattern, bool isRegexpKept );

    // What the bar buttons trigger.
    QAction* addFilterAction_ = nullptr;
    QAction* removeFilterAction_ = nullptr;
    QAction* upFilterAction_ = nullptr;
    QAction* downFilterAction_ = nullptr;

    EntryListDelegate* filtersDelegate_ = nullptr;
    PredefinedFilterSet filterSet_;
    // While the editor's fields are filled from a filter, which is no edit.
    bool showingFilter_{ false };
    bool readOnly_{ false };
    RegexLabAccess regexLabAccess_;
};
