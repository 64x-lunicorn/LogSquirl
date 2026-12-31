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

#include "recentandfavoritescontroller.h"

#include <algorithm>
#include <iterator>

#include <QAction>
#include <QActionGroup>
#include <QCoreApplication>
#include <QCursor>
#include <QFileInfo>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStringList>
#include <QToolTip>

#include "favoritefiles.h"
#include "mainwindowtext.h"
#include "plaintext.h"
#include "recentfiles.h"

namespace {

// The contexts lupdate gives the sources of mainwindowtext.cpp, by their
// namespace.
QString menuText( const char* source )
{
    return QCoreApplication::translate( "logsquirl::mainwindow::menu", source );
}

QString actionText( const char* source )
{
    return QCoreApplication::translate( "logsquirl::mainwindow::action", source );
}

} // namespace

using namespace logsquirl::mainwindow;

RecentAndFavoritesController::RecentAndFavoritesController( QWidget* parent )
    : QObject( parent )
    , dialogParent_( parent )
    , clearRecentFilesAction_( new QAction( this ) )
    , toggleFavoriteAction_( new QAction( this ) )
    , addToFavoritesMenuAction_( new QAction( this ) )
    , removeFromFavoritesAction_( new QAction( this ) )
    , recentFilesGroup_( new QActionGroup( this ) )
    , favoritesGroup_( new QActionGroup( this ) )
{
    for ( auto*& action : recentFileActions_ ) {
        action = new QAction( this );
        connect( action, &QAction::hovered, this, [ this, hovered = action ] {
            QToolTip::showText( QCursor::pos(), hovered->toolTip(), dialogParent_ );
        } );
        action->setVisible( false );
        action->setActionGroup( recentFilesGroup_ );
    }

    connect( recentFilesGroup_, &QActionGroup::triggered, this,
             &RecentAndFavoritesController::openRecentFile );
    connect( favoritesGroup_, &QActionGroup::triggered, this,
             &RecentAndFavoritesController::openFavorite );
    connect( clearRecentFilesAction_, &QAction::triggered, this,
             &RecentAndFavoritesController::clearRecentFiles );
    connect( toggleFavoriteAction_, &QAction::triggered, this,
             &RecentAndFavoritesController::toggleFavorite );
    connect( addToFavoritesMenuAction_, &QAction::triggered, this,
             &RecentAndFavoritesController::toggleFavorite );
    connect( removeFromFavoritesAction_, &QAction::triggered, this,
             &RecentAndFavoritesController::chooseFavoriteToRemove );

    retranslate();
}

void RecentAndFavoritesController::addRecentFilesMenuTo( QMenu& fileMenu )
{
    recentFilesMenu_ = fileMenu.addMenu( menuText( menu::recentFilesTitle ) );
    for ( auto* action : recentFileActions_ ) {
        recentFilesMenu_->addAction( action );
    }
    recentFilesMenu_->addSeparator();
    recentFilesMenu_->addAction( clearRecentFilesAction_ );
    updateRecentFiles();
}

void RecentAndFavoritesController::addFavoritesMenuTo( QMenuBar& menuBar )
{
    favoritesMenu_ = menuBar.addMenu( menuText( menu::favoritesTitle ) );
    favoritesMenu_->setToolTipsVisible( true );
    updateFavorites();
}

QAction* RecentAndFavoritesController::toggleFavoriteAction() const
{
    return toggleFavoriteAction_;
}

void RecentAndFavoritesController::readStored()
{
    RecentFiles::getSynced();
    updateRecentFiles();

    FavoriteFiles::getSynced();
    updateFavorites();
}

void RecentAndFavoritesController::updateRecentFiles()
{
    const auto& store = RecentFiles::get();
    const auto files = store.recentFiles();
    const auto shown = store.getNumberItemsToShow();

    if ( recentFilesMenu_ ) {
        recentFilesMenu_->setEnabled( !files.isEmpty() );
    }

    for ( auto i = 0; i < MAX_RECENT_FILES; ++i ) {
        auto* action = recentFileActions_[ static_cast<size_t>( i ) ];
        action->setVisible( i < shown );
        if ( i < shown ) {
            const auto& path = files[ i ];
            // The mnemonics: 1 to 9, then a, b...
            const auto key = QChar( i < 9 ? '1' + i : 'a' + i - 9 );
            action->setText( tr( "&%1 %2" ).arg( key ).arg( QFileInfo( path ).fileName() ) );
            action->setToolTip( logsquirl::plaintext::toolTip( path ) );
            action->setData( path );
        }
    }
}

void RecentAndFavoritesController::updateFavorites()
{
    const auto favorites = FavoriteFiles::get().favorites();
    const auto hasCurrentFile = !currentFile_.isEmpty();
    currentIsFavorite_
        = hasCurrentFile
          && std::any_of( favorites.begin(), favorites.end(), FullPathComparator( currentFile_ ) );

    const auto star = iconLoader_.load( currentIsFavorite_ ? "icons8-star-filled" : "icons8-star" );
    toggleFavoriteAction_->setIcon( star );
    addToFavoritesMenuAction_->setIcon( star );
    nameStar();

    toggleFavoriteAction_->setEnabled( hasCurrentFile );
    addToFavoritesMenuAction_->setEnabled( hasCurrentFile && !currentIsFavorite_ );
    removeFromFavoritesAction_->setEnabled( !favorites.empty() );

    if ( !favoritesMenu_ ) {
        return;
    }

    favoritesMenu_->clear();
    favoritesMenu_->addAction( addToFavoritesMenuAction_ );
    favoritesMenu_->addAction( removeFromFavoritesAction_ );
    favoritesMenu_->addSeparator();
    for ( const auto& file : favorites ) {
        auto* action = favoritesMenu_->addAction( file.displayName() );
        action->setActionGroup( favoritesGroup_ );
        action->setToolTip( logsquirl::plaintext::toolTip( file.nativeFullPath() ) );
        action->setData( file.fullPath() );
    }
}

