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

#include "sidebardock.h"

#include "buttonbar.h"
#include "spacing.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTabWidget>
#include <QToolButton>

namespace {

// A bar button outside a Button Bar: the stylesheet template styles it from
// its barButton property as one inside a bar (ADR 0030).
QToolButton* barButton( const QString& text, const QString& objectName, QWidget* parent )
{
    auto* button = new QToolButton( parent );
    button->setObjectName( objectName );
    button->setProperty( "barButton", true );
    button->setToolButtonStyle( Qt::ToolButtonIconOnly );
    button->setToolTip( text );
    button->setAccessibleName( text );
    button->setFixedSize( ButtonBar::ButtonSize );
    button->setAutoRaise( true );
    return button;
}

} // namespace

SidebarDock::SidebarDock( QWidget* parent )
    : QDockWidget( tr( "Sidebar" ), parent )
    , tabs_( new QTabWidget( this ) )
{
    setObjectName( QStringLiteral( "sidebarDock" ) );
    setAllowedAreas( Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea );

    tabs_->setObjectName( QStringLiteral( "sidebarTabs" ) );
    // Some styles elide the tabs or widen the bar instead: with arrows the
    // buttons beside the tabs are never pushed out of view.
    tabs_->setUsesScrollButtons( true );
    setWidget( tabs_ );

    // QTabWidget lays the corner widget out right of its tab bar, so the
    // tab bar's scroll arrows come before the buttons.
    auto* corner = new QWidget( tabs_ );
    corner->setObjectName( QStringLiteral( "sidebarCornerButtons" ) );
    auto* cornerLayout = new QHBoxLayout( corner );
    cornerLayout->setContentsMargins( Spacing::XSmall, 0, 0, 0 );
    cornerLayout->setSpacing( Spacing::ButtonBarSpacing );
    floatButton_ = barButton( tr( "Float" ), QStringLiteral( "sidebarFloatButton" ), corner );
    closeButton_ = barButton( tr( "Close" ), QStringLiteral( "sidebarCloseButton" ), corner );
    cornerLayout->addWidget( floatButton_ );
    cornerLayout->addWidget( closeButton_ );
    tabs_->setCornerWidget( corner, Qt::TopRightCorner );

    // A title bar widget of its own, even while docked: an empty one is how
    // a QDockWidget shows no title row. A floating dock with a title bar
    // widget is dragged by it on every platform, and docks where it is
    // dropped, which the native window title does not do everywhere.
    titleRow_ = new QWidget( this );
    titleRow_->setObjectName( QStringLiteral( "sidebarTitleRow" ) );
    auto* titleLayout = new QHBoxLayout( titleRow_ );
    titleLabel_ = new QLabel( windowTitle(), titleRow_ );
    titleLayout->addWidget( titleLabel_ );
    titleLayout->addStretch();
    setTitleBarWidget( titleRow_ );

    connect( floatButton_, &QToolButton::clicked, this,
             [ this ] { setFloating( !isFloating() ); } );
    connect( closeButton_, &QToolButton::clicked, this, &QDockWidget::close );
    connect( this, &QDockWidget::topLevelChanged, this, &SidebarDock::followFloating );
    followFloating( isFloating() );
}

void SidebarDock::followFloating( bool floating )
{
    // Without a visible child and margins, the row's size hint is empty and
    // the dock gives it no height.
    titleLabel_->setVisible( floating );
    if ( floating ) {
        titleRow_->layout()->setContentsMargins( Spacing::Small, Spacing::XSmall, Spacing::Small,
                                                 Spacing::XSmall );
    }
    else {
        titleRow_->layout()->setContentsMargins( 0, 0, 0, 0 );
    }
    titleRow_->updateGeometry();

    const auto floatText = floating ? tr( "Dock" ) : tr( "Float" );
    floatButton_->setToolTip( floatText );
    floatButton_->setAccessibleName( floatText );
}
