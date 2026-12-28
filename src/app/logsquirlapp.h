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

#ifndef LOGSQUIRL_LOGSQUIRLAPP_H
#define LOGSQUIRL_LOGSQUIRLAPP_H

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <numeric>
#include <optional>
#include <qapplication.h>
#include <sstream>
#include <stack>

#include <QApplication>
#include <vector>

#include <QCborValue>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QMessageBox>
#include <QNetworkProxyFactory>
#include <QUuid>

#ifdef Q_OS_MACOS
#include <QFileOpenEvent>
#endif

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "applicationplugins.h"
#include "arrivalsduringstart.h"
#include "configuration.h"
#include "crashhandler.h"
#include "fileassociationchoice.h"
#include "fileassociations.h"
#include "filewatcher.h"
#include "gesturemanager.h"
#include "log.h"
#include "logformatcatalog.h"
#include "logsquirl_version.h"
#include "pluginlogformats.h"
#include "seekablefile.h"
#include "session.h"
#include "settingspolicies.h"
#include "singleinstancedirectory.h"
#include "teamfolder.h"
#include "uuid.h"

#include <kdsingleapplication.h>

#include "installsource.h"
#include "instancehandover.h"
#include "mainwindow.h"
#include "messagereceiver.h"
#include "versionchecker.h"

class LogSquirlApp : public QApplication {

    Q_OBJECT

    // The name KDSingleApplication builds its lock file and local socket (a
    // named pipe on Windows) from: the executable's file name and the
    // version, with LOGSQUIRL_INSTANCE_ID folded in when it is set.
    //
    // The version (#827): a secondary instance only finds a primary instance
    // of its own version, and a primary instance only reads a hand-over of
    // its own version (readHandOverMessage), so another version never gets
    // the Log Files and a secondary instance that finds none opens them
    // itself. What the name does not prove is who listens: another process
    // of the user could take the name, and on Windows, where the pipe is not
    // in a directory, another process of the session. The directory the lock
    // and socket live in (singleInstanceLocation) keeps other users out.
    //
    // On macOS and Linux the lock file and socket live in a directory of the
    // user's own under QDir::tempPath() or the runtime directory, which an
    // isolated E2E instance redirects (#328), so two instances never collide
    // there regardless of this name. When that directory is too deep for the
    // socket's path, the socket goes to one under /tmp (#841), where the
    // instance id in the name is what keeps an isolated instance apart. On
    // Windows a named pipe is not scoped by a directory at all (#320):
    // without a per-instance name here, an isolated test instance could hand
    // its files to, or be activated by, a real running LogSquirl on the same
    // machine. tests/e2e/isolated_instance.py sets the variable for its
    // instances; a real run never sets it, so it keeps today's fixed name.
    static QString singleApplicationName()
    {
        auto executableName = QFileInfo( QCoreApplication::applicationFilePath() ).fileName();
        auto name = QStringLiteral( "%1-%2" ).arg( executableName, logsquirlVersion() );
        const auto instanceId = qEnvironmentVariable( "LOGSQUIRL_INSTANCE_ID" );
        if ( instanceId.isEmpty() ) {
            return name;
        }
        return QStringLiteral( "%1-%2" ).arg( name, instanceId );
    }

public:
    LogSquirlApp( int& argc, char* argv[] )
        : QApplication( argc, argv )
        , singleInstanceLocation_( singleInstanceLocation( singleApplicationName() ) )
        , singleApplication_( singleInstanceLocation_.socketName,
                              singleInstanceLocation_.directory )
    {
        // Before the File Watcher's poll thread starts (#698).
        createGestureManager();

        if ( singleApplication_.isListening() ) {
            QObject::connect( &singleApplication_, &KDSingleApplication::messageReceived,
                              &messageReceiver_, &MessageReceiver::receiveMessage,
                              Qt::QueuedConnection );

            QObject::connect( &messageReceiver_, &MessageReceiver::loadFile, this,
                              &LogSquirlApp::loadFileNonInteractive );
            QObject::connect( &messageReceiver_, &MessageReceiver::openStandardInputSpool, this,
                              &LogSquirlApp::openHandedOverStandardInput );
        }
    }

