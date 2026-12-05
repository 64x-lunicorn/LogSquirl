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

#include "theme.h"

#include "configuration.h"
#include "datalocation.h"
#include "log.h"

#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFont>
#include <QMetaObject>
#include <QPointer>
#include <QRegularExpression>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QTextStream>
#include <QVariant>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

// The stylesheet template is compiled into this static library. Nothing else
// references that resource object, so a linker may drop it unless it is
// initialized explicitly. Q_INIT_RESOURCE must be used outside a namespace.
static void initStyleSheetTemplateResource()
{
    static const bool initialized = [] {
        Q_INIT_RESOURCE( theme );
        return true;
    }();
    Q_UNUSED( initialized );
}

namespace {

#define LOGSQUIRL_TOKEN_NAME( name ) QStringLiteral( #name ),

const std::array<QString, ColorTokenCount>& colorTokenNames()
{
    static const std::array<QString, ColorTokenCount> names{ LOGSQUIRL_COLOR_TOKENS(
        LOGSQUIRL_TOKEN_NAME ) };
    return names;
}

const std::array<QString, StyleTokenCount>& styleTokenNames()
{
    static const std::array<QString, StyleTokenCount> names{ LOGSQUIRL_STYLE_TOKENS(
        LOGSQUIRL_TOKEN_NAME ) };
    return names;
}

#undef LOGSQUIRL_TOKEN_NAME

std::size_t indexOf( ColorToken token )
{
    return static_cast<std::size_t>( token );
}

std::size_t indexOf( StyleToken token )
{
    return static_cast<std::size_t>( token );
}

const QString& styleSheetTemplate()
{
    static const QString text = [] {
        initStyleSheetTemplateResource();
        QFile file( QStringLiteral( ":/themes/theme.qss" ) );
        if ( !file.open( QIODevice::ReadOnly | QIODevice::Text ) ) {
            LOG_ERROR << "Stylesheet template not found";
            return QString{};
        }
        return QString::fromUtf8( file.readAll() );
    }();
    return text;
}

QString styleSheetValue( const QColor& color )
{
    if ( color.alpha() == 255 ) {
        return color.name( QColor::HexRgb ).toUpper();
    }
    if ( color.alpha() == 0 ) {
        return QStringLiteral( "transparent" );
    }
    return QStringLiteral( "rgba(%1, %2, %3, %4)" )
        .arg( color.red() )
        .arg( color.green() )
        .arg( color.blue() )
        .arg( color.alpha() );
}

Theme& activeTheme()
{
    static Theme theme = Theme::fromName( Theme::defaultTheme(), Qt::ColorScheme::Light );
    return theme;
}

// The stored name last applied: unlike the active Theme, it can be System.
QString& chosenName()
{
    static QString name = Theme::defaultTheme();
    return name;
}

struct Refresh {
    QPointer<QObject> context;
    std::function<void()> refresh;
};

std::vector<Refresh>& refreshes()
{
    static std::vector<Refresh> list;
    return list;
}

// The Fusion style apply() installed. Null before the first apply(), and
// again if something else replaced the application style since.
QPointer<QStyle>& installedFusion()
{
    static QPointer<QStyle> style;
    return style;
}

// Where System reads the operating system's color scheme from; empty for
// QStyleHints. Only tests replace it.
std::function<Qt::ColorScheme()>& systemColorSchemeSource()
{
    static std::function<Qt::ColorScheme()> source;
    return source;
}

// The Color Labels of Light, Dark and High Contrast: the colors LogSquirl
// has given them since they existed. Label 9 has no text color of its own, so
// a labelled word keeps the color of its Log Line.
const std::array<ColorLabelColors, ColorLabelCount>& classicColorLabels()
{
    static const std::array<ColorLabelColors, ColorLabelCount> labels{ {
        { QColor( "#001e80" ), QColor( "#a1b7ff" ) },
        { QColor( "#80005D" ), QColor( "#ffa1c6" ) },
        { QColor( "#0f8000" ), QColor( "#acffa1" ) },
        { QColor( "#806000" ), QColor( "#ffe8a1" ) },
        { QColor( "#420080" ), QColor( "#d2a1ff" ) },
        { QColor( "#007f80" ), QColor( "#a1feff" ) },
        { QColor( "#004e80" ), QColor( "#a1dbff" ) },
        { QColor( "#120080" ), QColor( "#a29ccf" ) },
        { QColor(), QColor( Qt::gray ) },
    } };
    return labels;
}

// The Color Labels of both Smyck Themes: the light ANSI colors of the scheme,
// in the hue order of the classic labels, on the scheme's own background.
// Label 9 is its light black, which needs light text; every other label
// reaches 4.5:1 with the background color as its text. Smyck and Smyck Light
// share them, so switching between the two leaves the Color Labels alone.
const std::array<ColorLabelColors, ColorLabelCount>& smyckColorLabels()
{
    static const std::array<ColorLabelColors, ColorLabelCount> labels{ {
        { QColor( "#1B1B1B" ), QColor( "#9CD9F0" ) },
        { QColor( "#1B1B1B" ), QColor( "#FBB1F9" ) },
        { QColor( "#1B1B1B" ), QColor( "#CDEE69" ) },
        { QColor( "#1B1B1B" ), QColor( "#FFE377" ) },
        { QColor( "#1B1B1B" ), QColor( "#C8A0D1" ) },
        { QColor( "#1B1B1B" ), QColor( "#77DFD8" ) },
        { QColor( "#1B1B1B" ), QColor( "#4E90A7" ) },
        { QColor( "#1B1B1B" ), QColor( "#E09690" ) },
        { QColor( "#F7F7F7" ), QColor( "#5D5D5D" ) },
    } };
    return labels;
}

// The basic ANSI colors of Light, Dark and High Contrast: xterm's defaults,
// which most terminals start from.
const std::array<QColor, AnsiBasicColorCount>& xtermAnsiColors()
{
    static const std::array<QColor, AnsiBasicColorCount> colors{
        QColor( "#000000" ), QColor( "#CD0000" ), QColor( "#00CD00" ), QColor( "#CDCD00" ),
        QColor( "#0000EE" ), QColor( "#CD00CD" ), QColor( "#00CDCD" ), QColor( "#E5E5E5" ),
        QColor( "#7F7F7F" ), QColor( "#FF0000" ), QColor( "#00FF00" ), QColor( "#FFFF00" ),
        QColor( "#5C5CFF" ), QColor( "#FF00FF" ), QColor( "#00FFFF" ), QColor( "#FFFFFF" ),
    };
    return colors;
}

// The basic ANSI colors of both Smyck Themes: the SMYCK scheme's own
// (https://color.smyck.org/, the `colors` file of its repository).
const std::array<QColor, AnsiBasicColorCount>& smyckAnsiColors()
{
    static const std::array<QColor, AnsiBasicColorCount> colors{
        QColor( "#000000" ), QColor( "#C75646" ), QColor( "#8EB33B" ), QColor( "#D0B03C" ),
        QColor( "#4E90A7" ), QColor( "#C8A0D1" ), QColor( "#218693" ), QColor( "#B0B0B0" ),
        QColor( "#5D5D5D" ), QColor( "#E09690" ), QColor( "#CDEE69" ), QColor( "#FFE377" ),
        QColor( "#9CD9F0" ), QColor( "#FBB1F9" ), QColor( "#77DFD8" ), QColor( "#F7F7F7" ),
    };
    return colors;
}

// Every earlier version saved its full default dark palette. A stored color
// that was the default before a Dark Token changed is that old default, not
// a choice, so it does not override the new one.
bool isRetiredDarkDefault( const QString& token, const QColor& color )
{
    // Window before the flatter look (#265).
    return token == Theme::tokenName( ColorToken::Window )
           && color == QColor::fromString( QLatin1String( "#121212" ) );
}

} // namespace

// ---------------------------------------------------------------------------
//  Token definitions -- the only place where a Theme's values are written.
// ---------------------------------------------------------------------------

