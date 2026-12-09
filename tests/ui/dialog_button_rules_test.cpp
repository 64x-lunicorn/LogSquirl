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

// Every dialog and panel uses only the four button kinds and the spacing scale
// (ADR 0030, #1005): the Options, Merge, Highlight This, Command Output, Name
// This Value, Add as Predefined Filter, first start file associations, CSV
// export and Tab Group dialogs, the Highlighter editor, the lost file
// associations hint and the Dashboard; the Plugin dialog, the Regex Lab, the
// Chart Wizard, the Chart Series dialog, the chart panel and a sidebar tab.

#include <catch2/catch_test_macros.hpp>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>

#include <cstdlib>

#include "addpredefinedfilterdialog.h"
#include "applicationplugins.h"
#include "buttonbar.h"
#include "chartpanel.h"
#include "chartseriesdialog.h"
#include "chartwizarddialog.h"
#include "commandoutputdialog.h"
#include "csvexportdialog.h"
#include "dialog_rules.h"
#include "entry_button_bar.h"
#include "fake_file_associations.h"
#include "favoritefiles.h"
#include "firststartfileassociationsdialog.h"
#include "highlighteredit.h"
#include "highlighterpresets.h"
#include "highlightthisdialog.h"
#include "logformatcatalog.h"
#include "logformatdefinition.h"
#include "lostfileassociationshint.h"
#include "mergedialog.h"
#include "namevaluedialog.h"
#include "optionsdialog.h"
#include "plugindialog.h"
#include "recentfiles.h"
#include "regexlabwindow.h"
#include "shown_widget.h"
#include "sidebartab.h"
#include "tabgroupinfo.h"
#include "tabgroupmanagerdialog.h"
#include "theme.h"
#include "welcomedashboard.h"