    // Everything a LogSquirl that shows main windows needs. main() calls it
    // before any event is processed, so before a Log File handed over by a
    // secondary instance can arrive. A secondary instance never calls it: it
    // only hands its Log Files over (#302).
    void prepareForMainWindows()
    {
        QFontDatabase::addApplicationFont( ":/fonts/DejaVuSansMono.ttf" );

        QNetworkProxyFactory::setUseSystemConfiguration( true );

        // The types the log data and the Open Log File signal with are
        // registered by them (#394); these are the application's own.
        qRegisterMetaType<std::vector<LineNumber>>( "std::vector<LineNumber>" );
        qRegisterMetaType<logsquirl::vector<LineNumber>>( "logsquirl::vector<LineNumber>" );
        qRegisterMetaType<Portion>( "Portion" );
        qRegisterMetaType<Selection>( "Selection" );
        qRegisterMetaType<QFNotification>( "QFNotification" );
        qRegisterMetaType<QFNotificationReachedEndOfFile>( "QFNotificationReachedEndOfFile" );
        qRegisterMetaType<QFNotificationReachedBegininningOfFile>(
            "QFNotificationReachedBegininningOfFile" );
        qRegisterMetaType<QFNotificationProgress>( "QFNotificationProgress" );
        qRegisterMetaType<QFNotificationInterrupted>( "QFNotificationInterrupted" );
        qRegisterMetaType<QuickFindMatcher>( "QuickFindMatcher" );

        // Settings are loaded by now: main() calls Configuration::getSynced()
        // first, so this snapshot of the Policies is complete. A settings
        // change is re-derived by the Session (#245).
        settingsPolicies_ = deriveSettingsPolicies( Configuration::get() );

        // The application's one Log Format Catalog, built once here, beside
        // the Policies, and handed to the Session -- and through it to every
        // window, view and options dialog. Nothing else builds one.
        logFormatCatalog_
            = std::make_shared<LogFormatCatalog>( LogFormatCatalog::defaultUserFormatsDirectory() );
        logFormatCatalog_->rebuild();

        fileWatcher_ = FileWatcher::sharedFileWatcher();

        // The one Team Folder. The Session sets it up from the Team Folder
        // Policy, which starts its first sync, and every window shows it.
        teamFolder_ = std::make_shared<TeamFolder>( TeamFolder::defaultCloneDirectory() );

        // Loaded once, after the first window shows, and shared by every
        // window (#303).
        plugins_ = std::make_shared<logsquirl::plugins::ApplicationPlugins>(
            &LogSquirlApp::loadConfiguredPlugins );

        // The Log Formats the enabled plugins ship go into the Catalog once
        // the plugins are discovered, and come and go as plugins are enabled
        // and disabled (#793). The plugin layer reads no settings: which
        // plugins are enabled is read here, from the configuration.
        pluginLogFormats_ = std::make_unique<PluginLogFormats>(
            *plugins_, logFormatCatalog_, [] { return Configuration::get().enabledPlugins(); } );

        // The file types LogSquirl opens, as this platform tells them: one
        // for the run, which every window's Options Dialog and the questions
        // of the start use (#723).
        fileAssociations_ = createFileAssociations();
        // A choice the user confirms outside LogSquirl, on Windows' Default
        // apps page or in macOS' dialog, counts as confirmed once the system
        // tells it (#725).
        connect( fileAssociations_.get(), &FileAssociations::statesChanged, this, [ this ] {
            FileAssociationChoice::confirmIn( Configuration::getSynced(),
                                              fileAssociations_->states() );
        } );

        versionChecker_ = std::make_unique<VersionChecker>();
        if ( !isSecondary() ) {
            connect( versionChecker_.get(), &VersionChecker::newVersionFound,
                     [ this ]( const QString& new_version, const QString& url,
                               const QStringList& changes ) {
                         newVersionNotification( new_version, url, changes );
                     } );
        }
    }

    // Whether another instance holds the single-instance lock, and this one
    // hands over to it. False once this instance runs on its own (#827).
    bool isSecondary() const
    {
        return !singleApplication_.isPrimaryInstance() && !runsOnItsOwn_;
    }

    qint64 primaryPid() const
    {
        return singleApplication_.primaryPid();
    }

