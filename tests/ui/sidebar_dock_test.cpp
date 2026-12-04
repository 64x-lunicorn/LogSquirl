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

#include "buttonbar.h"
#include "iconloader.h"
#include "logformatcatalog.h"
#include "mainwindow.h"
#include "session.h"
#include "shown_widget.h"
#include "sidebardock.h"
#include "test_policies.h"
#include "theme.h"

#include <QAction>
#include <QDir>
#include <QLabel>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QTabBar>
#include <QTabWidget>
#include <QTest>
#include <QToolButton>
#include <QUuid>

#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <memory>

// The sidebar has no title row while docked: Float and Close are bar buttons
// beside its tabs. Floating, it is a window titled Sidebar that docks again
// on the left or the right (#1010).

namespace {

constexpr int WindowWidth = 1000;
constexpr int WindowHeight = 700;

// A window with a central widget and the sidebar docked on its right.
struct SidebarWindow {
    explicit SidebarWindow( int tabCount = 2 )
    {
        window.setCentralWidget( new QPlainTextEdit );
        dock = new SidebarDock( &window );
        for ( int i = 0; i < tabCount; ++i ) {
            dock->tabs()->addTab( new QPlainTextEdit,
                                  i == 0   ? QStringLiteral( "Filters" )
                                  : i == 1 ? QStringLiteral( "Scratchpad" )
                                           : QStringLiteral( "Another panel %1" ).arg( i ) );
        }
        // The icons MainWindow gives them.
        IconLoader icons;
        dock->floatButton()->setIcon( icons.load( "icons8-undock-16" ) );
        dock->closeButton()->setIcon( icons.load( "icons8-close-window-16" ) );
        window.addDockWidget( Qt::RightDockWidgetArea, dock );
        window.resize( WindowWidth, WindowHeight );
        showUntilExposed( window );
        QTest::qWait( 50 );
    }

    // Where widget lies in the tab widget.
    QRect inTabs( const QWidget* widget ) const
    {
        return QRect( widget->mapTo( dock->tabs(), QPoint( 0, 0 ) ), widget->size() );
    }

    void floatIt() const
    {
        dock->floatButton()->click();
        REQUIRE( dock->isFloating() );
        REQUIRE( QTest::qWaitForWindowExposed( dock ) );
        QTest::qWait( 50 );
    }

    QMainWindow window;
    SidebarDock* dock = nullptr;
};

bool titleShows( const SidebarDock& dock )
{
    const auto* label = dock.titleRow()->findChild<QLabel*>();
    return label != nullptr && label->isVisible() && label->text() == "Sidebar"
           && dock.titleRow()->height() > 0;
}

} // namespace

