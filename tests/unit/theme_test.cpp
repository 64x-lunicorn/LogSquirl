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

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <vector>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QRegularExpression>
#include <QTemporaryDir>

#include "theme.h"

namespace {

const QStringList& builtInThemes()
{
    static const QStringList themes = Theme::builtInThemes();
    return themes;
}

std::vector<ColorToken> allColorTokens()
{
    std::vector<ColorToken> tokens;
    for ( std::size_t i = 0; i < ColorTokenCount; ++i ) {
        tokens.push_back( static_cast<ColorToken>( i ) );
    }
    return tokens;
}

std::vector<StyleToken> allStyleTokens()
{
    std::vector<StyleToken> tokens;
    for ( std::size_t i = 0; i < StyleTokenCount; ++i ) {
        tokens.push_back( static_cast<StyleToken>( i ) );
    }
    return tokens;
}

struct RoleToken {
    QPalette::ColorGroup group;
    QPalette::ColorRole role;
    ColorToken token;
};

// Which Token each QPalette role of a Theme is derived from.
std::vector<RoleToken> paletteRoleTokens()
{
    const std::vector<std::pair<QPalette::ColorRole, ColorToken>> inEveryGroup{
        { QPalette::Window, ColorToken::Window },
        { QPalette::WindowText, ColorToken::WindowText },
        { QPalette::Base, ColorToken::Base },
        { QPalette::AlternateBase, ColorToken::AlternateBase },
        { QPalette::ToolTipBase, ColorToken::ToolTipBase },
        { QPalette::ToolTipText, ColorToken::ToolTipText },
        { QPalette::Text, ColorToken::Text },
        { QPalette::Button, ColorToken::Button },
        { QPalette::ButtonText, ColorToken::ButtonText },
        { QPalette::Link, ColorToken::Link },
        { QPalette::Highlight, ColorToken::Highlight },
        { QPalette::HighlightedText, ColorToken::HighlightedText },
        { QPalette::PlaceholderText, ColorToken::PlaceholderText },
        { QPalette::Light, ColorToken::Light },
        { QPalette::Midlight, ColorToken::Midlight },
        { QPalette::Mid, ColorToken::Mid },
        { QPalette::Dark, ColorToken::Dark },
        { QPalette::Shadow, ColorToken::Shadow },
    };
    const std::vector<RoleToken> perGroup{
        { QPalette::Active, QPalette::Button, ColorToken::ActiveButton },
        { QPalette::Disabled, QPalette::ButtonText, ColorToken::DisabledButtonText },
        { QPalette::Disabled, QPalette::WindowText, ColorToken::DisabledWindowText },
        { QPalette::Disabled, QPalette::Text, ColorToken::DisabledText },
        { QPalette::Disabled, QPalette::Light, ColorToken::DisabledLight },
    };

    std::vector<RoleToken> result = perGroup;
    for ( const auto group : { QPalette::Active, QPalette::Inactive, QPalette::Disabled } ) {
        for ( const auto& [ role, token ] : inEveryGroup ) {
            const auto overridden
                = std::any_of( perGroup.begin(), perGroup.end(), [ group, role ]( const auto& r ) {
                      return r.group == group && r.role == role;
                  } );
            if ( !overridden ) {
                result.push_back( { group, role, token } );
            }
        }
    }
    return result;
}

// The WCAG 2 contrast ratio of two opaque colors, from 1:1 to 21:1.
double contrastRatio( const QColor& a, const QColor& b )
{
    const auto luminance = []( const QColor& color ) {
        const auto linear = []( float value ) {
            const double channel = static_cast<double>( value );
            return channel <= 0.04045 ? channel / 12.92
                                      : std::pow( ( channel + 0.055 ) / 1.055, 2.4 );
        };
        return 0.2126 * linear( color.redF() ) + 0.7152 * linear( color.greenF() )
               + 0.0722 * linear( color.blueF() );
    };
    const auto first = luminance( a );
    const auto second = luminance( b );
    return ( std::max( first, second ) + 0.05 ) / ( std::min( first, second ) + 0.05 );
}

} // namespace

SCENARIO( "Every Token of every Theme is set", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        WHEN( "its Tokens are read" )
        {
            THEN( "every color is valid and every style value is non-empty" )
            {
                for ( const auto& name : builtInThemes() ) {
                    const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                    for ( const auto token : allColorTokens() ) {
                        INFO( name.toStdString()
                              << " " << Theme::tokenName( token ).toStdString() );
                        REQUIRE( theme.color( token ).isValid() );
                    }
                    for ( const auto token : allStyleTokens() ) {
                        INFO( name.toStdString()
                              << " " << Theme::tokenName( token ).toStdString() );
                        REQUIRE_FALSE( theme.value( token ).isEmpty() );
                    }
                }
            }
        }
    }
}

SCENARIO( "The palette of a Theme is its Tokens", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        WHEN( "its palette is derived" )
        {
            THEN( "every palette role has the color of its Token" )
            {
                for ( const auto& name : builtInThemes() ) {
                    const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                    const auto palette = theme.palette();
                    for ( const auto& [ group, role, token ] : paletteRoleTokens() ) {
                        INFO( name.toStdString() << " group " << group << " role " << role << " "
                                                 << Theme::tokenName( token ).toStdString() );
                        REQUIRE( palette.color( group, role ) == theme.color( token ) );
                    }
                }
            }
        }
    }
}

SCENARIO( "The stylesheet of a Theme is the template filled with its Tokens", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        WHEN( "its stylesheet is built" )
        {
            THEN( "it has rules, no placeholder left, and the Theme's highlight color" )
            {
                for ( const auto& name : builtInThemes() ) {
                    const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                    const auto styleSheet = theme.styleSheet();
                    INFO( name.toStdString() );

                    REQUIRE( styleSheet.contains( "QPushButton" ) );
                    REQUIRE_FALSE( styleSheet.contains( '@' ) );
                    REQUIRE( styleSheet.contains(
                        theme.color( ColorToken::Highlight ).name( QColor::HexRgb ),
                        Qt::CaseInsensitive ) );
                }
            }
        }
    }
}

SCENARIO( "The stylesheet template names no color", "[theme]" )
{
    GIVEN( "the stylesheet template resource" )
    {
        // Loads the template resource.
        REQUIRE_FALSE(
            Theme::fromName( Theme::LightKey, Qt::ColorScheme::Light ).styleSheet().isEmpty() );

        QFile file( ":/themes/theme.qss" );
        REQUIRE( file.open( QIODevice::ReadOnly | QIODevice::Text ) );

        WHEN( "its text is read" )
        {
            const auto templateText = QString::fromUtf8( file.readAll() );

            THEN( "it contains neither hex nor functional colors" )
            {
                static const QRegularExpression hexColor( "#[0-9A-Fa-f]{3,8}\\b" );
                static const QRegularExpression functionalColor( "\\brgba?\\s*\\(" );
                REQUIRE_FALSE( templateText.contains( hexColor ) );
                REQUIRE_FALSE( templateText.contains( functionalColor ) );
            }
        }
    }
}

