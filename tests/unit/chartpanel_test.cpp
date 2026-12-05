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

// The Chart Panel's series and its Value Count tabs, without a Log File (#444).

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <functional>

#include <QAction>
#include <QApplication>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimer>

#include "chartpanel.h"
#include "chartseries.h"
#include "chartseriesdialog.h"
#include "chartwizarddialog.h"
#include "logformatdefinition.h"
#include "theme.h"

namespace {

ChartSeriesDefinition seriesNamed( const QString& id, const QString& name )
{
    ChartSeriesDefinition def;
    def.id = id;
    def.name = name;
    def.pattern = R"(took (\d+) ms)";
    def.captureGroup = 1;
    def.compilePattern();
    return def;
}

QTabWidget* tabsOf( ChartPanel& panel )
{
    auto* tabs = panel.findChild<QTabWidget*>();
    REQUIRE( tabs != nullptr );
    return tabs;
}

// What the Chart Series dialog showed when it opened.
struct Shown {
    QString name;
    QString pattern;
    int captureGroup = 0;
};

// Runs opening, which opens the Chart Series dialog, notes what the dialog
// shows, fills in name and pattern and accepts, or cancels.
Shown inChartSeriesDialog( const std::function<void()>& opening, const QString& name,
                           const QString& pattern, bool accept )
{
    bool opened = false;
    Shown shown;
    QTimer::singleShot( 0, [ & ] {
        auto* dialog = qobject_cast<ChartSeriesDialog*>( QApplication::activeModalWidget() );
        REQUIRE( dialog != nullptr );
        opened = true;
        auto* nameEdit = dialog->findChild<QLineEdit*>( QStringLiteral( "seriesName" ) );
        auto* patternEdit = dialog->findChild<QLineEdit*>( QStringLiteral( "seriesPattern" ) );
        auto* group = dialog->findChild<QSpinBox*>( QStringLiteral( "seriesCaptureGroup" ) );
        REQUIRE( nameEdit != nullptr );
        REQUIRE( patternEdit != nullptr );
        REQUIRE( group != nullptr );
        shown = Shown{ nameEdit->text(), patternEdit->text(), group->value() };
        nameEdit->setText( name );
        patternEdit->setText( pattern );
        dialog->findChild<QDialogButtonBox*>()
            ->button( accept ? QDialogButtonBox::Ok : QDialogButtonBox::Cancel )
            ->click();
    } );
    opening();
    REQUIRE( opened );
    return shown;
}

QAction* actionNamed( ChartPanel& panel, const QString& text )
{
    for ( auto* action : panel.findChildren<QAction*>() ) {
        if ( action->text() == text ) {
            return action;
        }
    }
    FAIL( "no " << text.toStdString() );
    return nullptr;
}

QAction* addSeriesAction( ChartPanel& panel )
{
    return actionNamed( panel, QStringLiteral( "Add Series" ) );
}

// The colors of the series of panel, in order.
QVector<QColor> colorsOf( const ChartPanel& panel )
{
    QVector<QColor> colors;
    for ( const auto& definition : panel.seriesDefinitions() ) {
        colors.append( definition.color );
    }
    return colors;
}

// A Log Format with one pattern, so that the chart wizard has fields.
LogFormatDefinition wizardFormat()
{
    LogFormatDefinition format;
    format.setName( "took" );
    format.setTitle( "Took" );
    format.setRegexPatterns( { { "basic", R"(^(?<level>\w+) took (?<ms>\d+) ms$)" } } );
    QHash<QString, LogFormatValueDef> values;
    values[ "level" ] = { "string", false, false };
    values[ "ms" ] = { "integer", false, false };
    format.setValueDefinitions( values );
    format.setValueFieldOrder( { "level", "ms" } );
    return format;
}

// Applies a Theme for the life of the guard, and the default Theme after.
struct AppliedTheme {
    explicit AppliedTheme( const QString& name )
    {
        Theme::apply( name );
    }
    ~AppliedTheme()
    {
        Theme::apply( Theme::defaultTheme() );
    }
    AppliedTheme( const AppliedTheme& ) = delete;
    AppliedTheme& operator=( const AppliedTheme& ) = delete;
    AppliedTheme( AppliedTheme&& ) = delete;
    AppliedTheme& operator=( AppliedTheme&& ) = delete;
};

} // namespace