    // Where the lock file and socket are, for the log once logging is on:
    // the constructor runs before it (#841).
    const SingleInstanceLocation& instanceLocation() const
    {
        return singleInstanceLocation_;
    }

    // Hands the Log Files given on the command line over to the primary
    // instance and returns the exit code for this secondary instance. Given
    // "-", it hands standard input over with them and keeps reading it for the
    // primary instance until its writer closes it (#623).
    //
    // Nothing when no primary instance answers (#827): the lock is held, but
    // nothing listens on the socket -- a lock file left by a crash the lock
    // does not see as stale, or one taken by something that is not LogSquirl.
    // This instance then runs on its own, as if it were the first, instead
    // of exiting with its Log Files handed to nobody.
    std::optional<int> handOverToPrimaryInstance( const std::vector<QString>& allFilenames,
                                                  bool readStdin )
    {
        // What a shell passes for <(command) names a pipe of this process,
        // /dev/fd/63: in the primary instance the same path is another file,
        // or none. It is refused here (#1086); anything else that is not
        // seekable the primary instance refuses, in its window.
        std::vector<QString> filenames;
        for ( const auto& filename : allFilenames ) {
            if ( isNotSeekable( filename )
                 && ( filename.startsWith( "/dev/" ) || filename.startsWith( "/proc/" ) ) ) {
                std::cerr << "logsquirl: " << filename.toStdString()
                          << " is not a regular file and cannot be opened as a Log File. To read a "
                             "stream, pipe it into 'logsquirl -'.\n";
            }
            else {
                filenames.push_back( filename );
            }
        }
        if ( filenames.size() < allFilenames.size() && filenames.empty() && !readStdin ) {
            return EXIT_FAILURE;
        }

        if ( readStdin ) {
            // No event loop runs meanwhile: a Log File macOS would deliver
            // as a QFileOpenEvent is not waited for. What went wrong is told
            // only when this instance does not start on its own.
            std::ostringstream errors;
            const auto exitCode = handOverStandardInput(
                filenames, 0, logsquirlVersion(),
                [ this ]( const QByteArray& message ) { return sendToPrimaryInstance( message ); },
                errors );
            if ( exitCode != EXIT_SUCCESS && noPrimaryInstanceAnswered() ) {
                return runOnItsOwn();
            }
            std::cerr << errors.str();
            return exitCode;
        }

        if ( !filenames.empty() ) {
            if ( sendFilesToPrimaryInstance( filenames ) ) {
                return EXIT_SUCCESS;
            }
            return noPrimaryInstanceAnswered() ? runOnItsOwn() : std::optional<int>{ EXIT_FAILURE };
        }

        // Nothing to hand over: an empty hand-over asks whether a primary
        // instance is there at all (#827). One that is reads it and opens
        // nothing, as before.
        if ( !sendFilesToPrimaryInstance( {} ) && noPrimaryInstanceAnswered() ) {
            return runOnItsOwn();
        }

#ifdef Q_OS_MACOS
        // Launched by the Finder or `open -n` with a Log File, macOS delivers
        // it as a QFileOpenEvent, and only once the event loop runs. event()
        // hands it over and quits; with no Log File to come, give up after a
        // while.
        constexpr auto FileOpenEventTimeout = std::chrono::milliseconds( 500 );
        QTimer::singleShot( FileOpenEventTimeout, this, &QCoreApplication::quit );
        return exec();
#else
        return EXIT_SUCCESS;
#endif
    }

    // Returns once the message is written to the primary instance's local
    // socket (named pipe on Windows) -- no fixed delay. The primary reads it
    // from its event loop whenever that gets to it, so a busy primary does
    // not lose it; only if it cannot even be connected to or written to
    // within the timeout does this fail.
    bool sendFilesToPrimaryInstance( const std::vector<QString>& filenames )
    {
        LOG_INFO << "Handing over " << filenames.size() << " file(s) to the primary instance";
        return sendToPrimaryInstance(
            handOverMessage( HandOver{ filenames, {}, {} }, logsquirlVersion() ) );
    }