Theme Theme::light()
{
    Theme theme;
    theme.name_ = LightKey;
    theme.isDark_ = false;
    theme.userStyleSheetFileName_ = QStringLiteral( "fusion-light.qss" );
    theme.colorLabels_ = classicColorLabels();
    theme.ansiColors_ = xtermAnsiColors();

    using enum ColorToken;
    theme.setColors( {
        { Window, "#F8F9FA" },
        { WindowText, "#212529" },
        { Base, "#FFFFFF" },
        { AlternateBase, "#F8F9FA" },
        { ToolTipBase, "#343A40" },
        { ToolTipText, "#F8F9FA" },
        { Text, "#212529" },
        { Button, "#E9ECEF" },
        { ButtonText, "#212529" },
        { Link, "#0056B3" },
        { Highlight, "#0056B3" },
        { HighlightedText, "#FFFFFF" },
        { ActiveButton, "#DEE2E6" },
        { DisabledButtonText, "#868E96" },
        { DisabledWindowText, "#868E96" },
        { DisabledText, "#868E96" },
        { DisabledLight, "#FFFFFF" },
        { PlaceholderText, "#868E96" },
        { Light, "#FFFFFF" },
        { Midlight, "#E9ECEF" },
        { Mid, "#ADB5BD" },
        { Dark, "#6C757D" },
        { Shadow, "#868E96" },

        { Chrome, "#F8F9FA" },
        { Pane, "#F8F9FA" },
        { Panel, "#E9ECEF" },
        { Menu, "#F1F3F5" },
        { Border, "#DEE2E6" },
        { InputBorder, "#CED4DA" },
        { PopupBorder, "#CED4DA" },
        { ToolTipBorder, "#495057" },
        { DisabledBorder, "#E9ECEF" },
        { DisabledBackground, "#F1F3F5" },
        { Hover, "#DEE2E6" },
        { HoverText, "#212529" },
        { HoverBorder, "#DEE2E6" },
        { InputHoverBorder, "#CED4DA" },
        { HeaderHover, "#DEE2E6" },
        { ButtonHover, "#D8DDE3" },
        { ToolButtonHover, "#D8DDE3" },
        { ButtonPressed, "#C8CED6" },
        { ButtonPressedBorder, "#ADB5BD" },
        { PressedText, "#212529" },
        { Checked, "#CFE2FF" },
        { CheckedBorder, "#86B7FE" },
        { TabAddButtonHover, "#DEE2E6" },
        { TabAddButtonPressed, "#C8CED6" },
        { TabAddButtonPressedBorder, "#ADB5BD" },
        { TabUnderline, "transparent" },
        { CloseButtonHover, "#DC3545" },
        { SecondaryText, "#495057" },
        { ScrollBarTrack, "#F1F3F5" },
        { Handle, "#ADB5BD" },
        { HandleHover, "#868E96" },
        { Indicator, "#FFFFFF" },
        { IndicatorBorder, "#868E96" },
        { IndicatorIndeterminate, "#CFE2FF" },
        { IndicatorDisabled, "#F1F3F5" },
        { IndicatorDisabledBorder, "#CED4DA" },
        // The status colors are the backgrounds of badges with StatusText on
        // them, 4.5:1 and more; StatusWarning is also the text of a warning
        // on a Panel, 5.0:1 (#1006).
        { StatusOk, "#1A7F37" },
        { StatusWarning, "#8A5A00" },
        { StatusInactive, "#6E7681" },
        { StatusInfo, "#0969DA" },
        { StatusText, "#FFFFFF" },
        // Shortcuts in a selected row; SecondaryText is on Base.
        { HighlightedSecondaryText, "#FFFFFF" },
        { BadgeBackground, "#DEE2E6" },
        { BadgeText, "#212529" },
        { ViewportMargin, "#E9ECEF" },
        { ViewportMarginBorder, "#CED4DA" },
        { LineNumberText, "#495057" },
        { Bullet, "#FFFFFF" },
        { BulletOutline, "#495057" },
        // The Rows of a Match, a Mark and both in the Table View, which has
        // no gutter: the gutter's red, blue and violet as pale tints, with
        // the text at 11.5:1 and more on each.
        { MatchRow, "#F8D7DA" },
        { MarkRow, "#CFE2FF" },
        { MarkedMatchRow, "#EBDDF7" },
        { ProgressChunk, "#0056B3" },
        { SliderGroove, "#ADB5BD" },
        { ErrorBackground, "#F8D7DA" },
        { ErrorText, "#58151C" },
        { PullToFollowStripe, "#868E96" },
        // The default button of a dialog: filled in the accent color.
        { DefaultButton, "#0056B3" },
        { DefaultButtonText, "#FFFFFF" },
        { DefaultButtonBorder, "#0056B3" },
        { DefaultButtonHover, "#004494" },
        { DefaultButtonFocusBorder, "#212529" },
        // A disabled button keeps an enabled one's frame: only its text dims.
        { DisabledButtonBorder, "#CED4DA" },
        // The Regex Lab's match colors (#1008): yellow, green, blue and pink
        // pastels with black text, as the Lab has always marked matches.
        { RegexMatch1, "#FFE150" },
        { RegexMatch1Text, "#000000" },
        { RegexMatch2, "#96E196" },
        { RegexMatch2Text, "#000000" },
        { RegexMatch3, "#96C8FF" },
        { RegexMatch3Text, "#000000" },
        { RegexMatch4, "#FFAFD2" },
        { RegexMatch4Text, "#000000" },
        // The series palette of charts (#1009): the order of the colors the
        // chart has always given out, each dark enough for the white Base.
        { Series1, "#D62728" },
        { Series2, "#2E8B2E" },
        { Series3, "#1F6FD1" },
        { Series4, "#D35400" },
        { Series5, "#8E44AD" },
        { Series6, "#0086B3" },
        { Series7, "#C2185B" },
        { Series8, "#6B8E00" },
        { Series9, "#A0522D" },
        { Series10, "#00796B" },
        // The capture groups of a Naming Rule (#1016): orange, blue, green
        // and purple, each darker than the one before.
        { CaptureGroup1, "#AC5E00" },
        { CaptureGroup2, "#1957AF" },
        { CaptureGroup3, "#0E4E13" },
        { CaptureGroup4, "#4C134B" },
    } );

    using enum StyleToken;
    theme.setValues( {
        { BorderWidth, "1px" },
        { OutlineWidth, "0px" },
        { ButtonPadding, "4px 12px" },
        { ToolButtonPadding, "3px" },
        { InputPadding, "3px 6px" },
        { ComboArrowSize, "12px" },
        { TabPaneOffset, "0px" },
        { TabAddButtonPadding, "0 6px" },
        { TabAddButtonMargin, "2px 4px" },
        { TabAddButtonMinWidth, "20px" },
        { ScrollBarExtent, "8px" },
        { HandleRadius, "3px" },
        { MenuBarItemRadius, "4px" },
        { MenuItemPadding, "5px 24px 5px 28px" },
        { MenuIconOffset, "6px" },
        { IndicatorSize, "16px" },
        { ArrowDownIcon, "url(:/icons/arrow-down-light.svg)" },
        { ArrowUpIcon, "url(:/icons/arrow-up-light.svg)" },
        { CheckIcon, "url(:/icons/check-light.svg)" },
        { DisabledCheckIcon, "url(:/icons/check-disabled-light.svg)" },
        { CloseIcon, "url(:/icons/close-light.svg)" },
        { DisabledBorderStyle, "solid" },
        { ProgressChunkBorderWidth, "0px" },
        // Half the indicator and its 2px border: a circle.
        { RadioIndicatorRadius, "10px" },
        { IndeterminateIcon, "url(:/icons/dash-light.svg)" },
        { DisabledIndeterminateIcon, "url(:/icons/dash-disabled-light.svg)" },
        { ControlRadius, "4px" },
        { PopupRadius, "6px" },
        // Panes, header cells and group boxes have no box: surface colors
        // separate them.
        { BoxBorderWidth, "0px" },
        // The outer height of push, default and split buttons, line edits
        // and combo boxes, so that a row of them lines up (#1002).
        { ControlHeight, "26px" },
    } );
    return theme;
}

