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

#include "predefinedfiltersetedit.h"

#include <QAction>
#include <QCheckBox>
#include <QEvent>
#include <QKeyEvent>
#include <QToolButton>

#include <algorithm>

#include "buttonbar.h"
#include "entrylistdelegate.h"
#include "groupdialogcolumns.h"
#include "iconloader.h"
#include "spacing.h"
#include "theme.h"

PredefinedFilterSetEdit::PredefinedFilterSetEdit( QWidget* parent )
    : QWidget( parent )
{
    setupUi( this );

    // The Button Bar under the filters, the same as under the Group List
    // (#1004).
    addFilterAction_ = new QAction( tr( "Add Filter" ), this );
    removeFilterAction_ = new QAction( tr( "Remove Filter" ), this );
    upFilterAction_ = new QAction( tr( "Move Filter Up" ), this );
    downFilterAction_ = new QAction( tr( "Move Filter Down" ), this );
    auto* bar = new ButtonBar;
    const auto buttons = bar->addEntryButtons( addFilterAction_, removeFilterAction_,
                                               upFilterAction_, downFilterAction_ );
    addFilterButton = buttons[ 0 ];
    addFilterButton->setObjectName( QStringLiteral( "addFilterButton" ) );
    removeFilterButton = buttons[ 1 ];
    removeFilterButton->setObjectName( QStringLiteral( "removeFilterButton" ) );
    upFilterButton = buttons[ 2 ];
    upFilterButton->setObjectName( QStringLiteral( "upFilterButton" ) );
    downFilterButton = buttons[ 3 ];
    downFilterButton->setObjectName( QStringLiteral( "downFilterButton" ) );

    // One row per filter, its name and below it its pattern (#1014).
    filtersDelegate_ = new EntryListDelegate( filtersListWidget );
    filtersListWidget->setItemDelegate( filtersDelegate_ );
    filtersListWidget->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );

    // The Entry Editor in the form style of ADR 0030; its pattern in the
    // Log Font, as the Entry List shows it.
    filterEditorLayout->setSpacing( Spacing::ControlSpacing );
    patternLayout->setSpacing( Spacing::ControlSpacing );
    optionsLayout->setHorizontalSpacing( Spacing::ControlSpacing );
    optionsLayout->setVerticalSpacing( Spacing::ControlSpacing );
    setLogFont( EntryListDelegate::defaultPatternFont() );

    // The Filter Group's name and its filters in the middle column, the
    // filter's editor on the right (#1014).
    nameLabel->setBuddy( nameEdit );
    GroupDialogColumns::layOutGroup( *this, { nameLabel, nameEdit, tr( "Filters" ),
                                              ButtonBar::attach( filtersListWidget, bar, this ),
                                              filterEditor } );

    connect( nameEdit, &QLineEdit::textEdited, this, &PredefinedFilterSetEdit::setName );

    connect( addFilterAction_, &QAction::triggered, this, &PredefinedFilterSetEdit::addFilter );
    connect( removeFilterAction_, &QAction::triggered, this,
             &PredefinedFilterSetEdit::removeFilter );
    connect( upFilterAction_, &QAction::triggered, this, &PredefinedFilterSetEdit::moveFilterUp );
    connect( downFilterAction_, &QAction::triggered, this,
             &PredefinedFilterSetEdit::moveFilterDown );

    connect( filtersListWidget, &QListWidget::currentRowChanged, this,
             &PredefinedFilterSetEdit::showSelectedFilter );

    // An edit in the Entry Editor is taken into the filter and its row at
    // once; checking the Regex box alone is one too.
    connect( filterNameEdit, &QLineEdit::textEdited, this,
             &PredefinedFilterSetEdit::takeEditedFilter );
    connect( filterPatternEdit, &QLineEdit::textEdited, this,
             &PredefinedFilterSetEdit::takeEditedFilter );
    connect( regexCheckBox, &QCheckBox::toggled, this, [ this ] {
        if ( !showingFilter_ ) {
            takeEditedFilter();
        }
    } );
    connect( testFilterButton, &QPushButton::clicked, this, &PredefinedFilterSetEdit::testFilter );
    // Enter in a field ends nothing but the typing, as it ended a cell's edit
    // before: what is typed is taken at once, and OK stays a click away.
    filterNameEdit->installEventFilter( this );
    filterPatternEdit->installEventFilter( this );

    loadIcons();
    Theme::whenApplied( this, [ this ] { loadIcons(); } );

    reset();
}

