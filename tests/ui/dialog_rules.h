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

// The rules of ADR 0030 a dialog or panel is held to (#1005): its buttons are
// of the four kinds, styled by the Theme alone, at most one of them is the
// default button, and its layouts space their contents on the spacing scale.
// checkButtonRules() walks every widget and layout of a shown dialog or panel
// and checks them all; a QDialog's own layout is held to the dialog margins,
// and checkDialogMargins() holds a window that is not a QDialog (the Regex
// Lab) to them too.

#pragma once

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QBoxLayout>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QLayout>
#include <QLineEdit>
#include <QList>
#include <QMainWindow>
#include <QMargins>
#include <QPushButton>
#include <QScrollBar>
#include <QSpacerItem>
#include <QStackedLayout>
#include <QStatusBar>
#include <QString>
#include <QStringList>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>

#include <algorithm>

#include "spacing.h"

namespace dialogrules {

// What a widget or layout is called in a failed check.
inline QString nameOf( const QObject& object )
{
    return QStringLiteral( "%1 \"%2\"" )
        .arg( object.metaObject()->className(), object.objectName() );
}

// widget is a Qt widget that builds and lays out its parts itself (a button
// box, a line edit with its clear button, a tab bar with its scroll buttons,
// a combo box with its popup, a tool bar with its extension button, a status
// bar, a button): its parts and layouts are Qt's, not the dialog's own.
inline bool isQtOwnWidget( const QWidget& widget )
{
    return qobject_cast<const QDialogButtonBox*>( &widget ) != nullptr
           || qobject_cast<const QLineEdit*>( &widget ) != nullptr
           || qobject_cast<const QTabBar*>( &widget ) != nullptr
           || qobject_cast<const QComboBox*>( &widget ) != nullptr
           || qobject_cast<const QAbstractSpinBox*>( &widget ) != nullptr
           || qobject_cast<const QAbstractItemView*>( &widget ) != nullptr
           || qobject_cast<const QScrollBar*>( &widget ) != nullptr
           || qobject_cast<const QToolBar*>( &widget ) != nullptr
           || qobject_cast<const QStatusBar*>( &widget ) != nullptr
           || qobject_cast<const QAbstractButton*>( &widget ) != nullptr;
}

// widget is a part of a Qt widget that builds itself (isQtOwnWidget()): not a
// widget of the dialog's own.
inline bool isInsideQtWidget( const QWidget& widget, const QWidget& root )
{
    for ( const auto* ancestor = widget.parentWidget(); ancestor != nullptr && ancestor != &root;
          ancestor = ancestor->parentWidget() ) {
        if ( isQtOwnWidget( *ancestor ) ) {
            return true;
        }
    }
    return false;
}

// widget is a bar button: in a Button Bar, or one outside a bar that carries
// the barButton property (Float and Close beside the sidebar's tabs, the
// series actions beside the chart panel's series list).
inline bool isInButtonBar( const QWidget& widget )
{
    if ( widget.property( "barButton" ).toBool() ) {
        return true;
    }
    for ( const auto* ancestor = widget.parentWidget(); ancestor != nullptr;
          ancestor = ancestor->parentWidget() ) {
        if ( ancestor->property( "buttonBar" ).toBool() ) {
            return true;
        }
    }
    return false;
}

inline bool onScale( int value )
{
    return value == 0
           || std::find( Spacing::Scale.begin(), Spacing::Scale.end(), value )
                  != Spacing::Scale.end();
}

// No button of root sets a style sheet of its own: the Theme styles it.
inline void checkNoButtonStyleSheet( const QWidget& root )
{
    for ( const auto* button : root.findChildren<QAbstractButton*>() ) {
        INFO( nameOf( *button ).toStdString() << " " << button->text().toStdString() );
        CHECK( button->styleSheet().isEmpty() );
    }
}

// At most one push button of root is the default button or the primary
// action, filled in the accent color.
inline void checkAtMostOneDefaultButton( const QWidget& root )
{
    QStringList defaults;
    for ( const auto* button : root.findChildren<QPushButton*>() ) {
        if ( button->isDefault() || button->property( "primaryAction" ).toBool() ) {
            defaults.append( button->text() );
        }
    }
    INFO( defaults.join( QStringLiteral( ", " ) ).toStdString() );
    CHECK( defaults.size() <= 1 );
}

// A push button of the standard height: as high as a plain push button in the
// same widget.
inline void checkStandardPushButton( const QPushButton& button )
{
    // The Theme's stylesheet may give push buttons a minimum height: that is
    // the standard one then.
    QPushButton reference( QStringLiteral( "OK" ), button.parentWidget() );
    reference.ensurePolished();
    CHECK( button.height()
           == std::max( reference.sizeHint().height(), reference.minimumHeight() ) );
    CHECK( button.minimumHeight() == reference.minimumHeight() );
    CHECK( button.maximumHeight() == reference.maximumHeight() );
}

// The layout of window has the dialog margins on all four sides. A QDialog's
// is checked by checkButtonRules(); this holds a window that is no QDialog to
// them (the Regex Lab).
inline void checkDialogMargins( const QWidget& window )
{
    REQUIRE( window.layout() != nullptr );
    CHECK( window.layout()->contentsMargins()
           == QMargins( Spacing::DialogMargin, Spacing::DialogMargin, Spacing::DialogMargin,
                        Spacing::DialogMargin ) );
}

// Every push button of root shown now is one of the standard height, and no
// button outside a Button Bar has a fixed height of its own.
inline void checkStandardButtonHeights( const QWidget& root )
{
    const auto buttons = root.findChildren<QAbstractButton*>();
    for ( auto* button : buttons ) {
        if ( isInButtonBar( *button ) || isInsideQtWidget( *button, root ) ) {
            continue;
        }
        INFO( nameOf( *button ).toStdString() << " " << button->text().toStdString() );
        const bool fixedHeight
            = button->minimumHeight() > 0 && button->minimumHeight() == button->maximumHeight();
        CHECK_FALSE( fixedHeight );
        if ( auto* push = qobject_cast<QPushButton*>( button );
             push != nullptr && push->isVisible() && !push->isFlat() ) {
            checkStandardPushButton( *push );
        }
    }
}

// Every tool button of root outside a Button Bar is a split button, but for
// those named in allowed (a swatch, a disclosure arrow), which say why in the
// test.
inline void checkToolButtonKinds( const QWidget& root, const QStringList& allowed = {} )
{
    for ( const auto* button : root.findChildren<QToolButton*>() ) {
        if ( isInButtonBar( *button ) || isInsideQtWidget( *button, root )
             || allowed.contains( button->objectName() ) ) {
            continue;
        }
        INFO( nameOf( *button ).toStdString() << " " << button->text().toStdString() );
        CHECK( button->popupMode() == QToolButton::MenuButtonPopup );
        CHECK( button->menu() != nullptr );
    }
}

// The fixed spaces a layout adds between its items (addSpacing()), not the
// stretches.
inline void checkSpacersOnScale( const QLayout& layout )
{
    const auto* box = qobject_cast<const QBoxLayout*>( &layout );
    for ( int index = 0; index < layout.count(); ++index ) {
        auto* spacer = layout.itemAt( index )->spacerItem();
        if ( spacer == nullptr ) {
            continue;
        }
        const auto policy = spacer->sizePolicy();
        const bool vertical = box != nullptr
                              && ( box->direction() == QBoxLayout::TopToBottom
                                   || box->direction() == QBoxLayout::BottomToTop );
        const auto growing = vertical ? policy.verticalPolicy() : policy.horizontalPolicy();
        if ( growing != QSizePolicy::Fixed ) {
            continue;
        }
        const auto size = vertical ? spacer->sizeHint().height() : spacer->sizeHint().width();
        INFO( "a fixed space of " << size << " px in " << nameOf( layout ).toStdString() );
        CHECK( onScale( size ) );
    }
}

// The margins and spacings of every layout of root are on the spacing scale,
// those of a dialog's own layout the dialog margins. The layouts Qt widgets
// build themselves are theirs.
inline void checkLayoutsOnScale( const QWidget& root )
{
    QList<QLayout*> layouts = root.findChildren<QLayout*>();
    for ( auto* layout : layouts ) {
        const auto* owner = layout->parentWidget();
        // A stack (a QStackedWidget's too) shows one page at a time: it has
        // no spacing to set. A main window lays out its bars and docks
        // itself. A Button Bar's 2 px above and below its buttons are fixed
        // sizes of the bar (ADR 0030).
        if ( owner == nullptr || qobject_cast<const QStackedLayout*>( layout ) != nullptr
             || qobject_cast<const QMainWindow*>( owner ) != nullptr
             || owner->property( "buttonBar" ).toBool()
             || ( owner != &root
                  && ( isQtOwnWidget( *owner ) || isInsideQtWidget( *owner, root ) ) ) ) {
            continue;
        }
        INFO( nameOf( *layout ).toStdString() << " of " << nameOf( *owner ).toStdString() );
        const auto margins = layout->contentsMargins();
        if ( layout == root.layout() && qobject_cast<const QDialog*>( &root ) != nullptr ) {
            CHECK( margins.left() == Spacing::DialogMargin );
            CHECK( margins.top() == Spacing::DialogMargin );
            CHECK( margins.right() == Spacing::DialogMargin );
            CHECK( margins.bottom() == Spacing::DialogMargin );
        }
        else {
            INFO( "margins " << margins.left() << " " << margins.top() << " " << margins.right()
                             << " " << margins.bottom() );
            CHECK( onScale( margins.left() ) );
            CHECK( onScale( margins.top() ) );
            CHECK( onScale( margins.right() ) );
            CHECK( onScale( margins.bottom() ) );
        }
        if ( const auto* form = qobject_cast<const QFormLayout*>( layout ) ) {
            INFO( "spacings " << form->horizontalSpacing() << " " << form->verticalSpacing() );
            CHECK( onScale( form->horizontalSpacing() ) );
            CHECK( onScale( form->verticalSpacing() ) );
        }
        else if ( const auto* grid = qobject_cast<const QGridLayout*>( layout ) ) {
            INFO( "spacings " << grid->horizontalSpacing() << " " << grid->verticalSpacing() );
            CHECK( onScale( grid->horizontalSpacing() ) );
            CHECK( onScale( grid->verticalSpacing() ) );
        }
        else {
            INFO( "spacing " << layout->spacing() );
            CHECK( onScale( layout->spacing() ) );
        }
        checkSpacersOnScale( *layout );
    }
}

// All the rules on root, a dialog or panel shown, with the tool buttons named
// in allowedToolButtons let be.
inline void checkButtonRules( const QWidget& root, const QStringList& allowedToolButtons = {} )
{
    checkNoButtonStyleSheet( root );
    checkAtMostOneDefaultButton( root );
    checkStandardButtonHeights( root );
    checkToolButtonKinds( root, allowedToolButtons );
    checkLayoutsOnScale( root );
}

} // namespace dialogrules