    bool sendToPrimaryInstance( const QByteArray& message )
    {
#ifdef Q_OS_WIN
        // Windows keeps a process in the background from bringing its window to
        // the front. This one, started by the process in the foreground, may,
        // and passes that right on to the primary instance.
        ::AllowSetForegroundWindow( static_cast<DWORD>( primaryPid() ) );
#endif

        constexpr auto SendTimeoutMs = 5000;
        const auto result = singleApplication_.sendMessageWithResult( message, SendTimeoutMs );
        noPrimaryInstanceAnswered_ = result == KDSingleApplication::SendResult::NotConnected;
        if ( result != KDSingleApplication::SendResult::Sent ) {
            LOG_ERROR << "Could not hand over to the primary instance, pid " << primaryPid()
                      << ( noPrimaryInstanceAnswered_ ? ": nothing listens on "
                                                      : ": not written to " )
                      << singleApplication_.socketName();
        }
        return result == KDSingleApplication::SendResult::Sent;
    }

    // Whether the last hand-over found nothing listening on the primary
    // instance's socket (#827).
    bool noPrimaryInstanceAnswered() const
    {
        return noPrimaryInstanceAnswered_;
    }

    // This instance shows windows of its own although it holds no lock
    // (#827). Nothing for main() to exit with.
    std::optional<int> runOnItsOwn()
    {
        LOG_WARNING << "No primary instance answers, pid " << primaryPid()
                    << " holds the lock: starting on its own";
        runsOnItsOwn_ = true;
        return std::nullopt;
    }

    void initCrashHandler()
    {
        crashHandler_ = std::make_unique<CrashHandler>();
    }

    MainWindow* reloadSession()
    {
        if ( !session_ ) {
            session_ = std::make_shared<Session>( settingsPolicies_, logFormatCatalog_,
                                                  fileWatcher_, teamFolder_ );
            session_->setFileAssociations( fileAssociations_ );
        }

        for ( auto&& windowSession : session_->windowSessions() ) {
            auto w = newWindow( std::move( windowSession ) );
            w->reloadGeometry();
            w->reloadSession();
            w->show();
        }

        if ( mainWindows_.empty() ) {
            auto w = newWindow();
            w->show();
        }

        return mainWindows_.back().second;
    }

    void clearInactiveSessions()
    {
        LOG_INFO << "Clear inactive sessions";

        auto existingSessions = session_->windowSessions();
        existingSessions.erase( std::remove_if( existingSessions.begin(), existingSessions.end(),
                                                [ this ]( const auto& session ) {
                                                    return std::any_of(
                                                        mainWindows_.begin(), mainWindows_.end(),
                                                        [ &session ]( const auto& window ) {
                                                            return window.first.windowId()
                                                                   == session.windowId();
                                                        } );
                                                } ),
                                existingSessions.end() );

        for ( auto& session : existingSessions ) {
            session.close();
        }
    }

    MainWindow* newWindow()
    {
        if ( !session_ ) {
            session_ = std::make_shared<Session>( settingsPolicies_, logFormatCatalog_,
                                                  fileWatcher_, teamFolder_ );
            session_->setFileAssociations( fileAssociations_ );
        }

        const auto previousSessions = session_->windowSessions();

        QByteArray geometry;
        if ( !previousSessions.empty() ) {
            previousSessions.back().restoreGeometry( &geometry );
        }

        auto window = newWindow( { session_, generateIdFromUuid(), nextWindowIndex() } );
        window->restoreGeometry( geometry );

        return window;
    }

    // A Log File from macOS or handed over by a secondary instance. One that
    // arrives during the start waits for its windows (#1063).
    void loadFileNonInteractive( const QString& file )
    {
        arrivalsDuringStart_.open(
            [ this, file ] { windowToOpenIn()->loadFileNonInteractive( file ); } );
    }

    // Opens standard input a secondary instance spools to `spoolPath` in the
    // window the Log Files handed over open in (#623), once the start is over
    // (#1063).
    void openHandedOverStandardInput( const QString& spoolPath, const QString& displayName )
    {
        arrivalsDuringStart_.open( [ this, spoolPath, displayName ] {
            windowToOpenIn()->openHandedOverStandardInput( spoolPath, displayName );
        } );
    }

    // The windows of the start are there, and what the command line opens is
    // open in them: what arrived meanwhile opens now, in the order it
    // arrived, and from here on all opens as it arrives (#1063).
    void endStart()
    {
        arrivalsDuringStart_.endStart();
    }