SCENARIO( "The close button of a tab keeps its hover fill square", "[theme]" )
{
    GIVEN( "the close button rule of the stylesheet template" )
    {
        QFile file( ":/themes/theme.qss" );
        REQUIRE( file.open( QIODevice::ReadOnly | QIODevice::Text ) );
        const auto templateText = QString::fromUtf8( file.readAll() );

        static const QRegularExpression rule( "QTabBar::close-button\\s*\\{([^}]*)\\}" );
        const auto block = rule.match( templateText );
        REQUIRE( block.hasMatch() );

        WHEN( "its margins are read" )
        {
            static const QRegularExpression margin(
                "margin:\\s*(\\d+)px\\s+(\\d+)px\\s+(\\d+)px\\s+(\\d+)px\\s*;" );
            const auto sides = margin.match( block.captured( 1 ) );
            REQUIRE( sides.hasMatch() );
            const auto top = sides.captured( 1 ).toInt();
            const auto right = sides.captured( 2 ).toInt();
            const auto bottom = sides.captured( 3 ).toInt();
            const auto left = sides.captured( 4 ).toInt();

            THEN( "they take as much off the height as off the width" )
            {
                // A margin is taken off the drawn box. A right margin on its
                // own made the hover fill 14x20 around a 16px icon: narrower,
                // but no shorter (#418).
                REQUIRE( top + bottom == left + right );
            }
        }
    }
}

SCENARIO( "A Theme is chosen by its stored name", "[theme]" )
{
    GIVEN( "the stored names of the Themes" )
    {
        THEN( "every Theme can be chosen and Light is the default" )
        {
            REQUIRE( Theme::availableThemes()
                     == QStringList{ Theme::DarkKey, Theme::HighContrastKey, Theme::LightKey,
                                     Theme::SmyckKey, Theme::SmyckLightKey, Theme::SystemKey } );
            REQUIRE( Theme::defaultTheme() == Theme::LightKey );
        }

        THEN( "the Themes to choose from are the built-in ones and System" )
        {
            // The one list every test that says "every Theme" reads (#358),
            // so a Theme added to it cannot be forgotten in the other.
            auto expected = Theme::builtInThemes();
            expected.append( Theme::SystemKey );
            REQUIRE( Theme::availableThemes() == expected );
            REQUIRE_FALSE( Theme::builtInThemes().contains( Theme::SystemKey ) );
        }

        THEN( "every built-in Theme is a Theme of its own, not System" )
        {
            for ( const auto& name : Theme::builtInThemes() ) {
                INFO( name.toStdString() );
                REQUIRE( Theme::fromName( name, Qt::ColorScheme::Light ).name() == name );
            }
        }

        WHEN( "a Theme other than System is chosen" )
        {
            THEN( "the system color scheme does not matter" )
            {
                REQUIRE( Theme::fromName( Theme::LightKey, Qt::ColorScheme::Dark ).name()
                         == Theme::LightKey );
                REQUIRE_FALSE( Theme::fromName( Theme::LightKey, Qt::ColorScheme::Dark ).isDark() );
                REQUIRE( Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light ).isDark() );
                REQUIRE(
                    Theme::fromName( Theme::HighContrastKey, Qt::ColorScheme::Light ).isDark() );
                REQUIRE( Theme::fromName( Theme::SmyckKey, Qt::ColorScheme::Light ).isDark() );
                REQUIRE_FALSE(
                    Theme::fromName( Theme::SmyckLightKey, Qt::ColorScheme::Dark ).isDark() );
            }
        }

        WHEN( "System is chosen" )
        {
            THEN( "it follows the system color scheme" )
            {
                REQUIRE( Theme::fromName( Theme::SystemKey, Qt::ColorScheme::Dark ).name()
                         == Theme::DarkKey );
                REQUIRE( Theme::fromName( Theme::SystemKey, Qt::ColorScheme::Light ).name()
                         == Theme::LightKey );
                REQUIRE( Theme::fromName( Theme::SystemKey, Qt::ColorScheme::Unknown ).name()
                         == Theme::LightKey );
            }
        }

        WHEN( "an unknown name is chosen" )
        {
            THEN( "it is the default Theme" )
            {
                REQUIRE( Theme::fromName( "Fusion", Qt::ColorScheme::Dark ).name()
                         == Theme::defaultTheme() );
            }
        }
    }
}

SCENARIO( "A dark Theme shows the inverse icons", "[theme]" )
{
    GIVEN( "the built-in Themes" )
    {
        WHEN( "a Theme other than System is chosen" )
        {
            THEN( "only the dark ones show inverse icons" )
            {
                REQUIRE_FALSE(
                    Theme::fromName( Theme::LightKey, Qt::ColorScheme::Dark ).usesInverseIcons() );
                REQUIRE(
                    Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light ).usesInverseIcons() );
                REQUIRE( Theme::fromName( Theme::HighContrastKey, Qt::ColorScheme::Light )
                             .usesInverseIcons() );
                REQUIRE(
                    Theme::fromName( Theme::SmyckKey, Qt::ColorScheme::Light ).usesInverseIcons() );
                REQUIRE_FALSE( Theme::fromName( Theme::SmyckLightKey, Qt::ColorScheme::Dark )
                                   .usesInverseIcons() );
            }
        }

        WHEN( "System is chosen" )
        {
            THEN( "it follows the system color scheme" )
            {
                REQUIRE(
                    Theme::fromName( Theme::SystemKey, Qt::ColorScheme::Dark ).usesInverseIcons() );
                REQUIRE_FALSE( Theme::fromName( Theme::SystemKey, Qt::ColorScheme::Light )
                                   .usesInverseIcons() );
            }
        }
    }
}

