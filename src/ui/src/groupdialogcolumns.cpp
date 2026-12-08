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

#include "groupdialogcolumns.h"

#include "spacing.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QSplitter>
#include <QVBoxLayout>

namespace {

// Hands Enter to the field it watches and lets it go no further.
class EnterEndsTyping : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter( QObject* watched, QEvent* event ) override
    {
        if ( event->type() == QEvent::KeyPress ) {
            const auto key = static_cast<QKeyEvent*>( event )->key();
            if ( key == Qt::Key_Return || key == Qt::Key_Enter ) {
                // The field does with Enter what it always does (a line edit
                // says its editing is finished, a spin box takes the typed
                // value), but ignores it then, and the dialog would press
                // its default button; accepted, the key stops here.
                watched->event( event );
                event->accept();
                return true;
            }
        }
        return QObject::eventFilter( watched, event );
    }
};

} // namespace

namespace GroupDialogColumns {

void endTypingOnEnter( QWidget& field )
{
    field.installEventFilter( new EnterEndsTyping( &field ) );
}

QFrame* layOutGroup( QWidget& groupWidget, const Group& group )
{
    return layOutGroup( groupWidget, group.nameLabel, group.nameEdit,
                        { EntryList{ group.entryListTitle, group.entryList, 1 } },
                        group.entryEditor );
}

QFrame* layOutGroup( QWidget& groupWidget, QLabel* nameLabel, QLineEdit* nameEdit,
                     const QList<EntryList>& entryLists, QWidget* entryEditor )
{
    delete groupWidget.layout();
    auto* columns = new QHBoxLayout( &groupWidget );
    columns->setContentsMargins( 0, 0, 0, 0 );
    columns->setSpacing( Spacing::GroupSpacing );

    // The middle column: the name, its label above it, then each Entry List
    // under its title.
    auto* middle = new QVBoxLayout;
    middle->setSpacing( Spacing::GroupSpacing );
    auto* name = new QVBoxLayout;
    name->setSpacing( Spacing::XSmall );
    name->addWidget( nameLabel );
    name->addWidget( nameEdit );
    middle->addLayout( name );

    for ( const auto& entryList : entryLists ) {
        auto* entries = new QVBoxLayout;
        entries->setSpacing( Spacing::XSmall );
        auto* title = new QLabel( entryList.title, &groupWidget );
        title->setObjectName( QStringLiteral( "entryListTitle" ) );
        title->setBuddy( entryList.list );
        entries->addWidget( title );
        entries->addWidget( entryList.list, 1 );
        middle->addLayout( entries, entryList.stretch );
    }
    columns->addLayout( middle, 1 );

    // The right column: the Entry Editor in its panel, the Theme's frame
    // around it (QFrame#entryEditorPanel).
    auto* panel = new QFrame( &groupWidget );
    panel->setObjectName( QStringLiteral( "entryEditorPanel" ) );
    auto* panelLayout = new QVBoxLayout( panel );
    Spacing::applyMargins( panelLayout, Spacing::Large );
    panelLayout->setSpacing( Spacing::GroupSpacing );
    panelLayout->addWidget( entryEditor );
    columns->addWidget( panel, 2 );

    return panel;
}

void layOutDialog( QSplitter& splitter, QWidget& groupList, QWidget& groupWidget )
{
    splitter.setOrientation( Qt::Horizontal );
    splitter.setChildrenCollapsible( false );
    splitter.insertWidget( 0, &groupList );
    splitter.insertWidget( 1, &groupWidget );
    splitter.setStretchFactor( 0, 0 );
    splitter.setStretchFactor( 1, 1 );
}

} // namespace GroupDialogColumns