namespace {

// The color preset swatches of a Highlighter's colors: icon buttons in a grid,
// picking one color pair each, not a list's actions.
QStringList colorPresetSwatches()
{
    QStringList names;
    for ( int i = 0; i < HighlighterColorPresetCount; ++i ) {
        names << QStringLiteral( "colorPresetButton%1" ).arg( i );
    }
    return names;
}

QToolButton* barButtonWithText( const QWidget& bar, const QString& text )
{
    for ( auto* button : bar.findChildren<QToolButton*>() ) {
        if ( button->toolTip() == text ) {
            return button;
        }
    }
    return nullptr;
}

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

// A network that records what it is asked for and answers every request
// with an error, so a test sees whether a dialog went to the internet (#1067).
class RecordingNetwork : public QNetworkAccessManager {
public:
    QList<QUrl> requested;

protected:
    QNetworkReply* createRequest( Operation op, const QNetworkRequest& request,
                                  QIODevice* outgoingData ) override
    {
        requested << request.url();
        return QNetworkAccessManager::createRequest( op, QNetworkRequest(), outgoingData );
    }
};

// A catalog without plugins: shown before the Plugin dialog is, it stops the
// dialog from fetching the plugin index (#1067).
const QByteArray EmptyPluginCatalog = R"({ "schema_version": 1, "plugins": [] })";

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

SCENARIO( "Dialogs keep to the four button kinds, the standard button height and the spacing "
          "scale",
          "[ui][buttonRules]" )
{
    Theme::apply( Theme::DarkKey );

    GIVEN( "the Options dialog" )
    {
        LogFormatCatalog catalog;
        OptionsDialog dialog( catalog );
        showUntilExposed( dialog );
        auto* tabs = dialog.findChild<QTabWidget*>();
        REQUIRE( tabs != nullptr );
        for ( int index = 0; index < tabs->count(); ++index ) {
            INFO( "tab " << tabs->tabText( index ).toStdString() );
            tabs->setCurrentIndex( index );
            QTest::qWait( 10 );
            // Details from Git opens and closes the details below it, a
            // disclosure arrow, not an action.
            dialogrules::checkButtonRules( dialog,
                                           { QStringLiteral( "teamFolderDetailsButton" ) } );
        }
    }

    GIVEN( "the Merge dialog" )
    {
        MergeDialog dialog( { { "/logs/a.log", "a.log", "/logs/a.log" },
                              { "/logs/b.log", "b.log", "/logs/b.log" } } );
        showUntilExposed( dialog );
        dialogrules::checkButtonRules( dialog );

        THEN( "Move Up and Move Down are bar buttons under the list" )
        {
            auto* list = dialog.findChild<QListWidget*>();
            REQUIRE( list != nullptr );
            auto* bar = entrybuttonbar::barUnder( *list );
            REQUIRE( bar != nullptr );
            CHECK( bar->width() == list->width() );
            CHECK( barButtonWithText( *bar, QStringLiteral( "Move Up" ) ) != nullptr );
            CHECK( barButtonWithText( *bar, QStringLiteral( "Move Down" ) ) != nullptr );
            for ( const auto* button : dialog.findChildren<QPushButton*>() ) {
                CHECK( button->text() != QStringLiteral( "Move Up" ) );
            }
        }
    }

    GIVEN( "Highlight This" )
    {
        HighlightThisDialog dialog( QStringLiteral( "refused" ),
                                    QStringLiteral( "connection refused" ) );
        showUntilExposed( dialog );
        dialogrules::checkButtonRules( dialog, colorPresetSwatches() );
    }

    GIVEN( "the Highlighter editor" )
    {
        HighlighterEdit edit( Highlighter{} );
        edit.setHighlighter(
            Highlighter( QStringLiteral( "error" ), false, false, Qt::black, Qt::yellow ) );
        showUntilExposed( edit );
        dialogrules::checkButtonRules( edit, colorPresetSwatches() );

        THEN( "its color buttons are push buttons with a text, the color as their icon" )
        {
            for ( const auto* name : { "foreColorButton", "backColorButton" } ) {
                auto* button = edit.findChild<QPushButton*>( QString::fromLatin1( name ) );
                REQUIRE( button != nullptr );
                CHECK_FALSE( button->text().isEmpty() );
                CHECK_FALSE( button->icon().isNull() );
            }
        }
    }

    GIVEN( "the Command Output dialog" )
    {
        CommandOutputDialog dialog( { RecentCommand{ QStringLiteral( "journalctl -f" ), {} } } );
        showUntilExposed( dialog );
        dialogrules::checkButtonRules( dialog );
    }

    GIVEN( "Name This Value with the rows of its Name Table" )
    {
        const auto line = QStringLiteral( "modem EsimState=9 done" );
        NameValueDialog dialog( line, logsquirl::valuenames::LineRange{ line.indexOf( u'9' ), 1 } );
        showUntilExposed( dialog );
        dialogrules::checkButtonRules( dialog );
        dialog.findChild<QPushButton*>( QStringLiteral( "moreRows" ) )->click();
        QTest::qWait( 10 );
        dialogrules::checkButtonRules( dialog );

        THEN( "Add Row and Remove Row are bar buttons under the rows" )
        {
            auto* rows = dialog.findChild<QTableWidget*>( QStringLiteral( "nameRows" ) );
            REQUIRE( rows != nullptr );
            auto* bar = entrybuttonbar::barUnder( *rows );
            REQUIRE( bar != nullptr );
            auto* add = dialog.findChild<QToolButton*>( QStringLiteral( "addRow" ) );
            auto* remove = dialog.findChild<QToolButton*>( QStringLiteral( "removeRow" ) );
            REQUIRE( add != nullptr );
            REQUIRE( remove != nullptr );
            CHECK( add->parentWidget() == bar );
            CHECK( remove->parentWidget() == bar );
            CHECK( add->toolTip() == QStringLiteral( "Add Row" ) );
            CHECK( remove->toolTip() == QStringLiteral( "Remove Row" ) );
        }
    }

    GIVEN( "Add as Predefined Filter" )
    {
        AddPredefinedFilterDialog dialog( QStringLiteral( "connection refused" ) );
        showUntilExposed( dialog );
        dialogrules::checkButtonRules( dialog, colorPresetSwatches() );
    }

    GIVEN( "the first start file associations dialog and the lost associations hint" )
    {
        FakeFileAssociations associations;
        FirstStartFileAssociationsDialog dialog( associations, { "log" } );
        showUntilExposed( dialog );
        dialogrules::checkButtonRules( dialog );

        LostFileAssociationsHint hint( associations, { "log" }, {} );
        showUntilExposed( hint );
        dialogrules::checkButtonRules( hint );
    }

    GIVEN( "the CSV export dialog" )
    {
        CsvExportDialog::Setup setup;
        setup.rowOptions = { { QStringLiteral( "Include marks" ) } };
        setup.columns = { { QStringLiteral( "Time" ) }, { QStringLiteral( "Message" ) } };
        CsvExportDialog dialog( setup );
        showUntilExposed( dialog );
        dialogrules::checkButtonRules( dialog );
    }

    GIVEN( "the Tab Group manager with a group" )
    {
        auto& groups = TabGroupInfo::getSynced();
        const auto id = groups.addGroup( QStringLiteral( "Backend" ), Qt::darkCyan );
        groups.save();
        {
            TabGroupManagerDialog dialog;
            showUntilExposed( dialog );
            dialogrules::checkButtonRules( dialog );

            auto* table = dialog.findChild<QTableWidget*>();
            REQUIRE( table != nullptr );
            auto* bar = entrybuttonbar::barUnder( *table );
            REQUIRE( bar != nullptr );
            auto* rename = barButtonWithText( *bar, QStringLiteral( "Rename Tab Group" ) );
            auto* remove = barButtonWithText( *bar, QStringLiteral( "Delete Tab Group" ) );
            REQUIRE( rename != nullptr );
            REQUIRE( remove != nullptr );
            CHECK_FALSE( remove->isEnabled() );
            table->selectRow( 0 );
            CHECK( rename->isEnabled() );
            CHECK( remove->isEnabled() );
            // Close is the dialog's action, in its button box.
            auto* buttons = dialog.findChild<QDialogButtonBox*>();
            REQUIRE( buttons != nullptr );
            CHECK( buttons->button( QDialogButtonBox::Close ) != nullptr );
        }
        groups.removeGroup( id ).save();
    }

    GIVEN( "the Dashboard with a recent file" )
    {
        QTemporaryDir directory;
        const auto file = directory.filePath( QStringLiteral( "app.log" ) );
        {
            QFile log( file );
            REQUIRE( log.open( QIODevice::WriteOnly ) );
        }
        auto& recentFiles = RecentFiles::getSynced();
        const auto storedRecent = recentFiles.recentFiles();
        recentFiles.addRecent( file );
        recentFiles.save();
        {
            WelcomeDashboard dashboard;
            dashboard.resize( 1000, 900 );
            dashboard.refresh();
            showUntilExposed( dashboard );
            dialogrules::checkButtonRules( dashboard,
                                           { QStringLiteral( "dashboardStarRequestClose" ) } );

            THEN( "a file link is styled by the Theme" )
            {
                bool found = false;
                for ( const auto* button : dashboard.findChildren<QPushButton*>() ) {
                    if ( button->text() == QStringLiteral( "app.log" ) ) {
                        found = true;
                        CHECK( button->property( "linkButton" ).toBool() );
                    }
                }
                CHECK( found );
            }
        }
        recentFiles.removeAll();
        for ( auto path = storedRecent.crbegin(); path != storedRecent.crend(); ++path ) {
            recentFiles.addRecent( *path );
        }
        recentFiles.save();
    }

    Theme::apply( Theme::defaultTheme() );
}

SCENARIO( "The Plugin dialog uses only the four button kinds and the spacing scale",
          "[ui][buttonRules][plugins]" )
{
    QTemporaryDir pluginRoot;
    REQUIRE( pluginRoot.isValid() );
    installPlugin( pluginRoot.path() );
    logsquirl::plugins::ApplicationPlugins plugins;
    plugins.catalog().discoverPluginsIn( pluginRoot.path() );
    RecordingNetwork network;
    PluginDialog dialog( plugins, network );
    dialog.showCatalog( EmptyPluginCatalog );
    showUntilExposed( dialog );

    THEN( "it asked the network for nothing" )
    {
        CHECK( network.requested.isEmpty() );
    }

    THEN( "its buttons and layouts follow the rules, with the dialog margins" )
    {
        dialogrules::checkButtonRules( dialog );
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
        dialogrules::checkButtonRules( lab );
        // A window of its own, not a QDialog: held to the dialog margins
        // explicitly.
        dialogrules::checkDialogMargins( lab );
    }

    WHEN( "it offers Apply" )
    {
        lab.offerApply( true );
        QTest::qWait( 20 );

        THEN( "its buttons still follow the rules" )
        {
            dialogrules::checkButtonRules( lab );
        }
    }
}

SCENARIO( "The Chart Wizard, the Chart Series dialog and the chart panel use only the four "
          "button kinds and the spacing scale",
          "[ui][buttonRules][chart]" )
{
    GIVEN( "the Chart Wizard" )
    {
        const auto format = chartFormat();
        ChartWizardDialog dialog( &format );
        showUntilExposed( dialog );

        THEN( "its buttons and layouts follow the rules, with the dialog margins" )
        {
            dialogrules::checkButtonRules( dialog );
        }
    }

    GIVEN( "the Chart Series dialog" )
    {
        ChartSeriesDialog dialog;
        showUntilExposed( dialog );

        THEN( "its buttons and layouts follow the rules, with the dialog margins" )
        {
            dialogrules::checkButtonRules( dialog );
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
                dialogrules::checkNoButtonStyleSheet( dialog );
            }
        }
    }

