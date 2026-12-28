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

#ifndef LOGSQUIRL_SEEKABLEFILE_H
#define LOGSQUIRL_SEEKABLEFILE_H

#include <QString>

// Whether a path names something that cannot be read at any offset: a named
// pipe, a socket, a device or a folder. Log Lines are read by their offset, so
// only a regular file, or a link to one, can be a Log File. A path that names
// nothing is not one of these.
//
// The path is never opened to find out: opening a named pipe blocks until
// something writes to it, and takes from what was written.
bool isNotSeekable( const QString& fileName );

#endif