Theme Theme::dark()
{
    Theme theme;
    theme.name_ = DarkKey;
    theme.isDark_ = true;
    theme.userStyleSheetFileName_ = QStringLiteral( "dark.qss" );
    theme.colorLabels_ = classicColorLabels();
    theme.ansiColors_ = xtermAnsiColors();

    using enum ColorToken;
    theme.setColors( {
        { Window, "#1E1E1E" },
        { WindowText, "#E0E0E0" },
        { Base, "#1E1E1E" },
        { AlternateBase, "#252526" },
        { ToolTipBase, "#2D2D30" },
        { ToolTipText, "#E0E0E0" },
        { Text, "#E0E0E0" },
        { Button, "#2D2D30" },
        { ButtonText, "#E0E0E0" },
        { Link, "#4D90FE" },
        { Highlight, "#4D90FE" },
        { HighlightedText, "#FFFFFF" },
        { ActiveButton, "#252526" },
        { DisabledButtonText, "#666666" },
        { DisabledWindowText, "#666666" },
        { DisabledText, "#666666" },
        { DisabledLight, "#252526" },
        // Text at half opacity; follows an overridden Text (see fromName).
        { PlaceholderText, "#80E0E0E0" },
        // Fusion draws frames and tab-bar base lines in these: none is
        // brighter than Border. Mid is Border itself, for palette(mid) borders.
        { Light, "#3A3A3E" },
        { Midlight, "#2D2D30" },
        { Mid, "#3A3A3E" },
        { Dark, "#1E1E1E" },
        { Shadow, "#000000" },

        { Chrome, "#252526" },
        { Pane, "#1E1E1E" },
        { Panel, "#2D2D30" },
        { Menu, "#252526" },
        { Border, "#3A3A3E" },
        { InputBorder, "#505050" },
        { PopupBorder, "#3A3A3E" },
        { ToolTipBorder, "#505050" },
        { DisabledBorder, "#2D2D30" },
        { DisabledBackground, "#1E1E1E" },
        { Hover, "#3A3A3E" },
        { HoverText, "#E0E0E0" },
        { HoverBorder, "#3A3A3E" },
        { InputHoverBorder, "#505050" },
        { HeaderHover, "#3A3A3E" },
        { ButtonHover, "#3A3A3E" },
        { ToolButtonHover, "#3A3A3E" },
        { ButtonPressed, "#1E1E1E" },
        { ButtonPressedBorder, "#505050" },
        { PressedText, "#E0E0E0" },
        { Checked, "#1E3A5F" },
        { CheckedBorder, "#2D5A8F" },
        { TabAddButtonHover, "#3A3A3E" },
        { TabAddButtonPressed, "#1E1E1E" },
        { TabAddButtonPressedBorder, "#505050" },
        { TabUnderline, "transparent" },
        { CloseButtonHover, "#C42B1C" },
        { SecondaryText, "#A0A0A0" },
        { ScrollBarTrack, "#1E1E1E" },
        { Handle, "#505050" },
        { HandleHover, "#777777" },
        { Indicator, "#2D2D30" },
        { IndicatorBorder, "#777777" },
        { IndicatorIndeterminate, "#1E3A5F" },
        { IndicatorDisabled, "#252526" },
        { IndicatorDisabledBorder, "#505050" },
        // Bright status colors, so that StatusWarning reads as the text of a
        // warning on a Panel (5.4:1), with the background as the badge text
        // on all of them, 4.9:1 and more (#1006).
        { StatusOk, "#2EA043" },
        { StatusWarning, "#D29922" },
        { StatusInactive, "#8B949E" },
        { StatusInfo, "#388BFD" },
        { StatusText, "#1E1E1E" },
        // White on Highlight stays below 4.5:1, so dark text.
        { HighlightedSecondaryText, "#1E1E1E" },
        { BadgeBackground, "#3A3A3E" },
        { BadgeText, "#E0E0E0" },
        { ViewportMargin, "#252526" },
        { ViewportMarginBorder, "#3A3A3E" },
        { LineNumberText, "#A0A0A0" },
        { Bullet, "#1E1E1E" },
        { BulletOutline, "#A0A0A0" },
        // The gutter's red, blue and violet, dark enough for the text (8.7:1
        // and more). An overridden Base or Text does not change them.
        { MatchRow, "#5A2222" },
        { MarkRow, "#1E3A5F" },
        { MarkedMatchRow, "#4A2A5A" },
        // Highlight; follows an overridden Highlight (see fromName).
        { ProgressChunk, "#4D90FE" },
        { SliderGroove, "#505050" },
        { ErrorBackground, "#5A1D1D" },
        { ErrorText, "#FFDADA" },
        { PullToFollowStripe, "#777777" },
        // White on Highlight stays below 4.5:1: a darker accent, 4.75:1.
        { DefaultButton, "#2F6FDB" },
        { DefaultButtonText, "#FFFFFF" },
        { DefaultButtonBorder, "#2F6FDB" },
        { DefaultButtonHover, "#2A66C9" },
        { DefaultButtonFocusBorder, "#E0E0E0" },
        { DisabledButtonBorder, "#505050" },
        // The Regex Lab's match colors (#1008): dark yellow, green, blue and
        // pink with light text of the same hue.
        { RegexMatch1, "#5C4A00" },
        { RegexMatch1Text, "#FFF1B3" },
        { RegexMatch2, "#1E5631" },
        { RegexMatch2Text, "#D4F5DC" },
        { RegexMatch3, "#1D4A7A" },
        { RegexMatch3Text, "#D6E9FF" },
        { RegexMatch4, "#6E2449" },
        { RegexMatch4Text, "#FFD9EA" },
        // The series palette of charts (#1009): the order of Light's, each
        // light enough for the dark Base.
        { Series1, "#FF6B6B" },
        { Series2, "#5FD35F" },
        { Series3, "#6CA0FF" },
        { Series4, "#FFA04D" },
        { Series5, "#C792EA" },
        { Series6, "#4DD8F0" },
        { Series7, "#FF79C6" },
        { Series8, "#C6E85A" },
        { Series9, "#FFB3B3" },
        { Series10, "#4DB6AC" },
        // The capture groups of a Naming Rule (#1016): orange, blue, green
        // and pink, each of a lightness of its own.
        { CaptureGroup1, "#F8C281" },
        { CaptureGroup2, "#4A96FF" },
        { CaptureGroup3, "#D5F7CF" },
        { CaptureGroup4, "#FF8AC5" },
    } );

    using enum StyleToken;
    theme.setValues( {
        { BorderWidth, "1px" },
        { OutlineWidth, "0px" },
        { ButtonPadding, "4px 12px" },
        { ToolButtonPadding, "3px" },
        { InputPadding, "3px 6px" },
        { ComboArrowSize, "12px" },
        { TabPaneOffset, "0px" },
        { TabAddButtonPadding, "0 6px" },
        { TabAddButtonMargin, "2px 4px" },
        { TabAddButtonMinWidth, "20px" },
        { ScrollBarExtent, "8px" },
        { HandleRadius, "3px" },
        { MenuBarItemRadius, "4px" },
        { MenuItemPadding, "5px 24px 5px 28px" },
        { MenuIconOffset, "6px" },
        { IndicatorSize, "16px" },
        { ArrowDownIcon, "url(:/icons/arrow-down-dark.svg)" },
        { ArrowUpIcon, "url(:/icons/arrow-up-dark.svg)" },
        { CheckIcon, "url(:/icons/check-dark.svg)" },
        { DisabledCheckIcon, "url(:/icons/check-disabled-dark.svg)" },
        { CloseIcon, "url(:/icons/close-dark.svg)" },
        { DisabledBorderStyle, "solid" },
        { ProgressChunkBorderWidth, "0px" },
        { RadioIndicatorRadius, "10px" },
        { IndeterminateIcon, "url(:/icons/dash-dark.svg)" },
        { DisabledIndeterminateIcon, "url(:/icons/dash-disabled-dark.svg)" },
        { ControlRadius, "4px" },
        { PopupRadius, "6px" },
        { BoxBorderWidth, "0px" },
        { ControlHeight, "26px" },
    } );
    return theme;
}