bool PredefinedFilterSetEdit::eventFilter( QObject* watched, QEvent* event )
{
    if ( ( watched == filterNameEdit || watched == filterPatternEdit )
         && event->type() == QEvent::KeyPress ) {
        const auto key = static_cast<QKeyEvent*>( event )->key();
        if ( key == Qt::Key_Return || key == Qt::Key_Enter ) {
            return true;
        }
    }
    return QWidget::eventFilter( watched, event );
}

void PredefinedFilterSetEdit::loadIcons()
{
    loadListEditIcons( addFilterAction_, removeFilterAction_, upFilterAction_, downFilterAction_ );
}

void PredefinedFilterSetEdit::reset()
{
    addFilterAction_->setEnabled( false );

    nameEdit->clear();
    nameEdit->setEnabled( false );
    filtersListWidget->clear();
    showSelectedFilter();
}

void PredefinedFilterSetEdit::setRegexLabAccess( RegexLabAccess access )
{
    regexLabAccess_ = std::move( access );
}

void PredefinedFilterSetEdit::setLogFont( const QFont& font )
{
    filtersDelegate_->setPatternFont( font );
    filterPatternEdit->setFont( filtersDelegate_->patternFont() );
}

void PredefinedFilterSetEdit::setReadOnly( bool readOnly )
{
    readOnly_ = readOnly;
}

PredefinedFilterSet PredefinedFilterSetEdit::filterSet() const
{
    return filterSet_;
}

void PredefinedFilterSetEdit::setFilterSet( PredefinedFilterSet set )
{
    filterSet_ = std::move( set );
    populateList();

    nameEdit->setEnabled( true );
    nameEdit->setReadOnly( readOnly_ );
    nameEdit->setText( filterSet_.name() );

    // Disable renaming the Default set.
    if ( filterSet_.id() == defaultFilterSetId() ) {
        nameEdit->setEnabled( false );
    }

    addFilterAction_->setEnabled( !readOnly_ );

    // No filter is selected until one is chosen, as before the Entry Editor.
    showSelectedFilter();
}

