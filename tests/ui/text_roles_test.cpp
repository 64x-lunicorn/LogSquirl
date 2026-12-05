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

// Text in dialogs and panels comes in three text roles set by the Theme
// (#1012): hints and notes are secondary text of one size and color, headings
// are of one size, and both grow with the application font.

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <QLabel>
#include <QList>
#include <QPalette>
#include <QString>

#include <string>

#include "chartseriesdialog.h"
#include "chartwizarddialog.h"
#include "fake_file_associations.h"
#include "firststartfileassociationsdialog.h"
#include "logformatcatalog.h"
#include "logformatdefinition.h"
#include "optionsdialog.h"
#include "shown_widget.h"
#include "theme.h"
#include "welcomedashboard.h"

namespace {

double fontSize( const QFont& font )
{
    return font.pointSizeF() > 0 ? font.pointSizeF() : font.pixelSize();
}

// Puts the application font back when it goes, and the Theme with it.
struct ApplicationFontRestorer {
    ~ApplicationFontRestorer()
    {
        QApplication::setFont( font );
        Theme::apply( Theme::defaultTheme() );
    }
    QFont font = QApplication::font();
};

QLabel* labelNamed( const QWidget& parent, const char* name )
{
    auto* label = parent.findChild<QLabel*>( QString::fromLatin1( name ) );
    INFO( name );
    REQUIRE( label != nullptr );
    return label;
}

// label is secondary text, sized and colored as the Theme gives it.
void checkSecondary( const QLabel& label, const Theme& theme )
{
    INFO( label.objectName().toStdString() );
    CHECK( label.property( "textRole" ).toString() == QStringLiteral( "secondary" ) );
    CHECK( fontSize( label.font() )
           == fontSize( Theme::textRoleFont( TextRole::Secondary, QApplication::font() ) ) );
    CHECK( fontSize( label.font() ) < fontSize( QApplication::font() ) );
    CHECK( label.palette().color( QPalette::WindowText )
           == theme.color( ColorToken::SecondaryText ) );
}

// label is a heading, sized as the Theme gives it.
void checkHeading( const QLabel& label )
{
    INFO( label.objectName().toStdString() << " " << label.text().toStdString() );
    CHECK( label.property( "textRole" ).toString() == QStringLiteral( "heading" ) );
    CHECK( fontSize( label.font() )
           == fontSize( Theme::textRoleFont( TextRole::Heading, QApplication::font() ) ) );
    CHECK( fontSize( label.font() ) > fontSize( QApplication::font() ) );
    CHECK( label.font().weight() == QFont::DemiBold );
}

LogFormatDefinition chartFormat()
{
    LogFormatDefinition format;
    format.setName( "text_roles_test" );
    format.setTitle( "Text roles test" );
    QHash<QString, QString> regex;
    regex[ "basic" ] = R"(^(?<level>[A-Z]+) (?<duration>\d+) (?<body>.*)$)";
    format.setRegexPatterns( regex );
    format.setLevelField( "level" );
    format.setBodyField( "body" );
    QHash<QString, LogFormatValueDef> values;
    values[ "duration" ].kind = "integer";
    format.setValueDefinitions( values );
    format.setValueFieldOrder( { "level", "duration", "body" } );
    return format;
}

// The heading of every place that has one: the Team Folder status of Options,
// the first start file associations dialog and the Welcome dashboard's cards.
QList<double> headingSizes()
{
    QList<double> sizes;

    LogFormatCatalog catalog;
    OptionsDialog options( catalog );
    showUntilExposed( options );
    checkHeading( *labelNamed( options, "teamFolderStatusHeadingLabel" ) );
    sizes << fontSize( labelNamed( options, "teamFolderStatusHeadingLabel" )->font() );

    FakeFileAssociations associations;
    FirstStartFileAssociationsDialog firstStart( associations, { "log" } );
    showUntilExposed( firstStart );
    checkHeading( *labelNamed( firstStart, "fileAssociationsHeading" ) );
    sizes << fontSize( labelNamed( firstStart, "fileAssociationsHeading" )->font() );

    WelcomeDashboard dashboard;
    showUntilExposed( dashboard );
    const auto titles = dashboard.findChildren<QLabel*>( QStringLiteral( "dashboardCardTitle" ) );
    REQUIRE_FALSE( titles.isEmpty() );
    for ( const auto* title : titles ) {
        checkHeading( *title );
        sizes << fontSize( title->font() );
    }
    return sizes;
}

} // namespace

SCENARIO( "Hints and notes are secondary text of one size and color in every dialog",
          "[ui][theme][textRoles]" )
{
    for ( const auto* name : { Theme::LightKey.data(), Theme::DarkKey.data() } ) {
        GIVEN( std::string( "the " ) + name + " Theme" )
        {
            Theme::apply( QString::fromLatin1( name ) );
            const auto& theme = Theme::active();

            THEN( "the notes of Options are secondary text" )
            {
                LogFormatCatalog catalog;
                OptionsDialog dialog( catalog );
                showUntilExposed( dialog );
                for ( const auto* note : { "showDashboardHintLabel", "ansiColorSequencesNoteLabel",
                                           "fileAssociationsNoteLabel", "teamFolderNoteLabel" } ) {
                    checkSecondary( *labelNamed( dialog, note ), theme );
                }
                // Shown only with a Team Folder failure to explain.
                CHECK( labelNamed( dialog, "teamFolderHintLabel" )->property( "textRole" )
                       == QStringLiteral( "secondary" ) );
            }

            THEN( "the hints of the Chart Series dialog are secondary text" )
            {
                ChartSeriesDialog dialog;
                showUntilExposed( dialog );
                checkSecondary( *labelNamed( dialog, "seriesPatternHint" ), theme );
                checkSecondary( *labelNamed( dialog, "seriesTimestampHint" ), theme );
            }

            THEN( "the preview of the Chart Wizard is secondary text" )
            {
                const auto format = chartFormat();
                ChartWizardDialog dialog( &format );
                showUntilExposed( dialog );
                checkSecondary( *labelNamed( dialog, "chartPreview" ), theme );
            }

            Theme::apply( Theme::defaultTheme() );
        }
    }
}