SCENARIO( "A stored dark palette overrides Dark Tokens", "[theme]" )
{
    GIVEN( "stored overrides for Base and Text" )
    {
        const std::map<QString, QString> overrides{ { "Base", "#101010" }, { "Text", "#C0C0C0" } };

        WHEN( "the Dark Theme is built with them" )
        {
            const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light, overrides );

            THEN( "the Token, palette and stylesheet use the override" )
            {
                REQUIRE( dark.color( ColorToken::Base ) == QColor( "#101010" ) );
                REQUIRE( dark.palette().color( QPalette::Base ) == QColor( "#101010" ) );
                REQUIRE( dark.styleSheet().contains( "#101010", Qt::CaseInsensitive ) );
            }

            THEN( "the placeholder text follows an overridden text color" )
            {
                auto expected = QColor( "#C0C0C0" );
                expected.setAlpha( 128 );
                REQUIRE( dark.color( ColorToken::PlaceholderText ) == expected );
            }
        }

        WHEN( "System resolves to Dark" )
        {
            THEN( "it uses them too" )
            {
                REQUIRE( Theme::fromName( Theme::SystemKey, Qt::ColorScheme::Dark, overrides )
                             .color( ColorToken::Base )
                         == QColor( "#101010" ) );
            }
        }

        WHEN( "another Theme is built with them" )
        {
            THEN( "it ignores them" )
            {
                const auto plain = Theme::fromName( Theme::LightKey, Qt::ColorScheme::Light );
                const auto light
                    = Theme::fromName( Theme::LightKey, Qt::ColorScheme::Light, overrides );
                REQUIRE( light.color( ColorToken::Base ) == plain.color( ColorToken::Base ) );
            }
        }
    }

    GIVEN( "an invalid value and an unknown name" )
    {
        WHEN( "the Dark Theme is built with them" )
        {
            THEN( "they are ignored" )
            {
                const auto plain = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );
                const auto odd
                    = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light,
                                       { { "Base", "not a color" }, { "NoSuchToken", "#fff" } } );
                REQUIRE( odd.color( ColorToken::Base ) == plain.color( ColorToken::Base ) );
            }
        }
    }

    GIVEN( "the palette stored by earlier versions" )
    {
        // Every earlier version saved its full default dark palette, with
        // Window still #121212 before the flatter look (#265).
        const std::map<QString, QString> storedDefaults{
            { "Window", "#121212" },
            { "WindowText", "#E0E0E0" },
            { "Base", "#1E1E1E" },
            { "AlternateBase", "#252526" },
            { "ToolTipBase", "#2D2D30" },
            { "ToolTipText", "#E0E0E0" },
            { "Text", "#E0E0E0" },
            { "Button", "#2D2D30" },
            { "ButtonText", "#E0E0E0" },
            { "Link", "#4D90FE" },
            { "Highlight", "#4D90FE" },
            { "HighlightedText", "#FFFFFF" },
            { "ActiveButton", "#252526" },
            { "DisabledButtonText", "#666666" },
            { "DisabledWindowText", "#666666" },
            { "DisabledText", "#666666" },
            { "DisabledLight", "#252526" },
        };

        WHEN( "the Dark Theme is built with it" )
        {
            THEN( "Dark is unchanged" )
            {
                const auto plain = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );
                const auto stored
                    = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light, storedDefaults );
                for ( const auto token : allColorTokens() ) {
                    INFO( Theme::tokenName( token ).toStdString() );
                    REQUIRE( stored.color( token ) == plain.color( token ) );
                }
            }
        }
    }
}

SCENARIO( "A user stylesheet applies on top of the Theme's stylesheet", "[theme]" )
{
    GIVEN( "a user stylesheet for the Dark Theme" )
    {
        QTemporaryDir userThemes;
        REQUIRE( userThemes.isValid() );
        const QString userRule = "QLabel { color: red; }";
        {
            QFile file( QDir( userThemes.path() ).filePath( "dark.qss" ) );
            REQUIRE( file.open( QIODevice::WriteOnly | QIODevice::Text ) );
            file.write( userRule.toUtf8() );
        }

        WHEN( "the Dark Theme's stylesheet is built with the user file" )
        {
            const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );
            const auto withUser = dark.styleSheetWithUserFile( userThemes.path() );

            THEN( "the user rule follows the Theme's stylesheet" )
            {
                REQUIRE( withUser.startsWith( dark.styleSheet() ) );
                REQUIRE( withUser.endsWith( userRule ) );
            }
        }

        WHEN( "System resolves to Dark" )
        {
            THEN( "the user rule applies too" )
            {
                REQUIRE( Theme::fromName( Theme::SystemKey, Qt::ColorScheme::Dark )
                             .styleSheetWithUserFile( userThemes.path() )
                             .endsWith( userRule ) );
            }
        }

        WHEN( "the Light Theme's stylesheet is built with the user file" )
        {
            THEN( "the Dark user rule does not apply" )
            {
                const auto light = Theme::fromName( Theme::LightKey, Qt::ColorScheme::Light );
                REQUIRE( light.styleSheetWithUserFile( userThemes.path() ) == light.styleSheet() );
            }
        }
    }
}

SCENARIO( "A Theme's arrow icons point in their own direction", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "its up-arrow and down-arrow Tokens name different icons" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( theme.value( StyleToken::ArrowUpIcon )
                         != theme.value( StyleToken::ArrowDownIcon ) );
                REQUIRE( theme.value( StyleToken::ArrowUpIcon ).contains( "arrow-up" ) );
                REQUIRE( theme.value( StyleToken::ArrowDownIcon ).contains( "arrow-down" ) );
            }
        }
    }
}

SCENARIO( "Check boxes show every state distinctly and at one size in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "its check box indicator is 16px" )
        {
            for ( const auto& name : builtInThemes() ) {
                INFO( name.toStdString() );
                REQUIRE( Theme::fromName( name, Qt::ColorScheme::Light )
                             .value( StyleToken::IndicatorSize )
                         == "16px" );
            }
        }

        THEN( "a disabled check box shows a check mark and a dash of its own" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE(
                    theme.value( StyleToken::DisabledCheckIcon ).contains( "check-disabled" ) );
                REQUIRE( theme.value( StyleToken::DisabledIndeterminateIcon )
                             .contains( "dash-disabled" ) );
            }
        }

        THEN( "an indeterminate check box shows a dash, not the check mark" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( theme.value( StyleToken::IndeterminateIcon ).contains( "dash" ) );
                REQUIRE( theme.value( StyleToken::IndeterminateIcon )
                         != theme.value( StyleToken::CheckIcon ) );
            }
        }
    }
}

SCENARIO( "Every size Token is a stylesheet length with a unit", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        // An image Token names an icon or none, the border style Token a border
        // style; every other style Token is a size: one to four lengths, each
        // with a unit unless it is 0.
        static const QRegularExpression image( "^(url\\(.+\\)|none)$" );
        static const QRegularExpression borderStyle( "^(solid|dashed|dotted)$" );
        static const QRegularExpression length( "^(-?\\d+(\\.\\d+)?(px|pt|em|ex)|-?0)$" );

        THEN( "every length of every size Token carries a unit" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                for ( const auto token : allStyleTokens() ) {
                    const auto value = theme.value( token );
                    if ( token == StyleToken::DisabledBorderStyle ) {
                        INFO( name.toStdString()
                              << " DisabledBorderStyle = " << value.toStdString() );
                        REQUIRE( borderStyle.match( value ).hasMatch() );
                        continue;
                    }
                    if ( image.match( value ).hasMatch() ) {
                        continue;
                    }
                    INFO( name.toStdString() << " " << Theme::tokenName( token ).toStdString()
                                             << " = " << value.toStdString() );
                    const auto lengths = value.split( ' ', Qt::SkipEmptyParts );
                    REQUIRE( lengths.size() >= 1 );
                    REQUIRE( lengths.size() <= 4 );
                    for ( const auto& part : lengths ) {
                        INFO( part.toStdString() );
                        REQUIRE( length.match( part ).hasMatch() );
                    }
                }
            }
        }
    }
}

