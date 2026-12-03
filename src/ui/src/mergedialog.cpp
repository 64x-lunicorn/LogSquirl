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

#include "mergedialog.h"

#include "buttonbar.h"
#include "iconloader.h"
#include "plaintext.h"
#include "spacing.h"

#include <QAbstractItemModel>
#include <QAction>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
constexpr int PathRole = Qt::UserRole;
} // namespace

MergeDialog::MergeDialog( const std::vector<MergeCandidate>& candidates, QWidget* parent )
    : QDialog( parent )
{
    setWindowTitle( tr( "Merge Log Files" ) );

    auto* explanation = new QLabel(
        tr( "Check the Log Files to merge and put them in the order they are written in." ), this );
    explanation->setWordWrap( true );

    list_ = new QListWidget( this );
    list_->setSelectionMode( QAbstractItemView::SingleSelection );
    list_->setDragDropMode( QAbstractItemView::InternalMove );
    list_->setDefaultDropAction( Qt::MoveAction );
    for ( const auto& candidate : candidates ) {
        auto* item = new QListWidgetItem( candidate.name, list_ );
        item->setToolTip( logsquirl::plaintext::toolTip( candidate.toolTip ) );
        item->setData( PathRole, candidate.path );
        item->setFlags( Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable
                        | Qt::ItemIsDragEnabled );
        item->setCheckState( Qt::Checked );
    }

    // Move Up and Move Down are bar buttons in the Button Bar under the list
    // (ADR 0030); the Return key merges, whatever has the focus.
    moveUpAction_ = new QAction( tr( "Move Up" ), this );
    moveDownAction_ = new QAction( tr( "Move Down" ), this );
    IconLoader iconLoader;
    moveUpAction_->setIcon( iconLoader.load( QStringLiteral( "icons8-up-16" ) ) );
    moveDownAction_->setIcon( iconLoader.load( QStringLiteral( "icons8-down-arrow-16" ) ) );
    auto* bar = new ButtonBar;
    bar->addButton( moveUpAction_ )->setObjectName( QStringLiteral( "moveUpButton" ) );
    bar->addButton( moveDownAction_ )->setObjectName( QStringLiteral( "moveDownButton" ) );
    bar->addStretch();

    dropDuplicates_ = new QCheckBox( tr( "Drop duplicate lines" ), this );
    dropDuplicates_->setToolTip( tr( "Leaves out a line identical to one already written, from "
                                     "any of the files." ) );

    auto* buttons = new QDialogButtonBox( this );
    mergeButton_ = buttons->addButton( tr( "Merge" ), QDialogButtonBox::AcceptRole );
    buttons->addButton( QDialogButtonBox::Cancel );
    mergeButton_->setDefault( true );

    auto* layout = new QVBoxLayout( this );
    layout->setContentsMargins( Spacing::DialogMargin, Spacing::DialogMargin, Spacing::DialogMargin,
                                Spacing::DialogMargin );
    layout->setSpacing( Spacing::GroupSpacing );
    layout->addWidget( explanation );
    layout->addWidget( ButtonBar::attach( list_, bar, this ) );
    layout->addWidget( dropDuplicates_ );
    layout->addWidget( buttons );

    connect( buttons, &QDialogButtonBox::accepted, this, &QDialog::accept );
    connect( buttons, &QDialogButtonBox::rejected, this, &QDialog::reject );
    connect( moveUpAction_, &QAction::triggered, this, [ this ] { moveCurrentRow( -1 ); } );
    connect( moveDownAction_, &QAction::triggered, this, [ this ] { moveCurrentRow( 1 ); } );
    connect( list_, &QListWidget::currentRowChanged, this, &MergeDialog::updateButtons );
    connect( list_, &QListWidget::itemChanged, this, &MergeDialog::updateButtons );
    // A drag moves the rows in the model.
    connect( list_->model(), &QAbstractItemModel::rowsMoved, this, &MergeDialog::updateButtons );

    if ( list_->count() > 0 ) {
        list_->setCurrentRow( 0 );
    }
    list_->setFocus();
    updateButtons();
}

QStringList MergeDialog::checkedPaths() const
{
    QStringList paths;
    for ( int row = 0; row < list_->count(); ++row ) {
        const auto* item = list_->item( row );
        if ( item->checkState() == Qt::Checked ) {
            paths.append( item->data( PathRole ).toString() );
        }
    }
    return paths;
}

bool MergeDialog::dropsDuplicates() const
{
    return dropDuplicates_->isChecked();
}

void MergeDialog::moveCurrentRow( int by )
{
    const auto row = list_->currentRow();
    const auto target = row + by;
    if ( row < 0 || target < 0 || target >= list_->count() ) {
        return;
    }
    auto* item = list_->takeItem( row );
    list_->insertItem( target, item );
    list_->setCurrentRow( target );
    updateButtons();
}

void MergeDialog::updateButtons()
{
    const auto row = list_->currentRow();
    moveUpAction_->setEnabled( row > 0 );
    moveDownAction_->setEnabled( row >= 0 && row < list_->count() - 1 );
    mergeButton_->setEnabled( checkedPaths().size() >= 2 );
}