Theme Theme::highContrast()
{
    // Follows WCAG AAA contrast where possible and the Windows "Contrast
    // Themes" conventions: pure colors, 2px borders, yellow for selection and
    // focus, red for destructive actions.
    Theme theme;
    theme.name_ = HighContrastKey;
    theme.isDark_ = true;
    theme.userStyleSheetFileName_ = QStringLiteral( "high-contrast.qss" );
    theme.colorLabels_ = classicColorLabels();
    theme.ansiColors_ = xtermAnsiColors();

    using enum ColorToken;
    theme.setColors( {
        { Window, "#000000" },
        { WindowText, "#FFFFFF" },
        { Base, "#000000" },
        { AlternateBase, "#000000" },
        { ToolTipBase, "#000000" },
        { ToolTipText, "#FFFF00" },
        { Text, "#FFFFFF" },
        { Button, "#000000" },
        { ButtonText, "#FFFFFF" },
        { Link, "#00FFFF" },
        { Highlight, "#FFFF00" },
        { HighlightedText, "#000000" },
        { ActiveButton, "#000000" },
        { DisabledButtonText, "#A6A6A6" },
        { DisabledWindowText, "#A6A6A6" },
        { DisabledText, "#A6A6A6" },
        { DisabledLight, "#FFFFFF" },
        { PlaceholderText, "#808080" },
        { Light, "#FFFFFF" },
        { Midlight, "#CACACA" },
        { Mid, "#B8B8B8" },
        { Dark, "#FFFFFF" },
        { Shadow, "#767676" },

        { Chrome, "#000000" },
        { Pane, "#000000" },
        { Panel, "#000000" },
        { Menu, "#000000" },
        { Border, "#FFFFFF" },
        { InputBorder, "#FFFFFF" },
        { PopupBorder, "#FFFFFF" },
        { ToolTipBorder, "#FFFFFF" },
        { DisabledBorder, "#808080" },
        { DisabledBackground, "#000000" },
        { Hover, "#1F1F1F" },
        { HoverText, "#FFFF00" },
        { HoverBorder, "#FFFF00" },
        { InputHoverBorder, "#FFFF00" },
        { HeaderHover, "#000000" },
        { ButtonHover, "#1F1F1F" },
        { ToolButtonHover, "#1F1F1F" },
        { ButtonPressed, "#FFFF00" },
        { ButtonPressedBorder, "#FFFF00" },
        { PressedText, "#000000" },
        { Checked, "#FFFF00" },
        { CheckedBorder, "#FFFF00" },
        { TabAddButtonHover, "#1F1F1F" },
        { TabAddButtonPressed, "#000000" },
        { TabAddButtonPressedBorder, "#FFFFFF" },
        { TabUnderline, "transparent" },
        { CloseButtonHover, "#FF0000" },
        { SecondaryText, "#FFFFFF" },
        { ScrollBarTrack, "#000000" },
        { Handle, "#FFFFFF" },
        { HandleHover, "#FFFF00" },
        { Indicator, "#000000" },
        { IndicatorBorder, "#FFFFFF" },
        { IndicatorIndeterminate, "#1F1F1F" },
        { IndicatorDisabled, "#000000" },
        { IndicatorDisabledBorder, "#808080" },
        { StatusOk, "#00FF00" },
        { StatusWarning, "#FFFF00" },
        { StatusInactive, "#A6A6A6" },
        { StatusInfo, "#00FFFF" },
        { StatusText, "#000000" },
        { HighlightedSecondaryText, "#000000" },
        { BadgeBackground, "#FFFFFF" },
        { BadgeText, "#000000" },
        { ViewportMargin, "#000000" },
        { ViewportMarginBorder, "#FFFFFF" },
        { LineNumberText, "#FFFFFF" },
        { Bullet, "#000000" },
        { BulletOutline, "#FFFFFF" },
        // Deep red, blue and purple: white text reaches AAA on each (11.9:1
        // and more), and none can be taken for the yellow selection.
        { MatchRow, "#6B0000" },
        { MarkRow, "#00337A" },
        { MarkedMatchRow, "#5C0066" },
        // No single text color reaches 4.5:1 on both black and yellow, so the
        // filled part is black too, outlined in Highlight.
        { ProgressChunk, "#000000" },
        { SliderGroove, "#FFFFFF" },
        // Red for errors, as for destructive actions; darker than pure red,
        // on which white text stays below 4.5:1.
        { ErrorBackground, "#C00000" },
        { ErrorText, "#FFFFFF" },
        { PullToFollowStripe, "#FFFF00" },
        // Not filled: yellow text on black reaches AAA. Its border shows focus
        // like every push button's, since in a dialog the focused push button
        // becomes the default one.
        { DefaultButton, "#000000" },
        { DefaultButtonText, "#FFFF00" },
        { DefaultButtonBorder, "#FFFFFF" },
        { DefaultButtonHover, "#1F1F1F" },
        { DefaultButtonFocusBorder, "#FFFF00" },
        // Gray, and dashed (DisabledBorderStyle): a disabled button differs
        // from an enabled one by more than its text.
        { DisabledButtonBorder, "#808080" },
        // The Regex Lab's match colors (#1008): full yellow, green, cyan and
        // magenta with black text, far above 7:1.
        { RegexMatch1, "#FFFF00" },
        { RegexMatch1Text, "#000000" },
        { RegexMatch2, "#00FF00" },
        { RegexMatch2Text, "#000000" },
        { RegexMatch3, "#00FFFF" },
        { RegexMatch3Text, "#000000" },
        { RegexMatch4, "#FF80FF" },
        { RegexMatch4Text, "#000000" },
        // The series palette of charts (#1009): saturated colors on black.
        { Series1, "#FF5050" },
        { Series2, "#00FF00" },
        { Series3, "#66A3FF" },
        { Series4, "#FFA500" },
        { Series5, "#D98CFF" },
        { Series6, "#00FFFF" },
        { Series7, "#FF40FF" },
        { Series8, "#D4FF00" },
        { Series9, "#FFB6C1" },
        { Series10, "#20E0C0" },
        // The capture groups of a Naming Rule (#1016): amber, blue, green
        // and magenta, each of a lightness of its own.
        { CaptureGroup1, "#FFC246" },
        { CaptureGroup2, "#549CFF" },
        { CaptureGroup3, "#B9FFB9" },
        { CaptureGroup4, "#FF84FF" },
    } );

    using enum StyleToken;
    theme.setValues( {
        // Sizes and shapes are Dark's (#264); only borders and outlines are
        // thicker, and a padding inside a border shrinks by as much.
        { BorderWidth, "2px" },
        { OutlineWidth, "1px" },
        { ButtonPadding, "3px 11px" },
        { ToolButtonPadding, "2px" },
        { InputPadding, "2px 5px" },
        { ComboArrowSize, "12px" },
        { TabPaneOffset, "-2px" },
        { TabAddButtonPadding, "0 6px" },
        { TabAddButtonMargin, "2px 4px" },
        { TabAddButtonMinWidth, "20px" },
        { ScrollBarExtent, "10px" },
        { HandleRadius, "0px" },
        { MenuBarItemRadius, "0px" },
        { MenuItemPadding, "5px 24px 5px 28px" },
        { MenuIconOffset, "6px" },
        { IndicatorSize, "16px" },
        { ArrowDownIcon, "url(:/icons/arrow-down-hc.svg)" },
        { ArrowUpIcon, "url(:/icons/arrow-up-hc.svg)" },
        { CheckIcon, "url(:/icons/check-hc.svg)" },
        { DisabledCheckIcon, "url(:/icons/check-disabled-hc.svg)" },
        { CloseIcon, "url(:/icons/close-dark.svg)" },
        // A disabled button differs from an enabled one by more than a gray.
        { DisabledBorderStyle, "dashed" },
        { ProgressChunkBorderWidth, "2px" },
        { RadioIndicatorRadius, "10px" },
        { IndeterminateIcon, "url(:/icons/dash-hc.svg)" },
        { DisabledIndeterminateIcon, "url(:/icons/dash-disabled-hc.svg)" },
        // Square corners, and every box keeps its border.
        { ControlRadius, "0px" },
        { PopupRadius, "0px" },
        { BoxBorderWidth, "2px" },
        // Dark's: the thicker border is taken off the padding inside it.
        { ControlHeight, "26px" },
    } );
    return theme;
}

