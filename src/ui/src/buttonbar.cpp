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

#include <QHBoxLayout>
#include <QIcon>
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

QToolButton* ButtonBar::addButton( const QIcon& icon, const QString& text )
{
    auto* button = new QToolButton( this );
    button->setIcon( icon );
    button->setToolButtonStyle( Qt::ToolButtonIconOnly );
    button->setToolTip( text );
    button->setAccessibleName( text );
    button->setFixedSize( ButtonSize );
    button->setAutoRaise( true );
    layout_->addWidget( button );
    return button;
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