SCENARIO( "Dark draws no frame line brighter than its border", "[theme]" )
{
    GIVEN( "the Dark Theme" )
    {
        const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );

        THEN( "none of the palette roles Fusion draws frames with is lighter than Border" )
        {
            const auto border = dark.color( ColorToken::Border ).lightness();
            for ( const auto token : { ColorToken::Light, ColorToken::Midlight, ColorToken::Mid,
                                       ColorToken::Dark, ColorToken::Shadow } ) {
                INFO( Theme::tokenName( token ).toStdString() );
                REQUIRE( dark.color( token ).lightness() <= border );
            }
        }
    }
}

SCENARIO( "The Command Palette's badge and shortcut Tokens are readable in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "badge text on the badge and shortcut text on a row, selected or not, reach 4.5:1" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( contrastRatio( theme.color( ColorToken::BadgeText ),
                                        theme.color( ColorToken::BadgeBackground ) )
                         >= 4.5 );
                REQUIRE( contrastRatio( theme.color( ColorToken::SecondaryText ),
                                        theme.color( ColorToken::Menu ) )
                         >= 4.5 );
                REQUIRE( contrastRatio( theme.color( ColorToken::WindowText ),
                                        theme.color( ColorToken::Menu ) )
                         >= 4.5 );
                REQUIRE( contrastRatio( theme.color( ColorToken::HighlightedSecondaryText ),
                                        theme.color( ColorToken::Highlight ) )
                         >= 4.5 );
            }
        }
    }
}

SCENARIO( "The Plugin dialog's status badges and warnings are readable in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "StatusText reaches 4.5:1 on each status color" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                for ( const auto token : { ColorToken::StatusOk, ColorToken::StatusWarning,
                                           ColorToken::StatusInactive, ColorToken::StatusInfo } ) {
                    INFO( name.toStdString() << " " << Theme::tokenName( token ).toStdString() );
                    REQUIRE(
                        contrastRatio( theme.color( ColorToken::StatusText ), theme.color( token ) )
                        >= 4.5 );
                }
            }
        }

        THEN( "a warning in StatusWarning reaches 4.5:1 on the Panel of a card" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( contrastRatio( theme.color( ColorToken::StatusWarning ),
                                        theme.color( ColorToken::Panel ) )
                         >= 4.5 );
            }
        }
    }
}

// Text in dialogs and panels comes in three text roles, each sized relative to
// the application font (#1012).
SCENARIO( "The text roles are sized relative to the application font and grow with it", "[theme]" )
{
    GIVEN( "an application font sized in points" )
    {
        QFont font;
        font.setPointSizeF( 13 );

        THEN( "secondary text is 11 of its 13 points, a heading 16 of them" )
        {
            REQUIRE( Theme::textRoleFontSize( TextRole::Secondary, font )
                     == QStringLiteral( "11.0pt" ) );
            REQUIRE( Theme::textRoleFontSize( TextRole::Heading, font )
                     == QStringLiteral( "16.0pt" ) );
            REQUIRE( Theme::textRoleFontSize( TextRole::Normal, font )
                     == QStringLiteral( "13.0pt" ) );
        }

        THEN( "painted text in a role has the same size, and a heading is semibold" )
        {
            REQUIRE( Theme::textRoleFont( TextRole::Secondary, font ).pointSizeF() == 11.0 );
            REQUIRE( Theme::textRoleFont( TextRole::Heading, font ).pointSizeF() == 16.0 );
            REQUIRE( Theme::textRoleFont( TextRole::Heading, font ).weight() == QFont::DemiBold );
            REQUIRE( Theme::textRoleFont( TextRole::Normal, font ) == font );
        }

        WHEN( "the font is twice as large" )
        {
            font.setPointSizeF( 26 );

            THEN( "so is text in every role" )
            {
                REQUIRE( Theme::textRoleFontSize( TextRole::Secondary, font )
                         == QStringLiteral( "22.0pt" ) );
                REQUIRE( Theme::textRoleFontSize( TextRole::Heading, font )
                         == QStringLiteral( "32.0pt" ) );
                REQUIRE( Theme::textRoleFont( TextRole::Secondary, font ).pointSizeF() == 22.0 );
                REQUIRE( Theme::textRoleFont( TextRole::Heading, font ).pointSizeF() == 32.0 );
            }
        }
    }

    GIVEN( "an application font sized in pixels" )
    {
        QFont font;
        font.setPixelSize( 26 );

        THEN( "text roles are sized in pixels too" )
        {
            REQUIRE( Theme::textRoleFontSize( TextRole::Secondary, font )
                     == QStringLiteral( "22px" ) );
            REQUIRE( Theme::textRoleFontSize( TextRole::Heading, font )
                     == QStringLiteral( "32px" ) );
            REQUIRE( Theme::textRoleFont( TextRole::Secondary, font ).pixelSize() == 22 );
            REQUIRE( Theme::textRoleFont( TextRole::Heading, font ).pixelSize() == 32 );
        }
    }

    GIVEN( "the stylesheet of a Theme" )
    {
        const auto theme = Theme::fromName( Theme::LightKey, Qt::ColorScheme::Light );
        const auto styleSheet = theme.styleSheet();

        THEN( "it sizes secondary text and headings from the application font" )
        {
            REQUIRE( styleSheet.contains( QStringLiteral( "font-size: %1;" )
                                              .arg( Theme::textRoleFontSize(
                                                  TextRole::Secondary, QApplication::font() ) ) ) );
            REQUIRE( styleSheet.contains(
                QStringLiteral( "font-size: %1;" )
                    .arg( Theme::textRoleFontSize( TextRole::Heading, QApplication::font() ) ) ) );
        }
    }
}

