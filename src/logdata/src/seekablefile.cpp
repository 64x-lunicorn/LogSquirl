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

#include "seekablefile.h"

#include <QFileInfo>

bool isNotSeekable( const QString& fileName )
{
#ifdef Q_OS_WIN
    // A named pipe has no entry in a folder here, and asking for its
    // attributes may connect to it: it is known by its name. The separators
    // are replaced here, as QDir::fromNativeSeparators() drops the \\?\ prefix in
    // front of one.
    auto path = fileName;
    path.replace( '\\', '/' );
    if ( path.startsWith( "//./pipe/", Qt::CaseInsensitive )
         || path.startsWith( "//?/pipe/", Qt::CaseInsensitive ) ) {
        return true;
    }
#endif
    const QFileInfo file( fileName );
    return file.exists() && !file.isFile();
}