Theme Theme::smyck()
{
    // The SMYCK terminal color scheme (https://color.smyck.org/, MIT,
    // (c) 2012 John-Paul Bader): its background, its light white as the text
    // color, its selection color as the accent, and its ANSI colors for
    // status, errors and links. The grays between the background and the text
    // are the five steps Dark uses, in SMYCK's own black to white ramp. Every
    // token that carries text reaches 4.5:1 on the surface it sits on.
    Theme theme;
    theme.name_ = SmyckKey;
    theme.isDark_ = true;
    theme.userStyleSheetFileName_ = QStringLiteral( "smyck.qss" );
    theme.colorLabels_ = smyckColorLabels();
    theme.ansiColors_ = smyckAnsiColors();

    using enum ColorToken;
    theme.setColors( {
        { Window, "#1B1B1B" },
        { WindowText, "#F7F7F7" },
        { Base, "#1B1B1B" },
        { AlternateBase, "#242424" },
        { ToolTipBase, "#2E2E2E" },
        { ToolTipText, "#F7F7F7" },
        { Text, "#F7F7F7" },
        { Button, "#2E2E2E" },
        { ButtonText, "#F7F7F7" },
        { Link, "#9CD9F0" },
        // The scheme's selection color; light white on it reaches 5.1:1.
        { Highlight, "#207483" },
        { HighlightedText, "#F7F7F7" },
        { ActiveButton, "#242424" },
        { DisabledButtonText, "#5D5D5D" },
        { DisabledWindowText, "#5D5D5D" },
        { DisabledText, "#5D5D5D" },
        { DisabledLight, "#242424" },
        // Text at half opacity; unlike Dark's, no override follows it.
        { PlaceholderText, "#80F7F7F7" },
        // Fusion draws frames and tab-bar base lines in these: none is
        // brighter than Border. Mid is Border itself, for palette(mid) borders.
        { Light, "#3A3A3A" },
        { Midlight, "#2E2E2E" },
        { Mid, "#3A3A3A" },
        { Dark, "#1B1B1B" },
        { Shadow, "#000000" },

        { Chrome, "#242424" },
        { Pane, "#1B1B1B" },
        { Panel, "#2E2E2E" },
        { Menu, "#242424" },
        { Border, "#3A3A3A" },
        { InputBorder, "#5D5D5D" },
        { PopupBorder, "#3A3A3A" },
        { ToolTipBorder, "#5D5D5D" },
        { DisabledBorder, "#2E2E2E" },
        { DisabledBackground, "#1B1B1B" },
        { Hover, "#3A3A3A" },
        { HoverText, "#F7F7F7" },
        { HoverBorder, "#3A3A3A" },
        { InputHoverBorder, "#5D5D5D" },
        { HeaderHover, "#3A3A3A" },
        { ButtonHover, "#3A3A3A" },
        { ToolButtonHover, "#3A3A3A" },
        { ButtonPressed, "#1B1B1B" },
        { ButtonPressedBorder, "#5D5D5D" },
        { PressedText, "#F7F7F7" },
        // The accent, dark enough to keep light text on it legible.
        { Checked, "#14404A" },
        { CheckedBorder, "#218693" },
        { TabAddButtonHover, "#3A3A3A" },
        { TabAddButtonPressed, "#1B1B1B" },
        { TabAddButtonPressedBorder, "#5D5D5D" },
        { TabUnderline, "transparent" },
        // The scheme's red.
        { CloseButtonHover, "#C75646" },
        { SecondaryText, "#B0B0B0" },
        { ScrollBarTrack, "#1B1B1B" },
        { Handle, "#5D5D5D" },
        { HandleHover, "#7A7A7A" },
        { Indicator, "#2E2E2E" },
        { IndicatorBorder, "#7A7A7A" },
        { IndicatorIndeterminate, "#14404A" },
        { IndicatorDisabled, "#242424" },
        { IndicatorDisabledBorder, "#5D5D5D" },
        { StatusOk, "#8EB33B" },
        { StatusWarning, "#D0B03C" },
        // The scheme's dark white, not its light black: a status color is the
        // background of a badge, and StatusText has to read on it.
        { StatusInactive, "#B0B0B0" },
        { StatusInfo, "#4E90A7" },
        // The status colors are backgrounds here, and the background color is
        // the text color that reaches 4.5:1 on all of them.
        { StatusText, "#1B1B1B" },
        { HighlightedSecondaryText, "#F7F7F7" },
        { BadgeBackground, "#3A3A3A" },
        { BadgeText, "#F7F7F7" },
        { ViewportMargin, "#242424" },
        { ViewportMarginBorder, "#3A3A3A" },
        { LineNumberText, "#B0B0B0" },
        { Bullet, "#1B1B1B" },
        { BulletOutline, "#B0B0B0" },
        // The scheme's red, blue and magenta, darkened over its background
        // until its light white reads at 10.9:1 and more.
        { MatchRow, "#4F231E" },
        { MarkRow, "#223A52" },
        { MarkedMatchRow, "#46304C" },
        { ProgressChunk, "#207483" },
        { SliderGroove, "#5D5D5D" },
        // The scheme's red, dark enough for its light red as text (5.9:1).
        { ErrorBackground, "#4A1F1A" },
        { ErrorText, "#E09690" },
        { PullToFollowStripe, "#7A7A7A" },
        { DefaultButton, "#207483" },
        { DefaultButtonText, "#F7F7F7" },
        { DefaultButtonBorder, "#207483" },
        // Darker rather than lighter on hover: light text stays above 4.5:1.
        { DefaultButtonHover, "#1A5E6B" },
        { DefaultButtonFocusBorder, "#F7F7F7" },
        { DisabledButtonBorder, "#5D5D5D" },
        // The Regex Lab's match colors (#1008): the SMYCK yellow, green, blue
        // and magenta as text on dark tints of themselves.
        { RegexMatch1, "#4A3F14" },
        { RegexMatch1Text, "#E8D27A" },
        { RegexMatch2, "#2E3D14" },
        { RegexMatch2Text, "#B7D670" },
        { RegexMatch3, "#1C3A47" },
        { RegexMatch3Text, "#9FD0E3" },
        { RegexMatch4, "#3F2A45" },
        { RegexMatch4Text, "#DCC0E3" },
        // The series palette of charts (#1009): Smyck's own muted hues, light
        // enough for its dark Base.
        { Series1, "#E09690" },
        { Series2, "#8EB33B" },
        { Series3, "#6FA8C9" },
        { Series4, "#D0B03C" },
        { Series5, "#C8A0D1" },
        { Series6, "#9CD9F0" },
        { Series7, "#FBB1F9" },
        { Series8, "#CDEE69" },
        { Series9, "#E8A87C" },
        { Series10, "#77DFD8" },
        // The capture groups of a Naming Rule (#1016), in Smyck's muted
        // shades, each of a lightness of its own.
        { CaptureGroup1, "#E4C992" },
        { CaptureGroup2, "#56A1C6" },
        { CaptureGroup3, "#DFF3B8" },
        { CaptureGroup4, "#F28BF2" },
    } );

    using enum StyleToken;
    theme.setValues( {
        // Sizes and shapes are Dark's: Themes differ in color only (#264).
        { BorderWidth, "1px" },
        { OutlineWidth, "0px" },
        { ButtonPadding, "4px 12px" },
        { ToolButtonPadding, "3px" },
        { InputPadding, "3px 6px" },
        { ComboArrowSize, "12px" },
        { TabPaneOffset, "0px" },
        { TabAddButtonPadding, "0 6px" },
        { TabAddButtonMargin, "2px 4px" },
        { TabAddButtonMinWidth, "20px" },
        { ScrollBarExtent, "8px" },
        { HandleRadius, "3px" },
        { MenuBarItemRadius, "4px" },
        { MenuItemPadding, "5px 24px 5px 28px" },
        { MenuIconOffset, "6px" },
        { IndicatorSize, "16px" },
        { ArrowDownIcon, "url(:/icons/arrow-down-dark.svg)" },
        { ArrowUpIcon, "url(:/icons/arrow-up-dark.svg)" },
        { CheckIcon, "url(:/icons/check-dark.svg)" },
        { DisabledCheckIcon, "url(:/icons/check-disabled-dark.svg)" },
        { CloseIcon, "url(:/icons/close-dark.svg)" },
        { DisabledBorderStyle, "solid" },
        { ProgressChunkBorderWidth, "0px" },
        { RadioIndicatorRadius, "10px" },
        { IndeterminateIcon, "url(:/icons/dash-dark.svg)" },
        { DisabledIndeterminateIcon, "url(:/icons/dash-disabled-dark.svg)" },
        { ControlRadius, "4px" },
        { PopupRadius, "6px" },
        { BoxBorderWidth, "0px" },
        { ControlHeight, "26px" },
    } );
    return theme;
}

