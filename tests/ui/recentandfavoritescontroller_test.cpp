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

// The recent files and favorites of a window without the window (#1087): the
// controller fills menus of the test's own, is told which Log File is in
// front, and asks for a file to be opened with a signal.

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPixmap>
#include <QSignalSpy>
#include <QStringList>
#include <QTemporaryDir>
#include <QTranslator>
#include <QWidget>

#include "favoritefiles.h"
#include "modal_answers.h"
#include "recentandfavoritescontroller.h"
#include "recentfiles.h"

namespace {

QStringList storedRecentFiles()
{
    return RecentFiles::getSynced().recentFiles();
}

QStringList storedFavorites()
{
    QStringList paths;
    for ( const auto& file : FavoriteFiles::getSynced().favorites() ) {
        paths.append( file.fullPath() );
    }
    return paths;
}

/// Both stores are empty at its start and at its end.
class EmptyStores {
public:
    EmptyStores()
        : shownRecentFiles_( RecentFiles::getSynced().filesHistoryMaxItems() )
    {
        clear();
    }
    ~EmptyStores()
    {
        RecentFiles::get().setFilesHistoryMaxItems( shownRecentFiles_ );
        clear();
    }
    EmptyStores( const EmptyStores& ) = delete;
    EmptyStores& operator=( const EmptyStores& ) = delete;

private:
    static void clear()
    {
        auto& recentFiles = RecentFiles::get();
        recentFiles.removeAll();
        recentFiles.save();

        auto& favorites = FavoriteFiles::getSynced();
        for ( const auto& file : favorites.favorites() ) {
            favorites.remove( file.fullPath() );
        }
        favorites.save();
    }

    int shownRecentFiles_;
};

/// The controller with menus of the test's own, and two files that exist.
struct Fixture {
    Fixture()
    {
        REQUIRE( directory.isValid() );
        for ( const auto& path : { first, second } ) {
            QFile file( path );
            REQUIRE( file.open( QIODevice::WriteOnly ) );
        }
        controller.addRecentFilesMenuTo( fileMenu );
        controller.addFavoritesMenuTo( menuBar );
        controller.readStored();
    }

    QMenu* recentFilesMenu() const
    {
        return fileMenu.actions().constFirst()->menu();
    }

    QMenu* favoritesMenu() const
    {
        return menuBar.actions().constFirst()->menu();
    }

    QAction* clearList() const
    {
        return recentFilesMenu()->actions().constLast();
    }

    QAction* addToFavorites() const
    {
        return favoritesMenu()->actions().at( 0 );
    }

    QAction* removeFromFavorites() const
    {
        return favoritesMenu()->actions().at( 1 );
    }

    /// The entries of a menu made from a file, as shown.
    static QList<QAction*> fileEntries( const QMenu& menu )
    {
        QList<QAction*> entries;
        for ( auto* action : menu.actions() ) {
            if ( action->isVisible() && !action->data().toString().isEmpty() ) {
                entries.append( action );
            }
        }
        return entries;
    }

    static QStringList paths( const QList<QAction*>& entries )
    {
        QStringList paths;
        for ( const auto* entry : entries ) {
            paths.append( entry->data().toString() );
        }
        return paths;
    }

    QStringList shownRecentFiles() const
    {
        return paths( fileEntries( *recentFilesMenu() ) );
    }

    QStringList shownFavorites() const
    {
        return paths( fileEntries( *favoritesMenu() ) );
    }

    EmptyStores stores;
    QTemporaryDir directory;
    QString first = directory.filePath( "first.log" );
    QString second = directory.filePath( "second.log" );
    QString missing = directory.filePath( "missing.log" );

    QWidget parent;
    QMenu fileMenu;
    QMenuBar menuBar;
    RecentAndFavoritesController controller{ &parent };
    QSignalSpy openRequests{ &controller, &RecentAndFavoritesController::openFileRequested };
};

/// Names what the controller names, in brackets.
class BracketsTranslator : public QTranslator {
public:
    bool isEmpty() const override
    {
        return false;
    }