SCENARIO( "The docked sidebar has no title row and Float and Close sit beside its tabs",
          "[ui][sidebar][sidebarDock]" )
{
    GIVEN( "a window with the sidebar docked on its right" )
    {
        SidebarWindow shown;
        auto* dock = shown.dock;
        auto* tabs = dock->tabs();
        auto* floatButton = dock->floatButton();
        auto* closeButton = dock->closeButton();

        THEN( "no Sidebar row shows and the tabs start at the top of the dock" )
        {
            REQUIRE_FALSE( dock->isFloating() );
            REQUIRE( dock->titleBarWidget() == dock->titleRow() );
            REQUIRE( dock->titleRow()->height() == 0 );
            for ( const auto* label : dock->findChildren<QLabel*>() ) {
                REQUIRE_FALSE( ( label->isVisible() && label->text() == "Sidebar" ) );
            }
            REQUIRE( tabs->mapTo( dock, QPoint( 0, 0 ) ).y() <= 1 );
            REQUIRE( tabs->tabBar()->mapTo( dock, QPoint( 0, 0 ) ).y() <= 1 );
        }

        THEN( "Float and Close are bar buttons right of the tabs with their tooltips" )
        {
            REQUIRE( floatButton->isVisible() );
            REQUIRE( closeButton->isVisible() );
            REQUIRE( floatButton->toolTip() == "Float" );
            REQUIRE( floatButton->accessibleName() == "Float" );
            REQUIRE( closeButton->toolTip() == "Close" );
            REQUIRE( closeButton->accessibleName() == "Close" );
            REQUIRE( floatButton->property( "barButton" ).toBool() );
            REQUIRE( closeButton->property( "barButton" ).toBool() );
            REQUIRE( floatButton->size() == ButtonBar::ButtonSize );
            REQUIRE( closeButton->size() == ButtonBar::ButtonSize );
            REQUIRE( floatButton->autoRaise() );

            const auto tabBar = shown.inTabs( tabs->tabBar() );
            const auto floatRect = shown.inTabs( floatButton );
            const auto closeRect = shown.inTabs( closeButton );
            REQUIRE( floatRect.left() > tabBar.right() );
            REQUIRE( closeRect.left() > floatRect.right() );
            REQUIRE( closeRect.right() <= tabs->width() );
            // In the row of the tabs, above the pane.
            REQUIRE( floatRect.top() < tabBar.bottom() );
            REQUIRE( floatRect.bottom() >= tabBar.top() );
        }

        WHEN( "Close is clicked" )
        {
            closeButton->click();
            QCoreApplication::processEvents();

            THEN( "the sidebar is hidden" )
            {
                REQUIRE_FALSE( dock->isVisible() );
                REQUIRE( dock->isHidden() );
            }
        }

        WHEN( "Float is clicked" )
        {
            shown.floatIt();

            THEN( "the sidebar is a window with the title Sidebar" )
            {
                REQUIRE( dock->isWindow() );
                REQUIRE( dock->windowTitle() == "Sidebar" );
                REQUIRE( titleShows( *dock ) );
                REQUIRE( dock->titleRow()->mapTo( dock, QPoint( 0, 0 ) ).y()
                         < dock->tabs()->mapTo( dock, QPoint( 0, 0 ) ).y() );
            }

            THEN( "Float is named Dock and Close is still there" )
            {
                REQUIRE( floatButton->isVisible() );
                REQUIRE( floatButton->toolTip() == "Dock" );
                REQUIRE( floatButton->accessibleName() == "Dock" );
                REQUIRE( closeButton->isVisible() );
            }

            AND_WHEN( "Dock is clicked" )
            {
                floatButton->click();
                QTest::qWait( 50 );

                THEN( "the sidebar is docked again with no title row" )
                {
                    REQUIRE_FALSE( dock->isFloating() );
                    REQUIRE( shown.window.dockWidgetArea( dock ) == Qt::RightDockWidgetArea );
                    REQUIRE( dock->titleRow()->height() == 0 );
                    REQUIRE( floatButton->toolTip() == "Float" );
                }
            }

            AND_WHEN( "Close is clicked" )
            {
                closeButton->click();
                QCoreApplication::processEvents();

                THEN( "the sidebar is hidden" )
                {
                    REQUIRE_FALSE( dock->isVisible() );
                }
            }
        }
    }
}

// Dropping a dragged window onto a side of the main window ends in
// QMainWindow plugging the dock into that area, which is what these do; the
// drag itself is left to the platform and checked by hand.
SCENARIO( "A floating sidebar docks again on the left or the right", "[ui][sidebar][sidebarDock]" )
{
    GIVEN( "a floating sidebar" )
    {
        SidebarWindow shown;
        auto* dock = shown.dock;
        shown.floatIt();
        REQUIRE( titleShows( *dock ) );

        for ( const auto area : { Qt::LeftDockWidgetArea, Qt::RightDockWidgetArea } ) {
            WHEN( "it is docked on the "
                  + std::string( area == Qt::LeftDockWidgetArea ? "left" : "right" ) )
            {
                shown.window.addDockWidget( area, dock );
                dock->setFloating( false );
                QTest::qWait( 50 );

                THEN( "it sits there with no title row and Float and Close beside the tabs" )
                {
                    REQUIRE_FALSE( dock->isFloating() );
                    REQUIRE( shown.window.dockWidgetArea( dock ) == area );
                    REQUIRE( dock->titleRow()->height() == 0 );
                    REQUIRE( dock->floatButton()->isVisible() );
                    REQUIRE( dock->closeButton()->isVisible() );
                    REQUIRE( dock->floatButton()->toolTip() == "Float" );
                    const auto onLeft = dock->geometry().center().x() < WindowWidth / 2;
                    REQUIRE( onLeft == ( area == Qt::LeftDockWidgetArea ) );
                }
            }
        }
    }
}

