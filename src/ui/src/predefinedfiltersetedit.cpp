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
#include <QHBoxLayout>
#include <QToolButton>

#include "buttonbar.h"
#include "iconloader.h"
#include "log.h"
#include "theme.h"

namespace {

// Centered checkbox widget reused from predefinedfiltersdialog.cpp pattern.
class CenteredCheckbox : public QWidget {
public:
    explicit CenteredCheckbox( QWidget* parent = nullptr )
        : QWidget( parent )
    {
        auto* layout = new QHBoxLayout;
        layout->setAlignment( Qt::AlignCenter );
        checkbox_ = new QCheckBox;
        layout->addWidget( checkbox_ );
        this->setLayout( layout );

        useWindowColorAsBase();
        Theme::whenApplied( this, [ this ] { useWindowColorAsBase(); } );
    }

    bool isChecked() const
    {
        return checkbox_->isChecked();
    }
    void setChecked( bool checked )
    {
        checkbox_->setChecked( checked );
    }
    QCheckBox* checkBox() const
    {
        return checkbox_;
    }

private:
    // The check box shows its cell's window color as its base. A role set
    // explicitly no longer follows the application palette, so it is set
    // again after every Theme switch.
    void useWindowColorAsBase()
    {
        QPalette checkBoxPalette;
        checkBoxPalette.setColor( QPalette::Base, palette().color( QPalette::Window ) );
        checkbox_->setPalette( checkBoxPalette );
    }

    QCheckBox* checkbox_;
};

} // namespace

PredefinedFilterSetEdit::PredefinedFilterSetEdit( QWidget* parent )
    : QWidget( parent )
{
    setupUi( this );
    editTriggers_ = filtersTableWidget->editTriggers();

    // The Button Bar under the filters, the same as under the Group List
    // (#1004).
    addFilterAction_ = new QAction( tr( "New Filter" ), this );
    removeFilterAction_ = new QAction( tr( "Delete Filter" ), this );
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
    const auto tableIndex = verticalLayout_2->indexOf( filtersTableWidget );
    verticalLayout_2->removeWidget( filtersTableWidget );
    verticalLayout_2->insertWidget( tableIndex, ButtonBar::attach( filtersTableWidget, bar, this ),
                                    1 );

    connect( nameEdit, &QLineEdit::textEdited, this, &PredefinedFilterSetEdit::setName );

    connect( addFilterAction_, &QAction::triggered, this, &PredefinedFilterSetEdit::addFilter );
    connect( removeFilterAction_, &QAction::triggered, this,
             &PredefinedFilterSetEdit::removeFilter );
    connect( upFilterAction_, &QAction::triggered, this, &PredefinedFilterSetEdit::moveFilterUp );
    connect( downFilterAction_, &QAction::triggered, this,
             &PredefinedFilterSetEdit::moveFilterDown );

    connect( filtersTableWidget, &QTableWidget::currentCellChanged, this,
             &PredefinedFilterSetEdit::onCurrentCellChanged );
    connect( filtersTableWidget, &QTableWidget::cellChanged, this,
             &PredefinedFilterSetEdit::onCellChanged );
    connect( testFilterButton, &QPushButton::clicked, this, &PredefinedFilterSetEdit::testFilter );

    loadIcons();
    Theme::whenApplied( this, [ this ] { loadIcons(); } );

    reset();
}

void PredefinedFilterSetEdit::loadIcons()
{
    loadListEditIcons( addFilterAction_, removeFilterAction_, upFilterAction_, downFilterAction_ );
}

void PredefinedFilterSetEdit::reset()
{
    addFilterAction_->setEnabled( false );
    removeFilterAction_->setEnabled( false );
    upFilterAction_->setEnabled( false );
    downFilterAction_->setEnabled( false );

    testFilterButton->setEnabled( false );

    nameEdit->clear();
    nameEdit->setEnabled( false );
    filtersTableWidget->clearContents();
    filtersTableWidget->setRowCount( 0 );
}