TEST_CASE( "A Chart Panel starts with no series and gives back the ones it was given",
           "[chartpanel]" )
{
    ChartPanel panel;
    CHECK( panel.seriesDefinitions().isEmpty() );

    panel.setSeriesDefinitions( { seriesNamed( "a", "First" ), seriesNamed( "b", "Second" ) } );
    const auto definitions = panel.seriesDefinitions();
    REQUIRE( definitions.size() == 2 );
    CHECK( definitions[ 0 ].id == "a" );
    CHECK( definitions[ 0 ].name == "First" );
    CHECK( definitions[ 1 ].id == "b" );
    CHECK( definitions[ 1 ].pattern == R"(took (\d+) ms)" );

    panel.setSeriesDefinitions( {} );
    CHECK( panel.seriesDefinitions().isEmpty() );
}

TEST_CASE( "A Filter frequency series counts each pattern with the Search's Match case",
           "[chartpanel]" )
{
    ChartPanel panel;

    panel.addFilterFrequencySeries( { "error", "warn" }, false );
    const auto definitions = panel.seriesDefinitions();
    REQUIRE( definitions.size() == 2 );
    CHECK( definitions[ 0 ].pattern.contains( "error" ) );
    CHECK( definitions[ 1 ].pattern.contains( "warn" ) );
    for ( const auto& definition : definitions ) {
        CHECK_FALSE( definition.matchCase );
        // A count, not a value: the whole match.
        CHECK( definition.captureGroup == 0 );
    }
}

TEST_CASE( "A Value Count needs a Log File, and a Log Format for a field", "[chartpanel]" )
{
    ChartPanel panel;
    const auto tabsBefore = tabsOf( panel )->count();

    panel.countFieldValues( "level" );
    panel.countCaptureGroupValues( QRegularExpression( "(\\w+)" ), 1, "group 1" );

    CHECK( tabsOf( panel )->count() == tabsBefore );
}

TEST_CASE( "+ Add Series and a proposed series open the Chart Series dialog, and OK adds the "
           "series",
           "[chartpanel]" )
{
    ChartPanel panel;

    SECTION( "+ Add Series opens it empty, capture group 1" )
    {
        const auto shown = inChartSeriesDialog( [ & ] { addSeriesAction( panel )->trigger(); },
                                                "Took", R"(took (\d+) ms)", true );
        CHECK( shown.name.isEmpty() );
        CHECK( shown.pattern.isEmpty() );
        CHECK( shown.captureGroup == 1 );
        const auto definitions = panel.seriesDefinitions();
        REQUIRE( definitions.size() == 1 );
        CHECK( definitions[ 0 ].name == "Took" );
        CHECK( definitions[ 0 ].pattern == R"(took (\d+) ms)" );
        CHECK( definitions[ 0 ].color.isValid() );
    }

    SECTION( "a proposed series opens it filled in, and tells it was added" )
    {
        bool added = false;
        const auto shown = inChartSeriesDialog(
            [ & ] { added = panel.addProposedSeries( "took", R"(took (\d+))" ); }, "took",
            R"(took (\d+))", true );
        CHECK( shown.name == "took" );
        CHECK( shown.pattern == R"(took (\d+))" );
        CHECK( shown.captureGroup == 1 );
        CHECK( added );
        REQUIRE( panel.seriesDefinitions().size() == 1 );
    }

    SECTION( "Cancel adds nothing, and tells so" )
    {
        bool added = true;
        inChartSeriesDialog( [ & ] { added = panel.addProposedSeries( "took", R"(took (\d+))" ); },
                             "took", R"(took (\d+))", false );
        CHECK_FALSE( added );
        CHECK( panel.seriesDefinitions().isEmpty() );
    }
}

