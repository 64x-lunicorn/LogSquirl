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
#include "shown_widget.h"
#include "theme.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHoverEvent>
#include <QIcon>
#include <QImage>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>
#include <QToolButton>
#include <QVBoxLayout>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstdlib>

// The four kinds of button every button of LogSquirl is one of, styled once
// in the stylesheet template from Theme Tokens (#1002, ADR 0030).

namespace {

const QStringList& builtInThemes()
{
    static const QStringList themes = Theme::builtInThemes();
    return themes;
}

QToolButton* splitButton()
{
    auto* button = new QToolButton;
    button->setText( QStringLiteral( "New" ) );
    button->setToolButtonStyle( Qt::ToolButtonTextOnly );
    auto* menu = new QMenu( button );
    menu->addAction( QStringLiteral( "New Team" ) );
    button->setMenu( menu );
    button->setPopupMode( QToolButton::MenuButtonPopup );
    return button;
}

int pixels( const QString& length )
{
    auto text = length;
    text.remove( QStringLiteral( "px" ) );
    return text.toInt();
}

// Makes every widget of window leave the hovered state, so that none is drawn
// hovered wherever the mouse pointer of the offscreen platform is.
void moveMouseAway( QWidget& window )
{
    QTest::mouseMove( &window, QPoint( window.width() - 1, window.height() - 1 ) );
    for ( auto* widget : window.findChildren<QWidget*>() ) {
        QHoverEvent hoverLeave( QEvent::HoverLeave, QPointF( -1, -1 ), QPointF( -1, -1 ),
                                QPointF( -1, -1 ) );
        QApplication::sendEvent( widget, &hoverLeave );
        QEvent leave( QEvent::Leave );
        QApplication::sendEvent( widget, &leave );
        widget->setAttribute( Qt::WA_UnderMouse, false );
        widget->update();
    }
    QTest::qWait( 20 );
}

} // namespace

SCENARIO( "Push and split buttons, line edits and combo boxes in a row have one height",
          "[ui][theme]" )
{
    for ( const auto& name : builtInThemes() ) {
        GIVEN( "a push button, a split button, a line edit and a combo box in a row under "
               + name.toStdString() )
        {
            Theme::apply( name );
            QWidget window;
            auto* row = new QHBoxLayout( &window );
            auto* push = new QPushButton( QStringLiteral( "Apply" ) );
            auto* split = splitButton();
            auto* edit = new QLineEdit( QStringLiteral( "text" ) );
            auto* combo = new QComboBox;
            combo->addItems( { QStringLiteral( "First" ), QStringLiteral( "Second" ) } );
            row->addWidget( push );
            row->addWidget( split );
            row->addWidget( edit );
            row->addWidget( combo );
            showUntilExposed( window );
            moveMouseAway( window );

            THEN( "each is as high as the Theme's ControlHeight" )
            {
                const auto height = pixels( Theme::active().value( StyleToken::ControlHeight ) );
                REQUIRE( height == 26 );
                CHECK( push->height() == height );
                CHECK( split->height() == height );
                CHECK( edit->height() == height );
                CHECK( combo->height() == height );
            }

            Theme::apply( Theme::defaultTheme() );
        }
    }
}