SCENARIO( "A dialog's default button is readable and shows its focus in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "its text reaches 4.5:1 on the button, resting and hovered, and 7:1 in High "
              "Contrast" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                const auto minimum = name == Theme::HighContrastKey ? 7.0 : 4.5;
                const auto text = theme.color( ColorToken::DefaultButtonText );
                REQUIRE( contrastRatio( text, theme.color( ColorToken::DefaultButton ) )
                         >= minimum );
                REQUIRE( contrastRatio( text, theme.color( ColorToken::DefaultButtonHover ) )
                         >= minimum );
            }
        }

        THEN( "its border and its focus border reach 3:1 on the window" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                const auto window = theme.color( ColorToken::Window );
                REQUIRE( contrastRatio( theme.color( ColorToken::DefaultButtonBorder ), window )
                         >= 3.0 );
                REQUIRE(
                    contrastRatio( theme.color( ColorToken::DefaultButtonFocusBorder ), window )
                    >= 3.0 );
            }
        }
    }

    GIVEN( "the High Contrast Theme" )
    {
        const auto theme = Theme::fromName( Theme::HighContrastKey, Qt::ColorScheme::Light );

        THEN( "the default button is outlined, not filled" )
        {
            REQUIRE( theme.color( ColorToken::DefaultButton )
                     == theme.color( ColorToken::Button ) );
        }

        THEN( "it shows focus like every push button: in Highlight, on an input border at rest" )
        {
            // In a dialog the focused push button becomes the default one
            // (autoDefault), so a resting border in Highlight would hide focus.
            REQUIRE( theme.color( ColorToken::DefaultButtonBorder )
                     == theme.color( ColorToken::InputBorder ) );
            REQUIRE( theme.color( ColorToken::DefaultButtonFocusBorder )
                     == theme.color( ColorToken::Highlight ) );
        }
    }
}

SCENARIO( "A checked button's icon contrasts with the Checked color in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "the icon variant for the checked state is light on a dark Checked color and dark "
              "on a light one, reaching 3:1" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                // The inverse variants are drawn in white, the others in black.
                const QColor icon( theme.usesInverseIconsWhenChecked() ? Qt::white : Qt::black );
                REQUIRE( contrastRatio( icon, theme.color( ColorToken::Checked ) ) >= 3.0 );
            }
        }

        THEN( "Light and Dark show the same variant checked as unchecked" )
        {
            for ( const auto& name : { QString( Theme::LightKey ), QString( Theme::DarkKey ) } ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( theme.usesInverseIconsWhenChecked() == theme.usesInverseIcons() );
            }
        }
    }
}

SCENARIO( "High Contrast's progress bar text is readable over the filled and the empty part",
          "[theme]" )
{
    GIVEN( "the High Contrast Theme" )
    {
        const auto theme = Theme::fromName( Theme::HighContrastKey, Qt::ColorScheme::Light );

        THEN( "the text reaches 4.5:1 on the chunk and on the bar" )
        {
            const auto text = theme.color( ColorToken::Text );
            REQUIRE( contrastRatio( text, theme.color( ColorToken::ProgressChunk ) ) >= 4.5 );
            REQUIRE( contrastRatio( text, theme.color( ColorToken::Panel ) ) >= 4.5 );
        }

        THEN( "the chunk is outlined in a color that reaches 3:1 on the bar" )
        {
            REQUIRE( theme.value( StyleToken::ProgressChunkBorderWidth )
                     != QStringLiteral( "0px" ) );
            REQUIRE( contrastRatio( theme.color( ColorToken::Highlight ),
                                    theme.color( ColorToken::Panel ) )
                     >= 3.0 );
        }
    }

    GIVEN( "a stored Dark override of Highlight" )
    {
        THEN( "Dark's progress chunk follows it" )
        {
            const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light,
                                               { { "Highlight", "#FF8800" } } );
            REQUIRE( dark.color( ColorToken::ProgressChunk ) == QColor( "#FF8800" ) );
        }
    }
}

SCENARIO( "High Contrast shows hovered and disabled push buttons differently", "[theme]" )
{
    GIVEN( "the High Contrast Theme" )
    {
        const auto theme = Theme::fromName( Theme::HighContrastKey, Qt::ColorScheme::Light );

        THEN( "a hovered push button changes its background, border and text" )
        {
            REQUIRE( theme.color( ColorToken::ButtonHover ) != theme.color( ColorToken::Button ) );
            REQUIRE( theme.color( ColorToken::InputHoverBorder )
                     != theme.color( ColorToken::InputBorder ) );
            REQUIRE( theme.color( ColorToken::HoverText )
                     != theme.color( ColorToken::ButtonText ) );
        }

        THEN( "a disabled push button has a gray, dashed border and gray text" )
        {
            REQUIRE( theme.value( StyleToken::DisabledBorderStyle ) == QStringLiteral( "dashed" ) );
            REQUIRE( theme.color( ColorToken::DisabledBorder ).saturation() == 0 );
            REQUIRE( theme.color( ColorToken::DisabledBorder ).lightness()
                     < theme.color( ColorToken::InputBorder ).lightness() );
            REQUIRE( theme.color( ColorToken::DisabledButtonText ).lightness()
                     < theme.color( ColorToken::ButtonText ).lightness() );
        }
    }

    GIVEN( "Light and Dark" )
    {
        THEN( "their hover text is their button text, and disabled borders stay solid" )
        {
            for ( const auto& name : { QString( Theme::LightKey ), QString( Theme::DarkKey ) } ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( theme.color( ColorToken::HoverText )
                         == theme.color( ColorToken::ButtonText ) );
                REQUIRE( theme.value( StyleToken::DisabledBorderStyle )
                         == QStringLiteral( "solid" ) );
            }
        }
    }
}

SCENARIO( "Buttons and inputs are one height in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "its ControlHeight is 26px" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( theme.value( StyleToken::ControlHeight ) == QStringLiteral( "26px" ) );
            }
        }
    }
}

SCENARIO( "A control's content height falls back to 26px without a ControlHeight in px", "[theme]" )
{
    GIVEN( "a ControlHeight in px" )
    {
        THEN( "the content height is it inside the border" )
        {
            REQUIRE(
                Theme::controlContentHeight( QStringLiteral( "26px" ), QStringLiteral( "1px" ) )
                == QStringLiteral( "24px" ) );
            REQUIRE(
                Theme::controlContentHeight( QStringLiteral( "30px" ), QStringLiteral( "2px" ) )
                == QStringLiteral( "26px" ) );
        }
    }

    GIVEN( "no ControlHeight, or one not in px" )
    {
        THEN( "the content height is that of a 26px control, never negative" )
        {
            for ( const auto& height : { QString{}, QStringLiteral( "auto" ),
                                         QStringLiteral( "2em" ), QStringLiteral( "-4px" ) } ) {
                INFO( height.toStdString() );
                REQUIRE( Theme::controlContentHeight( height, QStringLiteral( "1px" ) )
                         == QStringLiteral( "24px" ) );
            }
        }
    }
}

