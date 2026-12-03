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

#ifndef LOGSQUIRL_SIDEBARDOCK_H
#define LOGSQUIRL_SIDEBARDOCK_H

#include <QDockWidget>

class QLabel;
class QTabWidget;
class QToolButton;

// The sidebar of a window: a dock with a tab widget. Docked it has no title
// row: its tabs start at the top of the dock, and Float and Close are two bar
// buttons in the right corner of the tab bar, after the tabs and its scroll
// arrows (#1010). Floating it is a window with the title row "Sidebar", by
// which it is dragged, and onto the left or right of the window docks it
// there; Float, now named Dock, or a double click on the title docks it again
// where it was.
class SidebarDock : public QDockWidget {
    Q_OBJECT

public:
    explicit SidebarDock( QWidget* parent = nullptr );

    QTabWidget* tabs() const
    {
        return tabs_;
    }

    // The bar buttons beside the tabs. Their icons are the caller's, so that
    // they follow its icon theme.
    QToolButton* floatButton() const
    {
        return floatButton_;
    }
    QToolButton* closeButton() const
    {
        return closeButton_;
    }

    // The title row: empty and zero high while docked, the title "Sidebar"
    // while floating.
    QWidget* titleRow() const
    {
        return titleRow_;
    }

private:
    void followFloating( bool floating );

    QTabWidget* tabs_ = nullptr;
    QToolButton* floatButton_ = nullptr;
    QToolButton* closeButton_ = nullptr;
    QWidget* titleRow_ = nullptr;
    QLabel* titleLabel_ = nullptr;
};

#endif