SCENARIO( "A disabled push button only dims its text", "[ui][theme]" )
{
    for ( const auto& name : builtInThemes() ) {
        GIVEN( "an enabled and a disabled push button under " + name.toStdString() )
        {
            Theme::apply( name );
            QWidget window;
            auto* row = new QHBoxLayout( &window );
            auto* enabled = new QPushButton( QStringLiteral( "Apply" ) );
            auto* disabled = new QPushButton( QStringLiteral( "Apply" ) );
            disabled->setEnabled( false );
            // A focused button shows its focus in its border.
            enabled->setFocusPolicy( Qt::NoFocus );
            row->addWidget( enabled );
            row->addWidget( disabled );
            showUntilExposed( window );
            moveMouseAway( window );
            REQUIRE( enabled->size() == disabled->size() );

            const auto enabledImage = enabled->grab().toImage();
            const auto disabledImage = disabled->grab().toImage();
            const auto ratio = enabledImage.devicePixelRatio();
            const auto at = [ ratio ]( const QImage& image, int x, int y ) {
                return image
                    .pixelColor( static_cast<int>( x * ratio ), static_cast<int>( y * ratio ) )
                    .name()
                    .toStdString();
            };
            const auto& theme = Theme::active();
            const auto middle = enabled->height() / 2;

            THEN( "its fill is an enabled one's" )
            {
                REQUIRE( at( disabledImage, 4, middle ) == at( enabledImage, 4, middle ) );
                REQUIRE( at( disabledImage, 4, middle )
                         == theme.color( ColorToken::Button ).name().toStdString() );
            }

            THEN( "its frame is an enabled one's, but gray in High Contrast" )
            {
                const auto expected
                    = name == Theme::HighContrastKey
                          ? theme.color( ColorToken::DisabledButtonBorder ).name().toStdString()
                          : at( enabledImage, 0, middle );
                REQUIRE( at( enabledImage, 0, middle )
                         == theme.color( ColorToken::InputBorder ).name().toStdString() );
                REQUIRE( at( disabledImage, 0, middle ) == expected );
            }

            THEN( "its text is drawn in DisabledButtonText" )
            {
                // Antialiased text may never hit the token's exact color, so the
                // pixel inside the frame that differs most from the fill stands
                // for the text, and it must be nearer to DisabledButtonText than
                // to the ButtonText of an enabled button.
                const auto distance = []( const QColor& a, const QColor& b ) {
                    return std::abs( a.red() - b.red() ) + std::abs( a.green() - b.green() )
                           + std::abs( a.blue() - b.blue() );
                };
                const auto fill = theme.color( ColorToken::Button );
                const auto border = static_cast<int>( 3 * ratio );
                QColor text = fill;
                for ( int x = border; x < disabledImage.width() - border; ++x ) {
                    for ( int y = border; y < disabledImage.height() - border; ++y ) {
                        const auto pixel = disabledImage.pixelColor( x, y );
                        if ( distance( pixel, fill ) > distance( text, fill ) ) {
                            text = pixel;
                        }
                    }
                }
                REQUIRE( text != fill );
                CHECK( distance( text, theme.color( ColorToken::DisabledButtonText ) )
                       < distance( text, theme.color( ColorToken::ButtonText ) ) );
            }

            Theme::apply( Theme::defaultTheme() );
        }
    }
}

SCENARIO( "A split button shows one frame with a thin divider before its arrow", "[ui][theme]" )
{
    for ( const auto& name : builtInThemes() ) {
        GIVEN( "a split button under " + name.toStdString() )
        {
            Theme::apply( name );
            QWidget window;
            auto* row = new QHBoxLayout( &window );
            auto* split = splitButton();
            // A focused button shows its focus in its border.
            split->setFocusPolicy( Qt::NoFocus );
            row->addWidget( split );
            showUntilExposed( window );
            moveMouseAway( window );

            const auto image = split->grab().toImage();
            const auto ratio = image.devicePixelRatio();
            const auto at = [ & ]( int x, int y ) {
                return image
                    .pixelColor( static_cast<int>( x * ratio ), static_cast<int>( y * ratio ) )
                    .name()
                    .toStdString();
            };
            const auto& theme = Theme::active();
            const auto border = theme.color( ColorToken::InputBorder ).name().toStdString();
            const auto fill = theme.color( ColorToken::Button ).name().toStdString();
            const auto width = split->width();
            const auto middle = split->height() / 2;
            const auto borderWidth = pixels( theme.value( StyleToken::BorderWidth ) );

            THEN( "its frame runs around label and arrow, filled alike on both sides" )
            {
                REQUIRE( at( 0, middle ) == border );
                REQUIRE( at( width - 1, middle ) == border );
                REQUIRE( at( width / 4, 0 ) == border );
                REQUIRE( at( width - 8, 0 ) == border );
                REQUIRE( at( width / 4, split->height() - 1 ) == border );
                REQUIRE( at( width - 8, split->height() - 1 ) == border );
                REQUIRE( at( borderWidth + 2, middle ) == fill );
                REQUIRE( at( width - borderWidth - 2, 4 ) == fill );
            }

            THEN( "a single line of the border color divides the arrow from the label" )
            {
                // Walking left from the right edge, past the arrow, the first
                // border-colored column inside the frame is the divider.
                int divider = -1;
                for ( int x = width - borderWidth - 1; x > width / 2; --x ) {
                    if ( at( x, 3 ) == border ) {
                        divider = x;
                        break;
                    }
                }
                REQUIRE( divider > 0 );
                REQUIRE( at( divider, middle ) == border );
                REQUIRE( at( divider - borderWidth, 3 ) == fill );
                REQUIRE( at( divider + 1, 3 ) == fill );
            }

            Theme::apply( Theme::defaultTheme() );
        }
    }
}

