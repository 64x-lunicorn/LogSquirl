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

// One builder lays out the three columns of a group dialog (#1013): the Group
// List, the group's name above its Entry List, and the Entry Editor in a
// framed panel.

#include <catch2/catch_test_macros.hpp>

#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSplitter>
#include <QVBoxLayout>

#include "groupdialogcolumns.h"
#include "shown_widget.h"
#include "theme.h"

namespace {

QRect geometryIn( const QWidget& top, const QWidget& widget )
{
    return QRect( widget.mapTo( &top, QPoint( 0, 0 ) ), widget.size() );
}

} // namespace

SCENARIO( "A group dialog shows Group List, Entry List and Entry Editor side by side",
          "[ui][groupDialogColumns]" )
{
    Theme::apply( Theme::DarkKey );

    GIVEN( "a dialog laid out by the builder" )
    {
        QDialog dialog;
        auto* dialogLayout = new QVBoxLayout( &dialog );
        auto* splitter = new QSplitter( &dialog );
        dialogLayout->addWidget( splitter );

        auto* groupList = new QListWidget;
        groupList->addItems( { "Errors and warnings", "Network" } );
        auto* groupWidget = new QWidget;
        auto* nameLabel = new QLabel( "Set name:" );
        auto* nameEdit = new QLineEdit( "Errors and warnings" );
        auto* entryList = new QListWidget;
        entryList->addItems( { "ERROR", "WARN" } );
        auto* entryEditor = new QLineEdit( "the selected entry" );

        auto* panel = GroupDialogColumns::layOutGroup(
            *groupWidget, { nameLabel, nameEdit, "Highlighters", entryList, entryEditor } );
        GroupDialogColumns::layOutDialog( *splitter, *groupList, *groupWidget );
        dialog.resize( 1000, 600 );
        showUntilExposed( dialog );

        const auto groupListRect = geometryIn( dialog, *groupList );
        const auto nameRect = geometryIn( dialog, *nameEdit );
        const auto listRect = geometryIn( dialog, *entryList );
        const auto editorRect = geometryIn( dialog, *entryEditor );

        THEN( "the Group List is on the left, the Entry List in the middle and the Entry "
              "Editor on the right" )
        {
            CHECK( splitter->indexOf( groupList ) == 0 );
            CHECK( splitter->indexOf( groupWidget ) == 1 );
            CHECK( groupListRect.right() < listRect.left() );
            CHECK( listRect.right() < editorRect.left() );
        }

        THEN( "the group's name is above its Entry List, its label above the field" )
        {
            CHECK( geometryIn( dialog, *nameLabel ).bottom() < nameRect.top() );
            CHECK( nameRect.bottom() < listRect.top() );
            CHECK( nameRect.left() == listRect.left() );
            const auto* title = groupWidget->findChild<QLabel*>( "entryListTitle" );
            REQUIRE( title != nullptr );
            CHECK( title->text() == QStringLiteral( "Highlighters" ) );
            CHECK( nameRect.bottom() < geometryIn( dialog, *title ).top() );
            CHECK( geometryIn( dialog, *title ).bottom() < listRect.top() );
        }

        THEN( "the Entry Editor sits in a framed panel that takes the width left over" )
        {
            REQUIRE( panel != nullptr );
            CHECK( panel->objectName() == QStringLiteral( "entryEditorPanel" ) );
            CHECK( panel->isAncestorOf( entryEditor ) );
            CHECK( geometryIn( dialog, *panel ).width() > listRect.width() );
            CHECK( geometryIn( dialog, *panel ).height() >= listRect.height() );
        }
    }

    Theme::apply( Theme::defaultTheme() );
}
