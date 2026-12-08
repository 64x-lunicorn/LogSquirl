/*
 * Copyright (C) 2009, 2010, 2011, 2013, 2014 Nicolas Bonnefon and other contributors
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

/*
 * Copyright (C) 2016 -- 2021 Anton Filimonov and other contributors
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

#include "log.h"
#include <QtGlobal>
#include <memory>
#include <optional>
#include <qapplication.h>
#include <qthreadpool.h>

#ifdef Q_OS_WIN
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <QStandardPaths>
#endif // _WIN32

#include <mimalloc.h>
#include <roaring.hh>

#ifdef LOGSQUIRL_HAS_HS
#include <hs.h>

#include "hyperscanruntime.h"
#endif

#include "tbb/global_control.h"

#include "configuration.h"
#include "datalocation.h"
#include "defaultencodingcheck.h"
#include "highlighterset.h"
#include "logger.h"
#include "mainwindow.h"
#include "starrequest.h"
#include "tbbworkersjoinedatexit.h"
#include "theme.h"

#include "benchmarkmode.h"
#include "cli.h"
#include "logsquirl_version.h"
#include "logsquirlapp.h"

#include <QPainter>
#include <QPixmap>
#include <QSplashScreen>

#ifdef LOGSQUIRL_PORTABLE
const bool DataLocation::ForcePortable = true;
#else
const bool DataLocation::ForcePortable = false;
#endif

// Nothing here reads a setting: a secondary instance sets these attributes
// too, and it never loads the settings (#302). Qt 6 always scales for high
// DPI, so the "enable high DPI" and "scale factor rounding" settings have
// nothing left to set here.
void setApplicationAttributes()
{
    // When QNetworkAccessManager is instantiated it regularly starts polling
    // all network interfaces to see if anything changes and if so, what. This
    // creates a latency spike every 10 seconds on Mac OS 10.12+ and Windows 7 >=
    // when on a wifi connection.
    // So here we disable it for lack of better measure.
    // This will also cause this message: QObject::startTimer: Timers cannot
    // have negative intervals
    // For more info see:
    // - https://bugreports.qt.io/browse/QTBUG-40332
    // - https://bugreports.qt.io/browse/QTBUG-46015
    qputenv( "QT_BEARER_POLL_TIMEOUT", QByteArray::number( std::numeric_limits<int>::max() ) );

    QCoreApplication::setAttribute( Qt::AA_DontShowIconsInMenus );
}

// A portable run takes over, on its first start, the data the portable package
// kept in the user profile before #602 (#613). A failure only costs that data,
// never the start.
void takeOverOldPortableData()
{
    const auto takeOver = DataLocation::current().takeOverOldPortableData();
    for ( const auto& copied : takeOver.copied ) {
        LOG_INFO << "Took over portable data " << copied;
    }
    for ( const auto& skipped : takeOver.skipped ) {
        LOG_INFO << "Did not take over portable data " << skipped;
    }
    for ( const auto& failed : takeOver.failed ) {
        LOG_WARNING << "Could not take over portable data " << failed;
    }
}

int main( int argc, char* argv[] )
{
    // The first thing done: the benchmark mode times its events from here and
    // from the process start (#666).
    const auto mainEntered = logsquirl::benchmark::Clock::now();

#ifdef LOGSQUIRL_USE_MIMALLOC
    mi_process_init();
#endif
    // Destroyed last: oneTBB's workers have ended before exit() runs (#665).
    const TbbWorkersJoinedAtExit tbbWorkers;

    setApplicationAttributes();

#ifdef Q_OS_WIN
    // Windows E2E isolation (#348): an isolated test instance sets
    // LOGSQUIRL_TEST_MODE alongside a redirected APPDATA/LOCALAPPDATA
    // (tests/e2e/isolated_instance.py). Test mode puts "/qttest" between the
    // known folder and the application name of QStandardPaths::
    // AppDataLocation/AppConfigLocation/CacheLocation, so an instance never
    // resolves the user's own locations; the fixture creates its plugin
    // directory under Roaming/qttest/logsquirl accordingly (#403). A real run
    // never sets the variable, so this is a no-op there. Must run before
    // anything reads a QStandardPaths location, so before LogSquirlApp is
    // even constructed.
    if ( qEnvironmentVariableIsSet( "LOGSQUIRL_TEST_MODE" ) ) {
        QStandardPaths::setTestModeEnabled( true );
    }
#endif

    // A Benchmark Run takes a single-instance lock of its own, which is taken
    // when the application object is made (#666).
    const auto benchmarkRequested = logsquirl::benchmark::BenchmarkMode::requested( argc, argv );
    if ( benchmarkRequested ) {
        logsquirl::benchmark::BenchmarkMode::prepareProcess();
    }

    LogSquirlApp app( argc, argv );
    CliParameters parameters( app );
    if ( parameters.version_printed ) {
        return EXIT_SUCCESS;
    }

    // Before anything reads a setting: a Benchmark Run reads and writes
    // nothing of the user's.
    std::unique_ptr<logsquirl::benchmark::BenchmarkMode> benchmark;
    if ( benchmarkRequested ) {
        benchmark = logsquirl::benchmark::BenchmarkMode::prepare( parameters, mainEntered );
        if ( !benchmark ) {
            return 2;
        }
    }

    // "-" with nothing piped in would wait on the keyboard behind a window
    // that never fills: refuse before anything is set up.
    if ( parameters.read_stdin && logsquirl::plugins::isTerminal( 0 ) ) {
        std::cerr << "logsquirl: '-' reads a Log File from standard input, but standard input "
                     "is a terminal. Pipe something into it, e.g. 'journalctl -f | logsquirl -'.\n";
        return EXIT_FAILURE;
    }

    // A secondary instance hands its Log Files over to the primary instance
    // and exits. It needs none of what follows -- no settings, translations,
    // crash handler, Log Format Catalog or file watcher -- so it checks first
    // (#302). When no primary instance answers, it goes on as the first
    // instance would (#827).
    if ( !benchmark && !parameters.multi_instance && app.isSecondary() ) {
        const auto logLevel = static_cast<logging::LogLevel>( parameters.log_level );
        logging::enableLogging( parameters.enable_logging, logLevel );
        logging::enableFileLogging( parameters.log_to_file, logLevel,
                                    DataLocation::current().dataDirectory() );

        LOG_INFO << "Found another logsquirl, pid " << app.primaryPid();
        if ( const auto exitCode
             = app.handOverToPrimaryInstance( parameters.filenames, parameters.read_stdin ) ) {
            return *exitCode;
        }
    }

    auto& config = Configuration::getSynced();
    MainWindow::installLanguage( config.language() );

    const auto logLevel
        = static_cast<logging::LogLevel>( std::max( parameters.log_level, config.loggingLevel() ) );
    logging::enableLogging( parameters.enable_logging || config.enableLogging(), logLevel );
    logging::enableFileLogging( parameters.log_to_file || config.enableLogging(), logLevel,
                                DataLocation::current().dataDirectory() );

    // Logging is on now, so the warning about an unknown Encoding lands in it.
    resetUnknownDefaultEncoding( config );

    if ( app.instanceLocation().fallback ) {
        LOG_INFO << "Single-instance lock and socket in " << app.instanceLocation().directory
                 << ", the first choice being too deep for a local socket's path or not the "
                    "user's own (#841)";
    }

    // Before anything reads the data or configuration directory, and with
    // logging on so the log says what was copied (#613). A Benchmark Run
    // takes nothing over, and leaves a crash to the operating system.
    if ( !benchmark ) {
        takeOverOldPortableData();
        app.initCrashHandler();
    }
    app.prepareForMainWindows();

    auto maxConcurrency
        = tbb::global_control::active_value( tbb::global_control::max_allowed_parallelism );

    LOG_INFO << "LogSquirl instance"
             << ", mimalloc v" << mi_version() << ", default concurrency " << maxConcurrency;

    roaring_memory_t roaring_memory_allocators;
    roaring_memory_allocators.malloc = mi_malloc;
    roaring_memory_allocators.realloc = mi_realloc;
    roaring_memory_allocators.calloc = mi_calloc;
    roaring_memory_allocators.free = mi_free;
    roaring_memory_allocators.aligned_malloc = mi_aligned_alloc;
    roaring_memory_allocators.aligned_free = mi_free;
    roaring_init_memory_hook( roaring_memory_allocators );

#ifdef LOGSQUIRL_HAS_HS
    // On Windows the first call into Hyperscan loads the build for this CPU (#281).
    hs_set_allocator( mi_malloc, mi_free );
    LOG_INFO << "Hyperscan runtime " << hyperscanRuntimeName( selectedHyperscanRuntime() );
#endif

    // Kept alive for the rest of main() (not scoped to this if): a
    // tbb::global_control's constraint only applies while the object itself is
    // alive, so a block-scoped instance here would revert the moment this if
    // exits -- before app.exec() ever runs -- silently undoing the override it
    // claims to make. Two threads let indexing and a Search make progress at
    // the same time. A flow graph itself does not need a second thread: the
    // indexing and Search graphs are run by the thread waiting on them (#142,
    // #146).
    std::optional<tbb::global_control> concurrencyControl;
    if ( maxConcurrency < 2 ) {
        maxConcurrency = 2;
        LOG_INFO << "Overriding default concurrency to " << maxConcurrency;
        concurrencyControl.emplace( tbb::global_control::max_allowed_parallelism, maxConcurrency );
        QThreadPool::globalInstance()->setMaxThreadCount( static_cast<int>( maxConcurrency ) );
    }

    // Before the first apply() and before any window: the Color Labels of a
    // Theme are in place before the views that paint with them refresh, since
    // refreshes run in the order they were registered (ADR-0006).
    HighlighterSetCollection::followTheme( qApp );

    Theme::apply( config.style() );
    Theme::followSystemColorScheme();

    // Show a splash screen while the application is initialising.
    QSplashScreen* splash = nullptr;
    if ( config.showSplashScreen() ) {
        constexpr int kSplashWidth = 420;
        constexpr int kSplashHeight = 260;
        constexpr int kIconSize = 96;

        QPixmap splashPixmap( kSplashWidth, kSplashHeight );
        splashPixmap.fill( QColor( "#282828" ) );

        QPainter painter( &splashPixmap );
        painter.setRenderHint( QPainter::Antialiasing );
        painter.setRenderHint( QPainter::SmoothPixmapTransform );

        // Draw the app icon centred near the top
        const QPixmap icon( ":/images/logsquirl-logo.png" );
        const auto scaled
            = icon.scaled( kIconSize, kIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation );
        painter.drawPixmap( ( kSplashWidth - kIconSize ) / 2, 36, scaled );

        // App name
        QFont nameFont( "Segoe UI", 24, QFont::DemiBold );
        painter.setFont( nameFont );
        painter.setPen( Qt::white );
        painter.drawText( QRect( 0, 140, kSplashWidth, 36 ), Qt::AlignHCenter,
                          QStringLiteral( "LogSquirl" ) );

        // Version
        QFont versionFont( "Segoe UI", 11 );
        painter.setFont( versionFont );
        painter.setPen( QColor( "#808080" ) );
        painter.drawText( QRect( 0, 174, kSplashWidth, 20 ), Qt::AlignHCenter,
                          QStringLiteral( "v%1" ).arg( logsquirlVersion() ) );

        // Accent bar at the bottom
        painter.fillRect( 0, kSplashHeight - 4, kSplashWidth, 4, QColor( "#2a82da" ) );

        painter.end();

        splash = new QSplashScreen( splashPixmap );
        splash->show();
        app.processEvents();
    }

    auto updateSplash = [ splash ]( const QString& message ) {
        if ( splash ) {
            splash->showMessage( message, Qt::AlignHCenter | Qt::AlignBottom, QColor( "#808080" ) );
            QCoreApplication::processEvents();
        }
    };

    // A Benchmark Run opens what its scenario measures, restores no Session
    // and starts no background task.
    if ( benchmark ) {
        benchmark->start( app );
        app.startIsOver();
        return benchmark->end( app.exec() );
    }

    // Once per start of the application, never per window: the Welcome
    // Dashboard asks for a star after some weeks of use (#934). A Benchmark
    // Run and a secondary instance handing its files over count nothing.
    StarRequest::countApplicationStart( QDate::currentDate() );

    updateSplash( QObject::tr( "Loading settings..." ) );

    auto startNewSession = true;
    MainWindow* mw = nullptr;

    updateSplash( QObject::tr( "Restoring session..." ) );

    if ( parameters.load_session
         || ( parameters.filenames.empty() && !parameters.read_stdin && !parameters.new_session
              && config.loadLastSession() ) ) {
        mw = app.reloadSession();
        startNewSession = false;
    }
    else {
        mw = app.newWindow();
        mw->reloadGeometry();
        mw->show();
    }

    if ( splash ) {
        splash->finish( mw );
        delete splash;
    }

    if ( parameters.window_width > 0 && parameters.window_height > 0 ) {
        mw->resize( parameters.window_width, parameters.window_height );
    }

    for ( const auto& filename : parameters.filenames ) {
        mw->loadInitialFile( filename, parameters.follow_file );
    }

    if ( parameters.read_stdin ) {
        mw->openStandardInput();
    }

    if ( startNewSession ) {
        app.clearInactiveSessions();
    }

    // A Log File macOS delivered or a secondary instance handed over while
    // the splash screen showed opens now, in one of the windows above, after
    // what the command line opens (#1063).
    app.startIsOver();

    app.startBackgroundTasks();
    app.checkFileAssociations( !parameters.filenames.empty() || parameters.read_stdin );

    return app.exec();
}