SCENARIO( "The Button Bar joins the list above it", "[ui][theme]" )
{
    for ( const auto& name : builtInThemes() ) {
        GIVEN( "a list with a Button Bar of two groups under " + name.toStdString() )
        {
            Theme::apply( name );
            QWidget window;
            auto* column = new QVBoxLayout( &window );
            auto* list = new QListWidget;
            list->addItems( { QStringLiteral( "First" ), QStringLiteral( "Second" ) } );
            auto* bar = new ButtonBar;
            auto* add = bar->addButton( QIcon(), QStringLiteral( "New" ) );
            bar->addButton( QIcon(), QStringLiteral( "Delete" ) );
            bar->addSeparator();
            bar->addButton( QIcon(), QStringLiteral( "Move up" ) );
            bar->addStretch();
            column->addWidget( ButtonBar::attach( list, bar ) );
            window.resize( 300, 220 );
            showUntilExposed( window );
            moveMouseAway( window );

            const auto& theme = Theme::active();
            const auto boxBorder = pixels( theme.value( StyleToken::BoxBorderWidth ) );

            THEN( "the bar starts right below the list, as wide as it" )
            {
                REQUIRE( bar->geometry().top() == list->geometry().bottom() + 1 );
                REQUIRE( bar->geometry().left() == list->geometry().left() );
                REQUIRE( bar->width() == list->width() );
            }

            THEN( "one line of the list's border parts the two, which continues around the bar" )
            {
                const auto image = bar->parentWidget()->grab().toImage();
                const auto ratio = image.devicePixelRatio();
                const auto at = [ & ]( int x, int y ) {
                    return image
                        .pixelColor( static_cast<int>( x * ratio ), static_cast<int>( y * ratio ) )
                        .name()
                        .toStdString();
                };
                const auto x = bar->width() - 20;
                const auto barTop = bar->geometry().top();
                const auto panel = theme.color( ColorToken::Panel ).name().toStdString();
                const auto borderColor = theme.color( ColorToken::Border ).name().toStdString();
                // The bar has no top border of its own.
                REQUIRE( at( x, barTop ) == panel );
                if ( boxBorder > 0 ) {
                    REQUIRE( at( x, barTop - 1 ) == borderColor );
                    REQUIRE( at( 0, barTop + bar->height() / 2 ) == borderColor );
                    REQUIRE( at( bar->width() - 1, barTop + bar->height() / 2 ) == borderColor );
                    REQUIRE( at( x, barTop + bar->height() - 1 ) == borderColor );
                }
                else {
                    REQUIRE( at( x, barTop - 1 )
                             == theme.color( ColorToken::Base ).name().toStdString() );
                    REQUIRE( at( 0, barTop + bar->height() / 2 ) == panel );
                }
            }

            THEN( "its buttons are 28x24, named by their action, with a separator between groups" )
            {
                REQUIRE( add->size() == QSize( 28, 24 ) );
                REQUIRE( add->toolTip() == QStringLiteral( "New" ) );
                REQUIRE( add->accessibleName() == QStringLiteral( "New" ) );
                REQUIRE( bar->findChildren<QToolButton*>().size() == 3 );
                const auto separators = bar->findChildren<QFrame*>();
                REQUIRE( std::count_if( separators.begin(), separators.end(),
                                        []( QFrame* frame ) {
                                            return frame->property( "buttonBarSeparator" ).toBool();
                                        } )
                         == 1 );
            }

            Theme::apply( Theme::defaultTheme() );
        }
    }
}