SCENARIO( "With more tabs than fit Float and Close stay visible after the scroll arrows",
          "[ui][sidebar][sidebarDock]" )
{
    GIVEN( "a narrow sidebar with eight tabs" )
    {
        SidebarWindow shown( 8 );
        auto* dock = shown.dock;
        auto* tabs = dock->tabs();
        shown.window.resizeDocks( { dock }, { 220 }, Qt::Horizontal );
        QTest::qWait( 100 );
        REQUIRE( dock->width() < 300 );

        THEN( "the tab bar shows its scroll arrows" )
        {
            REQUIRE( tabs->usesScrollButtons() );
            int shownArrows = 0;
            for ( const auto* arrow : tabs->tabBar()->findChildren<QToolButton*>() ) {
                shownArrows += arrow->isVisible() ? 1 : 0;
            }
            REQUIRE( shownArrows == 2 );
        }

        THEN( "Float and Close are wholly in view right of the tab bar and its arrows" )
        {
            const auto tabBar = shown.inTabs( tabs->tabBar() );
            for ( const auto* button : { dock->floatButton(), dock->closeButton() } ) {
                const auto rect = shown.inTabs( button );
                REQUIRE( button->isVisible() );
                REQUIRE( rect.left() > tabBar.right() );
                REQUIRE( rect.left() >= 0 );
                REQUIRE( rect.right() < tabs->width() );
            }
            for ( const auto* arrow : tabs->tabBar()->findChildren<QToolButton*>() ) {
                if ( arrow->isVisible() ) {
                    REQUIRE( shown.inTabs( arrow ).right()
                             < shown.inTabs( dock->floatButton() ).left() );
                }
            }
        }
    }
}

namespace {

// A window of its own in the stored Session, so a sidebar width saved by
// another test does not leak in.
struct ShownMainWindow {
    ShownMainWindow()
        : session( std::make_shared<Session>( testSettingsPolicies(),
                                              std::make_shared<LogFormatCatalog>() ) )
        , window( std::make_unique<MainWindow>(
              WindowSession{ session, QUuid::createUuid().toString( QUuid::WithoutBraces ), 0 },
              std::make_shared<logsquirl::plugins::ApplicationPlugins>() ) )
    {
        window->resize( 1200, 800 );
        showUntilExposed( *window );
        QTest::qWait( 50 );
        dock = window->findChild<SidebarDock*>( "sidebarDock" );
        REQUIRE( dock != nullptr );
        toggle = window->findChild<QAction*>( "toggleSidebarAction" );
        REQUIRE( toggle != nullptr );
    }

    std::shared_ptr<Session> session;
    std::unique_ptr<MainWindow> window;
    SidebarDock* dock = nullptr;
    QAction* toggle = nullptr;
};

} // namespace