Theme Theme::smyckLight()
{
    // The SMYCK terminal color scheme (https://color.smyck.org/, MIT,
    // (c) 2012 John-Paul Bader) on light surfaces: the scheme is dark only, so
    // this is Light's structure in SMYCK's own colors. Its light white is the
    // Window, its background the text color, its light black the secondary
    // text, and the grays between them are the steps Light uses, mirrored
    // through SMYCK's own black-to-white ramp. The accent and the status
    // colors are the scheme's, as in Smyck, and the Color Labels are Smyck's
    // too, so switching between the two keeps them. Every Token that carries
    // enabled text reaches 4.5:1 on the surface it sits on; disabled and
    // placeholder text is exempt, as in every other Theme.
    Theme theme;
    theme.name_ = SmyckLightKey;
    theme.isDark_ = false;
    theme.userStyleSheetFileName_ = QStringLiteral( "smyck-light.qss" );
    theme.colorLabels_ = smyckColorLabels();
    theme.ansiColors_ = smyckAnsiColors();

    using enum ColorToken;
    theme.setColors( {
        // The scheme's white is the Window; the Log Lines sit on white.
        { Window, "#F7F7F7" },
        { WindowText, "#1B1B1B" },
        { Base, "#FFFFFF" },
        { AlternateBase, "#F7F7F7" },
        // An inverted tool tip, as in Light: here the scheme's own surfaces.
        { ToolTipBase, "#242424" },
        { ToolTipText, "#F7F7F7" },
        // The scheme's background as the text color: 16.1:1 on the Window.
        { Text, "#1B1B1B" },
        { Button, "#E4E4E4" },
        { ButtonText, "#1B1B1B" },
        // The scheme's selection color, 5.0:1 on the Window.
        { Link, "#207483" },
        { Highlight, "#207483" },
        { HighlightedText, "#F7F7F7" },
        { ActiveButton, "#D8D8D8" },
        { DisabledButtonText, "#989898" },
        { DisabledWindowText, "#989898" },
        { DisabledText, "#989898" },
        { DisabledLight, "#FFFFFF" },
        { PlaceholderText, "#989898" },
        // Fusion draws frames and tab-bar base lines in these. As in Light,
        // Light is the Base and Midlight a surface, while Mid, Dark and
        // Shadow are all darker than Border.
        { Light, "#FFFFFF" },
        { Midlight, "#E4E4E4" },
        { Mid, "#B0B0B0" },
        { Dark, "#7A7A7A" },
        { Shadow, "#989898" },

        { Chrome, "#F7F7F7" },
        { Pane, "#F7F7F7" },
        { Panel, "#E4E4E4" },
        { Menu, "#EFEFEF" },
        { Border, "#D8D8D8" },
        { InputBorder, "#C4C4C4" },
        { PopupBorder, "#C4C4C4" },
        { ToolTipBorder, "#5D5D5D" },
        { DisabledBorder, "#E4E4E4" },
        { DisabledBackground, "#EFEFEF" },
        { Hover, "#D8D8D8" },
        { HoverText, "#1B1B1B" },
        { HoverBorder, "#D8D8D8" },
        { InputHoverBorder, "#C4C4C4" },
        { HeaderHover, "#D8D8D8" },
        { ButtonHover, "#CECECE" },
        { ToolButtonHover, "#CECECE" },
        { ButtonPressed, "#BDBDBD" },
        { ButtonPressedBorder, "#B0B0B0" },
        { PressedText, "#1B1B1B" },
        // The accent, light enough to keep dark text and a dark icon on it.
        { Checked, "#CFE5EA" },
        { CheckedBorder, "#218693" },
        { TabAddButtonHover, "#D8D8D8" },
        { TabAddButtonPressed, "#BDBDBD" },
        { TabAddButtonPressedBorder, "#B0B0B0" },
        { TabUnderline, "transparent" },
        // The scheme's red.
        { CloseButtonHover, "#C75646" },
        // The scheme's light black, 6.6:1 on the Base.
        { SecondaryText, "#5D5D5D" },
        { ScrollBarTrack, "#EFEFEF" },
        { Handle, "#B0B0B0" },
        { HandleHover, "#7A7A7A" },
        { Indicator, "#FFFFFF" },
        // A radio button's ring and a slider's handle are drawn in this, and
        // both have to reach 3:1 on the Window: 4.0:1 here.
        { IndicatorBorder, "#7A7A7A" },
        { IndicatorIndeterminate, "#CFE5EA" },
        { IndicatorDisabled, "#EFEFEF" },
        { IndicatorDisabledBorder, "#C4C4C4" },
        // The scheme's green, yellow and blue darkened, and its light black:
        // StatusWarning is also the text of a warning on a Panel (4.9:1), so
        // the badges are dark with the scheme's light white on them, 4.5:1
        // and more (#1006).
        { StatusOk, "#56721C" },
        { StatusWarning, "#735F12" },
        { StatusInactive, "#5D5D5D" },
        { StatusInfo, "#2F6B80" },
        { StatusText, "#F7F7F7" },
        { HighlightedSecondaryText, "#F7F7F7" },
        { BadgeBackground, "#D8D8D8" },
        { BadgeText, "#1B1B1B" },
        { ViewportMargin, "#E4E4E4" },
        { ViewportMarginBorder, "#C4C4C4" },
        { LineNumberText, "#5D5D5D" },
        { Bullet, "#FFFFFF" },
        { BulletOutline, "#5D5D5D" },
        // The scheme's red, blue and magenta as pale tints over the Base: its
        // background as the text reads at 13.2:1 and more.
        { MatchRow, "#F4DDD9" },
        { MarkRow, "#D9E6F2" },
        { MarkedMatchRow, "#EEDDF0" },
        { ProgressChunk, "#207483" },
        { SliderGroove, "#B0B0B0" },
        // The scheme's red over the Window, pale enough for a dark red as
        // text (8.2:1).
        { ErrorBackground, "#F4DDD9" },
        { ErrorText, "#6B2A20" },
        // A step darker than the handles: the stripes reach 4.0:1 on the
        // Window they are drawn on.
        { PullToFollowStripe, "#7A7A7A" },
        { DefaultButton, "#207483" },
        { DefaultButtonText, "#F7F7F7" },
        { DefaultButtonBorder, "#207483" },
        // Darker on hover: light text stays above 4.5:1.
        { DefaultButtonHover, "#1A5E6B" },
        { DefaultButtonFocusBorder, "#1B1B1B" },
        { DisabledButtonBorder, "#C4C4C4" },
        // The Regex Lab's match colors (#1008): pale tints of the SMYCK
        // yellow, green, blue and magenta with dark text of the same hue.
        { RegexMatch1, "#F3E7B8" },
        { RegexMatch1Text, "#4A3C00" },
        { RegexMatch2, "#E2EDC8" },
        { RegexMatch2Text, "#2F4010" },
        { RegexMatch3, "#D3E9F2" },
        { RegexMatch3Text, "#1B4252" },
        { RegexMatch4, "#EEDFF2" },
        { RegexMatch4Text, "#4A2B52" },
        // The series palette of charts (#1009): Smyck's hues, dark enough for
        // the white Base.
        { Series1, "#B5473A" },
        { Series2, "#5E7D1E" },
        { Series3, "#3060A8" },
        { Series4, "#9A6E12" },
        { Series5, "#8A5A96" },
        { Series6, "#1B7A8C" },
        { Series7, "#A8459F" },
        { Series8, "#66781A" },
        { Series9, "#A65A50" },
        { Series10, "#3A7A5A" },
        // The capture groups of a Naming Rule (#1016), in Smyck's muted
        // shades, each darker than the one before.
        { CaptureGroup1, "#8F6410" },
        { CaptureGroup2, "#225689" },
        { CaptureGroup3, "#1F460C" },
        { CaptureGroup4, "#3E153E" },
    } );

    using enum StyleToken;
    theme.setValues( {
        // Sizes and shapes are Dark's: Themes differ in color only (#264).
        { BorderWidth, "1px" },
        { OutlineWidth, "0px" },
        { ButtonPadding, "4px 12px" },
        { ToolButtonPadding, "3px" },
        { InputPadding, "3px 6px" },
        { ComboArrowSize, "12px" },
        { TabPaneOffset, "0px" },
        { TabAddButtonPadding, "0 6px" },
        { TabAddButtonMargin, "2px 4px" },
        { TabAddButtonMinWidth, "20px" },
        { ScrollBarExtent, "8px" },
        { HandleRadius, "3px" },
        { MenuBarItemRadius, "4px" },
        { MenuItemPadding, "5px 24px 5px 28px" },
        { MenuIconOffset, "6px" },
        { IndicatorSize, "16px" },
        // The icons of a light Theme: dark glyphs.
        { ArrowDownIcon, "url(:/icons/arrow-down-light.svg)" },
        { ArrowUpIcon, "url(:/icons/arrow-up-light.svg)" },
        { CheckIcon, "url(:/icons/check-light.svg)" },
        { DisabledCheckIcon, "url(:/icons/check-disabled-light.svg)" },
        { CloseIcon, "url(:/icons/close-light.svg)" },
        { DisabledBorderStyle, "solid" },
        { ProgressChunkBorderWidth, "0px" },
        { RadioIndicatorRadius, "10px" },
        { IndeterminateIcon, "url(:/icons/dash-light.svg)" },
        { DisabledIndeterminateIcon, "url(:/icons/dash-disabled-light.svg)" },
        { ControlRadius, "4px" },
        { PopupRadius, "6px" },
        { BoxBorderWidth, "0px" },
        { ControlHeight, "26px" },
    } );
    return theme;
}

// ---------------------------------------------------------------------------

namespace {

void sortByName( QStringList& themes )
{
    std::sort( themes.begin(), themes.end(), []( const auto& lhs, const auto& rhs ) {
        return lhs.compare( rhs, Qt::CaseInsensitive ) < 0;
    } );
}

} // namespace

QStringList Theme::builtInThemes()
{
    QStringList themes{ LightKey, DarkKey, HighContrastKey, SmyckKey, SmyckLightKey };
    sortByName( themes );
    return themes;
}

QStringList Theme::availableThemes()
{
    auto themes = builtInThemes();
    themes.append( SystemKey );
    sortByName( themes );
    return themes;
}

QString Theme::defaultTheme()
{
    return LightKey;
}

Theme Theme::fromName( const QString& name, Qt::ColorScheme systemScheme,
                       const std::map<QString, QString>& darkOverrides )
{
    QString resolved = name;
    if ( name == SystemKey ) {
        resolved = systemScheme == Qt::ColorScheme::Dark ? QString( DarkKey ) : QString( LightKey );
    }

    if ( resolved == DarkKey ) {
        auto theme = dark();
        theme.applyOverrides( darkOverrides );
        return theme;
    }
    if ( resolved == HighContrastKey ) {
        return highContrast();
    }
    if ( resolved == SmyckKey ) {
        return smyck();
    }
    if ( resolved == SmyckLightKey ) {
        return smyckLight();
    }
    return light();
}

void Theme::setColors( std::initializer_list<std::pair<ColorToken, const char*>> colors )
{
    for ( const auto& [ token, value ] : colors ) {
        colors_[ indexOf( token ) ] = QColor::fromString( QLatin1String( value ) );
    }
}

void Theme::setValues( std::initializer_list<std::pair<StyleToken, const char*>> values )
{
    for ( const auto& [ token, value ] : values ) {
        values_[ indexOf( token ) ] = QString::fromLatin1( value );
    }
}