    GIVEN( "the chart panel of a Log Format, 900 px wide" )
    {
        const auto format = chartFormat();
        ChartPanel panel;
        panel.setLogFormat( &format );
        panel.resize( 900, 300 );
        showUntilExposed( panel );

        THEN( "its buttons and layouts follow the rules" )
        {
            dialogrules::checkButtonRules( panel );
        }

        THEN( "it has no tool bar to hide controls in" )
        {
            CHECK( panel.findChildren<QToolBar*>().isEmpty() );
        }

        THEN( "Add, Edit and Remove Series and More are bar buttons beside the series list" )
        {
            auto* combo = panel.findChild<QComboBox*>( QStringLiteral( "chartSeriesCombo" ) );
            REQUIRE( combo != nullptr );
            const auto comboBox = QRect( combo->mapTo( &panel, QPoint( 0, 0 ) ), combo->size() );
            int left = comboBox.right();
            for ( const auto* name :
                  { "chartAddSeries", "chartEditSeries", "chartRemoveSeries", "chartMore" } ) {
                INFO( name );
                auto* button = panel.findChild<QToolButton*>( QString::fromLatin1( name ) );
                REQUIRE( button != nullptr );
                CHECK( button->property( "barButton" ).toBool() );
                CHECK( button->size() == ButtonBar::ButtonSize );
                CHECK( button->toolButtonStyle() == Qt::ToolButtonIconOnly );
                CHECK_FALSE( button->toolTip().isEmpty() );
                CHECK( button->accessibleName() == button->toolTip() );
                CHECK( button->isVisible() );
                const auto box = QRect( button->mapTo( &panel, QPoint( 0, 0 ) ), button->size() );
                CHECK( box.left() > left );
                CHECK( std::abs( box.center().y() - comboBox.center().y() ) <= 2 );
                left = box.right();
            }

            auto* more = panel.findChild<QToolButton*>( QStringLiteral( "chartMore" ) );
            REQUIRE( more->menu() != nullptr );
            CHECK( more->popupMode() == QToolButton::InstantPopup );
            QStringList items;
            for ( const auto* action : more->menu()->actions() ) {
                items.append( action->isSeparator() ? QStringLiteral( "-" ) : action->text() );
            }
            CHECK( items
                   == QStringList{ "Save Preset...", "Load Preset...", "Delete Preset...", "-",
                                   "Export...", "Import..." } );
        }

        THEN( "Wizard, Templates and Fit are push buttons of the standard height, all in view" )
        {
            for ( const auto* name :
                  { "chartWizardButton", "chartTemplatesButton", "chartFitButton" } ) {
                INFO( name );
                auto* button = panel.findChild<QPushButton*>( QString::fromLatin1( name ) );
                REQUIRE( button != nullptr );
                CHECK( button->isVisible() );
                CHECK( panel.rect().contains(
                    QRect( button->mapTo( &panel, QPoint( 0, 0 ) ), button->size() ) ) );
                dialogrules::checkStandardPushButton( *button );
            }
            auto* templates
                = panel.findChild<QPushButton*>( QStringLiteral( "chartTemplatesButton" ) );
            CHECK( templates->menu() != nullptr );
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
        dialogrules::checkButtonRules( tab );
    }
}

// The Plugin dialog, the Regex Lab, the chart dialogs, the chart panel and a
// sidebar tab in the Dark and the Light Theme, for the images of #1005. The
// dialogs of the first part are rendered by the scenario of the same tag in
// theme_screenshots_test.cpp. Hidden as the other screenshot runs are; run it
// by its tag [button-rules-screenshots] with LOGSQUIRL_SCREENSHOT_DIR set.
SCENARIO( "The places of the button rules are rendered to screenshots",
          "[.screenshots][button-rules-screenshots]" )
{
    const auto directory = qEnvironmentVariable( "LOGSQUIRL_SCREENSHOT_DIR" );
    if ( directory.isEmpty() ) {
        FAIL( "Set LOGSQUIRL_SCREENSHOT_DIR to the directory the images are written to" );
    }
    REQUIRE( QDir().mkpath( directory ) );

    for ( const auto& [ theme, suffix ] :
          { std::pair{ Theme::DarkKey, QStringLiteral( "_dark" ) },
            std::pair{ Theme::LightKey, QStringLiteral( "_light" ) } } ) {
        Theme::apply( theme );
        QTest::qWait( 150 );

        const auto save = [ & ]( QWidget& widget, const QString& name ) {
            showUntilExposed( widget );
            QTest::qWait( 300 );
            CHECK( widget.grab().save( directory + "/" + name + suffix + ".png" ) );
        };

        {
            QTemporaryDir pluginRoot;
            REQUIRE( pluginRoot.isValid() );
            installPlugin( pluginRoot.path() );
            logsquirl::plugins::ApplicationPlugins plugins;
            plugins.catalog().discoverPluginsIn( pluginRoot.path() );
            RecordingNetwork network;
            PluginDialog dialog( plugins, network );
            dialog.showCatalog( EmptyPluginCatalog );
            save( dialog, QStringLiteral( "dialog-plugins" ) );
            CHECK( network.requested.isEmpty() );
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
            // With a Log Format, so Wizard and Templates show too.
            const auto format = chartFormat();
            ChartPanel panel;
            panel.setLogFormat( &format );
            panel.resize( 900, 300 );
            save( panel, QStringLiteral( "chart-panel" ) );
        }
        {
            SidebarTab tab( QStringLiteral( "Search filters..." ) );
            tab.setSections( sidebarSections() );
            tab.resize( 260, 400 );
            save( tab, QStringLiteral( "sidebar-tab" ) );
        }
    }

    Theme::apply( Theme::defaultTheme() );
}
