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

// The Button Bar under a list of a group's entries, the filters of a Filter
// Group, the Highlighters of a Highlighter Set or the Naming Rules of a Naming
// Group (#1004): the same bar as under the Group List.

#pragma once

#include <catch2/catch_test_macros.hpp>

#include <QFrame>
#include <QList>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QToolButton>
#include <QWidget>

#include <algorithm>

namespace entrybuttonbar {

// The Button Bars in widget, told by the property the stylesheet draws them
// by.
inline QList<QFrame*> barsOf( const QWidget& widget )
{
    QList<QFrame*> bars;
    for ( auto* frame : widget.findChildren<QFrame*>() ) {
        if ( frame->property( "buttonBar" ).toBool() ) {
            bars.append( frame );
        }
    }
    return bars;
}

// The bar attached right below list, as wide as it, or null.
inline QFrame* barUnder( const QWidget& list )
{
    if ( list.parentWidget() == nullptr ) {
        return nullptr;
    }
    for ( auto* bar : barsOf( *list.parentWidget() ) ) {
        if ( bar->parentWidget() == list.parentWidget() ) {
            return bar;
        }
    }
    return nullptr;
}

// list, shown, has a Button Bar right below it holding buttons, Add, Remove,
// Move Up and Move Down, in this order, parted by a separator after Add and
// after Remove, each with its tooltip, which is its accessible name too.
inline void checkEntryButtonBar( const QWidget& list, const QList<QToolButton*>& buttons,
                                 const QStringList& toolTips )
{
    auto* bar = barUnder( list );
    REQUIRE( bar != nullptr );
    CHECK( bar->geometry().top() == list.geometry().bottom() + 1 );
    CHECK( bar->width() == list.width() );

    REQUIRE( buttons.size() == 4 );
    REQUIRE( toolTips.size() == buttons.size() );
    CHECK( bar->findChildren<QToolButton*>().size() == buttons.size() );
    for ( int index = 0; index < buttons.size(); ++index ) {
        INFO( "button " << index );
        REQUIRE( buttons[ index ] != nullptr );
        CHECK( buttons[ index ]->parentWidget() == bar );
        CHECK( buttons[ index ]->toolTip() == toolTips[ index ] );
        CHECK( buttons[ index ]->accessibleName() == toolTips[ index ] );
        CHECK( buttons[ index ]->toolButtonStyle() == Qt::ToolButtonIconOnly );
        CHECK_FALSE( buttons[ index ]->icon().isNull() );
        if ( index > 0 ) {
            CHECK( buttons[ index ]->x() > buttons[ index - 1 ]->x() );
        }
    }
    CHECK( bar->findChildren<QPushButton*>().isEmpty() );
    // Packed at the left end, however wide the bar: Move Up and Move Down
    // touch, as under the Group List.
    CHECK( buttons[ 3 ]->x() == buttons[ 2 ]->geometry().right() + 1 );
    CHECK( buttons[ 0 ]->x() < 8 );

    // A separator between Add and Remove, and between Remove and Move Up.
    QList<int> separators;
    for ( const auto* frame : bar->findChildren<QFrame*>() ) {
        if ( frame->property( "buttonBarSeparator" ).toBool() ) {
            separators.append( frame->x() );
        }
    }
    std::sort( separators.begin(), separators.end() );
    REQUIRE( separators.size() == 2 );
    CHECK( separators[ 0 ] > buttons[ 0 ]->geometry().right() );
    CHECK( separators[ 0 ] < buttons[ 1 ]->x() );
    CHECK( separators[ 1 ] > buttons[ 1 ]->geometry().right() );
    CHECK( separators[ 1 ] < buttons[ 2 ]->x() );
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

} // namespace entrybuttonbar
