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

// Every dialog and panel uses only the four button kinds (#1005): the Options,
// Merge, Highlight This, Command Output, Name This Value, Add as Predefined
// Filter, first start file associations, CSV export and Tab Group dialogs,
// the Highlighter editor, the lost file associations hint and the Dashboard.

#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QListWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include "addpredefinedfilterdialog.h"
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
#include "lostfileassociationshint.h"
#include "mergedialog.h"
#include "namevaluedialog.h"
#include "optionsdialog.h"
#include "recentfiles.h"
#include "shown_widget.h"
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

} // namespace

SCENARIO( "The dialogs of the first part of #1005 keep to the four button kinds",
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
