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

// No UI test case leaves a keyboard modifier set for the next one (#1062).
// The two cases below run in the order they are declared with
// `--order decl "[keyboardmodifiers]"`: the first leaves Ctrl pressed, the
// second starts after it. In any other order the second still starts with
// none, so neither depends on the order the binary runs them in.

#include <catch2/catch_test_macros.hpp>

#include <QGuiApplication>
#include <QTest>
#include <QWidget>

#include "keyboard_modifiers.h"

SCENARIO( "A UI test case leaves Ctrl pressed when it ends", "[ui][keyboardmodifiers]" )
{
    GIVEN( "A widget" )
    {
        QWidget widget;

        WHEN( "A key is pressed on it with Ctrl and not released" )
        {
            QTest::keyPress( &widget, Qt::Key_A, Qt::ControlModifier );

            THEN( "Ctrl is held down" )
            {
                REQUIRE( QGuiApplication::keyboardModifiers() == Qt::ControlModifier );
            }
        }
    }
}

SCENARIO( "A UI test case starts with no keyboard modifier held down", "[ui][keyboardmodifiers]" )
{
    THEN( "No keyboard modifier is held down" )
    {
        REQUIRE( QGuiApplication::keyboardModifiers() == Qt::NoModifier );
    }
}

SCENARIO( "A keyClick with Ctrl leaves Ctrl held down until the modifiers are released",
          "[ui][keyboardmodifiers]" )
{
    GIVEN( "A widget" )
    {
        QWidget widget;

        WHEN( "A key is clicked on it with Ctrl" )
        {
            QTest::keyClick( &widget, Qt::Key_A, Qt::ControlModifier );
            const auto afterClick = QGuiApplication::keyboardModifiers();

            AND_WHEN( "The keyboard modifiers are released" )
            {
                keyboard_modifiers::release();

                THEN( "Ctrl was held down after the click and is not any more" )
                {
                    REQUIRE( afterClick == Qt::ControlModifier );
                    REQUIRE( QGuiApplication::keyboardModifiers() == Qt::NoModifier );
                }
            }
        }
    }
}
