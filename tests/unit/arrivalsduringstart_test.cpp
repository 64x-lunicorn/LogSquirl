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

// A Log File or standard input that arrives while main() still makes the
// windows of the start waits for them, and then opens in the order it arrived
// (#1063).

#include <catch2/catch_test_macros.hpp>

#include "arrivalsduringstart.h"

#include <string>
#include <vector>

SCENARIO( "What arrives during the start opens once the start is over", "[arrivalsduringstart]" )
{
    ArrivalsDuringStart arrivals;
    std::vector<std::string> opened;

    WHEN( "Log Files and standard input arrive before the windows of the start are there" )
    {
        arrivals.open( [ &opened ] { opened.emplace_back( "first.log" ); } );
        arrivals.open( [ &opened ] { opened.emplace_back( "second.log" ); } );
        arrivals.open( [ &opened ] { opened.emplace_back( "standard input" ); } );

        THEN( "nothing opens yet" )
        {
            REQUIRE_FALSE( arrivals.isStartOver() );
            REQUIRE( opened.empty() );
        }

        AND_WHEN( "the start is over" )
        {
            arrivals.startIsOver();

            THEN( "all open, in the order they arrived" )
            {
                REQUIRE( arrivals.isStartOver() );
                REQUIRE(
                    opened
                    == std::vector<std::string>{ "first.log", "second.log", "standard input" } );
            }

            AND_WHEN( "the start is told over again" )
            {
                arrivals.startIsOver();

                THEN( "nothing opens twice" )
                {
                    REQUIRE( opened.size() == 3 );
                }
            }
        }
    }

    WHEN( "nothing arrives during the start" )
    {
        arrivals.startIsOver();

        THEN( "nothing opens" )
        {
            REQUIRE( opened.empty() );
        }
    }
}

SCENARIO( "What arrives after the start opens at once", "[arrivalsduringstart]" )
{
    ArrivalsDuringStart arrivals;
    std::vector<std::string> opened;
    arrivals.startIsOver();

    arrivals.open( [ &opened ] { opened.emplace_back( "later.log" ); } );
    REQUIRE( opened == std::vector<std::string>{ "later.log" } );

    arrivals.open( [ &opened ] { opened.emplace_back( "even later.log" ); } );
    REQUIRE( opened == std::vector<std::string>{ "later.log", "even later.log" } );
}

SCENARIO( "A Log File that arrives while the kept ones open waits behind them",
          "[arrivalsduringstart]" )
{
    // Opening a Log File can process events, and a secondary instance's
    // hand-over can arrive in them.
    ArrivalsDuringStart arrivals;
    std::vector<std::string> opened;

    arrivals.open( [ &opened, &arrivals ] {
        opened.emplace_back( "first.log" );
        arrivals.open( [ &opened ] { opened.emplace_back( "arrived meanwhile.log" ); } );
    } );
    arrivals.open( [ &opened ] { opened.emplace_back( "second.log" ); } );

    arrivals.startIsOver();

    REQUIRE( opened
             == std::vector<std::string>{ "first.log", "second.log", "arrived meanwhile.log" } );
}
