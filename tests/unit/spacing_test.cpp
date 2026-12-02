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

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>

#include "spacing.h"

// The spacing scale and its rules (#1002, ADR 0030).

SCENARIO( "Dialogs and panels space their controls on one scale", "[spacing]" )
{
    GIVEN( "the spacing scale" )
    {
        THEN( "it is 4, 8, 12, 16 and 24 px" )
        {
            REQUIRE( Spacing::Scale == std::array<int, 5>{ 4, 8, 12, 16, 24 } );
        }

        THEN( "a dialog has 16 px margins, groups are 12 px apart and controls in a row 8 px" )
        {
            REQUIRE( Spacing::DialogMargin == 16 );
            REQUIRE( Spacing::GroupSpacing == 12 );
            REQUIRE( Spacing::ControlSpacing == 8 );
        }

        THEN( "each of these rules is a step of the scale" )
        {
            for ( const auto spacing :
                  { Spacing::DialogMargin, Spacing::GroupSpacing, Spacing::ControlSpacing } ) {
                INFO( spacing );
                REQUIRE( std::find( Spacing::Scale.begin(), Spacing::Scale.end(), spacing )
                         != Spacing::Scale.end() );
            }
        }

        THEN( "the buttons of a Button Bar have no space between them" )
        {
            REQUIRE( Spacing::ButtonBarSpacing == 0 );
        }
    }
}