SCENARIO( "A disabled bar button dims its icon in the Dark Theme", "[ui][theme]" )
{
    GIVEN( "an enabled and a disabled bar button with the same icon under Dark" )
    {
        Theme::apply( Theme::DarkKey );
        QWidget window;
        auto* column = new QVBoxLayout( &window );
        auto* list = new QListWidget;
        auto* bar = new ButtonBar;
        const auto icon = IconLoader{}.load( QStringLiteral( "icons8-minus-16" ) );
        auto* enabled = bar->addButton( icon, QStringLiteral( "Delete" ) );
        auto* disabled = bar->addButton( icon, QStringLiteral( "Delete" ) );
        disabled->setEnabled( false );
        bar->addStretch();
        column->addWidget( ButtonBar::attach( list, bar ) );
        window.resize( 300, 220 );
        showUntilExposed( window );
        moveMouseAway( window );

        THEN( "the disabled icon is clearly darker than the enabled one" )
        {
            // The lightest pixel of a button stands for its icon, white on the
            // dark bar: Qt's own disabled icon was still at 0.87 (#1043).
            const auto lightest = []( const QImage& image ) {
                double best = 0;
                for ( int y = 0; y < image.height(); ++y ) {
                    for ( int x = 0; x < image.width(); ++x ) {
                        best = std::max(
                            best, static_cast<double>( image.pixelColor( x, y ).lightnessF() ) );
                    }
                }
                return best;
            };
            const auto enabledLightness = lightest( enabled->grab().toImage() );
            const auto disabledLightness = lightest( disabled->grab().toImage() );
            CAPTURE( enabledLightness, disabledLightness );
            REQUIRE( enabledLightness - disabledLightness >= 0.25 );
        }

        Theme::apply( Theme::defaultTheme() );
    }
}