void PredefinedFilterSetEdit::setRegexLabAccess( RegexLabAccess access )
{
    regexLabAccess_ = std::move( access );
}

void PredefinedFilterSetEdit::setReadOnly( bool readOnly )
{
    readOnly_ = readOnly;
    filtersTableWidget->setEditTriggers( readOnly_ ? QAbstractItemView::NoEditTriggers
                                                   : editTriggers_ );
}

PredefinedFilterSet PredefinedFilterSetEdit::filterSet() const
{
    return filterSet_;
}

void PredefinedFilterSetEdit::setFilterSet( PredefinedFilterSet set )
{
    filterSet_ = std::move( set );
    populateTable();

    nameEdit->setEnabled( true );
    nameEdit->setReadOnly( readOnly_ );
    nameEdit->setText( filterSet_.name() );

    // Disable renaming the Default set.
    if ( filterSet_.id() == defaultFilterSetId() ) {
        nameEdit->setEnabled( false );
    }

    addFilterAction_->setEnabled( !readOnly_ );
}

void PredefinedFilterSetEdit::setName( const QString& name )
{
    filterSet_.name_ = name;
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::populateTable()
{
    updatingTable_ = true;

    filtersTableWidget->clearContents();
    const auto& filters = filterSet_.filters_;
    filtersTableWidget->setRowCount( static_cast<int>( filters.size() ) );
    filtersTableWidget->setColumnCount( 3 );
    filtersTableWidget->setHorizontalHeaderLabels( QStringList() << tr( "Name" ) << tr( "Pattern" )
                                                                 << tr( "Regex" ) );

    for ( int i = 0; i < filters.size(); ++i ) {
        filtersTableWidget->setItem( i, 0, new QTableWidgetItem( filters[ i ].name ) );
        filtersTableWidget->setItem( i, 1, new QTableWidgetItem( filters[ i ].pattern ) );
        auto* regexCheckbox = new CenteredCheckbox;
        regexCheckbox->setChecked( filters[ i ].useRegex );
        regexCheckbox->setEnabled( !readOnly_ );
        filtersTableWidget->setCellWidget( i, 2, regexCheckbox );
        keepRegexChoice( regexCheckbox->checkBox() );
    }

    filtersTableWidget->horizontalHeader()->setSectionResizeMode( 0,
                                                                  QHeaderView::ResizeToContents );
    filtersTableWidget->horizontalHeader()->setSectionResizeMode( 1, QHeaderView::Stretch );
    filtersTableWidget->verticalHeader()->setSectionResizeMode( QHeaderView::ResizeToContents );
    filtersTableWidget->setWordWrap( false );

    updatingTable_ = false;

    updateButtons( filtersTableWidget->currentRow() );
}

void PredefinedFilterSetEdit::syncTableToSet()
{
    QList<PredefinedFilter> filters;
    const int rows = filtersTableWidget->rowCount();
    filters.reserve( rows );

    for ( int i = 0; i < rows; ++i ) {
        auto* nameItem = filtersTableWidget->item( i, 0 );
        auto* patternItem = filtersTableWidget->item( i, 1 );
        if ( !nameItem || !patternItem ) {
            continue;
        }
        auto* regexWidget
            = static_cast<CenteredCheckbox*>( filtersTableWidget->cellWidget( i, 2 ) );
        const bool useRegex = regexWidget ? regexWidget->isChecked() : false;

        filters.append( { nameItem->text(), patternItem->text(), useRegex } );
    }

    filterSet_.filters_ = std::move( filters );
}

// A filter's Regex box is no item of the table: checking it alone changes no
// cell, so it is kept as it is checked.
void PredefinedFilterSetEdit::keepRegexChoice( QCheckBox* regex )
{
    connect( regex, &QCheckBox::toggled, this, [ this ]() { onCellChanged( -1, 2 ); } );
}

void PredefinedFilterSetEdit::updateButtons( int currentRow )
{
    const int rowCount = filtersTableWidget->rowCount();
    removeFilterAction_->setEnabled( !readOnly_ && currentRow >= 0 );
    // A Team group that cannot be changed is still tested, without Apply.
    testFilterButton->setEnabled( currentRow >= 0 && currentRow < rowCount );
    upFilterAction_->setEnabled( !readOnly_ && currentRow > 0 );
    downFilterAction_->setEnabled( !readOnly_ && currentRow >= 0 && currentRow < rowCount - 1 );
}

void PredefinedFilterSetEdit::addFilter()
{
    const int newRow = filtersTableWidget->rowCount();
    filtersTableWidget->setRowCount( newRow + 1 );
    filtersTableWidget->setItem( newRow, 0, new QTableWidgetItem( "" ) );
    filtersTableWidget->setItem( newRow, 1, new QTableWidgetItem( "" ) );
    auto* regexCheckbox = new CenteredCheckbox;
    filtersTableWidget->setCellWidget( newRow, 2, regexCheckbox );
    keepRegexChoice( regexCheckbox->checkBox() );

    filtersTableWidget->scrollToItem( filtersTableWidget->item( newRow, 0 ) );
    filtersTableWidget->setCurrentCell( newRow, 0 );
    filtersTableWidget->editItem( filtersTableWidget->item( newRow, 0 ) );

    syncTableToSet();
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::removeFilter()
{
    const int row = filtersTableWidget->currentRow();
    if ( row < 0 ) {
        return;
    }

    filtersTableWidget->removeRow( row );
    syncTableToSet();
    updateButtons( filtersTableWidget->currentRow() );
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::moveFilterUp()
{
    const int row = filtersTableWidget->currentRow();
    if ( row <= 0 ) {
        return;
    }

    syncTableToSet();
    filterSet_.filters_.move( row, row - 1 );
    populateTable();
    filtersTableWidget->setCurrentCell( row - 1, 0 );
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::moveFilterDown()
{
    const int row = filtersTableWidget->currentRow();
    if ( row < 0 || row >= filtersTableWidget->rowCount() - 1 ) {
        return;
    }

    syncTableToSet();
    filterSet_.filters_.move( row, row + 1 );
    populateTable();
    filtersTableWidget->setCurrentCell( row + 1, 0 );
    Q_EMIT changed();
}

void PredefinedFilterSetEdit::onCurrentCellChanged( int currentRow, int /*currentColumn*/,
                                                    int /*previousRow*/, int /*previousColumn*/ )
{
    updateButtons( currentRow );
}

void PredefinedFilterSetEdit::onCellChanged( int /*row*/, int /*column*/ )
{
    if ( updatingTable_ ) {
        return;
    }

    syncTableToSet();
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

    const auto row = filtersTableWidget->currentRow();
    auto* patternItem = filtersTableWidget->item( row, 1 );
    if ( patternItem == nullptr ) {
        return;
    }
    const auto* regex = static_cast<CenteredCheckbox*>( filtersTableWidget->cellWidget( row, 2 ) );
    const auto isRegexp = regex != nullptr && regex->isChecked();
    const auto searchUsesRegexp = regexLabAccess_.searchUsesRegexp;

    const auto tested
        = RegularExpressionPattern( patternItem->text(), regexLabAccess_.searchMatchesCase, false,
                                    false, !( searchUsesRegexp && isRegexp ) );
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

// Writes what the Lab applied into the filter's cells as if it was entered
// there, so that whatever takes in an edit takes it in.
void PredefinedFilterSetEdit::applyTestedFilter( int row, const RegularExpressionPattern& pattern,
                                                 bool isRegexpKept )
{
    auto* patternItem = filtersTableWidget->item( row, 1 );
    if ( patternItem == nullptr ) {
        return;
    }
    patternItem->setText( pattern.pattern );
    if ( !isRegexpKept ) {
        return;
    }
    if ( auto* regex = static_cast<CenteredCheckbox*>( filtersTableWidget->cellWidget( row, 2 ) );
         regex != nullptr ) {
        regex->setChecked( !pattern.isPlainText );
    }
}
