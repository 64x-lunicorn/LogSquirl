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

#ifndef LOGSQUIRL_RECENTANDFAVORITESCONTROLLER_H
#define LOGSQUIRL_RECENTANDFAVORITESCONTROLLER_H

#include <array>

#include <QObject>
#include <QPointer>
#include <QString>

#include "configuration.h"
#include "iconloader.h"

class QAction;
class QActionGroup;
class QMenu;
class QMenuBar;
class QWidget;

// The recent files and the favorites of a window (#1087): their menus, the
// actions in them, and adding, removing and choosing a file. It keeps both
// lists in their stores, RecentFiles and FavoriteFiles.
//
// It knows no window and no tab. The window says where the menus go, which
// Log File is in front and when a file becomes a recent one, and opens the
// file openFileRequested() names.
class RecentAndFavoritesController : public QObject {
    Q_OBJECT

public:
    // Its dialogs and tooltips belong to `parent`, and so does it.
    explicit RecentAndFavoritesController( QWidget* parent );

    // Add the Open Recent submenu, or the Favorites menu, at the end of the
    // menu or menu bar. Each is called once.
    void addRecentFilesMenuTo( QMenu& fileMenu );
    void addFavoritesMenuTo( QMenuBar& menuBar );

    // The star for the toolbar: adds the Log File in front to the favorites,
    // or removes it once it is one.
    QAction* toggleFavoriteAction() const;

    // Reads both lists from their stores and shows them.
    void readStored();
    // Shows the recent files again, after a change of how many are shown.
    void updateRecentFiles();
    // Shows the favorites and the star again, with the icons of the active
    // Theme.
    void updateFavorites();
    // Names the menus and actions in the language now installed.
    void retranslate();

    // Puts the file first in the recent files.
    void addRecentFile( const QString& path );

    // The path of the Log File in front, and that none is.
    void setCurrentFile( const QString& path );
    void clearCurrentFile();

Q_SIGNALS:
    // The user chose a recent file or a favorite, and it can be read.
    void openFileRequested( const QString& path );

private:
    void openRecentFile( const QAction* action );
    void openFavorite( const QAction* action );
    void removeRecentFile( const QString& path );
    void clearRecentFiles();
    // Names the star for what it does to the Log File in front.
    void nameStar();
    // Adds the Log File in front, or removes it, as the star shows.
    void toggleFavorite();
    // Asks which favorite to remove.
    void chooseFavoriteToRemove();
    void removeFavorite( const QString& nativePath );

    QWidget* dialogParent_;
    IconLoader iconLoader_;

    // Empty while no Log File is in front.
    QString currentFile_;
    // Whether the star removes the Log File in front rather than adding it.
    bool currentIsFavorite_ = false;

    QPointer<QMenu> recentFilesMenu_;
    QPointer<QMenu> favoritesMenu_;

    std::array<QAction*, MAX_RECENT_FILES> recentFileActions_{};
    QAction* clearRecentFilesAction_;
    QAction* toggleFavoriteAction_;
    QAction* addToFavoritesMenuAction_;
    QAction* removeFromFavoritesAction_;
    QActionGroup* recentFilesGroup_;
    QActionGroup* favoritesGroup_;
};

#endif // LOGSQUIRL_RECENTANDFAVORITESCONTROLLER_H
