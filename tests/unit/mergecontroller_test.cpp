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

#include "mergecontroller.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTextStream>
#include <QThread>
#include <QTimer>

#ifndef Q_OS_WIN
#include <sys/stat.h>
#endif

namespace {

// Writes a temporary file with the given lines and returns the file path.
QString writeTestFile( const QTemporaryDir& dir, const QString& name, const QStringList& lines )
{
    const auto path = QDir( dir.path() ).filePath( name );
    QFile f( path );
    (void)f.open( QIODevice::WriteOnly | QIODevice::Text );
    QTextStream out( &f );
    for ( const auto& line : lines ) {
        out << line << '\n';
    }
    f.close();
    return path;
}

// Reads all lines from a file (strips trailing empty line from the trailing newline).
QStringList readAllLines( const QString& path )
{
    QFile f( path );
    (void)f.open( QIODevice::ReadOnly | QIODevice::Text );
    QTextStream in( &f );
    QStringList result;
    while ( !in.atEnd() ) {
        result.append( in.readLine() );
    }
    return result;
}

// Runs the event loop until the controller reports an update or `timeoutMs` passes.
bool waitForUpdate( MergeController& controller, int timeoutMs = 5000 )
{
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot( true );
    bool updated = false;
    QObject::connect( &controller, &MergeController::mergedFileUpdated, &loop, [ & ] {
        updated = true;
        loop.quit();
    } );
    QObject::connect( &timeout, &QTimer::timeout, &loop, &QEventLoop::quit );
    timeout.start( timeoutMs );
    loop.exec();
    return updated;
}

void appendToFile( const QString& path, const QString& text )
{
    QFile f( path );
    (void)f.open( QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text );
    QTextStream out( &f );
    out << text << '\n';
}

// Sets a file's modification time, as if its last write had happened then.
void setModificationTime( const QString& path, const QDateTime& time )
{
    QFile f( path );
    (void)f.open( QIODevice::ReadWrite );
    (void)f.setFileTime( time, QFileDevice::FileModificationTime );
}

} // namespace

SCENARIO( "MergeController concatenates files", "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );

    GIVEN( "Two source files with different content" )
    {
        const auto pathA = writeTestFile( tmpDir, "a.log", { "alpha", "beta" } );
        const auto pathB = writeTestFile( tmpDir, "b.log", { "gamma", "delta" } );

        WHEN( "Merging without dedup" )
        {
            MergeController controller( tmpDir.path() );
            const auto merged = controller.merge( { pathA, pathB }, false );

            THEN( "The merged file contains all lines in order" )
            {
                const auto lines = readAllLines( merged );
                REQUIRE( lines.size() == 4 );
                REQUIRE( lines[ 0 ] == "alpha" );
                REQUIRE( lines[ 1 ] == "beta" );
                REQUIRE( lines[ 2 ] == "gamma" );
                REQUIRE( lines[ 3 ] == "delta" );
            }
        }
    }
}

SCENARIO( "The merged file lives in the folder handed to the controller and goes with it",
          "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );
    QTemporaryDir mergeDir;
    REQUIRE( mergeDir.isValid() );

    GIVEN( "A source file and a folder of the window's own" )
    {
        const auto pathA = writeTestFile( tmpDir, "a.log", { "alpha" } );

        WHEN( "Merging" )
        {
            QString merged;
            {
                MergeController controller( mergeDir.path() );
                merged = controller.merge( { pathA }, false );

                THEN( "The merged file is in that folder, not the shared temporary one (#829)" )
                {
                    REQUIRE( QFileInfo( merged ).absolutePath()
                             == QDir( mergeDir.path() ).absolutePath() );
                    REQUIRE( QFileInfo( merged ).fileName().startsWith( "logsquirl_merged_" ) );
                    REQUIRE( readAllLines( merged ) == QStringList{ "alpha" } );
                }
            }

            THEN( "The merged file is gone with the controller" )
            {
                REQUIRE_FALSE( QFileInfo::exists( merged ) );
            }
        }
    }
}

SCENARIO( "MergeController deduplicates lines", "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );

    GIVEN( "Two files with overlapping lines" )
    {
        const auto pathA = writeTestFile( tmpDir, "a.log", { "alpha", "beta", "gamma" } );
        const auto pathB = writeTestFile( tmpDir, "b.log", { "beta", "delta", "alpha" } );

        WHEN( "Merging with dedup enabled" )
        {
            MergeController controller( tmpDir.path() );
            const auto merged = controller.merge( { pathA, pathB }, true );

            THEN( "Duplicate lines are removed, first occurrence kept" )
            {
                const auto lines = readAllLines( merged );
                REQUIRE( lines.size() == 4 );
                REQUIRE( lines[ 0 ] == "alpha" );
                REQUIRE( lines[ 1 ] == "beta" );
                REQUIRE( lines[ 2 ] == "gamma" );
                REQUIRE( lines[ 3 ] == "delta" );
            }
        }
    }
}

#ifndef Q_OS_WIN
// Nothing writes to the pipe: opening it to read would block for good (#1086).
SCENARIO( "MergeController leaves out a source that is a named pipe", "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );
    const auto path = writeTestFile( tmpDir, "a.log", { "alpha" } );
    const auto pipe = QDir( tmpDir.path() ).filePath( "pipe" );
    REQUIRE( ::mkfifo( QFile::encodeName( pipe ).constData(), 0600 ) == 0 );

    MergeController controller( tmpDir.path() );
    const auto mergedPath = controller.merge( { pipe, path }, false );

    REQUIRE( readAllLines( mergedPath ) == QStringList{ "alpha" } );
}
#endif