SCENARIO( "A bar button with variants and the More button stay bar buttons", "[ui][theme]" )
{
    for ( const auto& name : builtInThemes() ) {
        GIVEN( "a Button Bar with New and its arrow, and More, under " + name.toStdString() )
        {
            Theme::apply( name );
            QWidget window;
            auto* column = new QVBoxLayout( &window );
            auto* list = new QListWidget;
            auto* bar = new ButtonBar;
            auto* add = bar->addButton( QIcon(), QStringLiteral( "New" ) );
            auto* variants = new QMenu( add );
            variants->addAction( QStringLiteral( "New Team" ) );
            ButtonBar::setSplitMenu( add, variants );
            bar->addStretch();
            auto* moreMenu = new QMenu( bar );
            moreMenu->addAction( QStringLiteral( "Export..." ) );
            auto* more = bar->addMenuButton( QIcon(), QStringLiteral( "More" ), moreMenu );
            column->addWidget( ButtonBar::attach( list, bar ) );
            window.resize( 300, 220 );
            showUntilExposed( window );
            moveMouseAway( window );

            const auto image = bar->grab().toImage();
            const auto ratio = image.devicePixelRatio();
            const auto at = [ & ]( int x, int y ) {
                return image
                    .pixelColor( static_cast<int>( x * ratio ), static_cast<int>( y * ratio ) )
                    .name()
                    .toStdString();
            };
            const auto panel = Theme::active().color( ColorToken::Panel ).name().toStdString();

            THEN( "New grows by its arrow, with no frame and no divider: only the arrow is drawn" )
            {
                REQUIRE( add->popupMode() == QToolButton::MenuButtonPopup );
                REQUIRE( add->size()
                         == QSize( ButtonBar::ButtonSize.width() + ButtonBar::SplitArrowWidth,
                                   ButtonBar::ButtonSize.height() ) );
                const auto box = add->geometry();
                // Its frame's edges and the line between icon and arrow show
                // the bar's fill.
                for ( int y = box.top() + 2; y < box.bottom() - 2; ++y ) {
                    CHECK( at( box.left(), y ) == panel );
                    CHECK( at( box.right(), y ) == panel );
                    for ( int x = box.left() + ButtonBar::ButtonSize.width() - 4;
                          x < box.left() + ButtonBar::ButtonSize.width(); ++x ) {
                        CHECK( at( x, y ) == panel );
                    }
                }
                CHECK( at( box.center().x(), box.top() ) == panel );
            }

            THEN( "More is a bar button that opens its menu at once, with no arrow of its own" )
            {
                REQUIRE( more->size() == ButtonBar::ButtonSize );
                REQUIRE( more->popupMode() == QToolButton::InstantPopup );
                REQUIRE( more->menu() == moreMenu );
                CHECK( more->toolTip() == QStringLiteral( "More" ) );
                CHECK( more->accessibleName() == QStringLiteral( "More" ) );
                // No icon set: the whole button shows the bar's fill.
                const auto box = more->geometry();
                for ( int y = box.top(); y <= box.bottom(); ++y ) {
                    for ( int x = box.left(); x <= box.right(); ++x ) {
                        INFO( "at " << x << ", " << y );
                        REQUIRE( at( x, y ) == panel );
                    }
                }
            }

            THEN( "the Theme applied again leaves New at its size" )
            {
                Theme::apply( Theme::defaultTheme() == name ? QString( Theme::LightKey )
                                                            : Theme::defaultTheme() );
                Theme::apply( name );
                QCoreApplication::processEvents();
                CHECK( add->size()
                       == QSize( ButtonBar::ButtonSize.width() + ButtonBar::SplitArrowWidth,
                                 ButtonBar::ButtonSize.height() ) );
            }

            THEN( "the arrow goes again with its menu" )
            {
                ButtonBar::setSplitMenu( add, nullptr );
                CHECK( add->menu() == nullptr );
                CHECK( add->popupMode() != QToolButton::MenuButtonPopup );
                CHECK( add->size() == ButtonBar::ButtonSize );
            }

            Theme::apply( Theme::defaultTheme() );
        }
    }
}

SCENARIO( "A bar button for an action follows the action", "[ui][theme]" )
{
    ButtonBar bar;
    QAction action( QStringLiteral( "Delete Filter Group" ) );
    auto* button = bar.addButton( &action );

    CHECK( button->size() == ButtonBar::ButtonSize );
    CHECK( button->toolButtonStyle() == Qt::ToolButtonIconOnly );
    CHECK( button->toolTip() == QStringLiteral( "Delete Filter Group" ) );
    CHECK( button->accessibleName() == QStringLiteral( "Delete Filter Group" ) );

    action.setEnabled( false );
    CHECK_FALSE( button->isEnabled() );
    action.setText( QStringLiteral( "Delete Highlighter Set" ) );
    CHECK( button->toolTip() == QStringLiteral( "Delete Highlighter Set" ) );
    CHECK( button->accessibleName() == QStringLiteral( "Delete Highlighter Set" ) );

    QSignalSpy triggered( &action, &QAction::triggered );
    action.setEnabled( true );
    button->click();
    CHECK( triggered.count() == 1 );
}
