/*
 * Copyright (C) 2009, 2010 Nicolas Bonnefon and other contributors
 *
 * This file is part of glogg.
 *
 * glogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * glogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with glogg.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Copyright (C) 2019 Anton Filimonov and other contributors
 *
 * This file is part of logsquirl.
 *
 * logsquirl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * logsquirl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with logsquirl.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <QAction>
#include <QColorDialog>
#include <QTimer>
#include <QToolButton>

#include <utility>

#include "highlighterpresets.h"
#include "highlighterset.h"
#include "highlightersetedit.h"

#include "buttonbar.h"
#include "containers.h"
#include "groupdialogcolumns.h"
#include "iconloader.h"
#include "log.h"
#include "theme.h"

namespace {
static constexpr QLatin1String DEFAULT_PATTERN = QLatin1String( "New Highlighter", 15 );
static constexpr bool DEFAULT_IGNORE_CASE = false;
static constexpr bool DEFAULT_ONLY_MATCH = false;

// A new Highlighter takes the soft preset after the one the previous
// Highlighter took, so a few new ones in a row are told apart at once.
const HighlighterColorPreset& presetForNewHighlighter( qsizetype existingHighlighters )
{
    return highlighterColorPresets()[ static_cast<size_t>( existingHighlighters
                                                           % SoftHighlighterColorPresetCount ) ];
}
} // namespace

// Construct the box, including a copy of the global highlighterSet
// to handle ok/cancel/apply
HighlighterSetEdit::HighlighterSetEdit( QWidget* parent )
    : QWidget( parent )
{
    setupUi( this );

    const auto& defaultPreset = presetForNewHighlighter( 0 );
    highlighterEdit_
        = new HighlighterEdit( Highlighter{ "", DEFAULT_IGNORE_CASE, DEFAULT_ONLY_MATCH,
                                            defaultPreset.foreColor, defaultPreset.backColor },
                               this );
    highlighterEdit_->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Expanding );

    // The Button Bar under the Highlighters, the same as under the Group List
    // (#1004).
    addHighlighterAction_ = new QAction( tr( "Add Highlighter" ), this );
    removeHighlighterAction_ = new QAction( tr( "Remove Highlighter" ), this );
    upHighlighterAction_ = new QAction( tr( "Move Highlighter Up" ), this );
    downHighlighterAction_ = new QAction( tr( "Move Highlighter Down" ), this );
    auto* bar = new ButtonBar;
    const auto buttons = bar->addEntryButtons( addHighlighterAction_, removeHighlighterAction_,
                                               upHighlighterAction_, downHighlighterAction_ );
    addHighlighterButton = buttons[ 0 ];
    addHighlighterButton->setObjectName( QStringLiteral( "addHighlighterButton" ) );
    removeHighlighterButton = buttons[ 1 ];
    removeHighlighterButton->setObjectName( QStringLiteral( "removeHighlighterButton" ) );
    upHighlighterButton = buttons[ 2 ];
    upHighlighterButton->setObjectName( QStringLiteral( "upHighlighterButton" ) );
    downHighlighterButton = buttons[ 3 ];
    downHighlighterButton->setObjectName( QStringLiteral( "downHighlighterButton" ) );

    // The set's name and its Highlighters in the middle column, the
    // Highlighter editor as the Entry Editor on the right (#1013).
    nameLabel->setBuddy( nameEdit );
    GroupDialogColumns::layOutGroup( *this, { nameLabel, nameEdit, tr( "Highlighters" ),
                                              ButtonBar::attach( highlighterListWidget, bar, this ),
                                              highlighterEdit_ } );

    connect( nameEdit, &QLineEdit::textEdited, this, &HighlighterSetEdit::setName );
    // The name is taken as it is typed; Enter ends the typing and does not
    // press the dialog's OK (#1053).
    GroupDialogColumns::endTypingOnEnter( *nameEdit );

    connect( addHighlighterAction_, &QAction::triggered, this,
             &HighlighterSetEdit::addHighlighter );
    connect( removeHighlighterAction_, &QAction::triggered, this,
             &HighlighterSetEdit::removeHighlighter );

    connect( upHighlighterAction_, &QAction::triggered, this,
             &HighlighterSetEdit::moveHighlighterUp );
    connect( downHighlighterAction_, &QAction::triggered, this,
             &HighlighterSetEdit::moveHighlighterDown );

    // No highlighter selected by default
    selectedRow_ = -1;

    connect( highlighterListWidget, &QListWidget::itemSelectionChanged, this,
             &HighlighterSetEdit::updatePropertyFields );

    connect( highlighterEdit_, &HighlighterEdit::changed, this,
             &HighlighterSetEdit::updateHighlighterProperties );

    loadIcons();
    Theme::whenApplied( this, [ this ] { loadIcons(); } );

    reset();
}

void HighlighterSetEdit::loadIcons()
{
    loadListEditIcons( addHighlighterAction_, removeHighlighterAction_, upHighlighterAction_,
                       downHighlighterAction_ );
}

void HighlighterSetEdit::reset()
{
    addHighlighterAction_->setEnabled( false );
    removeHighlighterAction_->setEnabled( false );
    upHighlighterAction_->setEnabled( false );
    downHighlighterAction_->setEnabled( false );

    nameEdit->clear();
    nameEdit->setEnabled( false );
    highlighterListWidget->clear();

    highlighterEdit_->reset();
}

void HighlighterSetEdit::setRegexLabAccess( RegexLabAccess access )
{
    highlighterEdit_->setRegexLabAccess( std::move( access ) );
}

HighlighterSet HighlighterSetEdit::highlighters() const
{
    return highlighterSet_;
}

void HighlighterSetEdit::setHighlighters( HighlighterSet set )
{
    highlighterSet_ = std::move( set );
    populateHighlighterList();

    if ( !highlighterSet_.highlighterList_.empty() ) {
        setCurrentRow( 0 );
    }

    nameEdit->setEnabled( true );
    nameEdit->setText( highlighterSet_.name() );
    addHighlighterAction_->setEnabled( true );
}

void HighlighterSetEdit::setName( const QString& name )
{
    highlighterSet_.name_ = name;
    Q_EMIT changed();
}

void HighlighterSetEdit::addHighlighter()
{
    LOG_DEBUG << "addHighlighter()";

    const auto& preset = presetForNewHighlighter( highlighterSet_.highlighterList_.size() );
    highlighterSet_.highlighterList_.append( Highlighter( DEFAULT_PATTERN, DEFAULT_IGNORE_CASE,
                                                          DEFAULT_ONLY_MATCH, preset.foreColor,
                                                          preset.backColor ) );

    // Add and select the newly created highlighter
    highlighterListWidget->addItem( DEFAULT_PATTERN );

    setCurrentRow( highlighterListWidget->count() - 1 );

    Q_EMIT changed();
}

void HighlighterSetEdit::removeHighlighter()
{
    int index = highlighterListWidget->currentRow();
    LOG_DEBUG << "removeHighlighter() index " << index;

    if ( index >= 0 ) {
        setCurrentRow( -1 );
        highlighterSet_.highlighterList_.removeAt( index );

        QTimer::singleShot( 0, this, [ this, index ] {
            delete highlighterListWidget->takeItem( index );

            int count = highlighterListWidget->count();
            if ( index < count ) {
                // Select the new item at the same index
                setCurrentRow( index );
            }
            else {
                // or the previous index if it is at the end
                setCurrentRow( count - 1 );
            }
        } );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::moveHighlighterUp()
{
    int index = highlighterListWidget->currentRow();
    LOG_DEBUG << "moveHighlighterUp() index " << index;

    if ( index > 0 ) {
        highlighterSet_.highlighterList_.move( index, index - 1 );

        QTimer::singleShot( 0, this, [ this, index ] {
            QListWidgetItem* item = highlighterListWidget->takeItem( index );
            highlighterListWidget->insertItem( index - 1, item );

            setCurrentRow( index - 1 );
        } );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::moveHighlighterDown()
{
    int index = highlighterListWidget->currentRow();
    LOG_DEBUG << "moveHighlighterDown() index " << index;

    if ( ( index >= 0 ) && ( index < ( highlighterListWidget->count() - 1 ) ) ) {
        highlighterSet_.highlighterList_.move( index, index + 1 );

        QTimer::singleShot( 0, this, [ this, index ] {
            QListWidgetItem* item = highlighterListWidget->takeItem( index );
            highlighterListWidget->insertItem( index + 1, item );

            setCurrentRow( index + 1 );
        } );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::setCurrentRow( int row )
{
    // ugly hack for mac
    QTimer::singleShot( 0, this, [ this, row ]() { highlighterListWidget->setCurrentRow( row ); } );
}

void HighlighterSetEdit::updatePropertyFields()
{
    if ( highlighterListWidget->selectedItems().count() >= 1 )
        selectedRow_ = highlighterListWidget->row( highlighterListWidget->selectedItems().at( 0 ) );
    else
        selectedRow_ = -1;

    LOG_DEBUG << "updatePropertyFields(), row = " << selectedRow_;

    if ( selectedRow_ >= 0 ) {
        const Highlighter& currentHighlighter = highlighterSet_.highlighterList_.at( selectedRow_ );
        highlighterEdit_->setHighlighter( currentHighlighter );

        // Enable the buttons if needed
        removeHighlighterAction_->setEnabled( true );
        upHighlighterAction_->setEnabled( selectedRow_ > 0 );
        downHighlighterAction_->setEnabled( selectedRow_ < ( highlighterListWidget->count() - 1 ) );
    }
    else {
        highlighterEdit_->reset();

        removeHighlighterAction_->setEnabled( false );
        upHighlighterAction_->setEnabled( false );
        downHighlighterAction_->setEnabled( false );
    }
}

void HighlighterSetEdit::updateHighlighterProperties()
{
    LOG_DEBUG << "updateHighlighterProperties()";

    // If a row is selected
    if ( selectedRow_ >= 0 ) {
        Highlighter& currentHighlighter = highlighterSet_.highlighterList_[ selectedRow_ ];

        currentHighlighter = highlighterEdit_->highlighter();

        // Update the entry in the highlighterList widget
        highlighterListWidget->currentItem()->setText( currentHighlighter.pattern() );
        highlighterListWidget->currentItem()->setForeground(
            QBrush( currentHighlighter.foreColor() ) );
        highlighterListWidget->currentItem()->setBackground(
            QBrush( currentHighlighter.backColor() ) );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::populateHighlighterList()
{
    highlighterListWidget->clear();
    for ( const Highlighter& highlighter :
          logsquirl::as_const( highlighterSet_.highlighterList_ ) ) {
        auto* new_item = new QListWidgetItem( highlighter.pattern() );
        // new_item->setFlags( Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsEnabled );
        new_item->setForeground( QBrush( highlighter.foreColor() ) );
        new_item->setBackground( QBrush( highlighter.backColor() ) );
        highlighterListWidget->addItem( new_item );
    }
}
