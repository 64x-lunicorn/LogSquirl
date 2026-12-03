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

// The Plugin dialog, the Regex Lab, the Chart Wizard, the Chart Series dialog,
// the chart panel and a sidebar tab use only the four button kinds and the
// spacing scale (ADR 0030, #1005).

#include "applicationplugins.h"
#include "button_rules.h"
#include "chartpanel.h"
#include "chartseriesdialog.h"
#include "chartwizarddialog.h"
#include "logformatdefinition.h"
#include "plugindialog.h"
#include "regexlabwindow.h"
#include "shown_widget.h"
#include "sidebartab.h"
#include "spacing.h"
#include "theme.h"

#include <catch2/catch_test_macros.hpp>

#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

namespace {

// A plugin of the user's in root, as the catalog finds it on disk.
void installPlugin( const QString& root )
{
    const auto pluginDir = QDir( root ).filePath( QStringLiteral( "com.example.buttons" ) );
    REQUIRE( QDir().mkpath( pluginDir ) );
    QFile manifest( QDir( pluginDir ).filePath( "plugin.json" ) );
    REQUIRE( manifest.open( QIODevice::WriteOnly ) );
    manifest.write( QStringLiteral( R"({
        "id": "com.example.buttons",
        "name": "Acorn Reader",
        "author": "Somebody",
        "description": "Reads the logs of the acorn store.",
        "version": "1.0.0",
        "type": "ui",
        "library": "%1",
        "api_version": 1
    })" )
                        .arg( QStringLiteral( LOGSQUIRL_TEST_LOG_LINES_PLUGIN_PATH ) )
                        .toUtf8() );
}

// Timestamp, level and message, with a numeric duration.
LogFormatDefinition chartFormat()
{
    LogFormatDefinition format;
    format.setName( "button_rules_test" );
    format.setTitle( "Button rules test" );
    QHash<QString, QString> regex;
    regex[ "basic" ]
        = R"(^(?<timestamp>\d{2}:\d{2}:\d{2}\.\d{3}) (?<level>[A-Z]+) (?<duration>\d+) (?<body>.*)$)";
    format.setRegexPatterns( regex );
    format.setTimestampField( "timestamp" );
    format.setTimestampFormats( { "%H:%M:%S.%L" } );
    format.setLevelField( "level" );
    format.setBodyField( "body" );
    QHash<QString, LogFormatValueDef> values;
    values[ "duration" ].kind = "integer";
    format.setValueDefinitions( values );
    format.setValueFieldOrder( { "timestamp", "level", "duration", "body" } );
    return format;
}

QList<SidebarTab::Section> sidebarSections()
{
    using Group = SidebarTab::Group;
    Group own{ .name = QStringLiteral( "Own" ) };
    own.entries = { { .key = QStringLiteral( "own/Error" ),
                      .name = QStringLiteral( "Error" ),
                      .pattern = QStringLiteral( "ERROR" ),
                      .checked = true },
                    { .key = QStringLiteral( "own/WARN" ),
                      .name = QStringLiteral( "WARN" ),
                      .pattern = QStringLiteral( "WARN" ) } };
    return { { .title = QStringLiteral( "Mine" ), .groups = { own } } };
}

} // namespace

SCENARIO( "The Plugin dialog uses only the four button kinds and the spacing scale",
          "[ui][buttonRules][plugins]" )
{
    QTemporaryDir pluginRoot;
    REQUIRE( pluginRoot.isValid() );
    installPlugin( pluginRoot.path() );
    logsquirl::plugins::ApplicationPlugins plugins;
    plugins.catalog().discoverPluginsIn( pluginRoot.path() );
    PluginDialog dialog( plugins );
    showUntilExposed( dialog );

    THEN( "its buttons and layouts follow the rules, with the dialog margins" )
    {
        buttonrules::checkButtonRules( dialog );
        buttonrules::checkDialogMargins( dialog );
    }

    THEN( "the plugin card has its buttons" )
    {
        REQUIRE( dialog.findChildren<QPushButton*>( "toggleButton" ).size() == 1 );
    }

    THEN( "All, Installed and Updates are the tabs of a tab bar, not buttons" )
    {
        auto* tabs = dialog.findChild<QTabBar*>( QStringLiteral( "pluginTabs" ) );
        REQUIRE( tabs != nullptr );
        REQUIRE( tabs->count() == 3 );
        CHECK( tabs->tabText( 0 ).startsWith( "All" ) );
        CHECK( tabs->tabText( 1 ).startsWith( "Installed" ) );
        CHECK( tabs->tabText( 2 ).startsWith( "Updates" ) );
        // The only tool buttons are the tab bar's scroll arrows and the
        // search field's clear button.
        for ( const auto* button : dialog.findChildren<QToolButton*>() ) {
            CHECK( ( button->parentWidget() == tabs
                     || qobject_cast<const QLineEdit*>( button->parentWidget() ) != nullptr ) );
        }
    }

    WHEN( "the Updates tab is chosen, and then All again" )
    {
        auto* tabs = dialog.findChild<QTabBar*>( QStringLiteral( "pluginTabs" ) );
        REQUIRE( tabs != nullptr );
        auto* card = dialog.findChildren<QPushButton*>( "toggleButton" ).front()->parentWidget();
        tabs->setCurrentIndex( 2 );
        const auto shownOnUpdates = card->isVisibleTo( &dialog );
        tabs->setCurrentIndex( 0 );

        THEN( "the plugin without an update is hidden, then shown again" )
        {
            CHECK_FALSE( shownOnUpdates );
            CHECK( card->isVisibleTo( &dialog ) );
        }
    }

    THEN( "Close sits in the dialog's button box and is the default button, Plugin Folder "
          "beside it is not" )
    {
        auto* box = dialog.findChild<QDialogButtonBox*>();
        REQUIRE( box != nullptr );
        auto* close = box->button( QDialogButtonBox::Close );
        REQUIRE( close != nullptr );
        CHECK( close->isDefault() );
        auto* folder = dialog.findChild<QPushButton*>( QStringLiteral( "pluginFolderButton" ) );
        REQUIRE( folder != nullptr );
        CHECK( box->buttonRole( folder ) == QDialogButtonBox::ActionRole );
        CHECK_FALSE( folder->isDefault() );
    }
}