SCENARIO( "A disabled button keeps the frame of an enabled one but in High Contrast", "[theme]" )
{
    GIVEN( "every Theme but High Contrast" )
    {
        THEN( "a disabled button's border is an enabled one's, solid, and only its text is dimmed" )
        {
            for ( const auto& name : builtInThemes() ) {
                if ( name == Theme::HighContrastKey ) {
                    continue;
                }
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( theme.color( ColorToken::DisabledButtonBorder )
                         == theme.color( ColorToken::InputBorder ) );
                REQUIRE( theme.value( StyleToken::DisabledBorderStyle )
                         == QStringLiteral( "solid" ) );
                REQUIRE( theme.color( ColorToken::DisabledButtonText )
                         != theme.color( ColorToken::ButtonText ) );
            }
        }
    }

    GIVEN( "the High Contrast Theme" )
    {
        const auto theme = Theme::fromName( Theme::HighContrastKey, Qt::ColorScheme::Light );

        THEN( "a disabled button's border is gray and dashed" )
        {
            REQUIRE( theme.value( StyleToken::DisabledBorderStyle ) == QStringLiteral( "dashed" ) );
            REQUIRE( theme.color( ColorToken::DisabledButtonBorder ).saturation() == 0 );
            REQUIRE( theme.color( ColorToken::DisabledButtonBorder ).lightness()
                     < theme.color( ColorToken::InputBorder ).lightness() );
        }
    }
}

SCENARIO( "Every Theme's line numbers read against its Viewport margin", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "its line-number text has at least WCAG AA contrast against its margin" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( contrastRatio( theme.color( ColorToken::LineNumberText ),
                                        theme.color( ColorToken::ViewportMargin ) )
                         >= 4.5 );
            }
        }
    }
}

SCENARIO( "A radio button indicator is round in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        // Qt ignores a border radius larger than half the indicator's box, so
        // the radius is exactly half of it: the indicator and its 2px border.
        static const QRegularExpression pixels( "^(\\d+)px$" );

        THEN( "the radio indicator radius is half the indicator size plus its border" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                const auto size = pixels.match( theme.value( StyleToken::IndicatorSize ) );
                const auto radius = pixels.match( theme.value( StyleToken::RadioIndicatorRadius ) );
                REQUIRE( size.hasMatch() );
                REQUIRE( radius.hasMatch() );
                REQUIRE( radius.captured( 1 ).toInt() == size.captured( 1 ).toInt() / 2 + 2 );
            }
        }
    }
}

SCENARIO( "An error marker's text is readable in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "its error text has at least WCAG AA contrast against the error background" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( contrastRatio( theme.color( ColorToken::ErrorText ),
                                        theme.color( ColorToken::ErrorBackground ) )
                         >= 4.5 );
            }
        }

        // The Regex Lab writes what is wrong with a pattern in ErrorText
        // straight on its window (#1008).
        THEN( "its error text reaches 4.5:1 on the window too" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( contrastRatio( theme.color( ColorToken::ErrorText ),
                                        theme.color( ColorToken::Window ) )
                         >= 4.5 );
            }
        }
    }
}

// The Regex Lab marks the matches of each sub-pattern of a logical
// combination in a match color of the Theme (#1008).
SCENARIO( "The Regex Lab's match colors are readable in every Theme", "[theme][regexlab]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "each of its four match colors has text reaching 4.5:1 on its background" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                for ( std::size_t index = 0; index < RegexMatchColorCount; ++index ) {
                    INFO( name.toStdString() << " match color " << index + 1 );
                    const auto colors = theme.regexMatchColors( index );
                    REQUIRE( colors.text.isValid() );
                    REQUIRE( colors.background.isValid() );
                    REQUIRE( colors.background.alpha() == 255 );
                    REQUIRE( contrastRatio( colors.text, colors.background ) >= 4.5 );
                }
            }
        }

        THEN( "the four match colors differ from each other" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                std::set<QRgb> backgrounds;
                for ( std::size_t index = 0; index < RegexMatchColorCount; ++index ) {
                    backgrounds.insert( theme.regexMatchColors( index ).background.rgb() );
                }
                REQUIRE( backgrounds.size() == RegexMatchColorCount );
            }
        }

        THEN( "a fifth sub-pattern and beyond reuse the four in turn" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                for ( std::size_t index = 0; index < RegexMatchColorCount; ++index ) {
                    const auto first = theme.regexMatchColors( index );
                    const auto again = theme.regexMatchColors( index + RegexMatchColorCount );
                    REQUIRE( again.text == first.text );
                    REQUIRE( again.background == first.background );
                }
            }
        }
    }

    GIVEN( "the Light Theme" )
    {
        const auto light = Theme::fromName( Theme::LightKey, Qt::ColorScheme::Light );

        THEN( "it keeps the yellow green blue and pink with black text the Lab always had" )
        {
            const std::array<QColor, RegexMatchColorCount> backgrounds{ QColor( 255, 225, 80 ),
                                                                        QColor( 150, 225, 150 ),
                                                                        QColor( 150, 200, 255 ),
                                                                        QColor( 255, 175, 210 ) };
            for ( std::size_t index = 0; index < RegexMatchColorCount; ++index ) {
                INFO( "match color " << index + 1 );
                REQUIRE( light.regexMatchColors( index ).background == backgrounds[ index ] );
                REQUIRE( light.regexMatchColors( index ).text == QColor( Qt::black ) );
            }
        }
    }

    GIVEN( "the Dark Theme" )
    {
        const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );

        THEN( "it marks matches in dark colors with light text" )
        {
            for ( std::size_t index = 0; index < RegexMatchColorCount; ++index ) {
                INFO( "match color " << index + 1 );
                const auto colors = dark.regexMatchColors( index );
                REQUIRE( colors.background.lightnessF() < 0.4f );
                REQUIRE( colors.text.lightnessF() > 0.8f );
            }
        }
    }
}

// A new chart series gets its color from the series palette of the Theme
// (#1009).
SCENARIO( "Every Theme gives ten series colors that show on its chart", "[theme][chart]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "each of its ten series colors reaches 3:1 against the Base its chart is drawn on" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                const auto chartBackground = theme.color( ColorToken::Base );
                for ( std::size_t index = 0; index < SeriesColorCount; ++index ) {
                    INFO( name.toStdString() << " series color " << index + 1 );
                    const auto color = theme.seriesColor( index );
                    REQUIRE( color.isValid() );
                    REQUIRE( color.alpha() == 255 );
                    REQUIRE( contrastRatio( color, chartBackground ) >= 3.0 );
                }
            }
        }

        THEN( "the ten series colors differ from each other" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                std::set<QRgb> colors;
                for ( std::size_t index = 0; index < SeriesColorCount; ++index ) {
                    colors.insert( theme.seriesColor( index ).rgb() );
                }
                REQUIRE( colors.size() == SeriesColorCount );
            }
        }

        THEN( "an eleventh series and beyond reuse the ten in turn" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                for ( std::size_t index = 0; index < SeriesColorCount; ++index ) {
                    REQUIRE( theme.seriesColor( index + SeriesColorCount )
                             == theme.seriesColor( index ) );
                }
            }
        }
    }

    GIVEN( "the Light and the Dark Theme" )
    {
        const auto light = Theme::fromName( Theme::LightKey, Qt::ColorScheme::Light );
        const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );

        THEN( "each has a palette of its own" )
        {
            for ( std::size_t index = 0; index < SeriesColorCount; ++index ) {
                INFO( "series color " << index + 1 );
                REQUIRE( light.seriesColor( index ) != dark.seriesColor( index ) );
            }
        }
    }
}