void Theme::applyOverrides( const std::map<QString, QString>& overrides )
{
    for ( const auto& [ key, value ] : overrides ) {
        const auto& names = colorTokenNames();
        const auto found = std::find( names.begin(), names.end(), key );
        const auto color = QColor::fromString( value );
        if ( found == names.end() || !color.isValid() ) {
            LOG_WARNING << "Ignoring dark palette override " << key << "=" << value;
            continue;
        }
        if ( isRetiredDarkDefault( key, color ) ) {
            continue;
        }
        colors_[ static_cast<std::size_t>( found - names.begin() ) ] = color;
    }

    if ( !overrides.contains( QStringLiteral( "PlaceholderText" ) ) ) {
        auto placeholder = color( ColorToken::Text );
        placeholder.setAlpha( 128 );
        colors_[ indexOf( ColorToken::PlaceholderText ) ] = placeholder;
    }
    if ( !overrides.contains( QStringLiteral( "ProgressChunk" ) ) ) {
        colors_[ indexOf( ColorToken::ProgressChunk ) ] = color( ColorToken::Highlight );
    }
}

QString Theme::name() const
{
    return name_;
}

bool Theme::isDark() const
{
    return isDark_;
}

bool Theme::usesInverseIcons() const
{
    return isDark_;
}

bool Theme::usesInverseIconsWhenChecked() const
{
    return color( ColorToken::Checked ).lightness() < 128;
}

QColor Theme::color( ColorToken token ) const
{
    return colors_[ indexOf( token ) ];
}

QString Theme::value( StyleToken token ) const
{
    return values_[ indexOf( token ) ];
}

const std::array<ColorLabelColors, ColorLabelCount>& Theme::colorLabels() const
{
    return colorLabels_;
}

const std::array<QColor, AnsiBasicColorCount>& Theme::ansiColors() const
{
    return ansiColors_;
}

RegexMatchColors Theme::regexMatchColors( std::size_t subPattern ) const
{
    using enum ColorToken;
    static constexpr std::array<std::pair<ColorToken, ColorToken>, RegexMatchColorCount> Tokens{ {
        { RegexMatch1Text, RegexMatch1 },
        { RegexMatch2Text, RegexMatch2 },
        { RegexMatch3Text, RegexMatch3 },
        { RegexMatch4Text, RegexMatch4 },
    } };
    const auto& [ text, background ] = Tokens[ subPattern % Tokens.size() ];
    return { color( text ), color( background ) };
}

QColor Theme::seriesColor( std::size_t seriesBefore ) const
{
    using enum ColorToken;
    static constexpr std::array<ColorToken, SeriesColorCount> Tokens{
        Series1, Series2, Series3, Series4, Series5, Series6, Series7, Series8, Series9, Series10,
    };
    return color( Tokens[ seriesBefore % Tokens.size() ] );
}

QColor Theme::captureGroupColor( std::size_t group ) const
{
    using enum ColorToken;
    static constexpr std::array<ColorToken, CaptureGroupColorCount> Tokens{
        CaptureGroup1,
        CaptureGroup2,
        CaptureGroup3,
        CaptureGroup4,
    };
    return color( Tokens[ group % Tokens.size() ] );
}

bool Theme::sameColorLabelColor( const QColor& lhs, const QColor& rhs )
{
    return lhs == rhs;
}

bool Theme::isBuiltInColorLabel( std::size_t slot, const QColor& foreColor,
                                 const QColor& backColor )
{
    if ( slot >= ColorLabelCount ) {
        return false;
    }
    // Before an invalid color was kept as one (#353), the settings store wrote
    // it as opaque black and read it back as that, so a Color Label saved by
    // an earlier version holds the Theme's color, not a color the user chose.
    const auto isTheThemes = []( const QColor& themeColor, const QColor& stored ) {
        return sameColorLabelColor( themeColor, stored )
               || ( !themeColor.isValid() && stored == QColor( Qt::black ) );
    };

    for ( const auto* labels : { &classicColorLabels(), &smyckColorLabels() } ) {
        const auto& label = ( *labels )[ slot ];
        if ( isTheThemes( label.foreColor, foreColor )
             && isTheThemes( label.backColor, backColor ) ) {
            return true;
        }
    }
    return false;
}

QString Theme::tokenName( ColorToken token )
{
    return colorTokenNames()[ indexOf( token ) ];
}

QString Theme::tokenName( StyleToken token )
{
    return styleTokenNames()[ indexOf( token ) ];
}

QPalette Theme::palette() const
{
    QPalette palette;
    const auto inEveryGroup = [ & ]( QPalette::ColorRole role, ColorToken token ) {
        palette.setColor( role, color( token ) );
    };

    inEveryGroup( QPalette::Window, ColorToken::Window );
    inEveryGroup( QPalette::WindowText, ColorToken::WindowText );
    inEveryGroup( QPalette::Base, ColorToken::Base );
    inEveryGroup( QPalette::AlternateBase, ColorToken::AlternateBase );
    inEveryGroup( QPalette::ToolTipBase, ColorToken::ToolTipBase );
    inEveryGroup( QPalette::ToolTipText, ColorToken::ToolTipText );
    inEveryGroup( QPalette::Text, ColorToken::Text );
    inEveryGroup( QPalette::Button, ColorToken::Button );
    inEveryGroup( QPalette::ButtonText, ColorToken::ButtonText );
    inEveryGroup( QPalette::Link, ColorToken::Link );
    inEveryGroup( QPalette::Highlight, ColorToken::Highlight );
    inEveryGroup( QPalette::HighlightedText, ColorToken::HighlightedText );
    inEveryGroup( QPalette::PlaceholderText, ColorToken::PlaceholderText );
    inEveryGroup( QPalette::Light, ColorToken::Light );
    inEveryGroup( QPalette::Midlight, ColorToken::Midlight );
    inEveryGroup( QPalette::Mid, ColorToken::Mid );
    inEveryGroup( QPalette::Dark, ColorToken::Dark );
    inEveryGroup( QPalette::Shadow, ColorToken::Shadow );

    palette.setColor( QPalette::Active, QPalette::Button, color( ColorToken::ActiveButton ) );
    palette.setColor( QPalette::Disabled, QPalette::ButtonText,
                      color( ColorToken::DisabledButtonText ) );
    palette.setColor( QPalette::Disabled, QPalette::WindowText,
                      color( ColorToken::DisabledWindowText ) );
    palette.setColor( QPalette::Disabled, QPalette::Text, color( ColorToken::DisabledText ) );
    palette.setColor( QPalette::Disabled, QPalette::Light, color( ColorToken::DisabledLight ) );

    return palette;
}

QString Theme::styleSheet() const
{
    static const QRegularExpression placeholder( QStringLiteral( "@([A-Za-z]+)@" ) );

    const auto& text = styleSheetTemplate();
    const auto tokenValue = [ this ]( const QString& name ) -> std::optional<QString> {
        if ( name == QLatin1String( "ControlContentHeight" ) ) {
            return controlContentHeight( value( StyleToken::ControlHeight ),
                                         value( StyleToken::BorderWidth ) );
        }
        if ( name == QLatin1String( "SecondaryFontSize" ) ) {
            return textRoleFontSize( TextRole::Secondary, QApplication::font() );
        }
        if ( name == QLatin1String( "HeadingFontSize" ) ) {
            return textRoleFontSize( TextRole::Heading, QApplication::font() );
        }
        const auto& colorNames = colorTokenNames();
        if ( const auto it = std::find( colorNames.begin(), colorNames.end(), name );
             it != colorNames.end() ) {
            return styleSheetValue(
                colors_[ static_cast<std::size_t>( it - colorNames.begin() ) ] );
        }
        const auto& styleNames = styleTokenNames();
        if ( const auto it = std::find( styleNames.begin(), styleNames.end(), name );
             it != styleNames.end() ) {
            return values_[ static_cast<std::size_t>( it - styleNames.begin() ) ];
        }
        return std::nullopt;
    };

    QString result;
    result.reserve( text.size() );
    qsizetype copiedUpTo = 0;
    for ( auto matches = placeholder.globalMatch( text ); matches.hasNext(); ) {
        const auto match = matches.next();
        result += QStringView( text ).mid( copiedUpTo, match.capturedStart() - copiedUpTo );
        if ( const auto value = tokenValue( match.captured( 1 ) ) ) {
            result += *value;
        }
        else {
            LOG_WARNING << "Stylesheet template names unknown token " << match.captured( 1 );
            result += match.captured( 0 );
        }
        copiedUpTo = match.capturedEnd();
    }
    result += QStringView( text ).mid( copiedUpTo );
    return result;
}