// A new series gets its color from the series palette of the Theme (#1009).
TEST_CASE( "A series added after n others gets color n of the active Theme's series palette",
           "[chartpanel][theme]" )
{
    const QString name = GENERATE( as<QString>{}, Theme::LightKey, Theme::DarkKey );
    {
        INFO( name.toStdString() );
        const AppliedTheme applied( name );
        const auto& theme = Theme::active();
        ChartPanel panel;

        SECTION( "Filter frequency series take the colors in turn" )
        {
            panel.addFilterFrequencySeries( { "a", "b", "c" }, true );
            CHECK( colorsOf( panel )
                   == QVector<QColor>{ theme.seriesColor( 0 ), theme.seriesColor( 1 ),
                                       theme.seriesColor( 2 ) } );
        }

        SECTION( "the colors wrap after ten" )
        {
            QStringList patterns;
            for ( int index = 0; index < 12; ++index ) {
                patterns.append( QStringLiteral( "p%1" ).arg( index ) );
            }
            panel.addFilterFrequencySeries( patterns, true );
            const auto colors = colorsOf( panel );
            REQUIRE( colors.size() == 12 );
            CHECK( colors[ 10 ] == theme.seriesColor( 0 ) );
            CHECK( colors[ 11 ] == theme.seriesColor( 1 ) );
        }

        SECTION( "+ Add Series proposes the color after the series before it" )
        {
            panel.setSeriesDefinitions( { seriesNamed( "a", "First" ), seriesNamed( "b", "Second" ),
                                          seriesNamed( "c", "Third" ) } );
            inChartSeriesDialog( [ & ] { addSeriesAction( panel )->trigger(); }, "Took",
                                 R"(took (\d+) ms)", true );
            const auto colors = colorsOf( panel );
            REQUIRE( colors.size() == 4 );
            CHECK( colors[ 3 ] == theme.seriesColor( 3 ) );
        }

        SECTION( "the chart wizard proposes the same color as + Add Series" )
        {
            const auto format = wizardFormat();
            panel.setLogFormat( &format );
            panel.setSeriesDefinitions(
                { seriesNamed( "a", "First" ), seriesNamed( "b", "Second" ) } );
            bool opened = false;
            QColor proposed;
            QTimer::singleShot( 0, [ & ] {
                auto* dialog
                    = qobject_cast<ChartWizardDialog*>( QApplication::activeModalWidget() );
                REQUIRE( dialog != nullptr );
                opened = true;
                proposed = dialog->series().color;
                dialog->reject();
            } );
            panel.findChild<QPushButton*>( QStringLiteral( "chartWizardButton" ) )->click();
            REQUIRE( opened );
            CHECK( proposed == theme.seriesColor( 2 ) );
            panel.setLogFormat( nullptr );
        }
    }
}

namespace {

// A Log Format with a level field of three levels, for the level templates.
LogFormatDefinition levelFormat()
{
    LogFormatDefinition format;
    format.setName( "levels" );
    format.setTitle( "Levels" );
    format.setRegexPatterns(
        { { "basic", R"(^(?<timestamp>\d{2}:\d{2}:\d{2}) (?<level>[EWI]) (?<body>.*)$)" } } );
    format.setTimestampField( "timestamp" );
    format.setTimestampFormats( { "%H:%M:%S" } );
    format.setLevelField( "level" );
    format.setLevelMappings( { { "error", "E" }, { "warning", "W" }, { "info", "I" } } );
    QHash<QString, LogFormatValueDef> values;
    values[ "timestamp" ] = { "string", false, false };
    values[ "level" ] = { "string", false, false };
    values[ "body" ] = { "string", false, false };
    format.setValueDefinitions( values );
    format.setValueFieldOrder( { "timestamp", "level", "body" } );
    return format;
}

} // namespace