void RecentAndFavoritesController::retranslate()
{
    if ( recentFilesMenu_ ) {
        recentFilesMenu_->setTitle( menuText( menu::recentFilesTitle ) );
    }
    if ( favoritesMenu_ ) {
        favoritesMenu_->setTitle( menuText( menu::favoritesTitle ) );
    }
    clearRecentFilesAction_->setText( actionText( action::recentFilesCleanupText ) );
    nameStar();
    addToFavoritesMenuAction_->setText( actionText( action::addToFavoritesText ) );
    removeFromFavoritesAction_->setText( actionText( action::removeFromFavoritesText ) );
}

void RecentAndFavoritesController::nameStar()
{
    toggleFavoriteAction_->setText( actionText( currentIsFavorite_ ? action::removeFromFavoritesText
                                                                   : action::addToFavoritesText ) );
}

void RecentAndFavoritesController::addRecentFile( const QString& path )
{
    auto& recentFiles = RecentFiles::getSynced();
    recentFiles.addRecent( path );
    recentFiles.save();
    updateRecentFiles();
}

void RecentAndFavoritesController::setCurrentFile( const QString& path )
{
    currentFile_ = path;
    updateFavorites();
}

void RecentAndFavoritesController::clearCurrentFile()
{
    currentFile_.clear();
    // The star keeps its shape and is only disabled, until the next update.
    toggleFavoriteAction_->setEnabled( false );
    addToFavoritesMenuAction_->setEnabled( false );
}

void RecentAndFavoritesController::openRecentFile( const QAction* action )
{
    const auto path = action->data().toString();
    if ( QFileInfo( path ).isReadable() ) {
        Q_EMIT openFileRequested( path );
        return;
    }

    const auto answer = logsquirl::plaintext::question(
        dialogParent_, tr( "logsquirl - remove from recent" ),
        tr( "Could not read file %1. Remove it from recent files?" ).arg( path ),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No );
    if ( answer == QMessageBox::Yes ) {
        removeRecentFile( path );
    }
}

void RecentAndFavoritesController::openFavorite( const QAction* action )
{
    const auto path = action->data().toString();
    if ( QFileInfo( path ).isReadable() ) {
        Q_EMIT openFileRequested( path );
        return;
    }

    const auto answer = logsquirl::plaintext::question(
        dialogParent_, tr( "logsquirl - remove from favorites" ),
        tr( "Could not read file %1. Remove it from favorites?" ).arg( path ),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No );
    if ( answer == QMessageBox::Yes ) {
        removeFavorite( path );
    }
}

void RecentAndFavoritesController::removeRecentFile( const QString& path )
{
    auto& recentFiles = RecentFiles::get();
    recentFiles.removeRecent( path );
    recentFiles.save();
    updateRecentFiles();
}

void RecentAndFavoritesController::clearRecentFiles()
{
    auto& recentFiles = RecentFiles::getSynced();
    recentFiles.removeAll();
    recentFiles.save();
    updateRecentFiles();
}

void RecentAndFavoritesController::toggleFavorite()
{
    if ( currentFile_.isEmpty() ) {
        return;
    }

    auto& favorites = FavoriteFiles::get();
    if ( currentIsFavorite_ ) {
        favorites.remove( currentFile_ );
    }
    else {
        favorites.add( currentFile_ );
    }
    favorites.save();
    updateFavorites();
}

void RecentAndFavoritesController::chooseFavoriteToRemove()
{
    const auto favorites = FavoriteFiles::get().favorites();
    QStringList paths;
    std::transform( favorites.cbegin(), favorites.cend(), std::back_inserter( paths ),
                    []( const auto& file ) { return file.nativeFullPath(); } );

    // The Log File in front is proposed, when it is a favorite.
    auto proposed = 0;
    const auto current
        = std::find_if( favorites.cbegin(), favorites.cend(), FullPathComparator( currentFile_ ) );
    if ( !currentFile_.isEmpty() && current != favorites.cend() ) {
        proposed = static_cast<int>( std::distance( favorites.cbegin(), current ) );
    }

    bool accepted = false;
    const auto path = QInputDialog::getItem( dialogParent_, tr( "Remove from favorites" ),
                                             tr( "Select item to remove from favorites" ), paths,
                                             proposed, false, &accepted );
    if ( accepted ) {
        removeFavorite( path );
    }
}

void RecentAndFavoritesController::removeFavorite( const QString& nativePath )
{
    auto& store = FavoriteFiles::get();
    const auto favorites = store.favorites();
    const auto selected
        = std::find_if( favorites.cbegin(), favorites.cend(), [ &nativePath ]( const auto& file ) {
              return file.nativeFullPath() == nativePath;
          } );
    if ( selected != favorites.cend() ) {
        store.remove( selected->fullPath() );
        store.save();
        updateFavorites();
    }
}