SCENARIO( "The Regex Lab uses only the four button kinds and the spacing scale",
          "[ui][buttonRules][regexlab]" )
{
    RegexLabWindow lab( RegexpEngine::Vectorscan );
    showUntilExposed( lab );

    THEN( "its buttons and layouts follow the rules, with the dialog margins" )
    {
        buttonrules::checkButtonRules( lab );
        buttonrules::checkDialogMargins( lab );
    }

    WHEN( "it offers Apply" )
    {
        lab.offerApply( true );
        QTest::qWait( 20 );

        THEN( "its buttons still follow the rules" )
        {
            buttonrules::checkButtonRules( lab );
        }
    }
}

SCENARIO( "The Chart Wizard and the Chart Series dialog use only the four button kinds and "
          "the spacing scale",
          "[ui][buttonRules][chart]" )
{
    GIVEN( "the Chart Wizard" )
    {
        const auto format = chartFormat();
        ChartWizardDialog dialog( &format );
        showUntilExposed( dialog );

        THEN( "its buttons and layouts follow the rules, with the dialog margins" )
        {
            buttonrules::checkButtonRules( dialog );
            buttonrules::checkDialogMargins( dialog );
        }
    }

    GIVEN( "the Chart Series dialog" )
    {
        ChartSeriesDialog dialog;
        showUntilExposed( dialog );

        THEN( "its buttons and layouts follow the rules, with the dialog margins" )
        {
            buttonrules::checkButtonRules( dialog );
            buttonrules::checkDialogMargins( dialog );
        }

        WHEN( "another color is set" )
        {
            ChartSeriesDefinition series;
            series.name = QStringLiteral( "duration" );
            series.pattern = QStringLiteral( R"(duration=(\d+))" );
            series.color = QColor( "#218693" );
            dialog.setSeries( series );

            THEN( "the color button still sets no style sheet" )
            {
                buttonrules::checkNoButtonStyleSheets( dialog );
            }
        }
    }

    GIVEN( "the chart panel" )
    {
        ChartPanel panel;
        panel.resize( 900, 300 );
        showUntilExposed( panel );

        THEN( "its buttons and layouts follow the rules" )
        {
            buttonrules::checkButtonRules( panel );
        }
    }
}

SCENARIO( "A sidebar tab uses only the four button kinds and the spacing scale",
          "[ui][buttonRules][sidebartab]" )
{
    SidebarTab tab( QStringLiteral( "Search filters..." ) );
    tab.setSections( sidebarSections() );
    tab.resize( 260, 400 );
    showUntilExposed( tab );

    THEN( "its buttons and layouts follow the rules" )
    {
        buttonrules::checkButtonRules( tab );
    }
}

// The places of this file in the Dark Theme, for the before and after images
// of #1005. Hidden as the other screenshot runs are; run it by its tag
// [button-rules-screenshots] with LOGSQUIRL_SCREENSHOT_DIR set.
SCENARIO( "The places of the button rules are rendered to screenshots",
          "[.screenshots][button-rules-screenshots]" )
{
    const auto directory = qEnvironmentVariable( "LOGSQUIRL_SCREENSHOT_DIR" );
    if ( directory.isEmpty() ) {
        FAIL( "Set LOGSQUIRL_SCREENSHOT_DIR to the directory the images are written to" );
    }
    REQUIRE( QDir().mkpath( directory ) );
    Theme::apply( Theme::DarkKey );
    QTest::qWait( 150 );

    const auto save = [ & ]( QWidget& widget, const QString& name ) {
        showUntilExposed( widget );
        QTest::qWait( 300 );
        CHECK( widget.grab().save( directory + "/" + name + "_dark.png" ) );
    };

    {
        QTemporaryDir pluginRoot;
        REQUIRE( pluginRoot.isValid() );
        installPlugin( pluginRoot.path() );
        logsquirl::plugins::ApplicationPlugins plugins;
        plugins.catalog().discoverPluginsIn( pluginRoot.path() );
        PluginDialog dialog( plugins );
        save( dialog, QStringLiteral( "dialog-plugins" ) );
    }
    {
        RegexLabWindow lab( RegexpEngine::Vectorscan );
        save( lab, QStringLiteral( "regex-lab" ) );
        lab.offerApply( true );
        save( lab, QStringLiteral( "regex-lab-apply" ) );
    }
    {
        const auto format = chartFormat();
        ChartWizardDialog dialog( &format );
        save( dialog, QStringLiteral( "dialog-chart-wizard" ) );
    }
    {
        ChartSeriesDialog dialog;
        save( dialog, QStringLiteral( "dialog-chart-series" ) );
    }
    {
        ChartPanel panel;
        panel.resize( 900, 300 );
        save( panel, QStringLiteral( "chart-panel" ) );
    }
    {
        SidebarTab tab( QStringLiteral( "Search filters..." ) );
        tab.setSections( sidebarSections() );
        tab.resize( 260, 400 );
        save( tab, QStringLiteral( "sidebar-tab" ) );
    }

    Theme::apply( Theme::defaultTheme() );
}