    QString translate( const char* context, const char* sourceText, const char*,
                       int ) const override
    {
        return QByteArray( context ).startsWith( "logsquirl::mainwindow::" )
                   ? QStringLiteral( "[%1]" ).arg( QString::fromUtf8( sourceText ) )
                   : QString{};
    }
};

} // namespace

SCENARIO( "The recent files are listed newest first and stored", "[ui][recentandfavorites]" )
{
    GIVEN( "no recent files" )
    {
        Fixture fixture;

        THEN( "Open Recent is disabled" )
        {
            CHECK( fixture.recentFilesMenu()->title() == "Open Recent" );
            CHECK_FALSE( fixture.recentFilesMenu()->isEnabled() );
            CHECK( fixture.shownRecentFiles().isEmpty() );
        }

        WHEN( "two files are added" )
        {
            fixture.controller.addRecentFile( fixture.first );
            fixture.controller.addRecentFile( fixture.second );

            THEN( "the menu lists them with their mnemonics, and they are stored" )
            {
                const QStringList newestFirst{ fixture.second, fixture.first };
                CHECK( fixture.recentFilesMenu()->isEnabled() );
                CHECK( fixture.shownRecentFiles() == newestFirst );
                CHECK( storedRecentFiles() == newestFirst );
                const auto entries = Fixture::fileEntries( *fixture.recentFilesMenu() );
                CHECK( entries.at( 0 )->text() == "&1 second.log" );
                CHECK( entries.at( 1 )->text() == "&2 first.log" );
            }

            AND_WHEN( "the first is added again" )
            {
                fixture.controller.addRecentFile( fixture.first );

                THEN( "it moves to the front" )
                {
                    CHECK( fixture.shownRecentFiles()
                           == QStringList{ fixture.first, fixture.second } );
                }
            }

            AND_WHEN( "Clear List is chosen" )
            {
                fixture.clearList()->trigger();

                THEN( "none is left" )
                {
                    CHECK_FALSE( fixture.recentFilesMenu()->isEnabled() );
                    CHECK( fixture.shownRecentFiles().isEmpty() );
                    CHECK( storedRecentFiles().isEmpty() );
                }
            }
        }

        WHEN( "there are more files than the setting shows" )
        {
            for ( auto i = 0; i < 12; ++i ) {
                // The store drops files that do not exist.
                QFile file( fixture.directory.filePath( QString( "%1.log" ).arg( i ) ) );
                REQUIRE( file.open( QIODevice::WriteOnly ) );
                fixture.controller.addRecentFile( file.fileName() );
            }
            RecentFiles::get().setFilesHistoryMaxItems( 10 );
            fixture.controller.updateRecentFiles();

            THEN( "that many are shown, the tenth with a letter" )
            {
                const auto entries = Fixture::fileEntries( *fixture.recentFilesMenu() );
                REQUIRE( entries.size() == 10 );
                CHECK( entries.at( 8 )->text() == "&9 3.log" );
                CHECK( entries.at( 9 )->text() == "&a 2.log" );
            }
        }
    }
}

SCENARIO( "A recent file is opened, or removed once it cannot be read", "[ui][recentandfavorites]" )
{
    GIVEN( "a recent file that is gone, and one that is there" )
    {
        Fixture fixture;
        fixture.controller.addRecentFile( fixture.first );
        fixture.controller.addRecentFile( fixture.missing );
        const auto entries = Fixture::fileEntries( *fixture.recentFilesMenu() );
        REQUIRE( entries.size() == 2 );
        ModalAnswers modals;

        WHEN( "the one that is there is chosen" )
        {
            entries.at( 1 )->trigger();

            THEN( "it is asked to be opened, without a question" )
            {
                REQUIRE( fixture.openRequests.size() == 1 );
                CHECK( fixture.openRequests.at( 0 ).at( 0 ).toString() == fixture.first );
                CHECK_FALSE( modals.seen() );
            }
        }

        WHEN( "the one that is gone is chosen and the question answered Yes" )
        {
            modals.click( QMessageBox::Yes );
            entries.at( 0 )->trigger();

            THEN( "it is removed and nothing opens" )
            {
                CHECK( modals.unanswered() == 0 );
                CHECK( modals.messages().constFirst().contains( "missing.log" ) );
                CHECK( fixture.openRequests.isEmpty() );
                CHECK( fixture.shownRecentFiles() == QStringList{ fixture.first } );
                CHECK( storedRecentFiles() == QStringList{ fixture.first } );
            }
        }

        WHEN( "the one that is gone is chosen and the question answered No" )
        {
            modals.click( QMessageBox::No );
            entries.at( 0 )->trigger();

            THEN( "it stays" )
            {
                CHECK( modals.unanswered() == 0 );
                CHECK( fixture.openRequests.isEmpty() );
                CHECK( storedRecentFiles() == QStringList{ fixture.missing, fixture.first } );
            }
        }
    }
}