void PredefinedFilterSetEdit::setName( const QString& name )
{
    filterSet_.name_ = name;
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::populateList()
{
    const QSignalBlocker blocker( filtersListWidget );
    filtersListWidget->clear();
    for ( int row = 0; row < filterSet_.filters_.size(); ++row ) {
        filtersListWidget->addItem( new QListWidgetItem );
        updateRow( row );
    }
}

void PredefinedFilterSetEdit::updateRow( int row )
{
    auto* item = filtersListWidget->item( row );
    if ( item == nullptr || row >= filterSet_.filters_.size() ) {
        return;
    }
    const auto& filter = filterSet_.filters_.at( row );
    item->setText( filter.name );
    item->setData( EntryListDelegate::PatternRole, filter.pattern );
    item->setToolTip( filter.pattern );
}

void PredefinedFilterSetEdit::showSelectedFilter()
{
    const auto row = filtersListWidget->currentRow();
    const auto shown = row >= 0 && row < filterSet_.filters_.size();

    showingFilter_ = true;
    if ( shown ) {
        const auto& filter = filterSet_.filters_.at( row );
        filterNameEdit->setText( filter.name );
        filterPatternEdit->setText( filter.pattern );
        regexCheckBox->setChecked( filter.useRegex );
    }
    else {
        filterNameEdit->clear();
        filterPatternEdit->clear();
        regexCheckBox->setChecked( false );
    }
    showingFilter_ = false;

    // A filter of a group that cannot be changed is shown, never edited; it
    // is still tested, without Apply.
    filterEditor->setEnabled( shown );
    filterNameEdit->setReadOnly( readOnly_ );
    filterPatternEdit->setReadOnly( readOnly_ );
    regexCheckBox->setEnabled( !readOnly_ );
    testFilterButton->setEnabled( shown );

    updateButtons();
}

void PredefinedFilterSetEdit::updateButtons()
{
    const int row = filtersListWidget->currentRow();
    const int rowCount = filtersListWidget->count();
    const auto selected = row >= 0 && row < rowCount;
    removeFilterAction_->setEnabled( !readOnly_ && selected );
    upFilterAction_->setEnabled( !readOnly_ && selected && row > 0 );
    downFilterAction_->setEnabled( !readOnly_ && selected && row < rowCount - 1 );
}

void PredefinedFilterSetEdit::takeEditedFilter()
{
    const auto row = filtersListWidget->currentRow();
    if ( readOnly_ || row < 0 || row >= filterSet_.filters_.size() ) {
        return;
    }
    auto& filter = filterSet_.filters_[ row ];
    filter.name = filterNameEdit->text();
    filter.pattern = filterPatternEdit->text();
    filter.useRegex = regexCheckBox->isChecked();
    updateRow( row );
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::addFilter()
{
    filterSet_.filters_.append( { QString{}, QString{}, false } );
    const auto row = static_cast<int>( filterSet_.filters_.size() ) - 1;
    {
        const QSignalBlocker blocker( filtersListWidget );
        filtersListWidget->addItem( new QListWidgetItem );
    }
    updateRow( row );
    filtersListWidget->setCurrentRow( row );
    filtersListWidget->scrollToItem( filtersListWidget->item( row ) );

    // The new filter is named first, as its name cell was edited before.
    filterNameEdit->setFocus();
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::removeFilter()
{
    const int row = filtersListWidget->currentRow();
    if ( row < 0 || row >= filterSet_.filters_.size() ) {
        return;
    }

    filterSet_.filters_.removeAt( row );
    populateList();
    // The filter at the same place is selected next, or the one before it at
    // the end.
    filtersListWidget->setCurrentRow(
        std::min( row, static_cast<int>( filterSet_.filters_.size() ) - 1 ) );
    showSelectedFilter();
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::moveFilterUp()
{
    const int row = filtersListWidget->currentRow();
    if ( row <= 0 || row >= filterSet_.filters_.size() ) {
        return;
    }

    filterSet_.filters_.move( row, row - 1 );
    populateList();
    filtersListWidget->setCurrentRow( row - 1 );
    showSelectedFilter();
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::moveFilterDown()
{
    const int row = filtersListWidget->currentRow();
    if ( row < 0 || row >= filterSet_.filters_.size() - 1 ) {
        return;
    }

    filterSet_.filters_.move( row, row + 1 );
    populateList();
    filtersListWidget->setCurrentRow( row + 1 );
    showSelectedFilter();
    Q_EMIT changed();
}

// Opens the Regex Lab over the editor, which waits for its answer, with the
// current filter's pattern read exactly as the Search Line of the tab in
// front reads it once the filter is used there (SearchLine::useFilters()):
// with the Search's engine and its Match case, as one pattern, no logical
// combination. A Search Line in regular expression mode reads a filter as
// the filter says; one that is not reads every filter as plain text. A filter
// keeps only whether it is a regular expression, and that only matters to a
// Search Line in regular expression mode; the rest is shown fixed.
void PredefinedFilterSetEdit::testFilter()
{
    using Option = RegexLabWindow::Option;

    const auto row = filtersListWidget->currentRow();
    if ( row < 0 || row >= filterSet_.filters_.size() ) {
        return;
    }
    const auto& filter = filterSet_.filters_.at( row );
    const auto isRegexp = filter.useRegex;
    const auto searchUsesRegexp = regexLabAccess_.searchUsesRegexp;

    const auto tested = RegularExpressionPattern( filter.pattern, regexLabAccess_.searchMatchesCase,
                                                  false, false, !( searchUsesRegexp && isRegexp ) );
    showRegexLab(
        RegexLabOpening{ .engine = regexLabAccess_.searchEngine,
                         .parent = this,
                         .modal = true,
                         .offerApply = !readOnly_,
                         .sampleSource = regexLabAccess_.sampleSource },
        [ searchUsesRegexp, &tested ]( RegexLabWindow& lab ) {
            if ( searchUsesRegexp ) {
                lab.setOptionsKept( Option::UseRegexp, Option::MatchCase );
            }
            else {
                lab.setOptionsKept( {}, Option::MatchCase | Option::UseRegexp );
            }
            lab.setPattern( tested );
        },
        this,
        [ this, row, searchUsesRegexp ]( const RegularExpressionPattern& pattern ) {
            applyTestedFilter( row, pattern, searchUsesRegexp );
        } );
}

// Writes what the Lab applied into the filter as if it was entered in the
// Entry Editor, so that whatever takes in an edit takes it in.
void PredefinedFilterSetEdit::applyTestedFilter( int row, const RegularExpressionPattern& pattern,
                                                 bool isRegexpKept )
{
    if ( row < 0 || row >= filterSet_.filters_.size() ) {
        return;
    }
    auto& filter = filterSet_.filters_[ row ];
    filter.pattern = pattern.pattern;
    if ( isRegexpKept ) {
        filter.useRegex = !pattern.isPlainText;
    }
    updateRow( row );
    if ( row == filtersListWidget->currentRow() ) {
        showSelectedFilter();
    }
    Q_EMIT changed();
}
