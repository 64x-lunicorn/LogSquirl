/*
 * Copyright (C) 2016 -- 2019 Anton Filimonov and other contributors
 *
 * This file is part of logsquirl.
 *
 * logsquirl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * logsquirl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with logsquirl.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_case_info.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

#include <QApplication>
#include <QtConcurrent>

#include <configuration.h>
#include <datalocation.h>
#include <filewatcher.h>
#include <gesturemanager.h>
#include <highlighterset.h>

#include <logger.h>

#include "isolated_settings.h"
#include "keyboard_modifiers.h"
#include "tbbworkersjoinedatexit.h"

const bool DataLocation::ForcePortable = true;

/// Every test case starts with no keyboard modifier held down, whatever the
/// one before it pressed (#1062): Catch2 runs them in random order, and a
/// modifier left set changes what a later case does.
class KeyboardModifiersReleased : public Catch::EventListenerBase {
public:
    using Catch::EventListenerBase::EventListenerBase;

    void testCaseStarting( const Catch::TestCaseInfo& ) override
    {
        keyboard_modifiers::release();
    }
};

CATCH_REGISTER_LISTENER( KeyboardModifiersReleased )

class TestRunner : public QObject {
    Q_OBJECT

public:
    TestRunner( int argc, char** argv )
        : argc_( argc )
        , argv_( argv )
    {
    }

    int result()
    {
        return result_;
    }

public Q_SLOTS:
    void process()
    {
        result_ = Catch::Session().run( argc_, argv_ );
        Q_EMIT finished( result_ );
    }

Q_SIGNALS:
    void finished( int );

private:
    int argc_;
    char** argv_;

    int result_;
};

#include "qtests_main.moc"

int main( int argc, char* argv[] )
{
    // The test cases run beside a settings file of this process's own, so
    // that no test binary reads or writes the one in the build directory and
    // no case inherits what an earlier one left behind (#370).
    if ( const auto launcherExitCode = isolated_settings::relaunchWithOwnSettings( argc, argv ) ) {
        return *launcherExitCode;
    }

    // Destroyed last: oneTBB's workers have ended before exit() runs (#665).
    const TbbWorkersJoinedAtExit tbbWorkers;
    QApplication a( argc, argv );
    // Before a test case starts the File Watcher's poll thread (#698).
    createGestureManager();

    logging::enableLogging();

    auto& config = Configuration::getSynced();
    config.setSearchReadBufferSizeLines( 10 );
    config.setIndexReadBufferSizeMb( 1 );
    config.setUseSearchResultsCache( false );

    auto higthlighters = HighlighterSetCollection::getSynced();

#if defined( Q_OS_WIN ) || defined( Q_OS_MACOS )
    config.setPollingEnabled( true );
    config.setPollIntervalMs( 1000 );
#else
    config.setPollingEnabled( false );
#endif

    config.setNativeFileWatchEnabled( true );

    // Disable confirmation dialogs so tests don't block on modal QMessageBox.
    // Must persist to storage because other tests call getSynced() which reloads
    // all values from QSettings, overwriting in-memory-only changes.
    config.setConfirmTabClose( false );
    config.save();

    QThreadPool::globalInstance()->reserveThread();

    TestRunner* runner = new TestRunner( argc, argv );

    runner->process();

    // No event loop ran exec(), so nothing sent aboutToQuit: the watcher's
    // poll thread is ended here, before QApplication is destroyed (#510).
    FileWatcher::getFileWatcher().stopPolling();
    return runner->result();
}