SCENARIO( "The star adds the Log File in front to the favorites and removes it",
          "[ui][recentandfavorites]" )
{
    GIVEN( "no favorites" )
    {
        Fixture fixture;
        auto* star = fixture.controller.toggleFavoriteAction();

        THEN( "without a Log File in front there is nothing to add or remove" )
        {
            CHECK( fixture.favoritesMenu()->title() == "F&avorites" );
            CHECK_FALSE( star->isEnabled() );
            CHECK_FALSE( fixture.addToFavorites()->isEnabled() );
            CHECK_FALSE( fixture.removeFromFavorites()->isEnabled() );
        }

        WHEN( "a Log File is in front" )
        {
            fixture.controller.setCurrentFile( fixture.first );

            THEN( "it can be added" )
            {
                CHECK( star->isEnabled() );
                CHECK( star->text() == "Add to Favorites" );
                CHECK( fixture.addToFavorites()->isEnabled() );
            }

            AND_WHEN( "the menu's entry is chosen" )
            {
                const auto outline = star->icon().pixmap( 16 ).toImage();
                REQUIRE_FALSE( outline.isNull() );
                fixture.addToFavorites()->trigger();

                THEN( "it is a favorite, and the star offers to remove it" )
                {
                    CHECK( fixture.shownFavorites() == QStringList{ fixture.first } );
                    CHECK( storedFavorites() == QStringList{ fixture.first } );
                    CHECK( star->isEnabled() );
                    CHECK( star->text() == "Remove from Favorites..." );
                    CHECK( star->icon().pixmap( 16 ).toImage() != outline );
                    CHECK_FALSE( fixture.addToFavorites()->isEnabled() );
                    CHECK( fixture.removeFromFavorites()->isEnabled() );
                }

                AND_WHEN( "the star is clicked" )
                {
                    star->trigger();

                    THEN( "it is no favorite any more" )
                    {
                        CHECK( fixture.shownFavorites().isEmpty() );
                        CHECK( storedFavorites().isEmpty() );
                        CHECK( star->text() == "Add to Favorites" );
                    }
                }

                AND_WHEN( "another Log File comes to the front" )
                {
                    fixture.controller.setCurrentFile( fixture.second );

                    THEN( "the star offers to add that one" )
                    {
                        CHECK( star->text() == "Add to Favorites" );
                        CHECK( fixture.addToFavorites()->isEnabled() );
                    }
                }

                AND_WHEN( "no Log File is in front any more" )
                {
                    fixture.controller.clearCurrentFile();

                    THEN( "the star is disabled and the favorite stays" )
                    {
                        CHECK_FALSE( star->isEnabled() );
                        CHECK_FALSE( fixture.addToFavorites()->isEnabled() );
                        CHECK( fixture.removeFromFavorites()->isEnabled() );
                        CHECK( fixture.shownFavorites() == QStringList{ fixture.first } );
                    }
                }
            }
        }
    }
}