// The capture groups of a Naming Rule are marked in colors of the Theme, told
// apart by their lightness too, not only by their hue (#1016).
SCENARIO( "Every Theme gives four capture group colors that differ in lightness",
          "[theme][valuenames]" )
{
    // The CIE L* lightness, from 0 to 100.
    const auto lightness = []( const QColor& color ) {
        const auto linear = []( float value ) {
            const double channel = static_cast<double>( value );
            return channel <= 0.04045 ? channel / 12.92
                                      : std::pow( ( channel + 0.055 ) / 1.055, 2.4 );
        };
        const auto luminance = 0.2126 * linear( color.redF() ) + 0.7152 * linear( color.greenF() )
                               + 0.0722 * linear( color.blueF() );
        return luminance > 216.0 / 24389.0 ? 116.0 * std::cbrt( luminance ) - 16.0
                                           : luminance * 24389.0 / 27.0;
    };

    GIVEN( "each built-in Theme" )
    {
        THEN( "each capture group color reads at 4.5:1 on the Base and the Window" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                for ( std::size_t index = 0; index < CaptureGroupColorCount; ++index ) {
                    INFO( name.toStdString() << " capture group color " << index + 1 );
                    const auto color = theme.captureGroupColor( index );
                    REQUIRE( color.isValid() );
                    REQUIRE( color.alpha() == 255 );
                    REQUIRE( contrastRatio( color, theme.color( ColorToken::Base ) ) >= 4.5 );
                    REQUIRE( contrastRatio( color, theme.color( ColorToken::Window ) ) >= 4.5 );
                }
            }
        }

        THEN( "any two capture group colors differ by at least 8 in lightness" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                for ( std::size_t first = 0; first < CaptureGroupColorCount; ++first ) {
                    for ( std::size_t second = first + 1; second < CaptureGroupColorCount;
                          ++second ) {
                        INFO( name.toStdString() << " capture group colors " << first + 1
                                                 << " and " << second + 1 );
                        REQUIRE( std::abs( lightness( theme.captureGroupColor( first ) )
                                           - lightness( theme.captureGroupColor( second ) ) )
                                 >= 8.0 );
                    }
                }
            }
        }

        THEN( "a fifth capture group and beyond reuse the four in turn" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                for ( std::size_t index = 0; index < CaptureGroupColorCount; ++index ) {
                    REQUIRE( theme.captureGroupColor( index + CaptureGroupColorCount )
                             == theme.captureGroupColor( index ) );
                }
            }
        }
    }
}

SCENARIO( "The pull-to-follow bar's stripes stand out in every Theme", "[theme]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "the stripes have at least 3:1 contrast against the window color they are drawn on" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( contrastRatio( theme.color( ColorToken::PullToFollowStripe ),
                                        theme.color( ColorToken::Window ) )
                         >= 3.0 );
            }
        }
    }
}

// The Table View has no gutter, so it colors the Row of a Match, a Mark and a
// Mark that is a Match. The Row's text is the Theme's text color (#590).
SCENARIO( "A Match's and a Mark's Row is readable in every Theme", "[theme]" )
{
    const std::array rowTokens{ ColorToken::MatchRow, ColorToken::MarkRow,
                                ColorToken::MarkedMatchRow };

    GIVEN( "each built-in Theme" )
    {
        THEN( "its text reaches 4.5:1 on each Row color, and 7:1 in High Contrast" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                const auto minimum = name == Theme::HighContrastKey ? 7.0 : 4.5;
                for ( const auto token : rowTokens ) {
                    INFO( name.toStdString() << " " << Theme::tokenName( token ).toStdString() );
                    REQUIRE( theme.color( token ).isValid() );
                    REQUIRE( theme.color( token ).alpha() == 255 );
                    REQUIRE( contrastRatio( theme.color( ColorToken::Text ), theme.color( token ) )
                             >= minimum );
                }
            }
        }

        THEN( "the three Row colors differ from each other, from the Base and from the "
              "selection" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                QList<QRgb> colors{ theme.color( ColorToken::Base ).rgb(),
                                    theme.color( ColorToken::Highlight ).rgb() };
                for ( const auto token : rowTokens ) {
                    colors.append( theme.color( token ).rgb() );
                }
                auto distinct = colors;
                std::sort( distinct.begin(), distinct.end() );
                distinct.erase( std::unique( distinct.begin(), distinct.end() ), distinct.end() );
                REQUIRE( distinct.size() == colors.size() );
            }
        }
    }

    GIVEN( "Dark overrides stored before the Row colors were Tokens" )
    {
        const std::map<QString, QString> overrides{ { "Window", "#101010" },
                                                    { "Text", "#D0D0D0" } };

        THEN( "the Row colors are Dark's own" )
        {
            const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );
            const auto overridden
                = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light, overrides );
            for ( const auto token : rowTokens ) {
                INFO( Theme::tokenName( token ).toStdString() );
                REQUIRE( overridden.color( token ) == dark.color( token ) );
            }
        }
    }
}

namespace {

// The lengths of a size Token in pixels, e.g. "4px 12px" -> { 4, 12 }; "0"
// is 0px.
std::vector<int> pixelLengths( const QString& value )
{
    static const QRegularExpression length( "^(-?\\d+)(px)?$" );
    std::vector<int> result;
    for ( const auto& part : value.split( ' ', Qt::SkipEmptyParts ) ) {
        const auto match = length.match( part );
        REQUIRE( match.hasMatch() );
        result.push_back( match.captured( 1 ).toInt() );
    }
    return result;
}

int pixels( const QString& value )
{
    const auto lengths = pixelLengths( value );
    REQUIRE( lengths.size() == 1 );
    return lengths.front();
}

// A padding Token within a border of width border: the lengths of each side
// grown by the border, which is the room the widget takes around its content.
std::vector<int> outerPadding( const QString& padding, int border )
{
    auto lengths = pixelLengths( padding );
    for ( auto& length : lengths ) {
        length += border;
    }
    return lengths;
}

} // namespace

