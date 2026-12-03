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

// The rules every dialog and panel follows for its buttons and its layouts
// (ADR 0030, #1005): no button styles itself, at most one default button,
// push buttons of the standard height, and every margin and spacing on the
// spacing scale.

#pragma once

#include "entry_button_bar.h"
#include "spacing.h"

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLayout>
#include <QList>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QToolBar>
#include <QWidget>

#include <algorithm>

namespace buttonrules {

// A margin or spacing of a layout is on the scale, or none at all.
inline bool onScale( int value )
{
    return value == 0
           || std::find( Spacing::Scale.begin(), Spacing::Scale.end(), value )
                  != Spacing::Scale.end();
}

// Whether layout is one of a widget of Qt's own, which lays out its parts
// itself (a button box, a tool bar, a spin box ...), or of a Button Bar, whose
// fixed sizes ADR 0030 sets apart from the scale.
inline bool isOwnLayoutOfQt( const QLayout& layout )
{
    const auto* parent = layout.parentWidget();
    if ( parent == nullptr ) {
        return false;
    }
    return qobject_cast<const QDialogButtonBox*>( parent ) != nullptr
           || qobject_cast<const QToolBar*>( parent ) != nullptr
           || qobject_cast<const QAbstractSpinBox*>( parent ) != nullptr
           || qobject_cast<const QComboBox*>( parent ) != nullptr
           || qobject_cast<const QAbstractButton*>( parent ) != nullptr
           || qobject_cast<const QTabBar*>( parent ) != nullptr
           || qobject_cast<const QStackedWidget*>( parent ) != nullptr
           || qobject_cast<const QStatusBar*>( parent ) != nullptr
           || qobject_cast<const QMainWindow*>( parent ) != nullptr
           || parent->property( "buttonBar" ).toBool();
}

// The layouts of widget and of its children, but those Qt lays out itself.
inline QList<QLayout*> layoutsOf( const QWidget& widget )
{
    QList<QLayout*> layouts;
    if ( widget.layout() != nullptr ) {
        layouts.append( widget.layout() );
    }
    for ( auto* layout : widget.findChildren<QLayout*>() ) {
        if ( !layouts.contains( layout ) ) {
            layouts.append( layout );
        }
    }
    layouts.removeIf( []( const QLayout* layout ) { return isOwnLayoutOfQt( *layout ); } );
    return layouts;
}

// No button in widget sets a style sheet of its own: the Theme styles it.
inline void checkNoButtonStyleSheets( const QWidget& widget )
{
    for ( const auto* button : widget.findChildren<QAbstractButton*>() ) {
        INFO( "button " << button->objectName().toStdString() << " \""
                        << button->text().toStdString() << "\"" );
        CHECK( button->styleSheet().isEmpty() );
    }
}

// At most one push button of widget is the default one.
inline void checkAtMostOneDefaultButton( const QWidget& widget )
{
    const auto buttons = widget.findChildren<QPushButton*>();
    const auto defaults
        = std::count_if( buttons.begin(), buttons.end(), []( const QPushButton* button ) {
              return button->isDefault() || button->property( "primaryAction" ).toBool();
          } );
    CHECK( defaults <= 1 );
}

// Every margin and spacing of widget's layouts is on the spacing scale, also
// those a layout would take from the style for want of its own.
inline void checkLayoutsOnScale( const QWidget& widget )
{
    for ( const auto* layout : layoutsOf( widget ) ) {
        INFO( "layout " << layout->metaObject()->className() << " of "
                        << ( layout->parentWidget() != nullptr
                                 ? layout->parentWidget()->metaObject()->className()
                                 : "no widget" )
                        << " " << layout->objectName().toStdString() );
        const auto margins = layout->contentsMargins();
        for ( const int margin :
              { margins.left(), margins.top(), margins.right(), margins.bottom() } ) {
            CHECK( onScale( margin ) );
        }
        if ( const auto* form = qobject_cast<const QFormLayout*>( layout ) ) {
            CHECK( onScale( form->horizontalSpacing() ) );
            CHECK( onScale( form->verticalSpacing() ) );
        }
        else if ( const auto* grid = qobject_cast<const QGridLayout*>( layout ) ) {
            CHECK( onScale( grid->horizontalSpacing() ) );
            CHECK( onScale( grid->verticalSpacing() ) );
        }
        else {
            CHECK( onScale( layout->spacing() ) );
        }
    }
}

// The layout of dialog has the dialog margins on all four sides.
inline void checkDialogMargins( const QWidget& dialog )
{
    REQUIRE( dialog.layout() != nullptr );
    const auto margins = dialog.layout()->contentsMargins();
    CHECK( margins
           == QMargins( Spacing::DialogMargin, Spacing::DialogMargin, Spacing::DialogMargin,
                        Spacing::DialogMargin ) );
}

// Every shown push button of widget is of the standard height.
inline void checkStandardPushButtons( const QWidget& widget )
{
    for ( const auto* button : widget.findChildren<QPushButton*>() ) {
        if ( !button->isVisibleTo( &widget ) ) {
            continue;
        }
        INFO( "push button " << button->objectName().toStdString() << " \""
                             << button->text().toStdString() << "\"" );
        entrybuttonbar::checkStandardPushButton( *button );
    }
}

// All the rules above but the dialog margins, which only a dialog has.
inline void checkButtonRules( const QWidget& widget )
{
    checkNoButtonStyleSheets( widget );
    checkAtMostOneDefaultButton( widget );
    checkLayoutsOnScale( widget );
    checkStandardPushButtons( widget );
}

} // namespace buttonrules
