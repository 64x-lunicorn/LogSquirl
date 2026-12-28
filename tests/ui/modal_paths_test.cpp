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

// The paths of the main window that only a person clicked through until now
// (#492): each is driven through the window's actions, buttons and dialogs,
// with the dialogs answered by ModalAnswers. Nothing here calls a slot by name
// except where the path starts outside the window (a colleague's publish, the
// command line's standard input).

#include <catch2/catch_test_macros.hpp>

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QListWidget>
#include <QProcess>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>
#include <QToolButton>
#include <QUrl>

#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#ifndef Q_OS_WIN
#include <sys/stat.h>
#endif

#include <kcompressiondevice.h>
#include <kzip.h>

#include "applicationplugins.h"
#include "archivemember.h"
#include "chartpanel.h"
#include "configuration.h"
#include "crawler_children.h"
#include "crawlerwidget.h"
#include "fake_file_watch.h"
#include "highlighteredit.h"
#include "highlightersdialog.h"
#include "highlighterset.h"
#include "logformatcatalog.h"
#include "logformattablemodel.h"
#include "logtableview.h"
#include "mainwindow.h"
#include "mainwindowtext.h"
#include "modal_answers.h"
#include "open_log_file_of.h"
#include "openlogfile.h"
#include "predefinedfiltersdialog.h"
#include "recentfiles.h"
#include "regexlabwindow.h"
#include "session.h"
#include "sessioninfo.h"
#include "shown_widget.h"
#include "tabbedcrawlerwidget.h"
#include "tabgroupinfo.h"
#include "tabnamemapping.h"
#include "teamfolder.h"
#include "test_policies.h"
#include "test_utils.h"
#include "valuenamescollection.h"
#include "valuenamesmenu.h"

using namespace logsquirl::teamfolder;

namespace {

// What the tests below read of a tab, open in session, beyond its State: the
// state the paths leave behind -- the Search Limits of its Open Log File and
// the Search line's pattern.
struct CrawlerState {
    CrawlerWidget& crawler;
    const Session& session;

    LineNumber searchStart() const
    {
        return openLogFileOf( session, crawler ).searchStartLine();
    }

    LineNumber searchEnd() const
    {
        return openLogFileOf( session, crawler ).searchEndLine();
    }

    LineNumber currentLine() const
    {
        return crawler.state().selectedLine;
    }

    QString searchText() const
    {
        return searchLineOf( crawler ).pattern();
    }
};

constexpr int LineCount = 300;

SettingsPolicies recognitionEnabled()
{
    auto policies = testSettingsPolicies();
    policies.recognition.enabled = true;
    return policies;
}

// The Team Folder Policy the Session sets its Team Folder up with: the
// Session follows it, so it names the repository the Team Folder was set up with.
SettingsPolicies policiesWith( const TeamFolderPolicy& teamPolicy )
{
    auto policies = recognitionEnabled();
    policies.teamFolder = teamPolicy;
    return policies;
}

std::shared_ptr<LogFormatCatalog> builtInLogFormats()
{
    auto catalog = std::make_shared<LogFormatCatalog>();
    catalog->rebuild();
    return catalog;
}

// Line i is written at 12:00:00 plus ten seconds a line, in a Log Format the
// built-in catalog recognizes, with a level that repeats every three lines.
QByteArray timestampedLogLines()
{
    static const char* const levels[] = { "info", "warn", "error" };
    QByteArray text;
    for ( int i = 0; i < LineCount; ++i ) {
        const auto seconds = i * 10;
        text += QStringLiteral( "[2026-01-01 12:%1:%2.000] [modal] [%3] modal path line %4\n" )
                    .arg( seconds / 60, 2, 10, QChar( '0' ) )
                    .arg( seconds % 60, 2, 10, QChar( '0' ) )
                    .arg( levels[ i % 3 ] )
                    .arg( i )
                    .toUtf8();
    }
    return text;
}

bool writeFile( const QString& path, const QByteArray& content )
{
    QFile file( path );
    if ( !file.open( QIODevice::WriteOnly | QIODevice::Truncate ) ) {
        return false;
    }
    file.write( content );
    return true;
}

QAction* actionNamed( const MainWindow& window, const char* text )
{
    const auto translated = QApplication::translate( "logsquirl::mainwindow::action", text );
    for ( auto* action : window.findChildren<QAction*>() ) {
        if ( action->text() == translated ) {
            return action;
        }
    }
    return nullptr;
}

// The action of that text in parent, such as an item of a More menu.
QAction* menuActionNamed( QWidget& parent, const QString& text )
{
    for ( auto* action : parent.findChildren<QAction*>() ) {
        if ( action->text() == text ) {
            return action;
        }
    }
    return nullptr;
}

// A main window over a Session, shown and active.
struct WindowFixture {
    explicit WindowFixture( std::shared_ptr<TeamFolder> teamFolder = {},
                            const TeamFolderPolicy& teamPolicy = {},
                            std::shared_ptr<FakeFileWatch> watch
                            = std::make_shared<FakeFileWatch>(),
                            std::shared_ptr<LogFormatCatalog> catalog = builtInLogFormats() )
        : fileWatch( watch )
        , session( std::make_shared<Session>( policiesWith( teamPolicy ), std::move( catalog ),
                                              std::move( watch ), std::move( teamFolder ) ) )
        , plugins( std::make_shared<logsquirl::plugins::ApplicationPlugins>() )
        , mainWindow( std::make_unique<MainWindow>( WindowSession{ session, "Main", 0 }, plugins ) )
    {
        mainWindow->show();
        mainWindow->activateWindow();
        REQUIRE( QTest::qWaitForWindowActive( mainWindow.get(), 5000 ) );
        tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
        REQUIRE( tabArea != nullptr );
    }

    ~WindowFixture()
    {
        mainWindow.reset();
        QTest::qWait( 50 );
    }

    // Opens the Log File and waits for its tab, loaded.
    CrawlerWidget* open( const QString& path )
    {
        mainWindow->loadInitialFile( path, false );
        CrawlerWidget* found = nullptr;
        REQUIRE( waitUiState( [ & ] {
            for ( auto* crawler : mainWindow->findChildren<CrawlerWidget*>() ) {
                if ( crawler->state().lineCount.get() > 0 ) {
                    found = crawler;
                }
            }
            return found != nullptr;
        } ) );
        return found;
    }

    std::shared_ptr<FakeFileWatch> fileWatch;
    std::shared_ptr<Session> session;
    std::shared_ptr<logsquirl::plugins::ApplicationPlugins> plugins;
    std::unique_ptr<MainWindow> mainWindow;
    TabbedCrawlerWidget* tabArea = nullptr;
};

// --- The Team Folder against a real Git server on disk ---

// Git runs with an identity of the test's own and without the user's global
// and system configuration, so the real ~/.gitconfig is neither read nor changed.
class IsolatedGitEnvironment {
public:
    IsolatedGitEnvironment()
    {
#ifdef Q_OS_WIN
        const QByteArray nullDevice = "NUL";
#else
        const QByteArray nullDevice = "/dev/null";
#endif
        set( "GIT_CONFIG_GLOBAL", nullDevice );
        set( "GIT_CONFIG_NOSYSTEM", "1" );
        set( "GIT_TERMINAL_PROMPT", "0" );
        set( "GIT_AUTHOR_NAME", "Modal Path Test" );
        set( "GIT_AUTHOR_EMAIL", "modal-path-test@example.invalid" );
        set( "GIT_COMMITTER_NAME", "Modal Path Test" );
        set( "GIT_COMMITTER_EMAIL", "modal-path-test@example.invalid" );
    }

    ~IsolatedGitEnvironment()
    {
        for ( const auto& [ name, value ] : previous_ ) {
            if ( value.has_value() ) {
                qputenv( name.c_str(), *value );
            }
            else {
                qunsetenv( name.c_str() );
            }
        }
    }

