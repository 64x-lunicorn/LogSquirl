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

#include "buttonbar.h"

#include "spacing.h"

#include <QAction>
#include <QHBoxLayout>
#include <QIcon>
#include <QMenu>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

// Fixed sizes of the bar, not layout spacing, so not on the Spacing scale
// (ADR 0030).
// Above and below the bar buttons: room for a hover fill to show inside the
// bar.
constexpr int VerticalMargin = 2;

// The height of a separator, a little shorter than a bar button.
constexpr int SeparatorHeight = 16;

} // namespace

ButtonBar::ButtonBar( QWidget* parent )
    : QFrame( parent )
    , layout_( new QHBoxLayout( this ) )
{
    setProperty( "buttonBar", true );
    setSizePolicy( QSizePolicy::Preferred, QSizePolicy::Fixed );
    layout_->setContentsMargins( Spacing::XSmall, VerticalMargin, Spacing::XSmall, VerticalMargin );
    layout_->setSpacing( Spacing::ButtonBarSpacing );
}

QToolButton* ButtonBar::makeBarButton( const QIcon& icon, const QString& text, QWidget* parent )
{
    auto* button = new QToolButton( parent );
    button->setIcon( icon );
    button->setToolButtonStyle( Qt::ToolButtonIconOnly );
    button->setToolTip( text );
    button->setAccessibleName( text );
    button->setFixedSize( ButtonSize );
    button->setAutoRaise( true );
    return button;
}

QToolButton* ButtonBar::addButton( const QIcon& icon, const QString& text )
{
    auto* button = makeBarButton( icon, text, this );
    layout_->addWidget( button );
    return button;
}

QToolButton* ButtonBar::addButton( QAction* action )
{
    auto* button = addButton( action->icon(), action->text() );
    button->setDefaultAction( action );
    QObject::connect( action, &QAction::changed, button,
                      [ button, action ] { button->setAccessibleName( action->text() ); } );
    return button;
}

std::array<QToolButton*, 4> ButtonBar::addEntryButtons( QAction* add, QAction* remove, QAction* up,
                                                        QAction* down )
{
    auto* addingButton = addButton( add );
    addSeparator();
    auto* removingButton = addButton( remove );
    addSeparator();
    auto* upButton = addButton( up );
    auto* downButton = addButton( down );
    // Packed at the left end, as under the Group List.
    addStretch();
    return { addingButton, removingButton, upButton, downButton };
}

QToolButton* ButtonBar::addMenuButton( const QIcon& icon, const QString& text, QMenu* menu )
{
    auto* button = addButton( icon, text );
    button->setMenu( menu );
    button->setPopupMode( QToolButton::InstantPopup );
    return button;
}

void ButtonBar::setSplitMenu( QToolButton* button, QMenu* menu )
{
    if ( button->menu() == menu ) {
        return;
    }
    button->setMenu( menu );
    button->setPopupMode( menu != nullptr ? QToolButton::MenuButtonPopup
                                          : QToolButton::DelayedPopup );
    // The stylesheet makes room for the arrow by the popup mode, which it
    // reads only when it polishes the button.
    button->style()->unpolish( button );
    button->style()->polish( button );
    button->setFixedSize( ButtonSize.width() + ( menu != nullptr ? SplitArrowWidth : 0 ),
                          ButtonSize.height() );
}

void ButtonBar::addSeparator()
{
    auto* separator = new QFrame( this );
    separator->setProperty( "buttonBarSeparator", true );
    separator->setFixedSize( 1, SeparatorHeight );
    layout_->addSpacing( Spacing::XSmall );
    layout_->addWidget( separator );
    layout_->addSpacing( Spacing::XSmall );
}

void ButtonBar::addStretch()
{
    layout_->addStretch();
}

QWidget* ButtonBar::attach( QWidget* list, ButtonBar* bar, QWidget* parent )
{
    auto* widget = new QWidget( parent );
    auto* column = new QVBoxLayout( widget );
    column->setContentsMargins( 0, 0, 0, 0 );
    column->setSpacing( 0 );
    column->addWidget( list );
    column->addWidget( bar );
    return widget;
}