    void startBackgroundTasks()
    {
        LOG_DEBUG << "startBackgroundTasks";
        versionChecker_->startCheck();
    }

    // Once the main window shows, asks which file types LogSquirl opens where
    // that is still to be asked (#723) -- but not when the start opens a
    // file, from the command line or by a double-click, so the question does
    // not get in the way of that file. macOS delivers a double-clicked file as
    // a QFileOpenEvent once the event loop runs, so the question waits a
    // moment for one.
    void checkFileAssociations( bool startOpensFile )
    {
        constexpr auto FileOpenEventTimeout = std::chrono::milliseconds( 1000 );
        QTimer::singleShot( FileOpenEventTimeout, this, [ this, startOpensFile ] {
            while ( !activeWindows_.empty() && activeWindows_.top().isNull() ) {
                activeWindows_.pop();
            }
            if ( activeWindows_.empty() ) {
                return;
            }
            activeWindows_.top()->checkFileAssociationsAtStart( !startOpensFile
                                                                && !fileOpenedAtStart_ );
        } );
    }

#ifdef Q_OS_MACOS
    bool event( QEvent* event ) override
    {
        if ( event->type() == QEvent::FileOpen ) {
            QFileOpenEvent* openEvent = static_cast<QFileOpenEvent*>( event );
            LOG_INFO << "File open request " << openEvent->file();

            if ( !isSecondary() ) {
                fileOpenedAtStart_ = true;
                loadFileNonInteractive( openEvent->file() );
            }
            else {
                sendFilesToPrimaryInstance( { openEvent->file() } );
                // Every QFileOpenEvent of one launch arrives before the event
                // loop gets to this timer.
                QTimer::singleShot( 0, this, &QCoreApplication::quit );
            }
        }

        return QApplication::event( event );
    }
#endif

private:
    // The window a Log File from outside opens in: the one active last, or a
    // new one when every window is closed.
    MainWindow* windowToOpenIn()
    {
        while ( !activeWindows_.empty() && activeWindows_.top().isNull() ) {
            activeWindows_.pop();
        }

        if ( activeWindows_.empty() ) {
            newWindow();
        }

        return activeWindows_.top();
    }

    MainWindow* newWindow( WindowSession&& session )
    {
        mainWindows_.emplace_back( session, new MainWindow( session, plugins_ ) );

        auto& window = mainWindows_.back().second;

        activeWindows_.push( QPointer<MainWindow>( window ) );

        LOG_INFO << "Window " << &window << " created";
        connect( window, &MainWindow::newWindow, [ =, this ]() { newWindow()->show(); } );
        // A Session File opens in a new window, saved from then on with the
        // automatic Session as any window is (#576).
        connect( window, &MainWindow::sessionFileOpened, [ this ]( const SessionFileRead& read ) {
            auto* opened = newWindow();
            opened->restoreSessionFile( read );
            opened->show();
        } );
        connect( window, &MainWindow::windowActivated,
                 [ this, window ]() { onWindowActivated( *window ); } );
        connect( window, &MainWindow::windowClosed,
                 [ this, window ]() { onWindowClosed( *window ); } );
        connect( window, &MainWindow::exitRequested, [ this ] { exitApplication(); } );

        return window;
    }

    // Discovers the installed plugins and loads the enabled ones. The plugin
    // layer reads no settings: it is handed them, and a first run's default,
    // every discovered plugin enabled, is kept here.
    static void loadConfiguredPlugins( logsquirl::plugins::PluginCatalog& catalog,
                                       logsquirl::plugins::PluginHost& host )
    {
        catalog.discoverPlugins();

        auto& config = Configuration::get();
        const auto autoLoaded = host.autoLoadPlugins( { .autoLoad = config.pluginsAutoLoad(),
                                                        .enabled = config.enabledPlugins(),
                                                        .chosen = config.enabledPluginsChosen() } );
        if ( autoLoaded.enabledOnFirstRun ) {
            config.setEnabledPlugins( *autoLoaded.enabledOnFirstRun );
            config.save();
        }
        for ( const auto& error : autoLoaded.errors ) {
            LOG_WARNING << "Plugin auto-load error: " << error;
        }
    }

