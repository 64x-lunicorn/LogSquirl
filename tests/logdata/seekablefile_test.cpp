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

#include <QFile>
#include <QTemporaryDir>

#include "seekablefile.h"

// What can be a Log File is decided from its path, without opening it (#1086).
// Named pipes in the file system are covered with the Open Log File's tests.
TEST_CASE( "Only what exists and is no regular file is not seekable", "[logdata][seekable]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "app.log" );

    CHECK( isNotSeekable( directory.path() ) );
    CHECK_FALSE( isNotSeekable( path ) );

    QFile file( path );
    REQUIRE( file.open( QIODevice::WriteOnly ) );
    CHECK_FALSE( isNotSeekable( path ) );

#ifdef Q_OS_WIN
    // Known by its name, whether or not a process serves it.
    CHECK( isNotSeekable( R"(\\.\pipe\logsquirl_test)" ) );
    CHECK( isNotSeekable( R"(\\?\PIPE\logsquirl_test)" ) );
    CHECK( isNotSeekable( "//./pipe/logsquirl_test" ) );
#endif
}