QString Theme::controlContentHeight( const QString& controlHeight, const QString& borderWidth )
{
    // A length in px, such as "26px"; nullopt for any other.
    const auto pixels = []( const QString& length ) -> std::optional<int> {
        if ( !length.endsWith( QStringLiteral( "px" ) ) ) {
            return std::nullopt;
        }
        bool ok = false;
        const auto value = length.chopped( 2 ).trimmed().toInt( &ok );
        return ok && value >= 0 ? std::optional{ value } : std::nullopt;
    };
    constexpr int DefaultControlHeight = 26;
    const auto height = pixels( controlHeight ).value_or( DefaultControlHeight );
    const auto border = pixels( borderWidth ).value_or( 0 );
    return QStringLiteral( "%1px" ).arg( std::max( 0, height - 2 * border ) );
}

namespace {

// How much larger than the application font text in role is. On the 13
// points of the macOS application font, secondary text has the 11 points it
// had in pixels before it followed the font, and a heading 16.
double textRoleScale( TextRole role )
{
    switch ( role ) {
    case TextRole::Secondary:
        return 11.0 / 13.0;
    case TextRole::Heading:
        return 16.0 / 13.0;
    case TextRole::Normal:
        break;
    }
    return 1.0;
}

// The point size of text in role, or nullopt for a font sized in pixels.
// Rounded to the tenth of a point the stylesheet writes, so that painted text
// and a label in the same role have the same size.
std::optional<double> textRolePoints( TextRole role, const QFont& applicationFont )
{
    if ( applicationFont.pointSizeF() <= 0 ) {
        return std::nullopt;
    }
    const auto points = applicationFont.pointSizeF() * textRoleScale( role );
    return std::max( 1.0, std::round( points * 10 ) / 10 );
}

int textRolePixels( TextRole role, const QFont& applicationFont )
{
    return std::max( 1, qRound( applicationFont.pixelSize() * textRoleScale( role ) ) );
}

QLatin1String textRoleName( TextRole role )
{
    switch ( role ) {
    case TextRole::Secondary:
        return QLatin1String( "secondary" );
    case TextRole::Heading:
        return QLatin1String( "heading" );
    case TextRole::Normal:
        break;
    }
    return QLatin1String{};
}

} // namespace

QString Theme::textRoleFontSize( TextRole role, const QFont& applicationFont )
{
    if ( const auto points = textRolePoints( role, applicationFont ) ) {
        return QStringLiteral( "%1pt" ).arg( *points, 0, 'f', 1 );
    }
    return QStringLiteral( "%1px" ).arg( textRolePixels( role, applicationFont ) );
}

QFont Theme::textRoleFont( TextRole role, const QFont& applicationFont )
{
    if ( role == TextRole::Normal ) {
        return applicationFont;
    }
    auto font = applicationFont;
    if ( const auto points = textRolePoints( role, applicationFont ) ) {
        font.setPointSizeF( *points );
    }
    else {
        font.setPixelSize( textRolePixels( role, applicationFont ) );
    }
    if ( role == TextRole::Heading ) {
        font.setWeight( QFont::DemiBold );
    }
    return font;
}

void Theme::setTextRole( QWidget& label, TextRole role )
{
    const auto name = textRoleName( role );
    label.setProperty( "textRole", name.isEmpty() ? QVariant{} : QVariant{ QString{ name } } );
    // A label already polished takes a changed property only when polished
    // again.
    if ( label.testAttribute( Qt::WA_WState_Polished ) ) {
        label.style()->unpolish( &label );
        label.style()->polish( &label );
    }
}

QString Theme::userThemesDirectory()
{
    return DataLocation::current().configDirectory() + QStringLiteral( "/themes/" );
}

QString Theme::styleSheetWithUserFile( const QString& userThemesDirectory ) const
{
    auto result = styleSheet();

    QFile file( QDir( userThemesDirectory ).filePath( userStyleSheetFileName_ ) );
    if ( file.exists() && file.open( QIODevice::ReadOnly | QIODevice::Text ) ) {
        LOG_INFO << "Applying user stylesheet " << file.fileName();
        QTextStream stream( &file );
        result += QChar( '\n' );
        result += stream.readAll();
    }
    return result;
}

namespace {

// The operating system's color scheme as Qt reports it now. Right after
// unsetColorScheme() a platform may still report the application's former
// override, and report the system's own scheme later with
// colorSchemeChanged; followSystemColorScheme() applies System again then.
// QPlatformTheme, which knows the system's scheme directly, is private API.
Qt::ColorScheme systemColorScheme()
{
    const auto& source = systemColorSchemeSource();
    return source ? source() : qApp->styleHints()->colorScheme();
}

void runRefreshes()
{
    auto& list = refreshes();
    list.erase( std::remove_if( list.begin(), list.end(),
                                []( const Refresh& entry ) { return entry.context.isNull(); } ),
                list.end() );

    // A refresh may register further refreshes or destroy other contexts.
    const auto current = list;
    for ( const auto& entry : current ) {
        if ( entry.context ) {
            entry.refresh();
        }
    }
}

// Sets the active Theme's stylesheet again when the application font changes
// at runtime, so that secondary text and headings, which the stylesheet sizes
// from the application font, follow it (#1012, #1044). Queued: the font change is
// still being sent to every widget when the filter sees it.
class ApplicationFontFollower : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter( QObject* watched, QEvent* event ) override
    {
        if ( watched == qApp && event->type() == QEvent::ApplicationFontChange ) {
            QMetaObject::invokeMethod( this, &ApplicationFontFollower::followFont,
                                       Qt::QueuedConnection );
        }
        return QObject::eventFilter( watched, event );
    }

private:
    static void followFont()
    {
        const auto styleSheet
            = activeTheme().styleSheetWithUserFile( Theme::userThemesDirectory() );
        if ( styleSheet != qApp->styleSheet() ) {
            qApp->setStyleSheet( styleSheet );
            runRefreshes();
        }
    }
};

void followApplicationFont()
{
    static QPointer<ApplicationFontFollower> follower;
    if ( follower.isNull() ) {
        follower = new ApplicationFontFollower( qApp );
        qApp->installEventFilter( follower );
    }
}

void applyResolved( const QString& name, Qt::ColorScheme systemScheme )
{
    LOG_INFO << "Setting theme to " << name;

    auto& theme = activeTheme();
    theme = Theme::fromName( name, systemScheme, Configuration::get().darkPalette() );

    // Installed once: replacing the application style on every switch would
    // delete the style every widget is polished with.
    auto& fusion = installedFusion();
    if ( fusion.isNull() ) {
        fusion = QStyleFactory::create( QStringLiteral( "Fusion" ) );
        qApp->setStyle( fusion );
    }

    // Tells the platform which title bar / window chrome to use. System
    // leaves it to the operating system.
    if ( name != Theme::SystemKey ) {
        qApp->styleHints()->setColorScheme( theme.isDark() ? Qt::ColorScheme::Dark
                                                           : Qt::ColorScheme::Light );
    }

    qApp->setPalette( theme.palette() );
    qApp->setStyleSheet( theme.styleSheetWithUserFile( Theme::userThemesDirectory() ) );
    followApplicationFont();

    // Only now, with Qt's repolish over, may widgets touch their styles.
    runRefreshes();
}

// Applies System again if the operating system's color scheme now resolves
// to another Theme than the one shown. It reads the current state rather
// than a signal's argument: it runs queued, and a platform may deliver a
// change late, after a newer one -- including the application's own
// setColorScheme() calls, which also emit colorSchemeChanged.
void followSystemColorSchemeChange()
{
    if ( chosenName() != Theme::SystemKey ) {
        return;
    }
    const auto scheme = systemColorScheme();
    if ( Theme::fromName( Theme::SystemKey, scheme ).name() == Theme::active().name() ) {
        return;
    }
    applyResolved( Theme::SystemKey, scheme );
}

} // namespace

void Theme::apply( const QString& name )
{
    chosenName() = name;

    if ( name == SystemKey ) {
        // An earlier apply() set the application's color scheme, which hides
        // the system's until it is unset.
        qApp->styleHints()->unsetColorScheme();
    }

    applyResolved( name, systemColorScheme() );
}

void Theme::whenApplied( QObject* context, std::function<void()> refresh )
{
    refreshes().push_back( { context, std::move( refresh ) } );
}

void Theme::followSystemColorScheme()
{
    static const bool connected = [] {
        // Queued: Qt emits colorSchemeChanged from its own theme-change
        // handling, and applying a Theme repolishes every widget, which must
        // not run inside it.
        QObject::connect(
            qApp->styleHints(), &QStyleHints::colorSchemeChanged, qApp,
            [] { followSystemColorSchemeChange(); }, Qt::QueuedConnection );
        return true;
    }();
    Q_UNUSED( connected );
}

void Theme::setSystemColorSchemeSource( std::function<Qt::ColorScheme()> source )
{
    systemColorSchemeSource() = std::move( source );
}

const Theme& Theme::active()
{
    return activeTheme();
}
