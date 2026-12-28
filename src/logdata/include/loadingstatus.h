/*
 * Copyright (C) 2014 Nicolas Bonnefon and other contributors
 *
 * This file is part of glogg.
 *
 * glogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * glogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with glogg.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef LOADINGSTATUS_H
#define LOADINGSTATUS_H

#include <QMetaType>

// Loading status of a file. A Failed load comes with a description of what
// went wrong: the engine reports it and opens no dialog, and each caller
// decides what to do with it -- the desktop application offers an issue
// report, the command line tool prints it and exits non-zero. A
// NotSeekable load, of a named pipe for example (#1086), has a description too;
// it is no fault of the engine, so the desktop application only says so.
enum class LoadingStatus { Successful, Interrupted, NoMemory, Failed, NotSeekable };

enum class MonitoredFileStatus { Unchanged, DataAdded, Truncated };

// Data status (whether new, not seen, data is available)
enum class DataStatus { OLD_DATA, NEW_DATA, NEW_FILTERED_DATA };

Q_DECLARE_METATYPE( DataStatus )
Q_DECLARE_METATYPE( LoadingStatus )
Q_DECLARE_METATYPE( MonitoredFileStatus )

#endif