SCENARIO( "The sidebar of the main window closes by its Close button and keeps its width",
          "[ui][sidebar][sidebarDock]" )
{
    GIVEN( "a main window with the sidebar shown at 420 px" )
    {
        ShownMainWindow shown;
        shown.toggle->trigger();
        QTest::qWait( 100 );
        REQUIRE( shown.dock->isVisible() );
        REQUIRE( shown.toggle->isChecked() );
        shown.window->resizeDocks( { shown.dock }, { 420 }, Qt::Horizontal );
        QTest::qWait( 100 );
        REQUIRE( std::abs( shown.dock->width() - 420 ) <= 2 );

        THEN( "its tabs are Filters and Scratchpad and Float and Close have icons" )
        {
            REQUIRE( shown.dock->tabs()->count() == 2 );
            REQUIRE( shown.dock->tabs()->tabText( 0 ) == "Filters" );
            REQUIRE( shown.dock->tabs()->tabText( 1 ) == "Scratchpad" );
            REQUIRE_FALSE( shown.dock->floatButton()->icon().isNull() );
            REQUIRE_FALSE( shown.dock->closeButton()->icon().isNull() );
            REQUIRE( shown.dock->titleRow()->height() == 0 );
        }

        WHEN( "Close is clicked" )
        {
            shown.dock->closeButton()->click();
            QTest::qWait( 50 );

            THEN( "View > Sidebar and the toolbar button are unchecked" )
            {
                REQUIRE_FALSE( shown.dock->isVisible() );
                REQUIRE_FALSE( shown.toggle->isChecked() );
            }

            AND_WHEN( "View > Sidebar is chosen again" )
            {
                shown.toggle->trigger();
                QTest::qWait( 100 );

                THEN( "the sidebar shows at the width it had" )
                {
                    REQUIRE( shown.dock->isVisible() );
                    REQUIRE( shown.toggle->isChecked() );
                    REQUIRE( std::abs( shown.dock->width() - 420 ) <= 2 );
                }
            }
        }

        WHEN( "it floats and is closed there" )
        {
            shown.dock->floatButton()->click();
            REQUIRE( QTest::qWaitForWindowExposed( shown.dock ) );
            shown.dock->closeButton()->click();
            QTest::qWait( 50 );

            THEN( "View > Sidebar is unchecked" )
            {
                REQUIRE_FALSE( shown.toggle->isChecked() );
            }
        }
    }
}

// The docked and the floating sidebar in the Light and the Dark Theme, for
// the pull request. Hidden; run it by its tag with LOGSQUIRL_SCREENSHOT_DIR
// set to where the images go.
SCENARIO( "The docked and the floating sidebar are rendered to screenshots",
          "[.screenshots][sidebar-screenshots]" )
{
    const auto directory = qEnvironmentVariable( "LOGSQUIRL_SCREENSHOT_DIR" );
    if ( directory.isEmpty() ) {
        FAIL( "Set LOGSQUIRL_SCREENSHOT_DIR to the directory the images are written to" );
    }
    REQUIRE( QDir().mkpath( directory ) );

    for ( const auto& theme : QStringList{ Theme::LightKey, Theme::DarkKey } ) {
        INFO( theme.toStdString() );
        Theme::apply( theme );
        const auto suffix = theme.toLower();
        {
            SidebarWindow shown;
            shown.window.resizeDocks( { shown.dock }, { 320 }, Qt::Horizontal );
            QTest::qWait( 150 );
            REQUIRE( shown.dock->grab().save(
                QStringLiteral( "%1/sidebar-docked_%2.png" ).arg( directory, suffix ) ) );
            REQUIRE( shown.window.grab().save(
                QStringLiteral( "%1/sidebar-docked-window_%2.png" ).arg( directory, suffix ) ) );
            shown.floatIt();
            shown.dock->resize( 320, 400 );
            QTest::qWait( 150 );
            REQUIRE( shown.dock->grab().save(
                QStringLiteral( "%1/sidebar-floating_%2.png" ).arg( directory, suffix ) ) );
        }
        {
            SidebarWindow shown( 8 );
            shown.window.resizeDocks( { shown.dock }, { 240 }, Qt::Horizontal );
            QTest::qWait( 150 );
            REQUIRE( shown.dock->grab().save(
                QStringLiteral( "%1/sidebar-many-tabs_%2.png" ).arg( directory, suffix ) ) );
        }
    }
    Theme::apply( Theme::defaultTheme() );
}
