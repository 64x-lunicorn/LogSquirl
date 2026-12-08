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

#include "arrivalsduringstart.h"

#include <utility>

void ArrivalsDuringStart::open( std::function<void()> opening )
{
    waiting_.push_back( std::move( opening ) );
    if ( startIsOver_ ) {
        openWaiting();
    }
}

void ArrivalsDuringStart::startIsOver()
{
    startIsOver_ = true;
    openWaiting();
}

void ArrivalsDuringStart::openWaiting()
{
    // An opening that processes events can let the next one arrive here
    // again: it joins the queue, which the outer call works through.
    if ( opening_ ) {
        return;
    }
    opening_ = true;
    while ( !waiting_.empty() ) {
        auto next = std::move( waiting_.front() );
        waiting_.pop_front();
        next();
    }
    opening_ = false;
}