SCENARIO( "MergeController handles empty file list", "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );

    GIVEN( "An empty source list" )
    {
        WHEN( "Merging" )
        {
            MergeController controller( tmpDir.path() );
            const auto merged = controller.merge( {}, false );

            THEN( "The merged file is empty" )
            {
                const auto lines = readAllLines( merged );
                REQUIRE( lines.isEmpty() );
            }
        }
    }
}

SCENARIO( "MergeController scheduleRebuild re-merges", "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );

    GIVEN( "A merge with an initial file" )
    {
        const auto pathA = writeTestFile( tmpDir, "a.log", { "line1" } );

        MergeController controller( tmpDir.path() );
        controller.merge( { pathA }, false );

        WHEN( "The source file is modified and rebuild is triggered" )
        {
            // Rewrite the source file
            writeTestFile( tmpDir, "a.log", { "line1", "line2" } );

            // Ask explicitly; the watcher may already have asked, the
            // debounce folds both into one rebuild.
            bool signalReceived = false;
            QObject::connect( &controller, &MergeController::mergedFileUpdated,
                              [ &signalReceived ] { signalReceived = true; } );
            controller.scheduleRebuild();
            waitForUpdate( controller );

            THEN( "The merged file reflects the updated content" )
            {
                const auto lines = readAllLines( controller.mergedFilePath() );
                REQUIRE( lines.size() == 2 );
                REQUIRE( lines[ 0 ] == "line1" );
                REQUIRE( lines[ 1 ] == "line2" );
            }

            THEN( "The update signal was emitted" )
            {
                REQUIRE( signalReceived );
            }
        }
    }
}

SCENARIO( "MergeController follows its sources", "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );

    GIVEN( "A merge of two sources" )
    {
        const auto pathA = writeTestFile( tmpDir, "a.log", { "a1" } );
        const auto pathB = writeTestFile( tmpDir, "b.log", { "b1" } );

        // merge() writes the merged file and reports it before it returns, so
        // every update awaited below comes from a change made after it.
        MergeController controller( tmpDir.path() );
        int initialUpdates = 0;
        const auto initialConnection
            = QObject::connect( &controller, &MergeController::mergedFileUpdated,
                                [ &initialUpdates ] { ++initialUpdates; } );
        controller.merge( { pathA, pathB }, false );
        QObject::disconnect( initialConnection );
        REQUIRE( initialUpdates == 1 );
        REQUIRE( readAllLines( controller.mergedFilePath() ) == QStringList{ "a1", "b1" } );

        WHEN( "A line is appended to the second source" )
        {
            appendToFile( pathB, "b2" );

            THEN( "The merged file is rebuilt without anyone asking" )
            {
                REQUIRE( waitForUpdate( controller ) );
                REQUIRE( readAllLines( controller.mergedFilePath() )
                         == QStringList{ "a1", "b1", "b2" } );
            }
        }

        WHEN( "A source is truncated" )
        {
            writeTestFile( tmpDir, "a.log", {} );

            THEN( "Its lines leave the merged file, the other source stays" )
            {
                REQUIRE( waitForUpdate( controller ) );
                REQUIRE( readAllLines( controller.mergedFilePath() ) == QStringList{ "b1" } );

                AND_WHEN( "The truncated source grows again" )
                {
                    appendToFile( pathA, "a2" );

                    THEN( "The new lines are picked up" )
                    {
                        REQUIRE( waitForUpdate( controller ) );
                        REQUIRE( readAllLines( controller.mergedFilePath() )
                                 == QStringList{ "a2", "b1" } );
                    }
                }
            }
        }

        WHEN( "A source is replaced by a new file" )
        {
            const auto replacement = writeTestFile( tmpDir, "a.tmp", { "new" } );
            REQUIRE( QFile::remove( pathA ) );
            REQUIRE( QFile::rename( replacement, pathA ) );

            THEN( "The new content is merged and the new file is watched" )
            {
                REQUIRE( waitForUpdate( controller ) );
                REQUIRE( readAllLines( controller.mergedFilePath() )
                         == QStringList{ "new", "b1" } );

                appendToFile( pathA, "more" );
                REQUIRE( waitForUpdate( controller ) );
                REQUIRE( readAllLines( controller.mergedFilePath() )
                         == QStringList{ "new", "more", "b1" } );
            }
        }
    }
}

SCENARIO( "MergeController sees a source grow within one timestamp tick", "[mergecontroller]" )
{
    QTemporaryDir tmpDir;
    REQUIRE( tmpDir.isValid() );

    GIVEN( "A merge of two sources" )
    {
        const auto pathA = writeTestFile( tmpDir, "a.log", { "a1" } );
        const auto pathB = writeTestFile( tmpDir, "b.log", { "b1" } );

        MergeController controller( tmpDir.path() );
        controller.merge( { pathA, pathB }, false );

        WHEN( "A line is appended and the modification time stays what it was" )
        {
            // A file's modification time moves in ticks (on NTFS about every
            // 15 ms), so a write in the tick the watch began in leaves it where
            // it was. Windows reports a watched file as changed only when that
            // time moves, and so misses such a write (#500).
            const auto modified = QFileInfo( pathB ).lastModified();
            appendToFile( pathB, "b2" );
            setModificationTime( pathB, modified );

            THEN( "The merged file is rebuilt anyway" )
            {
                REQUIRE( waitForUpdate( controller ) );
                REQUIRE( readAllLines( controller.mergedFilePath() )
                         == QStringList{ "a1", "b1", "b2" } );
            }
        }
    }
}