SCENARIO( "Headings have one size in Options, on first start and on the Welcome dashboard",
          "[ui][theme][textRoles]" )
{
    Theme::apply( Theme::LightKey );

    const auto sizes = headingSizes();
    for ( const auto size : sizes ) {
        CHECK( size == sizes.front() );
    }

    Theme::apply( Theme::defaultTheme() );
}

SCENARIO( "Secondary text and headings grow with a larger application font",
          "[ui][theme][textRoles]" )
{
    ApplicationFontRestorer restorer;

    GIVEN( "the sizes of secondary text and headings under the application font" )
    {
        Theme::apply( Theme::LightKey );
        double secondary = 0;
        {
            ChartSeriesDialog dialog;
            showUntilExposed( dialog );
            secondary = fontSize( labelNamed( dialog, "seriesPatternHint" )->font() );
        }
        const auto heading = headingSizes().front();

        WHEN( "the application font is twice as large and the Theme is applied" )
        {
            auto larger = QApplication::font();
            if ( larger.pointSizeF() > 0 ) {
                larger.setPointSizeF( larger.pointSizeF() * 2 );
            }
            else {
                larger.setPixelSize( larger.pixelSize() * 2 );
            }
            QApplication::setFont( larger );
            Theme::apply( Theme::LightKey );

            THEN( "secondary text and headings are larger too" )
            {
                ChartSeriesDialog dialog;
                showUntilExposed( dialog );
                CHECK( fontSize( labelNamed( dialog, "seriesPatternHint" )->font() )
                       > secondary * 1.5 );
                CHECK( headingSizes().front() > heading * 1.5 );
            }
        }
    }
}

// A change of the application font while the application runs, such as a
// larger system font, reaches text in a role without the Theme being applied
// again, and an open Welcome dashboard's headings with it.
SCENARIO( "Headings of an open dashboard follow an application font changed at runtime",
          "[ui][theme][textRoles]" )
{
    ApplicationFontRestorer restorer;
    Theme::apply( Theme::LightKey );

    GIVEN( "the Welcome dashboard shown" )
    {
        WelcomeDashboard dashboard;
        showUntilExposed( dashboard );
        const auto* title = dashboard.findChild<QLabel*>( QStringLiteral( "dashboardCardTitle" ) );
        REQUIRE( title != nullptr );
        const auto before = fontSize( title->font() );

        WHEN( "the application font becomes twice as large" )
        {
            auto larger = QApplication::font();
            if ( larger.pointSizeF() > 0 ) {
                larger.setPointSizeF( larger.pointSizeF() * 2 );
            }
            else {
                larger.setPixelSize( larger.pixelSize() * 2 );
            }
            QApplication::setFont( larger );
            QCoreApplication::processEvents();
            QCoreApplication::processEvents();

            THEN( "its headings are larger too, still in the heading role" )
            {
                CHECK( fontSize( title->font() ) > before * 1.5 );
                checkHeading( *title );
            }
        }
    }
}

// The same for secondary text in an open dialog, such as the Plugin dialog's
// version, author and license (#1044): it keeps its size relative to the new
// application font, and the stylesheet set for it is the one a Theme apply
// under that font sets, so that following the font changes nothing further.
SCENARIO( "Secondary text of an open dialog follows an application font changed at runtime",
          "[ui][theme][textRoles]" )
{
    ApplicationFontRestorer restorer;
    Theme::apply( Theme::LightKey );

    GIVEN( "a dialog with secondary text shown" )
    {
        ChartSeriesDialog dialog;
        showUntilExposed( dialog );
        const auto* hint = labelNamed( dialog, "seriesPatternHint" );
        REQUIRE( hint->property( "textRole" ).toString() == QStringLiteral( "secondary" ) );
        const auto before = fontSize( hint->font() );

        WHEN( "the application font becomes twice as large" )
        {
            auto larger = QApplication::font();
            if ( larger.pointSizeF() > 0 ) {
                larger.setPointSizeF( larger.pointSizeF() * 2 );
            }
            else {
                larger.setPixelSize( larger.pixelSize() * 2 );
            }
            QApplication::setFont( larger );
            QCoreApplication::processEvents();
            QCoreApplication::processEvents();

            THEN( "the secondary text is larger too, still smaller than the new font" )
            {
                const auto after = fontSize( hint->font() );
                CHECK( after > before * 1.5 );
                CHECK( after < fontSize( QApplication::font() ) );
            }
            AND_THEN( "the application stylesheet is the one the Theme gives the new font" )
            {
                CHECK( qApp->styleSheet()
                       == Theme::active().styleSheetWithUserFile( Theme::userThemesDirectory() ) );
            }
        }
    }
}
