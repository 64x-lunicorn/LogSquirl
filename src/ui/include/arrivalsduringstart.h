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

#ifndef LOGSQUIRL_ARRIVALSDURINGSTART_H
#define LOGSQUIRL_ARRIVALSDURINGSTART_H

#include <deque>
#include <functional>

// What reaches the application while main() still makes the windows of the
// start: a Log File macOS delivers as a QFileOpenEvent, or Log Files and
// standard input a secondary instance hands over. The splash screen processes
// events before the first window exists, so these can arrive with no window
// to open in, and one made for them would be a second window beside the
// start's own (#1063).
//
// Each one is kept until the start is over and then opened, in the order it
// arrived. From then on each opens as it arrives. One that arrives while the
// kept ones open waits behind them, so the order holds even when opening one
// processes events.
class ArrivalsDuringStart {
public:
    // Opens now once the start is over, else when it is.
    void open( std::function<void()> opening );

    // The windows of the start are there: opens what was kept.
    void startIsOver();

    bool isStartOver() const
    {
        return startIsOver_;
    }

private:
    void openWaiting();

    bool startIsOver_ = false;
    bool opening_ = false;
    std::deque<std::function<void()>> waiting_;
};

#endif // LOGSQUIRL_ARRIVALSDURINGSTART_H