// A template added to a chart with series takes the next colors (#1045).
TEST_CASE( "A template added after n series takes the colors from n of the active Theme's "
           "series palette",
           "[chartpanel][theme]" )
{
    const QString name = GENERATE( as<QString>{}, Theme::LightKey, Theme::DarkKey );
    INFO( name.toStdString() );
    const AppliedTheme applied( name );
    const auto& theme = Theme::active();
    const auto format = levelFormat();
    ChartPanel panel;
    panel.setLogFormat( &format );

    SECTION( "after one series the level template's series take colors 1, 2 and 3" )
    {
        panel.setSeriesDefinitions( { seriesNamed( "a", "First" ) } );
        actionNamed( panel, QStringLiteral( "All Levels (1 s buckets)" ) )->trigger();
        CHECK( colorsOf( panel )
               == QVector<QColor>{ theme.seriesColor( 0 ), theme.seriesColor( 1 ),
                                   theme.seriesColor( 2 ), theme.seriesColor( 3 ) } );
    }

    SECTION( "after two series a one-series template takes color 2" )
    {
        panel.setSeriesDefinitions(
            { seriesNamed( "a", "First" ), seriesNamed( "b", "Second" ) } );
        actionNamed( panel, QStringLiteral( "per Second" ) )->trigger();
        CHECK( colorsOf( panel )
               == QVector<QColor>{ theme.seriesColor( 0 ), theme.seriesColor( 1 ),
                                   theme.seriesColor( 2 ) } );
    }

    SECTION( "on an empty chart the level template keeps its color per level" )
    {
        actionNamed( panel, QStringLiteral( "All Levels (1 s buckets)" ) )->trigger();
        // error red, warning orange, info green, in the template's level order.
        CHECK( colorsOf( panel )
               == QVector<QColor>{ theme.seriesColor( 0 ), theme.seriesColor( 3 ),
                                   theme.seriesColor( 1 ) } );
    }

    panel.setLogFormat( nullptr );
}

TEST_CASE( "A series keeps its color across a Theme switch and in a saved chart opened under "
           "another Theme",
           "[chartpanel][theme]" )
{
    QVector<ChartSeriesDefinition> saved;
    QVector<QColor> lightColors;
    {
        const AppliedTheme light( Theme::LightKey );
        ChartPanel panel;
        panel.addFilterFrequencySeries( { "error", "warn" }, true );
        lightColors = colorsOf( panel );
        REQUIRE( lightColors
                 == QVector<QColor>{ Theme::active().seriesColor( 0 ),
                                     Theme::active().seriesColor( 1 ) } );

        Theme::apply( Theme::DarkKey );
        CHECK( colorsOf( panel ) == lightColors );

        // A series added now takes Dark's palette, the others keep theirs.
        panel.addFilterFrequencySeries( { "info" }, true );
        const auto colors = colorsOf( panel );
        REQUIRE( colors.size() == 3 );
        CHECK( colors[ 0 ] == lightColors[ 0 ] );
        CHECK( colors[ 1 ] == lightColors[ 1 ] );
        CHECK( colors[ 2 ] == Theme::active().seriesColor( 2 ) );

        for ( const auto& definition : panel.seriesDefinitions() ) {
            saved.append( ChartSeriesDefinition::fromJson( definition.toJson() ) );
        }
    }

    const AppliedTheme dark( Theme::DarkKey );
    ChartPanel opened;
    opened.setSeriesDefinitions( saved );
    const auto colors = colorsOf( opened );
    REQUIRE( colors.size() == 3 );
    CHECK( colors[ 0 ] == lightColors[ 0 ] );
    CHECK( colors[ 1 ] == lightColors[ 1 ] );
    CHECK( colors[ 0 ] != Theme::active().seriesColor( 0 ) );
}

TEST_CASE( "A series stored without a color gets one of the active Theme's series palette",
           "[chartpanel][theme]" )
{
    const AppliedTheme dark( Theme::DarkKey );
    auto colored = seriesNamed( "a", "Colored" );
    colored.color = QColor( "#123456" );
    const auto uncolored = seriesNamed( "b", "Uncolored" );
    REQUIRE_FALSE( uncolored.color.isValid() );

    ChartPanel panel;
    panel.setSeriesDefinitions( { colored, uncolored } );
    CHECK( colorsOf( panel )
           == QVector<QColor>{ QColor( "#123456" ), Theme::active().seriesColor( 1 ) } );
}