SCENARIO( "A favorite is opened, or removed by its dialog or once it cannot be read",
          "[ui][recentandfavorites]" )
{
    GIVEN( "three favorites, one of them gone, and the second Log File in front" )
    {
        Fixture fixture;
        for ( const auto& path : { fixture.first, fixture.second, fixture.missing } ) {
            fixture.controller.setCurrentFile( path );
            fixture.addToFavorites()->trigger();
        }
        fixture.controller.setCurrentFile( fixture.second );
        const auto entries = Fixture::fileEntries( *fixture.favoritesMenu() );
        // By name.
        REQUIRE( Fixture::paths( entries )
                 == QStringList{ fixture.first, fixture.missing, fixture.second } );
        ModalAnswers modals;

        WHEN( "one that is there is chosen" )
        {
            entries.at( 0 )->trigger();

            THEN( "it is asked to be opened" )
            {
                REQUIRE( fixture.openRequests.size() == 1 );
                CHECK( fixture.openRequests.at( 0 ).at( 0 ).toString() == fixture.first );
                CHECK_FALSE( modals.seen() );
            }
        }

        WHEN( "the one that is gone is chosen and the question answered No" )
        {
            modals.click( QMessageBox::No );
            entries.at( 1 )->trigger();

            THEN( "it stays" )
            {
                CHECK( modals.unanswered() == 0 );
                CHECK( fixture.openRequests.isEmpty() );
                CHECK( storedFavorites().contains( fixture.missing ) );
            }
        }

        WHEN( "Remove from Favorites... is chosen" )
        {
            QString proposed;
            modals.answerWith( [ &proposed ]( QDialog& dialog ) {
                proposed = dynamic_cast<QInputDialog&>( dialog ).textValue();
                dialog.accept();
            } );
            fixture.removeFromFavorites()->trigger();

            THEN( "the Log File in front is proposed, and OK removes it" )
            {
                CHECK( modals.unanswered() == 0 );
                CHECK( proposed == QDir::toNativeSeparators( fixture.second ) );
                CHECK( storedFavorites() == QStringList{ fixture.first, fixture.missing } );
                CHECK( fixture.controller.toggleFavoriteAction()->text() == "Add to Favorites" );
            }
        }

        WHEN( "the dialog is cancelled" )
        {
            modals.cancelInput();
            fixture.removeFromFavorites()->trigger();

            THEN( "every favorite stays" )
            {
                CHECK( modals.unanswered() == 0 );
                CHECK( storedFavorites().size() == 3 );
            }
        }
    }
}

SCENARIO( "The lists of the last run are shown", "[ui][recentandfavorites]" )
{
    GIVEN( "a stored recent file and a stored favorite" )
    {
        Fixture fixture;
        auto& recentFiles = RecentFiles::getSynced();
        recentFiles.addRecent( fixture.first );
        recentFiles.save();
        auto& favorites = FavoriteFiles::getSynced();
        favorites.add( fixture.second );
        favorites.save();

        WHEN( "the stores are read" )
        {
            fixture.controller.readStored();

            THEN( "both menus show them" )
            {
                CHECK( fixture.shownRecentFiles() == QStringList{ fixture.first } );
                CHECK( fixture.shownFavorites() == QStringList{ fixture.second } );
            }
        }
    }
}

SCENARIO( "The menus and actions follow a change of language", "[ui][recentandfavorites]" )
{
    GIVEN( "a favorite in front" )
    {
        Fixture fixture;
        fixture.controller.setCurrentFile( fixture.first );
        fixture.addToFavorites()->trigger();

        WHEN( "another language is installed" )
        {
            BracketsTranslator translator;
            REQUIRE( QCoreApplication::installTranslator( &translator ) );
            fixture.controller.retranslate();

            THEN( "each is named in it, and the star still offers to remove" )
            {
                CHECK( fixture.recentFilesMenu()->title() == "[Open Recent]" );
                CHECK( fixture.favoritesMenu()->title() == "[F&avorites]" );
                CHECK( fixture.clearList()->text() == "[Clear List]" );
                CHECK( fixture.addToFavorites()->text() == "[Add to Favorites]" );
                CHECK( fixture.removeFromFavorites()->text() == "[Remove from Favorites...]" );
                CHECK( fixture.controller.toggleFavoriteAction()->text()
                       == "[Remove from Favorites...]" );
            }
            QCoreApplication::removeTranslator( &translator );
        }
    }
}