    IsolatedGitEnvironment( const IsolatedGitEnvironment& ) = delete;
    IsolatedGitEnvironment& operator=( const IsolatedGitEnvironment& ) = delete;

private:
    void set( const char* name, const QByteArray& value )
    {
        previous_.emplace( name, qEnvironmentVariableIsSet( name )
                                     ? std::optional<QByteArray>( qgetenv( name ) )
                                     : std::nullopt );
        qputenv( name, value );
    }

    std::map<std::string, std::optional<QByteArray>> previous_;
};

bool gitInstalled()
{
    return !QStandardPaths::findExecutable( QStringLiteral( "git" ) ).isEmpty();
}

bool settled( const TeamFolder& folder )
{
    return QTest::qWaitFor( [ &folder ] { return !folder.isSyncing(); }, 60'000 );
}

PublishOutcome publishAndWait( TeamFolder& folder, const QList<PublishRequest>& requests )
{
    QSignalSpy finished( &folder, &TeamFolder::publishFinished );
    folder.publish( requests );
    REQUIRE( finished.wait( 60'000 ) );
    return finished.at( 0 ).at( 0 ).value<PublishOutcome>();
}

PredefinedFilterSet filterGroup( const QString& name, const QString& pattern )
{
    auto group = PredefinedFilterSet::createNewSet( name );
    group.addFilter( { "Errors", pattern, true } );
    return group;
}

HighlighterSet highlighterSet( const QString& name, const QString& pattern = "ERROR" )
{
    auto set = HighlighterSet::createNewSet( name );
    set.addHighlighter( Highlighter( pattern, false, true, Qt::red, Qt::white ) );
    return set;
}

QStringList namesOf( const QList<PredefinedFilterSet>& groups )
{
    QStringList names;
    for ( const auto& group : groups ) {
        names.append( group.name() );
    }
    return names;
}

// The team's server, and Team Folders for two members of the team.
struct Team {
    Team()
    {
        REQUIRE( root.isValid() );
        server = root.filePath( "server.git" );
        QProcess git;
        git.start( "git", { "init", "--quiet", "--bare", server } );
        REQUIRE( git.waitForFinished( 60'000 ) );
        REQUIRE( git.exitCode() == 0 );
    }

    TeamFolderPolicy policy() const
    {
        return TeamFolderPolicy{ .enabled = true,
                                 .repositoryUrl = QUrl::fromLocalFile( server ).toString(),
                                 .subfolder = {} };
    }

    std::shared_ptr<TeamFolder> member( const QString& name )
    {
        auto folder = std::make_shared<TeamFolder>( root.filePath( name ) );
        folder->setUp( policy() );
        REQUIRE( settled( *folder ) );
        return folder;
    }

    // What the server's default branch holds.
    QStringList serverFiles() const
    {
        QProcess git;
        git.start( "git", { "--git-dir", server, "ls-tree", "-r", "--name-only", "HEAD" } );
        git.waitForFinished( 60'000 );
        return QString::fromUtf8( git.readAllStandardOutput() )
            .trimmed()
            .split( '\n', Qt::SkipEmptyParts );
    }

    QTemporaryDir root;
    QString server;
};

// The Highlighter Sets of the collection, put back when this goes.
class KeepCollection {
public:
    KeepCollection()
        : sets_( HighlighterSetCollection::get().highlighterSets() )
        , active_( HighlighterSetCollection::get().activeSetIds() )
    {
    }
    ~KeepCollection()
    {
        auto& collection = HighlighterSetCollection::get();
        collection.setHighlighterSets( sets_ );
        collection.deactivateAll();
        for ( const auto& id : active_ ) {
            collection.activateSet( id );
        }
        collection.save();
    }

private:
    QList<HighlighterSet> sets_;
    QStringList active_;
};

} // namespace

// --- The Team Folder conflict question ---

TEST_CASE( "A publish that meets a colleague's change asks the user and carries out the answer",
           "[ui][modal][teamfolder]" )
{
    const IsolatedGitEnvironment environment;
    if ( !gitInstalled() ) {
        SKIP( "Git is not installed" );
    }

    Team team;
    const auto alice = team.member( "alice" );
    const auto network = filterGroup( "Network", "original" );
    const auto storage = filterGroup( "Storage", "storage" );
    const auto seeded
        = publishAndWait( *alice, { PublishRequest::forGroup( network, GroupAction::Add ),
                                    PublishRequest::forGroup( storage, GroupAction::Add ) } );
    REQUIRE( seeded.results.size() == 2 );
    for ( const auto& result : seeded.results ) {
        INFO( result.message.toStdString() );
        REQUIRE( result.status == PublishStatus::Published );
    }
    REQUIRE( settled( *alice ) );

    const auto bob = team.member( "bob" );
    WindowFixture window( bob, team.policy() );
    ModalAnswers modals;

    // Bob's edit, made against the group as he loaded it.
    auto mine = network;
    mine.setFilters( { { "Bobs", "bobs pattern", false } } );
    auto request = PublishRequest::forGroup( mine, GroupAction::Change );
    request.baseRevision = bob->filterGroupRevision( network.id() );
    REQUIRE_FALSE( request.baseRevision.value_or( QString{} ).isEmpty() );

    // Alice changed it meanwhile.
    auto theirs = network;
    theirs.setFilters( { { "Alices", "alices pattern", false } } );
    auto theirRequest = PublishRequest::forGroup( theirs, GroupAction::Change );
    theirRequest.baseRevision = alice->filterGroupRevision( network.id() );
    REQUIRE( publishAndWait( *alice, { theirRequest } ).results[ 0 ].status
             == PublishStatus::Published );

    const auto answered
        = [ & ] { return waitUiState( [ & ] { return modals.unanswered() == 0; }, 60'000 ); };

    SECTION( "Keep mine publishes bob's version over theirs" )
    {
        modals.clickButton( "Keep mine" );
        bob->publish( { request } );
        REQUIRE( answered() );
        REQUIRE( waitUiState( [ & ] { return team.serverFiles().size() == 2; }, 5000 ) );
        REQUIRE( settled( *bob ) );
        REQUIRE( waitUiState(
            [ & ] {
                alice->sync();
                return settled( *alice ) && alice->filterGroups().size() == 2
                       && alice->filterGroups()[ 0 ].filters()[ 0 ].pattern == "bobs pattern";
            },
            30'000 ) );
    }

    SECTION( "Take theirs drops bob's change" )
    {
        modals.clickButton( "Take theirs" );
        bob->publish( { request } );
        REQUIRE( answered() );
        REQUIRE( settled( *bob ) );
        const auto groups = bob->filterGroups();
        REQUIRE( groups.size() == 2 );
        CHECK( groups[ 0 ].filters()[ 0 ].pattern == "alices pattern" );
    }

    SECTION( "Save mine as a copy adds a group and leaves theirs" )
    {
        modals.clickButton( "Save mine as a copy" );
        bob->publish( { request } );
        REQUIRE( answered() );
        REQUIRE( waitUiState( [ & ] { return team.serverFiles().size() == 3; }, 30'000 ) );
        REQUIRE( settled( *bob ) );
        alice->sync();
        REQUIRE( settled( *alice ) );
        const auto groups = alice->filterGroups();
        REQUIRE( groups.size() == 3 );
        CHECK( namesOf( groups ) == QStringList{ "Network", "Network (2)", "Storage" } );
        CHECK( groups[ 0 ].filters()[ 0 ].pattern == "alices pattern" );
        CHECK( groups[ 1 ].filters()[ 0 ].pattern == "bobs pattern" );
    }

    SECTION( "Two conflicts of one publish are asked one after the other" )
    {
        // Alice changes the second group as well, and bob's edit of it is stale, too.
        auto storageTheirs = storage;
        storageTheirs.setFilters( { { "Alices", "alices storage", false } } );
        auto storageTheirRequest = PublishRequest::forGroup( storageTheirs, GroupAction::Change );
        storageTheirRequest.baseRevision = alice->filterGroupRevision( storage.id() );
        REQUIRE( publishAndWait( *alice, { storageTheirRequest } ).results[ 0 ].status
                 == PublishStatus::Published );
        auto storageMine = storage;
        storageMine.setFilters( { { "Bobs", "bobs storage", false } } );
        auto storageRequest = PublishRequest::forGroup( storageMine, GroupAction::Change );
        storageRequest.baseRevision = bob->filterGroupRevision( storage.id() );

        QStringList openedWhenAnswering;
        modals
            .clickButton( "Take theirs",
                          [ & ] { openedWhenAnswering << QString::number( modals.unanswered() ); } )
            .clickButton( "Take theirs", [ & ] {
                openedWhenAnswering << QString::number( modals.unanswered() );
            } );
        bob->publish( { request, storageRequest } );
        REQUIRE( answered() );
        // The second question was still waiting while the first was answered.
        CHECK( openedWhenAnswering == QStringList{ "1", "0" } );
        CHECK( modals.unexpectedMessageBoxes() == 0 );
        REQUIRE( settled( *bob ) );
        const auto groups = bob->filterGroups();
        REQUIRE( groups.size() == 2 );
        CHECK( groups[ 0 ].filters()[ 0 ].pattern == "alices pattern" );
        CHECK( groups[ 1 ].filters()[ 0 ].pattern == "alices storage" );
    }

    SECTION( "Nothing is asked while a dialog is open; the question follows the dialog" )
    {
        auto* openUrl
            = actionNamed( *window.mainWindow, logsquirl::mainwindow::action::openUrlText );
        REQUIRE( openUrl != nullptr );

        bool askedWhileOpen = true;
        modals
            .answerWith( [ & ]( QDialog& dialog ) {
                // A colleague's change meets this window's edit while the
                // "Open from URL" dialog is open.
                bob->publish( { request } );
                REQUIRE( waitUiState(
                    [ & ] { return bob->hasPendingChanges() || !bob->isSyncing(); }, 30'000 ) );
                QTest::qWait( 1500 );
                askedWhileOpen
                    = qobject_cast<QMessageBox*>( QApplication::activeModalWidget() ) != nullptr;
                dialog.reject();
            } )
            .clickButton( "Take theirs" );

        openUrl->trigger();
        CHECK_FALSE( askedWhileOpen );
        // The dialog is gone and the window system gives the window the focus
        // back (the offscreen platform does not): the window asks now.
        window.mainWindow->activateWindow();
        REQUIRE( answered() );
        CHECK( modals.unexpectedMessageBoxes() == 0 );
        REQUIRE( modals.titles().size() == 2 );
        REQUIRE( modals.messages().size() == 1 );
        CHECK(
            modals.messages()[ 0 ].contains( "Somebody else changed the Team group \"Network\"" ) );
    }
}

// --- The tab of standard input ---

TEST_CASE( "Team Naming Groups reach the Value Names, and a conflict on one is asked",
           "[ui][modal][teamfolder][valuenames]" )
{
    using logsquirl::valuenames::NamingGroup;
    using logsquirl::valuenames::NamingRule;

    const IsolatedGitEnvironment environment;
    if ( !gitInstalled() ) {
        SKIP( "Git is not installed" );
    }
    // The Team groups are the process's own: none are left for other cases.
    struct NoTeamGroupsAfter {
        ~NoTeamGroupsAfter()
        {
            ValueNamesCollection::get().setTeamGroups( {} );
        }
    } noTeamGroupsAfter;

    Team team;
    const auto alice = team.member( "alice" );
    auto shared = NamingGroup::createNewGroup( "Shared" );
    NamingRule rule;
    rule.name = "Mine";
    rule.pattern = "id=(\\d+)";
    shared.setRules( { rule } );
    REQUIRE( publishAndWait( *alice, { PublishRequest::forGroup( shared, GroupAction::Add ) } )
                 .results[ 0 ]
                 .status
             == PublishStatus::Published );
    REQUIRE( settled( *alice ) );

    const auto bob = team.member( "bob" );
    WindowFixture window( bob, team.policy() );
    ModalAnswers modals;

    // The window hands the Team group to the Value Names, last, and Tools ->
    // Value Names shows it as the team's, last of the groups (#997).
    const auto& collection = ValueNamesCollection::get();
    REQUIRE( waitUiState( [ & ] { return collection.teamGroupCount() == 1; } ) );
    REQUIRE( collection.groups().back().id() == shared.id() );
    auto* valueNamesMenu = window.mainWindow->findChild<ValueNamesMenu*>();
    REQUIRE( valueNamesMenu != nullptr );
    REQUIRE( waitUiState( [ & ] {
        valueNamesMenu->populate();
        // The groups end before the separator above Edit Value Names...
        const auto entries = valueNamesMenu->actions();
        return entries.size() >= 3
               && entries[ entries.size() - 3 ]->text() == QStringLiteral( "Shared (Team)" );
    } ) );

    // Bob's edit, made against the group as he loaded it; Alice's meanwhile.
    auto mine = shared;
    rule.pattern = "bob=(\\d+)";
    mine.setRules( { rule } );
    auto request = PublishRequest::forGroup( mine, GroupAction::Change );
    request.baseRevision = bob->namingGroupRevision( shared.id() );
    REQUIRE_FALSE( request.baseRevision.value_or( QString{} ).isEmpty() );
    auto theirs = shared;
    rule.pattern = "alice=(\\d+)";
    theirs.setRules( { rule } );
    REQUIRE( publishAndWait( *alice, { PublishRequest::forGroup( theirs, GroupAction::Change ) } )
                 .results[ 0 ]
                 .status
             == PublishStatus::Published );

    modals.clickButton( "Save mine as a copy" );
    bob->publish( { request } );
    REQUIRE( waitUiState( [ & ] { return modals.unanswered() == 0; }, 60'000 ) );
    REQUIRE( modals.messages().size() == 1 );
    CHECK( modals.messages()[ 0 ].contains( "Somebody else changed the Team group \"Shared\"" ) );
    REQUIRE( waitUiState( [ & ] { return team.serverFiles().size() == 2; }, 30'000 ) );
    REQUIRE( settled( *bob ) );

    // Both versions are Team groups now, theirs and the copy of bob's.
    REQUIRE( waitUiState( [ & ] { return collection.teamGroupCount() == 2; }, 30'000 ) );
    CHECK( collection.groups()[ collection.groups().size() - 2 ].rules()[ 0 ].pattern
           == "alice=(\\d+)" );
    CHECK( collection.groups().back().name() == "Shared (2)" );
    CHECK( collection.groups().back().rules()[ 0 ].pattern == "bob=(\\d+)" );
}

TEST_CASE( "The tab of standard input is named stdin and takes no other tab's name",
           "[ui][modal][stdin]" )
{
    // The window reads from a stream that ends at once, not from the tests' own.
#ifdef Q_OS_WIN
    const char* const nullDevice = "NUL";
#else
    const char* const nullDevice = "/dev/null";
#endif
    REQUIRE( std::freopen( nullDevice, "r", stdin ) != nullptr );

    // A window whose plugins have not loaded: the Log File opens when they do,
    // later than the call that asked for it.
    WindowFixture window;
    const auto dashboardTabs = window.tabArea->count();

    window.mainWindow->openStandardInput();

    REQUIRE( waitUiState( [ & ] { return window.tabArea->count() == dashboardTabs + 1; } ) );
    QStringList titles;
    for ( int i = 0; i < window.tabArea->count(); ++i ) {
        titles << window.tabArea->tabText( i );
    }
    INFO( titles.join( ", " ).toStdString() );
    REQUIRE( titles.count( "stdin" ) == 1 );
    // The tab that was in front keeps its own name: nothing was renamed, one tab came.
    CHECK( titles.size() == dashboardTabs + 1 );
    auto* stdinTab = qobject_cast<CrawlerWidget*>( window.tabArea->currentWidget() );
    REQUIRE( stdinTab != nullptr );
    CHECK( window.tabArea->tabText( window.tabArea->currentIndex() ) == "stdin" );
    CHECK( window.tabArea->tabToolTip( window.tabArea->currentIndex() )
               .startsWith( "Standard input" ) );

    // The spool is gone after a restart, so the Session does not save it: no
    // stdin tab and no error comes back (#570). Quitting saves every window.
    const auto spoolPath = window.session->getFilename( stdinTab );
    REQUIRE_FALSE( spoolPath.isEmpty() );
    window.session->setExitRequested( true );
    window.mainWindow->close();
    window.session->setExitRequested( false );
    const auto saved = SessionInfo::get().openFiles( "Main" );
    CHECK( std::none_of( saved.cbegin(), saved.cend(), [ &spoolPath ]( const auto& file ) {
        return file.fileName == spoolPath;
    } ) );
}

TEST_CASE( "A window closed right after opening a followed Log File leaves its tab alone",
           "[ui][modal][follow]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "followed.log" );
    REQUIRE( writeFile( path, "first line\nsecond line\n" ) );

    WindowFixture window;
    REQUIRE( waitUiState( [ & ] { return window.plugins->isLoaded(); }, 5000 ) );
    REQUIRE( window.session->watchPolicy().anyWatchEnabled() );

    // Opening a followed Log File follows its tab; the window, and with it the
    // tab, goes before the event loop runs again. The sanitizer jobs report a
    // call still queued for the tab if it reaches the freed tab (#607).
    window.mainWindow->loadInitialFile( path, true );
    REQUIRE_FALSE( window.mainWindow->findChildren<CrawlerWidget*>().isEmpty() );
    window.mainWindow.reset();
    QTest::qWait( 50 );
}

// --- Log Files from an archive and from a URL ---

namespace {

// Answers what opening an archive or a URL shows once it is under way: the
// progress, which closes itself when it is done.
std::function<void( QDialog& )> answerProgress()
{
    return
        []( QDialog& modal ) { waitUiState( [ &modal ] { return !modal.isVisible(); }, 30'000 ); };
}

// Has the window pick `member` of an archive of several files where the user
// would pick it in the file dialog, which the tests do not open: Qt's file
// dialog races with itself under ThreadSanitizer (#634).
void pickArchiveMember( MainWindow& window, const QString& member )
{
    window.setArchiveMemberChooser( [ member ]( QWidget*, const QString& directory ) {
        return QStringList{ QDir( directory ).filePath( member ) };
    } );
}

// The Log Files of the tabs of a window, by their paths.
std::vector<CrawlerWidget*> logFileTabs( const WindowFixture& window )
{
    std::vector<CrawlerWidget*> crawlers;
    for ( const auto index : window.tabArea->logFileTabs() ) {
        crawlers.push_back( qobject_cast<CrawlerWidget*>( window.tabArea->widget( index ) ) );
    }
    return crawlers;
}

} // namespace

// A Log File decompressed from an archive is saved with the archive and the
// member picked in it, and a restart decompresses the archive again. One
// downloaded from a URL is a Transient Log File: it is not saved, so a start
// never fetches anything unasked (#596).
TEST_CASE( "A Log File from an archive comes back after a restart, one from a URL does not",
           "[ui][modal][session][archive]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const QByteArray logLines = "first Log Line\nsecond Log Line\n";
    const auto zipPath = directory.filePath( "logs.zip" );
    {
        KZip zip( zipPath );
        REQUIRE( zip.open( QIODevice::WriteOnly ) );
        REQUIRE( zip.writeFile( "app.log", logLines ) );
        REQUIRE( zip.writeFile( "other.log", "another Log File\n" ) );
        zip.close();
    }
    const auto gzPath = directory.filePath( "single.log.gz" );
    {
        KCompressionDevice gz( gzPath, KCompressionDevice::GZip );
        REQUIRE( gz.open( QIODevice::WriteOnly ) );
        REQUIRE( gz.write( logLines ) == logLines.size() );
    }
    const auto remotePath = directory.filePath( "remote.log" );
    REQUIRE( writeFile( remotePath, logLines ) );

    {
        WindowFixture window;

        // The member of the archive of several, then the compressed single
        // file; each is extracted once the user said so.
        for ( const auto& [ archive, member ] : { std::pair{ zipPath, QStringLiteral( "app.log" ) },
                                                  std::pair{ gzPath, QString{} } } ) {
            const auto tabsBefore = logFileTabs( window ).size();
            ModalAnswers modals;
            modals.click( QMessageBox::Yes ).answerWith( answerProgress() );
            pickArchiveMember( *window.mainWindow, member );
            window.mainWindow->loadInitialFile( archive, false );
            REQUIRE( waitUiState( [ & ] { return logFileTabs( window ).size() > tabsBefore; } ) );
            CHECK( modals.unexpectedMessageBoxes() == 0 );
        }

        // Downloaded, from a URL the file dialog would not take.
        {
            const auto tabsBefore = logFileTabs( window ).size();
            ModalAnswers modals;
            modals.inputText( QUrl::fromLocalFile( remotePath ).toString() )
                .answerWith( answerProgress() );
            auto* openUrl
                = actionNamed( *window.mainWindow, logsquirl::mainwindow::action::openUrlText );
            REQUIRE( openUrl != nullptr );
            openUrl->trigger();
            REQUIRE( waitUiState( [ & ] { return logFileTabs( window ).size() > tabsBefore; } ) );
            CHECK( modals.unexpectedMessageBoxes() == 0 );
        }

        const auto tabs = logFileTabs( window );
        REQUIRE( tabs.size() == 3 );
        for ( auto* tab : tabs ) {
            REQUIRE( waitUiState( [ tab ] { return tab->state().lineCount.get() > 0; } ) );
        }
        const auto downloadedPath = window.session->getFilename( tabs.back() );

        // Quitting saves every window.
        window.session->setExitRequested( true );
        window.mainWindow->close();
        window.session->setExitRequested( false );

        const auto saved = SessionInfo::get().openFiles( "Main" );
        REQUIRE( saved.size() == 2 );
        CHECK( saved[ 0 ].archiveMember == ArchiveMember{ zipPath, { "app.log" } } );
        CHECK( saved[ 1 ].archiveMember == ArchiveMember{ gzPath, { QString{} } } );
        CHECK( std::none_of( saved.cbegin(), saved.cend(), [ & ]( const auto& file ) {
            return file.fileName == downloadedPath;
        } ) );
    }

    // The next start: the temporary files are gone with the window.
    WindowFixture restarted;
    ModalAnswers modals;
    restarted.mainWindow->reloadSession();
    // The archives decompress in the background, one after the other (#610).
    REQUIRE( waitUiState( [ & ] { return logFileTabs( restarted ).size() == 2; } ) );
    const auto tabs = logFileTabs( restarted );
    for ( auto* tab : tabs ) {
        REQUIRE( waitUiState( [ tab ] { return tab->state().lineCount.get() == 2; } ) );
    }
    CHECK_FALSE( modals.seen() );
}

// A compressed Log File that expands past the decompression budget is not
// opened; the message names the budget and where to raise it (#816).
TEST_CASE( "A Log File past the decompression budget is refused with the budget named",
           "[ui][modal][archive][budget]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto gzPath = directory.filePath( "huge.log.gz" );
    {
        KCompressionDevice gz( gzPath, KCompressionDevice::GZip );
        REQUIRE( gz.open( QIODevice::WriteOnly ) );
        const QByteArray expanding( 4 * 1024 * 1024, 'x' );
        REQUIRE( gz.write( expanding ) == expanding.size() );
    }

    WindowFixture window;
    auto policies = testSettingsPolicies();
    policies.fileAccess.decompressionBudgetBytes = 2 * 1024 * 1024;
    window.session->applyPolicies( policies );

    // The question, the progress -- which may be gone before it is seen, a
    // few KB stopping at once -- and the warning.
    ModalAnswers modals;
    modals.click( QMessageBox::Yes ).answerWith( [ &modals ]( QDialog& modal ) {
        if ( auto* box = qobject_cast<QMessageBox*>( &modal ) ) {
            box->done( QMessageBox::Ok );
            return;
        }
        answerProgress()( modal );
        modals.click( QMessageBox::Ok );
    } );
    window.mainWindow->loadInitialFile( gzPath, false );
    REQUIRE( waitUiState( [ & ] { return modals.messages().size() >= 2; } ) );

    CHECK( logFileTabs( window ).empty() );
    const auto& message = modals.messages().back();
    CAPTURE( message.toStdString() );
    CHECK( message.contains( "2 MB" ) );
    CHECK( message.contains( "Preferences" ) );
    CHECK( message.contains( "File" ) );
    CHECK( message.contains( "Archives" ) );
}

// A file picked from the extraction folder through the file dialog opens only
// when it is a regular file inside that folder, with the check a member
// chosen by name gets (#815): a link planted there is refused, so its target
// is never opened (#847).
#ifndef Q_OS_WIN
// QFile::link makes a shortcut on Windows, which is no link to the dialog.
TEST_CASE( "A link picked from an archive's extraction folder is refused", "[ui][modal][archive]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto zipPath = directory.filePath( "logs.zip" );
    {
        KZip zip( zipPath );
        REQUIRE( zip.open( QIODevice::WriteOnly ) );
        REQUIRE( zip.writeFile( "app.log", "first Log Line\nsecond Log Line\n" ) );
        REQUIRE( zip.writeFile( "other.log", "another Log File\n" ) );
        zip.close();
    }
    const auto secretPath = directory.filePath( "secret.log" );
    REQUIRE( writeFile( secretPath, "the user's own file\n" ) );

    WindowFixture window;
    ModalAnswers modals;
    modals.click( QMessageBox::Yes ).answerWith( answerProgress() );
    // Where the user would pick in the file dialog: a link to the user's own
    // file, planted in the extraction folder.
    bool picked = false;
    window.mainWindow->setArchiveMemberChooser( [ & ]( QWidget*, const QString& extracted ) {
        const auto link = QDir( extracted ).filePath( "link.log" );
        REQUIRE( QFile::link( secretPath, link ) );
        picked = true;
        return QStringList{ link };
    } );
    window.mainWindow->loadInitialFile( zipPath, false );
    REQUIRE( waitUiState( [ & ] { return picked; } ) );
    // A tab would open once the event loop turns.
    QTest::qWait( 500 );

    CHECK( logFileTabs( window ).empty() );
    CHECK( modals.unexpectedMessageBoxes() == 0 );
}

// Opening a named pipe blocks until something writes to it, which froze the
// window (#1086). It is refused before anything opens it, with a message and
// no offer to report an issue; one that took an open Log File's name is met in
// the engine.
TEST_CASE( "A named pipe is refused with a message and opens no tab", "[ui][modal][notseekable]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const auto path = directory.filePath( "stream.log" );

    WindowFixture window;
    ModalAnswers modals;

    SECTION( "asked for by name" )
    {
        REQUIRE( ::mkfifo( QFile::encodeName( path ).constData(), 0600 ) == 0 );
        modals.click( QMessageBox::Ok );
        window.mainWindow->loadInitialFile( path, false );
    }

    SECTION( "found under the name of an open Log File as it is reloaded" )
    {
        REQUIRE( writeFile( path, "first Log Line\nsecond Log Line\n" ) );
        window.mainWindow->loadInitialFile( path, false );
        REQUIRE( waitUiState( [ & ] {
            const auto tabs = logFileTabs( window );
            return tabs.size() == 1 && tabs.front()->hasLoaded();
        } ) );
        REQUIRE( QFile::remove( path ) );
        REQUIRE( ::mkfifo( QFile::encodeName( path ).constData(), 0600 ) == 0 );
        modals.click( QMessageBox::Ok );
        logFileTabs( window ).front()->reload();
    }

    REQUIRE( waitUiState( [ & ] { return modals.unanswered() == 0; } ) );
    REQUIRE( waitUiState( [ & ] { return logFileTabs( window ).empty(); } ) );
    REQUIRE( modals.messages().size() == 1 );
    const auto message = modals.messages().front();
    CAPTURE( message.toStdString() );
    CHECK( message.contains( "stream.log" ) );
    CHECK( message.contains( "not a regular file" ) );
    CHECK( modals.unexpectedMessageBoxes() == 0 );
}
#endif

namespace {

QStringList recentFiles()
{
    QStringList files;
    for ( const auto& file : RecentFiles::getSynced().recentFiles() ) {
        files.append( QDir::fromNativeSeparators( file ) );
    }
    return files;
}

void forgetRecentFiles()
{
    auto& recent = RecentFiles::getSynced();
    recent.removeAll();
    recent.save();
}

} // namespace

// The temporary path a Log File from an archive is read from is gone after a
// restart, which decompresses the archive again into another. The recent files
// keep the archive instead, and the tab's name and group are stored by the
// archive and its member, so that the tab keeps them across the restart (#609).
TEST_CASE( "A Log File from an archive is known by its archive to the recent files, tab names "
           "and tab groups",
           "[ui][modal][session][archive]" )
{
    QTemporaryDir directory;
    REQUIRE( directory.isValid() );
    const QByteArray logLines = "first Log Line\nsecond Log Line\n";
    const auto zipPath = directory.filePath( "logs.zip" );
    {
        KZip zip( zipPath );
        REQUIRE( zip.open( QIODevice::WriteOnly ) );
        REQUIRE( zip.writeFile( "app.log", logLines ) );
        REQUIRE( zip.writeFile( "other.log", "another Log File\n" ) );
        zip.close();
    }
    const auto gzPath = directory.filePath( "single.log.gz" );
    {
        KCompressionDevice gz( gzPath, KCompressionDevice::GZip );
        REQUIRE( gz.open( QIODevice::WriteOnly ) );
        REQUIRE( gz.write( logLines ) == logLines.size() );
    }
    const auto zipKey = ArchiveMember{ zipPath, { "app.log" } }.key();
    const auto gzKey = ArchiveMember{ gzPath, { QString{} } }.key();

    auto& groups = TabGroupInfo::getSynced();
    const auto groupId
        = groups.addGroup( QStringLiteral( "Group 609" ), QColor( 0x60, 0x90, 0x09 ) );
    groups.save();
    auto& config = Configuration::get();
    const auto confirmTabClose = config.confirmTabClose();
    config.setConfirmTabClose( false );
    forgetRecentFiles();

    const auto tempPathsOf = []( const WindowFixture& window ) {
        QStringList paths;
        for ( auto* tab : logFileTabs( window ) ) {
            paths.append( QDir::fromNativeSeparators( window.session->getFilename( tab ) ) );
        }
        return paths;
    };

    {
        WindowFixture window;
        for ( const auto& [ archive, member ] : { std::pair{ zipPath, QStringLiteral( "app.log" ) },
                                                  std::pair{ gzPath, QString{} } } ) {
            const auto tabsBefore = logFileTabs( window ).size();
            ModalAnswers modals;
            modals.click( QMessageBox::Yes ).answerWith( answerProgress() );
            pickArchiveMember( *window.mainWindow, member );
            window.mainWindow->loadInitialFile( archive, false );
            REQUIRE( waitUiState( [ & ] { return logFileTabs( window ).size() > tabsBefore; } ) );
            CHECK( modals.unexpectedMessageBoxes() == 0 );
        }
        const auto tabs = logFileTabs( window );
        REQUIRE( tabs.size() == 2 );
        for ( auto* tab : tabs ) {
            REQUIRE( waitUiState( [ tab ] { return tab->state().lineCount.get() > 0; } ) );
        }

        // Opening them listed the archives, never the temporary paths.
        const auto recent = recentFiles();
        CHECK( recent.contains( zipPath ) );
        CHECK( recent.contains( gzPath ) );
        for ( const auto& tempPath : tempPathsOf( window ) ) {
            CHECK_FALSE( recent.contains( tempPath ) );
        }

        const auto indices = window.tabArea->logFileTabs();
        window.tabArea->renameTab( indices[ 0 ], QStringLiteral( "Renamed 609" ) );
        window.tabArea->addTabToGroup( indices[ 1 ], groupId );
        CHECK( TabNameMapping::getSynced().tabName( zipKey ) == QStringLiteral( "Renamed 609" ) );
        CHECK( TabGroupInfo::getSynced().groupForTab( gzKey )->id == groupId );

        // Quitting saves every window.
        window.session->setExitRequested( true );
        window.mainWindow->close();
        window.session->setExitRequested( false );
    }
    forgetRecentFiles();

    // The next start: the archives are decompressed into new temporary paths.
    WindowFixture restarted;
    ModalAnswers modals;
    restarted.mainWindow->reloadSession();
    // The archives decompress in the background, one after the other (#610).
    REQUIRE( waitUiState( [ & ] { return logFileTabs( restarted ).size() == 2; } ) );
    const auto tabs = logFileTabs( restarted );
    for ( auto* tab : tabs ) {
        REQUIRE( waitUiState( [ tab ] { return tab->state().lineCount.get() == 2; } ) );
    }
    CHECK_FALSE( modals.seen() );

    const auto indices = restarted.tabArea->logFileTabs();
    CHECK( restarted.tabArea->tabText( indices[ 0 ] ) == QStringLiteral( "Renamed 609" ) );
    const auto group = restarted.tabArea->groupOfTab( indices[ 1 ] );
    REQUIRE( group.has_value() );
    CHECK( group->id == groupId );

    // Closing them by hand lists the archives again, never the temporary paths.
    const auto tempPaths = tempPathsOf( restarted );
    Q_EMIT restarted.tabArea->tabCloseRequested( indices[ 1 ] );
    Q_EMIT restarted.tabArea->tabCloseRequested( indices[ 0 ] );
    REQUIRE( restarted.tabArea->logFileTabs().isEmpty() );
    const auto recent = recentFiles();
    CHECK( recent.contains( zipPath ) );
    CHECK( recent.contains( gzPath ) );
    for ( const auto& tempPath : tempPaths ) {
        CHECK_FALSE( recent.contains( tempPath ) );
    }

    // Leave the settings store as it was.
    TabNameMapping::getSynced().setTabName( zipKey, {} ).save();
    TabGroupInfo::getSynced().removeGroup( groupId ).save();
    forgetRecentFiles();
    config.setConfirmTabClose( confirmTabClose );
}

// --- The time dialogs ---

namespace {

struct TimedLogFile {
    TimedLogFile()
    {
        REQUIRE( directory.isValid() );
        path = directory.filePath( "timed.log" );
        REQUIRE( writeFile( path, timestampedLogLines() ) );
    }

    QTemporaryDir directory;
    QString path;
};

// Waits until the actions that need a Timestamp are there for the Log File.
void waitForTimeActions( const MainWindow& window )
{
    auto* goTo = actionNamed( window, logsquirl::mainwindow::action::goToTimestampText );
    REQUIRE( goTo != nullptr );
    REQUIRE( waitUiState( [ & ] { return goTo->isEnabled(); }, 30'000 ) );
}

} // namespace

TEST_CASE( "The time dialogs move to a time and limit the search to it", "[ui][modal][time]" )
{
    TimedLogFile file;
    WindowFixture window;
    auto* crawler = window.open( file.path );
    waitForTimeActions( *window.mainWindow );
    CrawlerState state{ *crawler, *window.session };
    ModalAnswers modals;
    const auto trigger = [ & ]( const char* text ) {
        auto* action = actionNamed( *window.mainWindow, text );
        REQUIRE( action != nullptr );
        REQUIRE( action->isEnabled() );
        action->trigger();
    };
    const auto wholeFile = std::pair{ state.searchStart(), state.searchEnd() };

    SECTION( "Go to timestamp selects the first line at or after the time" )
    {
        modals.inputText( "12:10:00" );
        trigger( logsquirl::mainwindow::action::goToTimestampText );
        REQUIRE( waitUiState( [ & ] { return modals.unanswered() == 0; }, 10'000 ) );
        CHECK( modals.unexpectedMessageBoxes() == 0 );
        // 12:10:00 is line 60 (ten seconds a line, from 12:00:00).
        REQUIRE( waitUiState( [ & ] { return state.currentLine().get() == 60; }, 10'000 ) );
    }

    SECTION( "Go to timestamp before the first line says so and goes to the first line" )
    {
        modals.inputText( "11:00:00" ).click( QMessageBox::Ok );
        trigger( logsquirl::mainwindow::action::goToTimestampText );
        // The lookup runs in the background: the answer comes a moment later.
        REQUIRE( waitUiState( [ & ] { return modals.messages().size() == 1; }, 10'000 ) );
        CHECK( modals.messages()[ 0 ].contains( "before the first timestamp" ) );
    }

    SECTION( "Go to timestamp with text that is no time says so" )
    {
        modals.inputText( "not a time" ).click( QMessageBox::Ok );
        trigger( logsquirl::mainwindow::action::goToTimestampText );
        // The lookup runs in the background: the answer comes a moment later.
        REQUIRE( waitUiState( [ & ] { return modals.messages().size() == 1; }, 10'000 ) );
        CHECK( modals.messages()[ 0 ].contains( "is not a time" ) );
    }

    SECTION( "Cancelling the dialog changes nothing" )
    {
        modals.cancelInput();
        trigger( logsquirl::mainwindow::action::goToTimestampText );
        REQUIRE( waitUiState( [ & ] { return modals.unanswered() == 0; }, 10'000 ) );
        CHECK( state.currentLine().get() == 0 );
    }

    SECTION( "Set search limits to a time range takes two times" )
    {
        modals.inputText( "12:10:00" ).inputText( "12:20:00" );
        trigger( logsquirl::mainwindow::action::searchLimitsTimeRangeText );
        REQUIRE( waitUiState( [ & ] { return state.searchEnd().get() == 120; }, 10'000 ) );
        CHECK( modals.unanswered() == 0 );
        CHECK( modals.unexpectedMessageBoxes() == 0 );
        CHECK( state.searchStart().get() == 60 );
    }

    SECTION( "Set search limits to a time range after the end of the file says so" )
    {
        modals.inputText( "13:00:00" ).inputText( "13:10:00" ).click( QMessageBox::Ok );
        trigger( logsquirl::mainwindow::action::searchLimitsTimeRangeText );
        // The lookup runs in the background: the answer comes a moment later.
        REQUIRE( waitUiState( [ & ] { return modals.messages().size() == 1; }, 10'000 ) );
        CHECK( modals.messages()[ 0 ].contains( "after the last timestamp" ) );
        CHECK( state.searchStart() == wholeFile.first );
        CHECK( state.searchEnd() == wholeFile.second );
    }

    SECTION( "Set search limits around the current line takes minutes before and after" )
    {
        // Get to line 150 (12:25:00) first, the way a person would.
        modals.inputText( "12:25:00" );
        trigger( logsquirl::mainwindow::action::goToTimestampText );
        REQUIRE( waitUiState( [ & ] { return state.currentLine().get() == 150; }, 10'000 ) );

        modals.inputInt( 2 );
        trigger( logsquirl::mainwindow::action::searchLimitsAroundLineText );
        REQUIRE( waitUiState( [ & ] { return state.searchEnd().get() == 162; }, 10'000 ) );
        CHECK( modals.unanswered() == 0 );
        // Two minutes are twelve lines, each way.
        CHECK( state.searchStart().get() == 138 );
    }
}

TEST_CASE( "Go to timestamp in a sorted Table View selects the Row of the Log Line",
           "[ui][modal][time][sortorder]" )
{
    TimedLogFile file;
    WindowFixture window;
    auto* crawler = window.open( file.path );
    waitForTimeActions( *window.mainWindow );
    CrawlerState state{ *crawler, *window.session };
    ModalAnswers modals;

    auto* toggle = crawler->findChild<QToolButton*>( "tableViewToggle" );
    REQUIRE( toggle != nullptr );
    toggle->setChecked( true );
    auto* table = crawler->findChild<LogTableView*>();
    REQUIRE( table != nullptr );
    REQUIRE( waitUiState( [ & ] { return table->model() != nullptr && table->isVisible(); } ) );

    // The first column descending: the Log Lines in another order than
    // their own.
    table->sortBy( LogTableView::SortOrder{ 0, Qt::DescendingOrder } );
    REQUIRE( waitUiState( [ & ] { return table->sortOrder().has_value(); }, 30'000 ) );
    const auto& rows = qobject_cast<const LogFormatTableModel*>( table->model() )->rowMapping();
    const auto rowOf60 = rows.rowOf( 60_lnum );
    REQUIRE( rowOf60.has_value() );
    REQUIRE( *rowOf60 != 60 );

    modals.inputText( "12:10:00" );
    auto* goTo
        = actionNamed( *window.mainWindow, logsquirl::mainwindow::action::goToTimestampText );
    REQUIRE( goTo != nullptr );
    goTo->trigger();

    // 12:10:00 is line 60 (ten seconds a line, from 12:00:00).
    REQUIRE( waitUiState( [ & ] { return state.currentLine().get() == 60; }, 10'000 ) );
    CHECK( modals.unexpectedMessageBoxes() == 0 );
    CHECK( table->selectedLogLines() == logsquirl::vector<LineNumber>{ 60_lnum } );
    CHECK( table->currentIndex().row() == *rowOf60 );
}

TEST_CASE( "A Log File truncated while a time dialog is open is not read through what it held",
           "[ui][modal][time]" )
{
    TimedLogFile file;
    WindowFixture window;
    auto* crawler = window.open( file.path );
    waitForTimeActions( *window.mainWindow );
    CrawlerState state{ *crawler, *window.session };
    const auto wholeEnd = state.searchEnd();
    ModalAnswers modals;

    // While the first dialog is open the Log File is cut down to something
    // that has no Log Format: the Timestamp reader and the Log Data it read
    // from are gone when the dialog is answered.
    const auto truncate = [ & ] {
        REQUIRE( writeFile( file.path, "nothing to recognize here\n" ) );
        REQUIRE( window.fileWatch->reportChange( file.path ) );
        REQUIRE( waitUiState( [ & ] { return crawler->state().lineCount.get() == 1; }, 60'000 ) );
        REQUIRE( waitUiState(
            [ & ] { return !crawler->state().searchLimitsByTimeUnavailable.isEmpty(); }, 60'000 ) );
    };
    modals.inputText( "12:10:00", truncate ).inputText( "12:20:00" );

    auto* action = actionNamed( *window.mainWindow,
                                logsquirl::mainwindow::action::searchLimitsTimeRangeText );
    REQUIRE( action != nullptr );
    action->trigger();

    // The window is still there, and no limits came out of a reader that was
    // gone: the first dialog's answer ends the path.
    QTest::qWait( 200 );
    CHECK( window.mainWindow->isVisible() );
    CHECK( state.searchStart().get() == 0 );
    CHECK( state.searchEnd().get() <= wholeEnd.get() );
    CHECK_FALSE( action->isEnabled() );
}

// --- The Team Folder buttons of the Highlighters dialog ---

TEST_CASE( "The Highlighters dialog shares and copies and deletes Team sets",
           "[ui][modal][teamfolder]" )
{
    const IsolatedGitEnvironment environment;
    if ( !gitInstalled() ) {
        SKIP( "Git is not installed" );
    }
    const KeepCollection keep;

    Team team;
    const auto alice = team.member( "alice" );
    REQUIRE( publishAndWait( *alice, { PublishRequest::forGroup( highlighterSet( "Theirs" ),
                                                                 GroupAction::Add ) } )
                 .results[ 0 ]
                 .status
             == PublishStatus::Published );
    REQUIRE( settled( *alice ) );

    const auto bob = team.member( "bob" );
    REQUIRE( bob->highlighterGroups().size() == 1 );
    WindowFixture window( bob, team.policy() );
    ModalAnswers modals;
    auto* action
        = actionNamed( *window.mainWindow, logsquirl::mainwindow::action::editHighlightersText );
    REQUIRE( action != nullptr );

    SECTION( "Share with team publishes a set of the user's own; Copy takes a Team set" )
    {
        const auto ownBefore = HighlighterSetCollection::get().highlighterSets().size();
        modals.answerWith( [ & ]( QDialog& dialog ) {
            auto& highlighters = static_cast<HighlightersDialog&>( dialog );
            auto* share = menuActionNamed( dialog, "Share with team" );
            auto* copy = menuActionNamed( dialog, "Copy to my groups" );
            REQUIRE( share != nullptr );
            REQUIRE( copy != nullptr );

            // A set of the user's own, selected.
            auto* sets = highlighters.groupList();
            sets->newButton()->click();
            QCoreApplication::processEvents();
            CHECK( share->isEnabled() );
            REQUIRE( sets->count( GroupList::Section::Team ) == 1 );
            share->trigger();
            CHECK( sets->count( GroupList::Section::Team ) == 2 );

            sets->setCurrent( GroupList::Section::Team, 0 );
            CHECK( copy->isEnabled() );
            copy->trigger();
            highlighters.buttonBox->button( QDialogButtonBox::Ok )->click();
        } );

        QSignalSpy finished( bob.get(), &TeamFolder::publishFinished );
        action->trigger();
        CHECK( modals.unanswered() == 0 );
        REQUIRE( finished.count() + ( finished.wait( 60'000 ) ? 1 : 0 ) >= 1 );
        REQUIRE( settled( *bob ) );
        // The server has the shared set beside theirs.
        REQUIRE( waitUiState( [ & ] { return team.serverFiles().size() == 2; }, 30'000 ) );
        // The user's own sets: the new one, and the copy of the Team set.
        CHECK( HighlighterSetCollection::get().highlighterSets().size() >= ownBefore + 2 );
    }

    SECTION( "Answering No to the question keeps the Team set" )
    {
        modals.answerWith( [ & ]( QDialog& dialog ) {
            auto& highlighters = static_cast<HighlightersDialog&>( dialog );
            auto* sets = highlighters.groupList();
            auto* remove = sets->deleteButton();
            REQUIRE( remove != nullptr );
            REQUIRE( sets->count( GroupList::Section::Team ) == 1 );
            sets->setCurrent( GroupList::Section::Team, 0 );
            remove->click();
            CHECK( sets->count( GroupList::Section::Team ) == 1 );
            highlighters.buttonBox->button( QDialogButtonBox::Cancel )->click();
        } );
        modals.click( QMessageBox::No );

        action->trigger();
        CHECK( modals.unanswered() == 0 );
        CHECK( team.serverFiles().size() == 1 );
        CHECK( bob->highlighterGroups().size() == 1 );
    }

    SECTION( "Delete for the team removes the set for everybody" )
    {
        modals.answerWith( [ & ]( QDialog& dialog ) {
            auto& highlighters = static_cast<HighlightersDialog&>( dialog );
            auto* sets = highlighters.groupList();
            auto* remove = sets->deleteButton();
            REQUIRE( remove != nullptr );
            REQUIRE( sets->count( GroupList::Section::Team ) == 1 );
            sets->setCurrent( GroupList::Section::Team, 0 );
            REQUIRE( remove->isEnabled() );
            remove->click();
            CHECK( sets->count( GroupList::Section::Team ) == 0 );
            highlighters.buttonBox->button( QDialogButtonBox::Ok )->click();
        } );
        // What the dialog asks before it deletes for the whole team.
        modals.click( QMessageBox::Yes );

        QSignalSpy finished( bob.get(), &TeamFolder::publishFinished );
        action->trigger();
        CHECK( modals.unanswered() == 0 );
        REQUIRE( finished.count() + ( finished.wait( 60'000 ) ? 1 : 0 ) >= 1 );
        REQUIRE( settled( *bob ) );
        REQUIRE( waitUiState( [ & ] { return team.serverFiles().isEmpty(); }, 30'000 ) );
        alice->sync();
        REQUIRE( settled( *alice ) );
        CHECK( alice->highlighterGroups().isEmpty() );
    }
}

// --- Test... in the editors of Highlighters and Predefined Filters (#660) ---

TEST_CASE( "Test... in the editors opens the Regex Lab on the tab in front",
           "[ui][modal][regexlab]" )
{
    const KeepCollection keep;
    TimedLogFile file;
    WindowFixture window;
    window.open( file.path );
    ModalAnswers modals;

    // The Lab Test... opened, once it shows a sample of the tab.
    const auto labOver = [ & ]( QWidget& editor ) {
        auto* lab = editor.window()->findChild<RegexLabWindow*>();
        REQUIRE( lab != nullptr );
        REQUIRE( waitUiState( [ & ] { return !lab->result().lines.empty(); }, 10'000 ) );
        return lab;
    };

    SECTION( "The Highlighters dialog" )
    {
        modals.answerWith( [ & ]( QDialog& dialog ) {
            auto& highlighters = static_cast<HighlightersDialog&>( dialog );
            // A set of the user's own, with a Highlighter in it.
            highlighters.groupList()->newButton()->click();
            QCoreApplication::processEvents();
            auto* setEdit = dialog.findChild<HighlighterSetEdit*>();
            REQUIRE( setEdit != nullptr );
            setEdit->addHighlighterButton->click();
            auto* edit = setEdit->findChild<HighlighterEdit*>();
            REQUIRE( waitUiState( [ & ] { return edit->testPatternButton->isEnabled(); } ) );
            edit->patternEdit->clear();
            QTest::keyClicks( edit->patternEdit, "12:0[0-9]" );

            edit->testPatternButton->click();
            auto* lab = labOver( *edit );
            CHECK( lab->sample() != RegexLabWindow::Sample::PastedText );
            CHECK( lab->pattern().pattern == "12:0[0-9]" );
            CHECK( lab->result().matchingLines > 0 );
            lab->close();
            highlighters.buttonBox->button( QDialogButtonBox::Cancel )->click();
        } );
        actionNamed( *window.mainWindow, logsquirl::mainwindow::action::editHighlightersText )
            ->trigger();
        CHECK( modals.unanswered() == 0 );
    }

    SECTION( "The Predefined Filters dialog" )
    {
        modals.answerWith( [ & ]( QDialog& dialog ) {
            auto& filters = static_cast<PredefinedFiltersDialog&>( dialog );
            // A group of the user's own, with a filter in it.
            filters.groupList()->newButton()->click();
            QCoreApplication::processEvents();
            auto* edit = dialog.findChild<PredefinedFilterSetEdit*>();
            REQUIRE( edit != nullptr );
            REQUIRE( waitUiState( [ & ] { return edit->addFilterButton->isEnabled(); } ) );
            edit->addFilterButton->click();
            REQUIRE( edit->filtersListWidget->currentRow()
                     == edit->filtersListWidget->count() - 1 );
            QTest::keyClicks( edit->filterPatternEdit, "12:0" );

            edit->testFilterButton->click();
            auto* lab = labOver( *edit );
            CHECK( lab->sample() != RegexLabWindow::Sample::PastedText );
            CHECK( lab->engine() == window.session->searchPolicy().regexpEngine );
            CHECK( lab->result().matchingLines > 0 );
            lab->close();
            filters.buttonBox->button( QDialogButtonBox::Cancel )->click();
        } );
        actionNamed( *window.mainWindow,
                     logsquirl::mainwindow::action::predefinedFiltersDialogText )
            ->trigger();
        CHECK( modals.unanswered() == 0 );
    }

    // The Labs closed go now, so that no window is left for the next test.
    QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
    CHECK( window.mainWindow->findChildren<RegexLabWindow*>().isEmpty() );
}

// --- Value Count ---

TEST_CASE( "A click on a value of a Value Count searches for it", "[ui][modal][valuecount]" )
{
    // A Log Format of the test's own, with a level field to count.
    QTemporaryDir formats;
    REQUIRE( formats.isValid() );
    REQUIRE( writeFile( formats.filePath( "modal_path.json" ), R"({
        "modal_path_log": {
            "title": "Modal path",
            "regex": { "basic": { "pattern": "^MODAL (?<timestamp>\\d{6}) (?<level>[A-Z]+) (?<body>.*)$" } },
            "timestamp-field": "timestamp",
            "level-field": "level",
            "body-field": "body",
            "value": { "level": { "kind": "string" } },
            "sample": [{ "line": "MODAL 000001 INFO hello" }]
        }
    })" ) );
    TimedLogFile file;
    QByteArray text;
    for ( int i = 0; i < LineCount; ++i ) {
        text += QStringLiteral( "MODAL %1 %2 line %3\n" )
                    .arg( i, 6, 10, QChar( '0' ) )
                    .arg( i % 3 == 0   ? "INFO"
                          : i % 3 == 1 ? "WARN"
                                       : "ERROR" )
                    .arg( i )
                    .toUtf8();
    }
    REQUIRE( writeFile( file.path, text ) );
    auto catalog = std::make_shared<LogFormatCatalog>( formats.path() );
    catalog->rebuild();

    WindowFixture window( {}, {}, std::make_shared<FakeFileWatch>(), catalog );
    auto* crawler = window.open( file.path );
    REQUIRE( waitUiState( [ & ] { return crawler->state().goToTimestampUnavailable.isEmpty(); },
                          30'000 ) );
    CrawlerState state{ *crawler, *window.session };

    auto* chart = crawler->findChild<ChartPanel*>();
    REQUIRE( chart != nullptr );
    // What the Table View's "count values" does: the panel opens, and counts.
    showUntilExposed( *chart );
    chart->countFieldValues( "level" );
    // The panel is given room to lay its rows out.
    window.mainWindow->resize( 1200, 900 );
    auto sizes = crawler->sizes();
    for ( int i = 0; i < sizes.size(); ++i ) {
        sizes[ i ] = i == crawler->indexOf( chart ) ? 500 : 50;
    }
    crawler->setSizes( sizes );
    QTest::qWait( 100 );

    // The tab lists the values, most frequent first: "info", "warn" and
    // "error" 100 times each.
    QAbstractItemView* view = nullptr;
    REQUIRE( waitUiState(
        [ & ] {
            for ( auto* candidate : chart->findChildren<QAbstractItemView*>() ) {
                // The table's own headers are item views of the same model.
                if ( !qobject_cast<QHeaderView*>( candidate ) && candidate->model()
                     && candidate->model()->rowCount() == 3 ) {
                    view = candidate;
                }
            }
            return view != nullptr;
        },
        30'000 ) );

    const auto index = view->model()->index( 1, 0 );
    const auto value = index.data().toString();
    REQUIRE_FALSE( value.isEmpty() );
    REQUIRE( view->viewport()->isVisible() );
    view->scrollTo( index );
    QTest::mouseClick( view->viewport(), Qt::LeftButton, Qt::NoModifier,
                       view->visualRect( index ).center() );

    waitUiState( [ & ] { return state.searchText() == value; }, 3000 );
    INFO( "value " << value.toStdString() << " search " << state.searchText().toStdString() );
    REQUIRE( state.searchText() == value );
}