    void onWindowActivated( MainWindow& window )
    {
        LOG_INFO << "Window " << &window << " activated";
        activeWindows_.push( QPointer<MainWindow>( &window ) );
    }

    void onWindowClosed( MainWindow& window )
    {
        LOG_INFO << "Window " << &window << " closed";
        auto w = std::find_if( mainWindows_.begin(), mainWindows_.end(),
                               [ &window ]( const auto& p ) { return p.second == &window; } );

        if ( w != mainWindows_.end() ) {
            mainWindows_.erase( w );
        }
    }

    void exitApplication()
    {
        LOG_INFO << "exit application";
        session_->setExitRequested( true );
        auto mainWindows = mainWindows_;
        mainWindows.reverse();
        for ( const auto& [ session, window ] : mainWindows ) {
            Q_UNUSED( session );
            window->close();
        }

        QTimer::singleShot( 100, this, &QCoreApplication::quit );
    }

    void newVersionNotification( const QString& new_version, const QString& url,
                                 const QStringList& changes )
    {
        LOG_DEBUG << "newVersionNotification( " << new_version << " from " << url << " )";

        // Decided now, when the notice is shown, from what is on this machine.
        const auto message = logsquirl::versioncheck::updateNoticeHtml(
            new_version, url, changes,
            logsquirl::versioncheck::detectInstallSource(
                logsquirl::versioncheck::runningInstallEnvironment() ) );

        QMessageBox msgBox;
        msgBox.setText( message );
        msgBox.exec();
    }

    size_t nextWindowIndex() const
    {
        if ( mainWindows_.empty() ) {
            return 0;
        }
        else {
            const auto windowWithMaxIndex = std::max_element(
                mainWindows_.begin(), mainWindows_.end(), []( const auto& lhs, const auto& rhs ) {
                    return lhs.first.windowIndex() < rhs.first.windowIndex();
                } );
            return windowWithMaxIndex->first.windowIndex() + 1;
        }
    }

private:
    // Before singleApplication_, which is built from it.
    SingleInstanceLocation singleInstanceLocation_;
    KDSingleApplication singleApplication_;
    bool noPrimaryInstanceAnswered_ = false;
    bool runsOnItsOwn_ = false;
    std::unique_ptr<CrashHandler> crashHandler_;

    MessageReceiver messageReceiver_;

    // The one file watcher, looked up in prepareForMainWindows() and nowhere
    // else: the Session hands it the Watch Policy, and to every Log File it
    // opens as their File Watch Port (#249, #245). File watching reads no
    // setting of its own (#93).
    std::shared_ptr<FileWatcher> fileWatcher_;

    // The application's one Team Folder, handed to the Session (#470).
    std::shared_ptr<TeamFolder> teamFolder_;

    std::shared_ptr<Session> session_;

    // The Policies the Session starts with and the Log Format Catalog, both
    // set up by prepareForMainWindows().
    SettingsPolicies settingsPolicies_;
    std::shared_ptr<LogFormatCatalog> logFormatCatalog_;

    // The one Plugin Catalog and Plugin Host, set up by
    // prepareForMainWindows() and handed to every window (#303).
    std::shared_ptr<logsquirl::plugins::ApplicationPlugins> plugins_;

    // Hands the Log Format Catalog the Log Formats the enabled plugins ship
    // (#793). Declared after both, which it refers to.
    std::unique_ptr<PluginLogFormats> pluginLogFormats_;

    std::list<std::pair<WindowSession, MainWindow*>> mainWindows_;
    std::stack<QPointer<MainWindow>> activeWindows_;

    // The splash screen processes events before the first window exists: a
    // Log File or standard input that arrives by then waits here for the
    // windows of the start instead of getting a window of its own (#1063).
    ArrivalsDuringStart arrivalsDuringStart_;

    std::unique_ptr<VersionChecker> versionChecker_;

    // The application's one file associations (#723).
    std::shared_ptr<FileAssociations> fileAssociations_;

    // Whether macOS opened a file, as a double-click on it does (#723).
    bool fileOpenedAtStart_ = false;
};

#endif // LOGSQUIRL_LOGSQUIRLAPP_H