SCENARIO( "Themes differ in color only, not in sizes or shapes", "[theme]" )
{
    // Dark is the reference for sizes and shapes (#264). High Contrast may
    // draw thicker borders and outlines; where a border grows, the padding
    // inside it shrinks by as much, so the widget keeps Dark's geometry.
    const auto dark = Theme::fromName( Theme::DarkKey, Qt::ColorScheme::Light );
    static const QRegularExpression image( "^(url\\(.+\\)|none)$" );

    GIVEN( "every Theme but High Contrast" )
    {
        THEN( "every size and shape Token has Dark's value" )
        {
            for ( const auto& name : { QString( Theme::LightKey ), QString( Theme::SmyckKey ),
                                       QString( Theme::SmyckLightKey ) } ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                for ( const auto token : allStyleTokens() ) {
                    if ( image.match( dark.value( token ) ).hasMatch() ) {
                        continue;
                    }
                    INFO( name.toStdString() << " " << Theme::tokenName( token ).toStdString() );
                    REQUIRE( theme.value( token ) == dark.value( token ) );
                }
            }
        }
    }

    GIVEN( "the High Contrast Theme" )
    {
        const auto highContrast = Theme::fromName( Theme::HighContrastKey, Qt::ColorScheme::Light );
        const auto border = pixels( highContrast.value( StyleToken::BorderWidth ) );
        const auto darkBorder = pixels( dark.value( StyleToken::BorderWidth ) );
        const auto outline = pixels( highContrast.value( StyleToken::OutlineWidth ) );
        const auto darkOutline = pixels( dark.value( StyleToken::OutlineWidth ) );

        // High Contrast draws square corners (#265).
        const std::vector<StyleToken> radiusTokens{ StyleToken::ControlRadius,
                                                    StyleToken::PopupRadius,
                                                    StyleToken::HandleRadius,
                                                    StyleToken::MenuBarItemRadius };
        const std::vector<StyleToken> borderTokens{
            StyleToken::BorderWidth, StyleToken::OutlineWidth, StyleToken::BoxBorderWidth,
            StyleToken::ProgressChunkBorderWidth, StyleToken::DisabledBorderStyle
        };
        const std::vector<StyleToken> paddingsInBorder{ StyleToken::ButtonPadding,
                                                        StyleToken::ToolButtonPadding,
                                                        StyleToken::InputPadding };

        THEN( "its borders and outlines are at least as thick as Dark's" )
        {
            REQUIRE( border >= darkBorder );
            REQUIRE( outline >= darkOutline );
        }

        THEN( "its corners are square" )
        {
            for ( const auto token : radiusTokens ) {
                INFO( Theme::tokenName( token ).toStdString() );
                REQUIRE( pixels( highContrast.value( token ) ) == 0 );
            }
        }

        THEN( "a padding inside a border shrinks by as much as the border grows" )
        {
            for ( const auto token : paddingsInBorder ) {
                INFO( Theme::tokenName( token ).toStdString() );
                REQUIRE( outerPadding( highContrast.value( token ), border )
                         == outerPadding( dark.value( token ), darkBorder ) );
            }
        }

        THEN( "the tab pane overlaps the tabs by its box border, and a scroll bar's outline "
              "adds to its extent" )
        {
            REQUIRE( pixels( highContrast.value( StyleToken::TabPaneOffset ) )
                     == -pixels( highContrast.value( StyleToken::BoxBorderWidth ) ) );
            REQUIRE( pixels( dark.value( StyleToken::TabPaneOffset ) )
                     == -pixels( dark.value( StyleToken::BoxBorderWidth ) ) );
            REQUIRE( pixels( highContrast.value( StyleToken::ScrollBarExtent ) ) - 2 * outline
                     == pixels( dark.value( StyleToken::ScrollBarExtent ) ) - 2 * darkOutline );
        }

        THEN( "every other size and shape Token has Dark's value" )
        {
            for ( const auto token : allStyleTokens() ) {
                if ( image.match( dark.value( token ) ).hasMatch()
                     || std::find( borderTokens.begin(), borderTokens.end(), token )
                            != borderTokens.end()
                     || std::find( radiusTokens.begin(), radiusTokens.end(), token )
                            != radiusTokens.end()
                     || std::find( paddingsInBorder.begin(), paddingsInBorder.end(), token )
                            != paddingsInBorder.end()
                     || token == StyleToken::TabPaneOffset
                     || token == StyleToken::ScrollBarExtent ) {
                    continue;
                }
                INFO( Theme::tokenName( token ).toStdString() );
                REQUIRE( highContrast.value( token ) == dark.value( token ) );
            }
        }
    }

    GIVEN( "each built-in Theme" )
    {
        THEN( "an unselected tab shows no underline, only the selected one does" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                REQUIRE( theme.color( ColorToken::TabUnderline ).alpha() == 0 );
            }
        }
    }
}

SCENARIO( "Every Theme gives the 16 basic ANSI colors", "[theme][ansi]" )
{
    GIVEN( "each built-in Theme" )
    {
        THEN( "all 16 are valid and opaque" )
        {
            for ( const auto& name : builtInThemes() ) {
                const auto theme = Theme::fromName( name, Qt::ColorScheme::Light );
                INFO( name.toStdString() );
                for ( const auto& color : theme.ansiColors() ) {
                    REQUIRE( color.isValid() );
                    REQUIRE( color.alpha() == 255 );
                }
            }
        }
    }

    GIVEN( "the Smyck Themes" )
    {
        THEN( "they give the SMYCK scheme's colors, in ANSI order" )
        {
            const std::array<QColor, AnsiBasicColorCount> smyck{
                QColor( "#000000" ), QColor( "#C75646" ), QColor( "#8EB33B" ), QColor( "#D0B03C" ),
                QColor( "#4E90A7" ), QColor( "#C8A0D1" ), QColor( "#218693" ), QColor( "#B0B0B0" ),
                QColor( "#5D5D5D" ), QColor( "#E09690" ), QColor( "#CDEE69" ), QColor( "#FFE377" ),
                QColor( "#9CD9F0" ), QColor( "#FBB1F9" ), QColor( "#77DFD8" ), QColor( "#F7F7F7" ),
            };
            for ( const auto name : { Theme::SmyckKey, Theme::SmyckLightKey } ) {
                INFO( name.data() );
                REQUIRE( Theme::fromName( name, Qt::ColorScheme::Light ).ansiColors() == smyck );
            }
        }
    }

    GIVEN( "Light, Dark and High Contrast" )
    {
        THEN( "they give the xterm colors" )
        {
            for ( const auto name : { Theme::LightKey, Theme::DarkKey, Theme::HighContrastKey } ) {
                INFO( name.data() );
                const auto colors = Theme::fromName( name, Qt::ColorScheme::Light ).ansiColors();
                REQUIRE( colors[ 1 ] == QColor( "#CD0000" ) );
                REQUIRE( colors[ 12 ] == QColor( "#5C5CFF" ) );
                REQUIRE( colors[ 15 ] == QColor( "#FFFFFF" ) );
            }
        }
    }
}
