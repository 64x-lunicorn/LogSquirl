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

// The Value Names submenu of the Tools menu and the context menu (#997) and
// the Value Names dialog (#647): the submenu switches the tab's Value Names
// and each Naming Group, its checks outlive a restart, the dialog edits the
// groups, and what either changes reaches the views.

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QFontMetrics>
#include <QFrame>
#include <QGroupBox>
#include <QHash>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMetaObject>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QTranslator>
#include <QTreeWidget>

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <utility>

#include "abstractlogview.h"
#include "applicationplugins.h"
#include "context_menu_entries.h"
#include "crawler_children.h"
#include "crawlerwidget.h"
#include "entry_button_bar.h"
#include "entrylistdelegate.h"
#include "groupexchange.h"
#include "logformatcatalog.h"
#include "mainwindow.h"
#include "regexlabwindow.h"
#include "session.h"
#include "shown_widget.h"
#include "test_policies.h"
#include "test_utils.h"
#include "theme.h"
#include "valuenames_fixture.h"
#include "valuenamescollection.h"
#include "valuenamesdialog.h"
#include "valuenamesmenu.h"

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

using valuenamesfixture::exampleGroup;
using valuenamesfixture::GroupTable;
using valuenamesfixture::NameRow;
using valuenamesfixture::NameTable;
using valuenamesfixture::NamingGroup;
using valuenamesfixture::NamingRule;

namespace {

// Restores the collection, and what is stored of it, when it goes.
class StoredValueNamesGuard {
public:
    StoredValueNamesGuard()
        : before_( ValueNamesCollection::get().ownGroups() )
        , teamBefore_( ValueNamesCollection::get().groups().mid(
              ValueNamesCollection::get().ownGroups().size() ) )
    {
    }

    ~StoredValueNamesGuard()
    {
        auto& collection = ValueNamesCollection::get();
        collection.setTeamGroups( teamBefore_ );
        collection.setGroups( before_ );
        collection.save();
    }

    StoredValueNamesGuard( const StoredValueNamesGuard& ) = delete;
    StoredValueNamesGuard& operator=( const StoredValueNamesGuard& ) = delete;

private:
    QList<NamingGroup> before_;
    QList<NamingGroup> teamBefore_;
};

// Sets and stores the groups, as the dialog does.
void storeGroups( const QList<NamingGroup>& groups )
{
    auto& collection = ValueNamesCollection::get();
    collection.setTeamGroups( {} );
    collection.setGroups( groups );
    collection.save();
}

NamingRule rule( const QString& name, const QString& pattern )
{
    NamingRule namingRule;
    namingRule.name = name;
    namingRule.pattern = pattern;
    return namingRule;
}

// Group A with the rules One, Two and Three, group B with the rule Four.
QList<NamingGroup> twoGroups()
{
    auto first = NamingGroup::createNewGroup( QStringLiteral( "A" ) );
    first.setRules( { rule( QStringLiteral( "One" ), QStringLiteral( "one=(\\d)" ) ),
                      rule( QStringLiteral( "Two" ), QStringLiteral( "two=(\\d)" ) ),
                      rule( QStringLiteral( "Three" ), QStringLiteral( "three=(\\d)" ) ) } );
    auto second = NamingGroup::createNewGroup( QStringLiteral( "B" ) );
    second.setRules( { rule( QStringLiteral( "Four" ), QStringLiteral( "four=(\\d)" ) ) } );
    return { first, second };
}

QToolButton* toolButtonOf( QWidget& widget, const QString& toolTipOrText )
{
    for ( auto* button : widget.findChildren<QToolButton*>() ) {
        if ( button->toolTip() == toolTipOrText || button->text() == toolTipOrText ) {
            return button;
        }
    }
    FAIL( "no tool button " << toolTipOrText.toStdString() );
    return nullptr;
}

// Types text into the field of that name in the dialog's Entry Editor and
// ends the edit, as Enter or leaving the field does.
void editField( QWidget& dialog, const char* name, const QString& text )
{
    auto* field = dialog.findChild<QLineEdit*>( QString::fromLatin1( name ) );
    REQUIRE( field != nullptr );
    field->setText( text );
    Q_EMIT field->textEdited( text );
    Q_EMIT field->editingFinished();
}

// Whether each of the collection's groups is checked.
QList<bool> groupChecks()
{
    QList<bool> checks;
    for ( const auto& group : ValueNamesCollection::get().groups() ) {
        checks.append( group.isEnabled() );
    }
    return checks;
}

// The entries of a menu, in order: a separator as "--", a checkable entry
// with "[x] " or "[ ] " before its text.
QStringList layoutOf( const QMenu& menu )
{
    QStringList layout;
    for ( const auto* action : menu.actions() ) {
        if ( action->isSeparator() ) {
            layout << QStringLiteral( "--" );
        }
        else if ( action->isCheckable() ) {
            layout << ( action->isChecked() ? QStringLiteral( "[x] " ) : QStringLiteral( "[ ] " ) )
                          + action->text();
        }
        else {
            layout << action->text();
        }
    }
    return layout;
}

// The entry of a menu with the text.
QAction* entryOf( const QMenu& menu, const QString& text )
{
    for ( auto* action : menu.actions() ) {
        if ( !action->isSeparator() && action->text() == text ) {
            return action;
        }
    }
    FAIL( "no entry " << text.toStdString() );
    return nullptr;
}

// Shows what the menu holds now, as it does when it opens.
void openMenu( QMenu& menu )
{
    Q_EMIT menu.aboutToShow();
}

// The submenu of a menu with the title.
QMenu* submenuOf( const QMenu& menu, const QString& title )
{
    auto* entry = entryOf( menu, title );
    REQUIRE( entry->menu() != nullptr );
    return entry->menu();
}

// The tab's switch, as the window has it.
struct ShowValueNames {
    ShowValueNames()
    {
        action.setCheckable( true );
        action.setChecked( true );
    }

    QAction action{ QStringLiteral( "Show Value Names" ) };
};

} // namespace

SCENARIO( "The Value Names submenu switches the tab's Value Names and each Naming Group",
          "[ui][valuenames][valuenamesmenu]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( twoGroups() );

    GIVEN( "the submenu over two groups, both checked, of a tab showing Value Names" )
    {
        ShowValueNames show;
        ValueNamesMenu menu( QStringLiteral( "Value Names" ), &show.action );
        QSignalSpy changed( &menu, &ValueNamesMenu::valueNamesChanged );
        QSignalSpy edit( &menu, &ValueNamesMenu::editRequested );
        openMenu( menu );

        THEN( "it has the tab's switch, one check per group and Edit Value Names..." )
        {
            REQUIRE( layoutOf( menu )
                     == QStringList{ "[x] Show Value Names", "--", "[x] A", "[x] B", "--",
                                     "Edit Value Names..." } );
            REQUIRE( entryOf( menu, QStringLiteral( "Show Value Names" ) ) == &show.action );
        }

        WHEN( "a group is unchecked" )
        {
            entryOf( menu, QStringLiteral( "A" ) )->trigger();

            THEN( "the collection has it unchecked, and the views are told once" )
            {
                REQUIRE( groupChecks() == QList<bool>{ false, true } );
                REQUIRE( changed.count() == 1 );
            }

            AND_WHEN( "the submenu opens again" )
            {
                openMenu( menu );

                THEN( "it shows the group unchecked" )
                {
                    REQUIRE( layoutOf( menu )
                             == QStringList{ "[x] Show Value Names", "--", "[ ] A", "[x] B", "--",
                                             "Edit Value Names..." } );
                }
            }

            AND_WHEN( "it is checked again" )
            {
                entryOf( menu, QStringLiteral( "A" ) )->trigger();

                THEN( "it is checked again" )
                {
                    REQUIRE( groupChecks() == QList<bool>{ true, true } );
                    REQUIRE( changed.count() == 2 );
                }
            }
        }

        WHEN( "Edit Value Names... is chosen" )
        {
            entryOf( menu, QStringLiteral( "Edit Value Names..." ) )->trigger();

            THEN( "the dialog is asked for, and no check changes" )
            {
                REQUIRE( edit.count() == 1 );
                REQUIRE( changed.count() == 0 );
            }
        }

        WHEN( "Show Value Names is chosen" )
        {
            entryOf( menu, QStringLiteral( "Show Value Names" ) )->trigger();

            THEN( "the tab's switch is off, and no group's check changes" )
            {
                REQUIRE_FALSE( show.action.isChecked() );
                REQUIRE( groupChecks() == QList<bool>{ true, true } );
                REQUIRE( changed.count() == 0 );
            }
        }

        WHEN( "the collection gets a Team group, and the submenu opens again" )
        {
            auto team = NamingGroup::createNewGroup( QStringLiteral( "Shared" ) );
            team.setRules( { rule( QStringLiteral( "Five" ), QStringLiteral( "five=(\\d)" ) ) } );
            ValueNamesCollection::get().setTeamGroups( { team } );
            openMenu( menu );

            THEN( "it lists the Team group last, after a separator, with one check" )
            {
                REQUIRE( layoutOf( menu )
                         == QStringList{ "[x] Show Value Names", "--", "[x] A", "[x] B", "--",
                                         "[x] Shared (Team)", "--", "Edit Value Names..." } );
            }

            AND_WHEN( "it is unchecked" )
            {
                entryOf( menu, QStringLiteral( "Shared (Team)" ) )->trigger();

                THEN( "the collection has it unchecked, as an own group" )
                {
                    REQUIRE( groupChecks() == QList<bool>{ true, true, false } );
                    REQUIRE( ValueNamesCollection::get().uncheckedKeys()
                             == QSet<QString>{ ValueNamesCollection::groupCheckKey( team.id() ) } );
                }
            }
        }

        WHEN( "the collection holds no group, and the submenu opens again" )
        {
            storeGroups( {} );
            openMenu( menu );

            THEN( "it has the tab's switch and Edit Value Names... alone" )
            {
                REQUIRE( layoutOf( menu )
                         == QStringList{ "[x] Show Value Names", "--", "Edit Value Names..." } );
            }
        }
    }
}

SCENARIO( "A group's name is shown as it is in the Value Names submenu",
          "[ui][valuenames][valuenamesmenu]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { NamingGroup::createNewGroup( QStringLiteral( "Rock & Roll" ) ) } );

    ShowValueNames show;
    ValueNamesMenu menu( QStringLiteral( "Value Names" ), &show.action );
    openMenu( menu );

    THEN( "an & in it is no mnemonic" )
    {
        REQUIRE( layoutOf( menu ).contains( QStringLiteral( "[x] Rock && Roll" ) ) );
    }
}

SCENARIO( "The checks of the Value Names submenu outlive a restart",
          "[ui][valuenames][valuenamesmenu]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( twoGroups() );

    GIVEN( "a group unchecked in the submenu" )
    {
        {
            ShowValueNames show;
            ValueNamesMenu menu( QStringLiteral( "Value Names" ), &show.action );
            openMenu( menu );
            entryOf( menu, QStringLiteral( "A" ) )->trigger();
        }
        const auto checked = groupChecks();
        REQUIRE( checked == QList<bool>{ false, true } );

        WHEN( "the settings are read again, as at the next start" )
        {
            // Forgets the checks held, so that only what is stored counts.
            ValueNamesCollection::get().setUncheckedKeys( {} );
            REQUIRE( groupChecks() != checked );
            ValueNamesCollection::getSynced();
            ShowValueNames show;
            ValueNamesMenu menu( QStringLiteral( "Value Names" ), &show.action );
            openMenu( menu );

            THEN( "the same groups are checked, in the collection and in the submenu" )
            {
                REQUIRE( groupChecks() == checked );
                REQUIRE( layoutOf( menu )
                         == QStringList{ "[x] Show Value Names", "--", "[ ] A", "[x] B", "--",
                                         "Edit Value Names..." } );
            }
        }
    }
}

SCENARIO( "The Value Names dialog edits the Naming Groups", "[ui][valuenames][valuenamesdialog]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );

    GIVEN( "the dialog showing the example group" )
    {
        ValueNamesDialog dialog;
        QSignalSpy changed( &dialog, &ValueNamesDialog::valueNamesChanged );
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        auto* rows = dialog.findChild<QTableWidget*>( QStringLiteral( "rowsTable" ) );
        auto* tables = dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) );
        auto* captureGroups = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
        auto* preview = dialog.findChild<QLineEdit*>( QStringLiteral( "previewInput" ) );
        auto* warnings = dialog.findChild<QListWidget*>( QStringLiteral( "warnings" ) );
        REQUIRE( rules != nullptr );
        REQUIRE( rows != nullptr );
        REQUIRE( tables != nullptr );
        REQUIRE( captureGroups != nullptr );
        REQUIRE( preview != nullptr );
        REQUIRE( warnings != nullptr );

        REQUIRE( dialog.groupList()->count( GroupList::Section::Own ) == 1 );
        REQUIRE( rules->count() == 2 );
        REQUIRE( tables->count() == 3 );
        // The rule BAP ECU is selected: two capture groups, tables ECU and Function.
        REQUIRE( captureGroups->rowCount() == 2 );
        REQUIRE( warnings->count() == 0 );

        const auto warningTexts = [ warnings ] {
            QStringList texts;
            for ( int row = 0; row < warnings->count(); ++row ) {
                texts.append( warnings->item( row )->text() );
            }
            return texts.join( QLatin1Char( '\n' ) );
        };

        WHEN( "a sample Log Line is pasted into the preview" )
        {
            preview->setText( QStringLiteral( "BAP << ECU 0x15 0x14 id=7" ) );

            THEN( "it is shown with the group's Value Names" )
            {
                REQUIRE(
                    dialog.shownPreview()
                    == QStringLiteral( "BAP << ECU Beispiel(0x15) Sample(0x14) id=seven(7)" ) );
            }
        }

        WHEN( "a rule is added, named like another, and given a regex and a Name Table" )
        {
            toolButtonOf( dialog, QStringLiteral( "Add Naming Rule" ) )->click();
            REQUIRE( rules->count() == 3 );
            rules->setCurrentRow( 2 );
            editField( dialog, "ruleName", QStringLiteral( "Id" ) );
            rules->setCurrentRow( 2 );
            editField( dialog, "ruleRegex", QStringLiteral( "v=(?<ecu>0x\\d+)" ) );
            rules->setCurrentRow( 2 );
            editField( dialog, "ruleTemplate", QStringLiteral( "{name}" ) );
            REQUIRE( captureGroups->rowCount() == 1 );
            // The group as written in the regex, its number and name in its tooltip.
            REQUIRE( captureGroups->item( 0, 0 )->text() == QStringLiteral( "(?<ecu>0x\\d+)" ) );
            REQUIRE(
                captureGroups->item( 0, 0 )->toolTip().contains( QStringLiteral( "1 (ecu)" ) ) );
            auto* combo = qobject_cast<QComboBox*>( captureGroups->cellWidget( 0, 1 ) );
            REQUIRE( combo != nullptr );
            combo->setCurrentIndex( combo->findText( QStringLiteral( "ECU" ) ) );
            preview->setText( QStringLiteral( "v=0x15" ) );

            THEN( "the rule gets a name of its own, uses the table by the group's name, and names" )
            {
                const auto& added = dialog.groups()[ 0 ].rules()[ 2 ];
                REQUIRE( added.name == QStringLiteral( "Id (2)" ) );
                REQUIRE( rules->item( 2 )->text() == QStringLiteral( "Id (2)" ) );
                REQUIRE(
                    added.groupTables
                    == QList<GroupTable>{ { QStringLiteral( "ecu" ), QStringLiteral( "ECU" ) } } );
                REQUIRE( dialog.shownPreview() == QStringLiteral( "v=Beispiel" ) );
            }
        }

        WHEN( "a capture group is given no Name Table" )
        {
            auto* combo = qobject_cast<QComboBox*>( captureGroups->cellWidget( 1, 1 ) );
            REQUIRE( combo != nullptr );
            combo->setCurrentIndex( 0 );
            preview->setText( QStringLiteral( "BAP << ECU 0x15 0x14" ) );

            THEN( "its value stays as it is" )
            {
                REQUIRE(
                    dialog.groups()[ 0 ].rules()[ 0 ].tableFor( QStringLiteral( "2" ) ).isEmpty() );
                REQUIRE( dialog.shownPreview()
                         == QStringLiteral( "BAP << ECU Beispiel(0x15) 0x14" ) );
            }
        }

        WHEN( "a row is added to the table Ids, a table renamed and keys made case-sensitive" )
        {
            tables->setCurrentRow( 2 );
            toolButtonOf( dialog, QStringLiteral( "Add a row" ) )->click();
            REQUIRE( rows->rowCount() == 2 );
            rows->item( 1, 0 )->setText( QStringLiteral( "8" ) );
            rows->item( 1, 1 )->setText( QStringLiteral( "eight" ) );
            tables->setCurrentRow( 0 );
            editField( dialog, "tableName", QStringLiteral( "Ecus" ) );
            dialog.findChild<QCheckBox*>( QStringLiteral( "caseSensitive" ) )->setChecked( true );
            preview->setText( QStringLiteral( "id=8 BAP << ECU 0x15 0x14" ) );

            THEN( "the group has the row, the rules use the table by its new name" )
            {
                const auto& group = dialog.groups()[ 0 ];
                REQUIRE( group.tables()[ 2 ].rows.last()
                         == NameRow{ QStringLiteral( "8" ), QStringLiteral( "eight" ) } );
                REQUIRE( group.tables()[ 0 ].name == QStringLiteral( "Ecus" ) );
                REQUIRE( group.tables()[ 0 ].caseSensitive );
                REQUIRE( group.rules()[ 0 ].tableFor( QStringLiteral( "1" ) )
                         == QStringLiteral( "Ecus" ) );
                REQUIRE(
                    dialog.shownPreview()
                    == QStringLiteral( "id=eight(8) BAP << ECU Beispiel(0x15) Sample(0x14)" ) );
                REQUIRE( warnings->count() == 0 );
            }
        }

        WHEN(
            "a key is not a valid regex, another is there twice, and a name uses a missing group" )
        {
            tables->setCurrentRow( 2 );
            toolButtonOf( dialog, QStringLiteral( "Add a row" ) )->click();
            toolButtonOf( dialog, QStringLiteral( "Add a row" ) )->click();
            toolButtonOf( dialog, QStringLiteral( "Add a row" ) )->click();
            rows->item( 1, 0 )->setText( QStringLiteral( "(" ) );
            rows->item( 1, 1 )->setText( QStringLiteral( "broken" ) );
            rows->item( 2, 0 )->setText( QStringLiteral( "7" ) );
            rows->item( 2, 1 )->setText( QStringLiteral( "again" ) );
            rows->item( 3, 0 )->setText( QStringLiteral( "9" ) );
            rows->item( 3, 1 )->setText( QStringLiteral( "nine{1}" ) );
            rules->setCurrentRow( 1 );
            editField( dialog, "ruleRegex", QStringLiteral( "id=(\\d+" ) );

            THEN( "the warnings tell of each, with its row" )
            {
                const auto texts = warningTexts();
                REQUIRE(
                    texts.contains( QStringLiteral( "Rule \"Id\": the regex is not valid" ) ) );
                REQUIRE( texts.contains(
                    QStringLiteral( "Table \"Ids\", row 2: the key is not a valid regex" ) ) );
                REQUIRE( texts.contains(
                    QStringLiteral( "Table \"Ids\", row 3: the key \"7\" is already in row 1" ) ) );
                REQUIRE( texts.contains( QStringLiteral(
                    "Table \"Ids\", row 4: the name uses {1}, but the key has no such group" ) ) );
            }
        }

        WHEN( "CSV with a header and a key twice replaces the rows of the table Ids" )
        {
            tables->setCurrentRow( 2 );
            logsquirl::valuenames::CsvImportOptions options;
            options.hasHeader = true;
            dialog.importCsvText( QStringLiteral( "key;name\n1;one\n1;uno\n2;two\n" ), options,
                                  CsvImportTarget::ReplaceRows );

            THEN( "it replaces the rows, the first key wins, and the warning names the line" )
            {
                REQUIRE( dialog.groups()[ 0 ].tables()[ 2 ].rows
                         == QList<NameRow>{ { QStringLiteral( "1" ), QStringLiteral( "one" ) },
                                            { QStringLiteral( "2" ), QStringLiteral( "two" ) } } );
                REQUIRE( rows->rowCount() == 2 );
                REQUIRE( warningTexts().contains( QStringLiteral( "CSV line 3: the key \"1\"" ) ) );
            }

            AND_WHEN( "rows copied from a spreadsheet are pasted" )
            {
                dialog.pasteRows( QStringLiteral( "3\tthree\n" ) );

                THEN( "they are added, and Export CSV writes all of them" )
                {
                    REQUIRE( rows->rowCount() == 3 );
                    REQUIRE( dialog.exportCsvText()
                             == QStringLiteral( "1,one\n2,two\n3,three\n" ) );
                }
            }
        }

        WHEN( "CSV is imported while no table is selected" )
        {
            toolButtonOf( dialog, QStringLiteral( "New Naming Group" ) )->click();
            dialog.importCsvText( QStringLiteral( "a,b\n" ), {}, CsvImportTarget::ReplaceRows,
                                  QStringLiteral( "Codes" ) );

            THEN( "it becomes a new table, named after the file" )
            {
                REQUIRE( dialog.groups().size() == 2 );
                REQUIRE( dialog.groups()[ 1 ].tables().size() == 1 );
                REQUIRE( dialog.groups()[ 1 ].tables()[ 0 ].name == QStringLiteral( "Codes" ) );
            }
        }

        WHEN( "CSV is imported into a new table and appended to the table Ids" )
        {
            tables->setCurrentRow( 2 );
            dialog.importCsvText( QStringLiteral( "8,eight\n" ), {}, CsvImportTarget::NewTable,
                                  QStringLiteral( "Ids" ) );
            const auto newTable = dialog.groups()[ 0 ].tables().last();
            tables->setCurrentRow( 2 );
            dialog.importCsvText( QStringLiteral( "9,nine\n" ), {}, CsvImportTarget::AppendRows );

            THEN( "the new table has a name of its own, and Ids keeps its row before the new one" )
            {
                REQUIRE( dialog.groups()[ 0 ].tables().size() == 4 );
                REQUIRE( newTable.name == QStringLiteral( "Ids (2)" ) );
                REQUIRE(
                    newTable.rows
                    == QList<NameRow>{ { QStringLiteral( "8" ), QStringLiteral( "eight" ) } } );
                REQUIRE( dialog.groups()[ 0 ].tables()[ 2 ].rows
                         == QList<NameRow>{ { QStringLiteral( "7" ), QStringLiteral( "seven" ) },
                                            { QStringLiteral( "9" ), QStringLiteral( "nine" ) } } );
            }
        }

        WHEN( "a key holding %2 is there twice" )
        {
            tables->setCurrentRow( 2 );
            dialog.pasteRows( QStringLiteral( "a%2Fb\tone\na%2Fb\ttwo\n" ) );
            const auto pasted = warningTexts();
            dialog.pasteRows( QStringLiteral( "a%2Fb\tthree\n" ) );

            THEN( "the warnings show the key as it is, with the right rows and CSV line" )
            {
                REQUIRE( pasted.contains( QStringLiteral(
                    "CSV line 2: the key \"a%2Fb\" was already read on line 1" ) ) );
                REQUIRE( warningTexts().contains( QStringLiteral(
                    "Table \"Ids\", row 3: the key \"a%2Fb\" is already in row 2" ) ) );
            }
        }

        WHEN( "the regex of the rule BAP ECU loses its second capture group" )
        {
            rules->setCurrentRow( 0 );
            editField( dialog, "ruleRegex", QStringLiteral( "BAP << ECU (0x[0-9A-F]{2})" ) );

            THEN( "the table of the group gone goes, that of group 1 stays" )
            {
                REQUIRE(
                    dialog.groups()[ 0 ].rules()[ 0 ].groupTables
                    == QList<GroupTable>{ { QStringLiteral( "1" ), QStringLiteral( "ECU" ) } } );
                REQUIRE( captureGroups->rowCount() == 1 );
                REQUIRE( warnings->count() == 0 );
            }
        }

        WHEN( "a rule looking up its whole match gets a capture group, then it is renamed" )
        {
            rules->setCurrentRow( 1 );
            rules->setCurrentRow( 1 );
            editField( dialog, "ruleRegex", QStringLiteral( "id=\\d+" ) );
            auto* combo = qobject_cast<QComboBox*>( captureGroups->cellWidget( 0, 1 ) );
            REQUIRE( combo != nullptr );
            REQUIRE( captureGroups->item( 0, 0 )->text() == QStringLiteral( "whole match" ) );
            combo->setCurrentIndex( combo->findText( QStringLiteral( "Ids" ) ) );
            REQUIRE( dialog.groups()[ 0 ].rules()[ 1 ].groupTables
                     == QList<GroupTable>{ { QStringLiteral( "0" ), QStringLiteral( "Ids" ) } } );

            rules->setCurrentRow( 1 );
            editField( dialog, "ruleRegex", QStringLiteral( "id=(?<id>\\d+)" ) );
            const auto withGroup = dialog.groups()[ 0 ].rules()[ 1 ].groupTables;
            rules->setCurrentRow( 1 );
            editField( dialog, "ruleRegex", QStringLiteral( "id=(?<number>\\d+)" ) );

            THEN( "the whole match's table goes to the group, and follows it under its new name" )
            {
                REQUIRE(
                    withGroup
                    == QList<GroupTable>{ { QStringLiteral( "id" ), QStringLiteral( "Ids" ) } } );
                REQUIRE( dialog.groups()[ 0 ].rules()[ 1 ].groupTables
                         == QList<GroupTable>{
                             { QStringLiteral( "number" ), QStringLiteral( "Ids" ) } } );
                REQUIRE( warnings->count() == 0 );
            }
        }

        WHEN( "the table Function is removed" )
        {
            tables->setCurrentRow( 1 );
            toolButtonOf( dialog, QStringLiteral( "Remove Name Table" ) )->click();

            THEN( "the rule that used it uses no table for that capture group" )
            {
                REQUIRE(
                    dialog.groups()[ 0 ].rules()[ 0 ].tableFor( QStringLiteral( "2" ) ).isEmpty() );
                REQUIRE( warnings->count() == 0 );
            }
        }

        WHEN( "a second group is named like the first, and another emptied" )
        {
            auto* name = dialog.findChild<QLineEdit*>( QStringLiteral( "groupName" ) );
            toolButtonOf( dialog, QStringLiteral( "New Naming Group" ) )->click();
            name->setText( QStringLiteral( "BAP" ) );
            Q_EMIT name->textEdited( name->text() );
            Q_EMIT name->editingFinished();
            toolButtonOf( dialog, QStringLiteral( "New Naming Group" ) )->click();
            name->setText( QString{} );
            Q_EMIT name->textEdited( name->text() );
            Q_EMIT name->editingFinished();

            THEN( "each gets a name of its own" )
            {
                REQUIRE( dialog.groups()[ 1 ].name() == QStringLiteral( "BAP (2)" ) );
                REQUIRE( dialog.groups()[ 2 ].name() == QStringLiteral( "New Naming Group" ) );
                REQUIRE( name->text() == QStringLiteral( "New Naming Group" ) );
            }
        }

        WHEN( "the selected rule and a group added are moved, past the ends too" )
        {
            // Index 0: the group's buttons, 1: the rules', beside the rules table.
            QList<QToolButton*> up{ nullptr, nullptr };
            QList<QToolButton*> down{ nullptr, nullptr };
            for ( auto* button : dialog.findChildren<QToolButton*>() ) {
                const auto index = rules->parentWidget()->isAncestorOf( button ) ? 1 : 0;
                if ( button->toolTip() == QStringLiteral( "Move Naming Rule Up" )
                     || button->toolTip() == QStringLiteral( "Move Naming Group Up" ) ) {
                    up[ index ] = button;
                }
                else if ( button->toolTip() == QStringLiteral( "Move Naming Rule Down" )
                          || button->toolTip() == QStringLiteral( "Move Naming Group Down" ) ) {
                    down[ index ] = button;
                }
            }
            REQUIRE( !up.contains( nullptr ) );
            REQUIRE( !down.contains( nullptr ) );
            const auto firstRule = dialog.groups()[ 0 ].rules()[ 0 ].name;
            const auto secondRule = dialog.groups()[ 0 ].rules()[ 1 ].name;

            THEN( "a rule moves down to the end and up to the start, no further" )
            {
                down[ 1 ]->click();
                REQUIRE( dialog.groups()[ 0 ].rules()[ 1 ].name == firstRule );
                down[ 1 ]->click();
                REQUIRE( dialog.groups()[ 0 ].rules()[ 1 ].name == firstRule );
                REQUIRE( rules->currentRow() == 1 );
                up[ 1 ]->click();
                up[ 1 ]->click();
                REQUIRE( dialog.groups()[ 0 ].rules()[ 0 ].name == firstRule );
                REQUIRE( dialog.groups()[ 0 ].rules()[ 1 ].name == secondRule );
                REQUIRE( rules->currentRow() == 0 );
            }

            THEN( "a group added moves up to the start, no further, and down again" )
            {
                toolButtonOf( dialog, QStringLiteral( "New Naming Group" ) )->click();
                auto* groupList = dialog.groupList();
                up[ 0 ]->click();
                up[ 0 ]->click();
                REQUIRE( dialog.groups()[ 0 ].name() == QStringLiteral( "New Naming Group" ) );
                REQUIRE( groupList->currentSection() == GroupList::Section::Own );
                REQUIRE( groupList->currentRow() == 0 );
                down[ 0 ]->click();
                down[ 0 ]->click();
                REQUIRE( dialog.groups()[ 1 ].name() == QStringLiteral( "New Naming Group" ) );
                REQUIRE( groupList->currentRow() == 1 );
            }
        }

        WHEN( "Enter is pressed in the preview" )
        {
            showUntilExposed( dialog );
            preview->setFocus();
            QTest::keyClick( preview, Qt::Key_Return );

            THEN( "the dialog stays open and nothing is applied" )
            {
                REQUIRE( dialog.isVisible() );
                REQUIRE( dialog.result() == 0 );
                REQUIRE( changed.count() == 0 );
            }
        }

        WHEN( "Apply is clicked after a change" )
        {
            const auto generation = ValueNamesCollection::get().generation();
            auto* name = dialog.findChild<QLineEdit*>( QStringLiteral( "groupName" ) );
            name->setText( QStringLiteral( "Renamed" ) );
            Q_EMIT name->textEdited( name->text() );
            dialog.findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Apply )->click();

            THEN( "the collection holds and stores the groups, and says so" )
            {
                REQUIRE( changed.count() == 1 );
                REQUIRE( ValueNamesCollection::get().generation() > generation );
                REQUIRE( ValueNamesCollection::getSynced().ownGroups()[ 0 ].name()
                         == QStringLiteral( "Renamed" ) );
            }
        }

        WHEN( "Cancel is clicked after a change" )
        {
            toolButtonOf( dialog, QStringLiteral( "Delete Naming Group" ) )->click();
            dialog.findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Cancel )->click();

            THEN( "the collection is unchanged" )
            {
                REQUIRE( changed.count() == 0 );
                REQUIRE( ValueNamesCollection::get().ownGroups().size() == 1 );
            }
        }
    }
}

namespace {

// The German of the dialog's labels and check boxes, as src/app/i18n/de.ts
// has them, and as proposed for those it does not have yet: the tests do not
// load the application's translations.
class GermanLabels : public QTranslator {
public:
    bool isEmpty() const override
    {
        return false;
    }

    QString translate( const char* /*context*/, const char* sourceText,
                       const char* /*disambiguation*/, int /*n*/ ) const override
    {
        // An empty translation keeps the English text.
        return texts_.value( QString::fromUtf8( sourceText ) );
    }

private:
    QHash<QString, QString> texts_{
        { QStringLiteral( "Keys are case-sensitive" ),
          QStringLiteral( "Groß-/Kleinschreibung der Schlüssel beachten" ) },
        { QStringLiteral( "each capture group in a Name Table" ),
          QStringLiteral( "jede Erfassungsgruppe in einer Namenstabelle nachschlagen" ) },
        { QStringLiteral( "a regex; each capture group is one value to name" ),
          QStringLiteral( "ein regulärer Ausdruck; jede Erfassungsgruppe ist ein zu benennender "
                          "Wert" ) },
        { QStringLiteral( "what the Text View shows in place of the value" ),
          QStringLiteral( "was die Textansicht an Stelle des Werts anzeigt" ) },
        { QStringLiteral( "Show as:" ), QStringLiteral( "Anzeigen als:" ) },
        { QStringLiteral( "Look up:" ), QStringLiteral( "Nachschlagen:" ) },
        { QStringLiteral( "Edit table" ), QStringLiteral( "Tabelle bearbeiten" ) },
        { QStringLiteral( "Name Tables" ), QStringLiteral( "Namenstabellen" ) },
        { QStringLiteral( "Naming Rules" ), QStringLiteral( "Namensregeln" ) },
        { QStringLiteral( "Preview" ), QStringLiteral( "Vorschau" ) },
        { QStringLiteral( "Share with team" ), QStringLiteral( "Mit Team teilen" ) },
        { QStringLiteral( "Export..." ), QStringLiteral( "Exportieren..." ) },
        { QStringLiteral( "My Naming Groups" ), QStringLiteral( "Meine Namensgruppen" ) },
    };
};

// Installs a translator for as long as it lives.
class InstalledTranslator {
public:
    explicit InstalledTranslator( QTranslator* translator )
        : translator_( translator )
    {
        if ( translator_ != nullptr ) {
            QCoreApplication::installTranslator( translator_ );
        }
    }

    ~InstalledTranslator()
    {
        if ( translator_ != nullptr ) {
            QCoreApplication::removeTranslator( translator_ );
        }
    }

    InstalledTranslator( const InstalledTranslator& ) = delete;
    InstalledTranslator& operator=( const InstalledTranslator& ) = delete;

private:
    QTranslator* translator_;
};

// The texts of the labels and check boxes shown in the dialog that do not
// fit: narrower or lower than their text needs, or reaching out of a widget
// that holds them.
QStringList cutOffTexts( QWidget& dialog )
{
    QStringList cut;
    const auto check = [ &dialog, &cut ]( QWidget* widget, const QString& text, bool wraps ) {
        if ( text.isEmpty() || !widget->isVisibleTo( &dialog ) ) {
            return;
        }
        bool fits = wraps ? widget->height() >= widget->heightForWidth( widget->width() )
                          : widget->width() >= widget->sizeHint().width();
        for ( auto* inner = widget; fits && inner != &dialog; inner = inner->parentWidget() ) {
            fits = inner->parentWidget()->rect().contains( inner->geometry() );
        }
        if ( !fits ) {
            cut.append( text );
        }
    };
    for ( auto* label : dialog.findChildren<QLabel*>() ) {
        check( label, label->text(), label->wordWrap() );
    }
    for ( auto* box : dialog.findChildren<QCheckBox*>() ) {
        check( box, box->text(), false );
    }
    return cut;
}

} // namespace

// Group List, the two Entry Lists with their Button Bars, and the Entry
// Editor side by side, built by the shared builder (#1015).
SCENARIO( "The Value Names dialog shows Group List, its Entry Lists and the Entry Editor side "
          "by side",
          "[ui][valuenames][valuenamesdialog]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );

    GIVEN( "the dialog showing the example group" )
    {
        ValueNamesDialog dialog;
        showUntilExposed( dialog );
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        auto* tables = dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) );
        auto* editors = dialog.findChild<QStackedWidget*>( QStringLiteral( "entryEditors" ) );
        auto* preview = dialog.findChild<QLineEdit*>( QStringLiteral( "previewInput" ) );
        REQUIRE( rules != nullptr );
        REQUIRE( tables != nullptr );
        REQUIRE( editors != nullptr );
        REQUIRE( preview != nullptr );
        const auto rect = [ &dialog ]( const QWidget& widget ) {
            return QRect( widget.mapTo( &dialog, QPoint( 0, 0 ) ), widget.size() );
        };

        THEN( "the Group List, the two Entry Lists and the Entry Editor are columns, left to "
              "right, the Naming Rules above the Name Tables" )
        {
            CHECK( rect( *dialog.groupList() ).right() < rect( *rules ).left() );
            CHECK( rect( *rules ).right() < rect( *editors ).left() );
            CHECK( rect( *rules ).bottom() < rect( *tables ).top() );
            CHECK( rect( *tables ).right() < rect( *editors ).left() );
            CHECK( entrybuttonbar::barUnder( *rules ) != nullptr );
            CHECK( entrybuttonbar::barUnder( *tables ) != nullptr );
            const auto* panel = dialog.findChild<QFrame*>( QStringLiteral( "entryEditorPanel" ) );
            REQUIRE( panel != nullptr );
            CHECK( panel->isAncestorOf( editors ) );
            CHECK( panel->isAncestorOf( preview ) );
        }

        THEN( "a rule's row shows its name and its regex, a table's its name and row count" )
        {
            const auto group = exampleGroup();
            REQUIRE( rules->count() == group.rules().size() );
            CHECK( rules->item( 0 )->text() == group.rules()[ 0 ].name );
            CHECK( rules->item( 0 )->data( EntryListDelegate::PatternRole ).toString()
                   == group.rules()[ 0 ].pattern );
            REQUIRE( tables->count() == group.tables().size() );
            CHECK( tables->item( 0 )->text() == group.tables()[ 0 ].name );
            CHECK( tables->item( 0 )->data( EntryListDelegate::DetailRole ).toString()
                   == QStringLiteral( "%1 row(s)" ).arg( group.tables()[ 0 ].rows.size() ) );
        }

        THEN( "the first rule is edited, and no table is selected" )
        {
            CHECK( rules->currentRow() == 0 );
            CHECK( tables->currentRow() == -1 );
            CHECK( editors->currentWidget()->objectName() == "ruleEditor" );
        }

        WHEN( "a table is selected" )
        {
            tables->setCurrentRow( 1 );

            THEN( "the table editor is shown, never with the rule's, and the rule is no longer "
                  "selected" )
            {
                CHECK( editors->currentWidget()->objectName() == "tableEditor" );
                CHECK( rules->currentRow() == -1 );
                CHECK( preview->isVisibleTo( &dialog ) );
            }

            AND_WHEN( "a rule is selected again" )
            {
                rules->setCurrentRow( 1 );

                THEN( "the rule editor is shown, and no table is selected" )
                {
                    CHECK( editors->currentWidget()->objectName() == "ruleEditor" );
                    CHECK( tables->currentRow() == -1 );
                    CHECK( preview->isVisibleTo( &dialog ) );
                }
            }
        }
    }
}

// Every field of a rule and of a table is shown once (#1015).
SCENARIO( "Every Naming Rule and Name Table field exists once in the Value Names dialog",
          "[ui][valuenames][valuenamesdialog]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );
    ValueNamesDialog dialog;

    for ( const auto* name :
          { "ruleName", "ruleRegex", "ruleTemplate", "tableName", "previewInput" } ) {
        INFO( name );
        CHECK( dialog.findChildren<QLineEdit*>( QString::fromLatin1( name ) ).size() == 1 );
    }
    CHECK( dialog.findChildren<QTableWidget*>().size() == 2 );
    CHECK( dialog.findChild<QTableWidget*>( QStringLiteral( "rulesTable" ) ) == nullptr );
    for ( auto* list : { dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) ),
                         dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) ) } ) {
        REQUIRE( list != nullptr );
        for ( int row = 0; row < list->count(); ++row ) {
            CHECK_FALSE( list->item( row )->flags().testFlag( Qt::ItemIsEditable ) );
        }
    }
}

// The rows of a Name Table have a Button Bar: Add, Remove, and More with
// Paste rows and the CSV files (#1015).
SCENARIO( "The rows of a Name Table have a Button Bar with a More menu",
          "[ui][valuenames][valuenamesdialog][entrybar]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );
    ValueNamesDialog dialog;
    showUntilExposed( dialog );
    dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) )->setCurrentRow( 0 );
    auto* rows = dialog.findChild<QTableWidget*>( QStringLiteral( "rowsTable" ) );
    REQUIRE( rows != nullptr );
    auto* bar = entrybuttonbar::barUnder( *rows );
    REQUIRE( bar != nullptr );
    auto* more = dialog.findChild<QToolButton*>( QStringLiteral( "rowsMore" ) );
    REQUIRE( more != nullptr );
    CHECK( bar->isAncestorOf( more ) );
    REQUIRE( more->menu() != nullptr );
    QStringList entries;
    for ( const auto* action : more->menu()->actions() ) {
        if ( !action->isSeparator() ) {
            entries.append( action->text() );
        }
    }
    CHECK( entries == QStringList{ "Paste rows", "Import CSV...", "Export CSV..." } );

    // Paste rows and Import CSV... make a new table while none is selected:
    // they are in the More menu under the Name Tables too.
    auto* tablesMore = dialog.findChild<QToolButton*>( QStringLiteral( "tablesMore" ) );
    REQUIRE( tablesMore != nullptr );
    REQUIRE( tablesMore->menu() != nullptr );
    QStringList tableEntries;
    for ( const auto* action : tablesMore->menu()->actions() ) {
        if ( !action->isSeparator() ) {
            tableEntries.append( action->text() );
            CHECK( action->isEnabled() );
        }
    }
    CHECK( tableEntries == QStringList{ "Paste rows", "Import CSV..." } );
    CHECK( entrybuttonbar::barUnder(
               *dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) ) )
               ->isAncestorOf( tablesMore ) );
    const auto before = rows->rowCount();
    toolButtonOf( dialog, QStringLiteral( "Add a row" ) )->click();
    CHECK( rows->rowCount() == before + 1 );
    CHECK( dialog.groups()[ 0 ].tables()[ 0 ].rows.size() == before + 1 );
    rows->selectRow( 0 );
    toolButtonOf( dialog, QStringLiteral( "Remove the selected rows" ) )->click();
    CHECK( dialog.groups()[ 0 ].tables()[ 0 ].rows.size() == before );
}

SCENARIO( "The Value Names dialog names a Name Table in a field of its own",
          "[ui][valuenames][valuenamesdialog]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );

    GIVEN( "the dialog showing the example group" )
    {
        ValueNamesDialog dialog;
        auto* tables = dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) );
        auto* tableName = dialog.findChild<QLineEdit*>( QStringLiteral( "tableName" ) );
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        auto* captureGroups = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
        REQUIRE( tables != nullptr );
        REQUIRE( tableName != nullptr );
        tables->setCurrentRow( 0 );
        REQUIRE( tableName->text() == QStringLiteral( "ECU" ) );
        tables->setCurrentRow( 2 );
        REQUIRE( tableName->text() == QStringLiteral( "Ids" ) );

        WHEN( "the selected table is renamed in its field, letter by letter" )
        {
            tableName->selectAll();
            QTest::keyClicks( tableName, QStringLiteral( "Numbers" ) );

            THEN( "the table, the list and the rule that uses it follow" )
            {
                const auto& group = dialog.groups()[ 0 ];
                REQUIRE( group.tables()[ 2 ].name == QStringLiteral( "Numbers" ) );
                REQUIRE( tables->item( 2 )->text() == QStringLiteral( "Numbers" ) );
                REQUIRE( group.rules()[ 1 ].tableFor( QStringLiteral( "1" ) )
                         == QStringLiteral( "Numbers" ) );
                // The rule BAP ECU keeps its tables ECU and Function.
                REQUIRE( group.rules()[ 0 ].tableFor( QStringLiteral( "1" ) )
                         == QStringLiteral( "ECU" ) );
                rules->setCurrentRow( 1 );
                auto* combo = qobject_cast<QComboBox*>( captureGroups->cellWidget( 0, 1 ) );
                REQUIRE( combo != nullptr );
                REQUIRE( combo->currentText() == QStringLiteral( "Numbers" ) );
            }
        }

        WHEN( "it is given the name of another table, and editing ends" )
        {
            tableName->setText( QStringLiteral( "ECU" ) );
            Q_EMIT tableName->textEdited( tableName->text() );
            const auto whileTyping = tableName->text();
            Q_EMIT tableName->editingFinished();

            THEN( "it gets a name of its own, and the field shows it once editing ends" )
            {
                REQUIRE( whileTyping == QStringLiteral( "ECU" ) );
                REQUIRE( dialog.groups()[ 0 ].tables()[ 2 ].name == QStringLiteral( "ECU (2)" ) );
                REQUIRE( dialog.groups()[ 0 ].tables()[ 0 ].name == QStringLiteral( "ECU" ) );
                REQUIRE( dialog.groups()[ 0 ].rules()[ 1 ].tableFor( QStringLiteral( "1" ) )
                         == QStringLiteral( "ECU (2)" ) );
                REQUIRE( dialog.groups()[ 0 ].rules()[ 0 ].tableFor( QStringLiteral( "1" ) )
                         == QStringLiteral( "ECU" ) );
                REQUIRE( tableName->text() == QStringLiteral( "ECU (2)" ) );
            }
        }

        WHEN( "two Name Tables are added" )
        {
            showUntilExposed( dialog );
            toolButtonOf( dialog, QStringLiteral( "Add Name Table" ) )->click();
            const auto first = tableName->text();
            toolButtonOf( dialog, QStringLiteral( "Add Name Table" ) )->click();

            THEN( "each gets a name of its own, and its name field the focus" )
            {
                const auto& added = dialog.groups()[ 0 ].tables();
                REQUIRE( added.size() == 5 );
                REQUIRE( added[ 3 ].name == QStringLiteral( "Name Table 1" ) );
                REQUIRE( added[ 4 ].name == QStringLiteral( "Name Table 2" ) );
                REQUIRE( first == QStringLiteral( "Name Table 1" ) );
                REQUIRE( tableName->text() == QStringLiteral( "Name Table 2" ) );
                REQUIRE( tableName->selectedText() == QStringLiteral( "Name Table 2" ) );
                REQUIRE( dialog.focusWidget() == tableName );
                REQUIRE( tables->currentRow() == 4 );
            }
        }

        WHEN( "a new group gets a table by Paste, and another is added" )
        {
            toolButtonOf( dialog, QStringLiteral( "New Naming Group" ) )->click();
            dialog.pasteRows( QStringLiteral( "1\tone\n" ) );
            toolButtonOf( dialog, QStringLiteral( "Add Name Table" ) )->click();

            THEN( "they are Name Table 1 and Name Table 2" )
            {
                const auto& added = dialog.groups()[ 1 ].tables();
                REQUIRE( added.size() == 2 );
                REQUIRE( added[ 0 ].name == QStringLiteral( "Name Table 1" ) );
                REQUIRE( added[ 1 ].name == QStringLiteral( "Name Table 2" ) );
            }
        }

        WHEN( "the name field is emptied" )
        {
            tableName->setText( QString{} );
            Q_EMIT tableName->textEdited( tableName->text() );
            Q_EMIT tableName->editingFinished();

            THEN( "the table gets a new table's name" )
            {
                REQUIRE( dialog.groups()[ 0 ].tables()[ 2 ].name
                         == QStringLiteral( "Name Table 1" ) );
                REQUIRE( tableName->text() == QStringLiteral( "Name Table 1" ) );
            }
        }
    }
}

SCENARIO( "A Name Table is created while choosing it for a capture group",
          "[ui][valuenames][valuenamesdialog]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );

    GIVEN( "the dialog showing the example group, the rule BAP ECU selected" )
    {
        ValueNamesDialog dialog;
        QSignalSpy changed( &dialog, &ValueNamesDialog::valueNamesChanged );
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        auto* tables = dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) );
        auto* tableName = dialog.findChild<QLineEdit*>( QStringLiteral( "tableName" ) );
        auto* ruleRegex = dialog.findChild<QLineEdit*>( QStringLiteral( "ruleRegex" ) );
        auto* rows = dialog.findChild<QTableWidget*>( QStringLiteral( "rowsTable" ) );
        const auto typeRegex = [ ruleRegex ]( const QString& text ) {
            ruleRegex->setText( text );
            Q_EMIT ruleRegex->textEdited( text );
        };
        auto* captureGroups = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
        REQUIRE( rules != nullptr );
        REQUIRE( tables != nullptr );
        REQUIRE( tableName != nullptr );
        REQUIRE( rows != nullptr );
        REQUIRE( captureGroups != nullptr );
        REQUIRE( captureGroups->rowCount() == 2 );

        const auto choice = [ captureGroups ]( int row ) {
            auto* combo = qobject_cast<QComboBox*>( captureGroups->cellWidget( row, 1 ) );
            REQUIRE( combo != nullptr );
            return combo;
        };
        const auto chooseNewTable = [ &choice ]( int row ) {
            auto* combo = choice( row );
            combo->setCurrentIndex( combo->findText( QStringLiteral( "New Name Table..." ) ) );
        };

        THEN( "the choice of every capture group lists New Name Table... after the tables" )
        {
            for ( int row = 0; row < captureGroups->rowCount(); ++row ) {
                auto* combo = choice( row );
                QStringList items;
                for ( int index = 0; index < combo->count(); ++index ) {
                    items.append( combo->itemText( index ) );
                }
                REQUIRE( items
                         == QStringList{ QStringLiteral( "(none)" ), QStringLiteral( "ECU" ),
                                         QStringLiteral( "Function" ), QStringLiteral( "Ids" ),
                                         QStringLiteral( "New Name Table..." ) } );
            }
        }

        WHEN( "New Name Table... is chosen for the unnamed capture group 2" )
        {
            showUntilExposed( dialog );
            chooseNewTable( 1 );

            THEN( "a table is created, used by the group and selected for editing" )
            {
                const auto& group = dialog.groups()[ 0 ];
                REQUIRE( group.tables().size() == 4 );
                REQUIRE( group.tables()[ 3 ].name == QStringLiteral( "Name Table 1" ) );
                REQUIRE( group.tables()[ 3 ].rows.isEmpty() );
                REQUIRE( group.rules()[ 0 ].tableFor( QStringLiteral( "2" ) )
                         == QStringLiteral( "Name Table 1" ) );
                REQUIRE( group.rules()[ 0 ].tableFor( QStringLiteral( "1" ) )
                         == QStringLiteral( "ECU" ) );
                REQUIRE( tables->currentRow() == 3 );
                REQUIRE( tableName->text() == QStringLiteral( "Name Table 1" ) );
                REQUIRE( dialog.focusWidget() == tableName );
                REQUIRE( rows->rowCount() == 0 );
                rules->setCurrentRow( 0 );
                REQUIRE( choice( 1 )->currentText() == QStringLiteral( "Name Table 1" ) );
                REQUIRE( choice( 0 )->currentText() == QStringLiteral( "ECU" ) );
            }
        }

        WHEN( "a rule with the named capture group state chooses New Name Table..." )
        {
            rules->setCurrentRow( 1 );
            typeRegex( QStringLiteral( "state=(?<state>\\d+)" ) );
            REQUIRE( captureGroups->rowCount() == 1 );
            chooseNewTable( 0 );

            THEN( "the table is named state and used by the group by its name" )
            {
                const auto& group = dialog.groups()[ 0 ];
                REQUIRE( group.tables().size() == 4 );
                REQUIRE( group.tables()[ 3 ].name == QStringLiteral( "state" ) );
                REQUIRE( group.rules()[ 1 ].groupTables
                         == QList<GroupTable>{
                             { QStringLiteral( "state" ), QStringLiteral( "state" ) } } );
                REQUIRE( tables->currentRow() == 3 );
                rules->setCurrentRow( 1 );
                REQUIRE( choice( 0 )->currentText() == QStringLiteral( "state" ) );
            }
        }

        WHEN( "the name state is taken when the capture group state chooses New Name Table..." )
        {
            tables->setCurrentRow( 2 );
            tableName->setText( QStringLiteral( "state" ) );
            Q_EMIT tableName->textEdited( tableName->text() );
            rules->setCurrentRow( 1 );
            typeRegex( QStringLiteral( "state=(?<state>\\d+)" ) );
            chooseNewTable( 0 );

            THEN( "the new table gets a name of its own" )
            {
                const auto& group = dialog.groups()[ 0 ];
                REQUIRE( group.tables().size() == 4 );
                REQUIRE( group.tables()[ 2 ].name == QStringLiteral( "state" ) );
                REQUIRE( group.tables()[ 3 ].name == QStringLiteral( "state (2)" ) );
                REQUIRE( group.rules()[ 1 ].tableFor( QStringLiteral( "state" ) )
                         == QStringLiteral( "state (2)" ) );
            }
        }

        WHEN( "a table created from the choice is followed by Cancel" )
        {
            chooseNewTable( 1 );
            REQUIRE( dialog.groups()[ 0 ].tables().size() == 4 );
            dialog.findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Cancel )->click();

            THEN( "the collection is unchanged" )
            {
                REQUIRE( changed.count() == 0 );
                REQUIRE( ValueNamesCollection::get().ownGroups()[ 0 ].sameAs( exampleGroup() ) );
            }
        }
    }
}

// The Naming Rules of a group have the same Button Bar as the Group List
// (#1004).
SCENARIO( "The Naming Rules of a group have a Button Bar under them",
          "[ui][valuenames][valuenamesdialog][entrybar]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( twoGroups() );

    ValueNamesDialog dialog;
    showUntilExposed( dialog );
    auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
    REQUIRE( rules != nullptr );
    REQUIRE( rules->count() == 3 );
    const auto button = [ &dialog ]( const char* name ) {
        return dialog.findChild<QToolButton*>( QString::fromLatin1( name ) );
    };
    const QList<QToolButton*> buttons{ button( "addRuleButton" ), button( "removeRuleButton" ),
                                       button( "upRuleButton" ), button( "downRuleButton" ) };

    THEN( "Add | Remove | Move Up and Move Down sit in the bar below the rules" )
    {
        entrybuttonbar::checkEntryButtonBar( *rules, buttons,
                                             { "Add Naming Rule", "Remove Naming Rule",
                                               "Move Naming Rule Up", "Move Naming Rule Down" } );
    }

    THEN( "the buttons are enabled by the selected rule" )
    {
        rules->setCurrentRow( 0 );
        CHECK( buttons[ 0 ]->isEnabled() );
        CHECK( buttons[ 1 ]->isEnabled() );
        CHECK_FALSE( buttons[ 2 ]->isEnabled() );
        CHECK( buttons[ 3 ]->isEnabled() );
        rules->setCurrentRow( 2 );
        CHECK( buttons[ 2 ]->isEnabled() );
        CHECK_FALSE( buttons[ 3 ]->isEnabled() );
        rules->setCurrentRow( -1 );
        CHECK( buttons[ 0 ]->isEnabled() );
        CHECK_FALSE( buttons[ 1 ]->isEnabled() );
        CHECK_FALSE( buttons[ 2 ]->isEnabled() );
        CHECK_FALSE( buttons[ 3 ]->isEnabled() );
    }

    WHEN( "the buttons are clicked" )
    {
        rules->setCurrentRow( 0 );
        buttons[ 3 ]->click();
        buttons[ 1 ]->click();
        buttons[ 0 ]->click();

        THEN( "they move, remove and add rules" )
        {
            const auto groupRules = dialog.groups()[ 0 ].rules();
            REQUIRE( groupRules.size() == 3 );
            CHECK( groupRules[ 0 ].name == QStringLiteral( "Two" ) );
            CHECK( groupRules[ 1 ].name == QStringLiteral( "Three" ) );
        }
    }
}

SCENARIO( "The Value Names dialog edits the selected Naming Rule in fields of its own",
          "[ui][valuenames][valuenamesdialog]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );

    GIVEN( "the dialog showing the example group, the rule BAP ECU selected" )
    {
        ValueNamesDialog dialog;
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        auto* ruleName = dialog.findChild<QLineEdit*>( QStringLiteral( "ruleName" ) );
        auto* ruleRegex = dialog.findChild<QLineEdit*>( QStringLiteral( "ruleRegex" ) );
        auto* ruleTemplate = dialog.findChild<QLineEdit*>( QStringLiteral( "ruleTemplate" ) );
        auto* captureGroups = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
        REQUIRE( rules != nullptr );
        REQUIRE( ruleName != nullptr );
        REQUIRE( ruleRegex != nullptr );
        REQUIRE( ruleTemplate != nullptr );
        const auto ecu = exampleGroup().rules()[ 0 ];
        REQUIRE( ruleName->text() == ecu.name );
        REQUIRE( ruleRegex->text() == ecu.pattern );
        REQUIRE( ruleTemplate->text() == ecu.displayTemplate );

        const auto edit = []( QLineEdit* field, const QString& text ) {
            field->setText( text );
            Q_EMIT field->textEdited( text );
        };

        WHEN( "the rule Id is selected" )
        {
            rules->setCurrentRow( 1 );

            THEN( "its fields show it" )
            {
                REQUIRE( ruleName->text() == QStringLiteral( "Id" ) );
                REQUIRE( ruleRegex->text() == QStringLiteral( "id=(\\d+)" ) );
            }
        }

        WHEN( "its name is typed as another rule's, and its template changed" )
        {
            edit( ruleName, QStringLiteral( "Id" ) );
            edit( ruleTemplate, QStringLiteral( "{name}" ) );
            Q_EMIT ruleName->editingFinished();

            THEN( "the rule and its row in the Entry List change, its name made unique" )
            {
                const auto& changed = dialog.groups()[ 0 ].rules()[ 0 ];
                REQUIRE( changed.name == QStringLiteral( "Id (2)" ) );
                REQUIRE( changed.displayTemplate == QStringLiteral( "{name}" ) );
                REQUIRE( rules->item( 0 )->text() == QStringLiteral( "Id (2)" ) );
                REQUIRE( ruleName->text() == QStringLiteral( "Id (2)" ) );
            }
        }

        WHEN( "its regex is typed through a state with one capture group" )
        {
            edit( ruleRegex, QStringLiteral( "BAP << ECU (0x[0-9A-F]{2})" ) );
            REQUIRE( captureGroups->rowCount() == 1 );
            edit( ruleRegex, QStringLiteral( "BAP << ECU (0x[0-9A-F]{2}) (0x[0-9A-F]{2})" ) );
            Q_EMIT ruleRegex->editingFinished();

            THEN( "the second capture group keeps its Name Table" )
            {
                REQUIRE( dialog.groups()[ 0 ].rules()[ 0 ].groupTables == ecu.groupTables );
                REQUIRE( captureGroups->rowCount() == 2 );
                REQUIRE( rules->item( 0 )->data( EntryListDelegate::PatternRole ).toString()
                         == ruleRegex->text() );
            }

            AND_WHEN( "a capture group goes once editing ended" )
            {
                edit( ruleRegex, QStringLiteral( "BAP << ECU (0x[0-9A-F]{2})" ) );
                Q_EMIT ruleRegex->editingFinished();
                edit( ruleRegex, QStringLiteral( "BAP << ECU (0x[0-9A-F]{2}) (0x[0-9A-F]{2})" ) );

                THEN( "its Name Table went with it" )
                {
                    REQUIRE( dialog.groups()[ 0 ]
                                 .rules()[ 0 ]
                                 .tableFor( QStringLiteral( "2" ) )
                                 .isEmpty() );
                }
            }
        }

        WHEN( "Test... is clicked and the regex applied in the Regex Lab" )
        {
            showUntilExposed( dialog );
            auto* test = dialog.findChild<QPushButton*>( QStringLiteral( "testRuleButton" ) );
            REQUIRE( test != nullptr );
            REQUIRE( test->isEnabled() );
            CHECK( test->geometry().left() > ruleRegex->geometry().right() );
            test->click();
            auto* lab = dialog.findChild<RegexLabWindow*>();
            REQUIRE( lab != nullptr );
            CHECK( lab->pattern().pattern == ecu.pattern );
            CHECK_FALSE( lab->pattern().isPlainText );
            CHECK( lab->engine() == RegexpEngine::QRegularExpression );
            lab->setPattern( RegularExpressionPattern(
                QStringLiteral( "BAP << ECU (0x[0-9A-F]{2})" ), true, false, false, false ) );
            Q_EMIT lab->applied( lab->pattern() );
            lab->close();

            THEN( "the rule, its field and its row take the regex" )
            {
                const auto& changed = dialog.groups()[ 0 ].rules()[ 0 ];
                CHECK( changed.pattern == QStringLiteral( "BAP << ECU (0x[0-9A-F]{2})" ) );
                CHECK( ruleRegex->text() == changed.pattern );
                CHECK( rules->item( 0 )->data( EntryListDelegate::PatternRole ).toString()
                       == changed.pattern );
                CHECK( captureGroups->rowCount() == 1 );
            }
        }
    }
}

namespace {

// Applies a Theme for as long as it lives, and the one before again when it
// goes.
class AppliedTheme {
public:
    explicit AppliedTheme( const QString& name )
        : before_( Theme::active().name() )
    {
        Theme::apply( name );
    }

    ~AppliedTheme()
    {
        Theme::apply( before_ );
    }

    AppliedTheme( const AppliedTheme& ) = delete;
    AppliedTheme& operator=( const AppliedTheme& ) = delete;

private:
    QString before_;
};

// The leftmost and the rightmost column of the pixels of exactly that color,
// -1 and -1 when there is none.
std::pair<int, int> columnsOf( const QImage& image, const QColor& color )
{
    int left = -1;
    int right = -1;
    for ( int y = 0; y < image.height(); ++y ) {
        for ( int x = 0; x < image.width(); ++x ) {
            if ( image.pixelColor( x, y ).rgb() == color.rgb() ) {
                left = left < 0 ? x : std::min( left, x );
                right = std::max( right, x );
            }
        }
    }
    return { left, right };
}

// The leftmost and rightmost columns in which two images of the same size
// differ, or -1 if they do not.
std::pair<int, int> columnsChanged( const QImage& before, const QImage& after )
{
    int left = -1;
    int right = -1;
    for ( int y = 0; y < before.height(); ++y ) {
        for ( int x = 0; x < before.width(); ++x ) {
            if ( before.pixel( x, y ) != after.pixel( x, y ) ) {
                left = left < 0 ? x : std::min( left, x );
                right = std::max( right, x );
            }
        }
    }
    return { left, right };
}

// A group whose rule State has two capture groups, each with a Name Table,
// whose rule Plan uses a table the group does not have, and with a table no
// rule uses.
NamingGroup twoCaptureGroups()
{
    auto group = NamingGroup::createNewGroup( QStringLiteral( "States" ) );
    NamingRule state;
    state.name = QStringLiteral( "State" );
    state.pattern = QStringLiteral( "state=(\\w+) level=(\\d+)" );
    state.groupTables = { GroupTable{ QStringLiteral( "1" ), QStringLiteral( "States" ) },
                          GroupTable{ QStringLiteral( "2" ), QStringLiteral( "Levels" ) } };
    state.displayTemplate = QStringLiteral( "{value} ({name})" );
    NamingRule plan;
    plan.name = QStringLiteral( "Plan" );
    plan.pattern = QStringLiteral( "plan=(\\d+)" );
    plan.groupTables = { GroupTable{ QStringLiteral( "1" ), QStringLiteral( "Missing" ) } };
    group.setRules( { state, plan } );
    group.setTables(
        { NameTable{ QStringLiteral( "States" ),
                     { NameRow{ QStringLiteral( "on" ), QStringLiteral( "ACTIVE" ) } } },
          NameTable{ QStringLiteral( "Levels" ),
                     { NameRow{ QStringLiteral( "2" ), QStringLiteral( "EXPIRING" ) } } },
          NameTable{ QStringLiteral( "Unused" ), {} } } );
    return group;
}

} // namespace

// The Entry Editor of a Naming Rule reads as the three steps a rule takes
// (#1016).
SCENARIO( "The Naming Rule editor shows Find, Look up and Show as as numbered steps",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );

    GIVEN( "the dialog, the rule State selected" )
    {
        ValueNamesDialog dialog;
        showUntilExposed( dialog );

        THEN( "each step has its number, its name for its field, and its hint, in order" )
        {
            const auto step = [ &dialog ]( const char* name ) {
                return dialog.findChild<QLabel*>( QString::fromLatin1( name ) );
            };
            struct Step {
                const char* name;
                QString title;
                QString hint;
                const char* field;
            };
            const QList<Step> steps{
                { "findStep", QStringLiteral( "Find:" ),
                  QStringLiteral( "a regex; each capture group is one value to name" ),
                  "ruleRegex" },
                { "lookUpStep", QStringLiteral( "Look up:" ),
                  QStringLiteral( "each capture group in a Name Table" ), "captureGroups" },
                { "showAsStep", QStringLiteral( "Show as:" ),
                  QStringLiteral( "what the Text View shows in place of the value" ),
                  "ruleTemplate" },
            };
            int above = -1;
            for ( const auto& expected : steps ) {
                INFO( expected.name );
                auto* title = step( expected.name );
                auto* hint = step( ( QByteArray( expected.name ) + "Hint" ).constData() );
                auto* number = step( ( QByteArray( expected.name ) + "Number" ).constData() );
                REQUIRE( title != nullptr );
                REQUIRE( hint != nullptr );
                REQUIRE( number != nullptr );
                CHECK( title->text() == expected.title );
                CHECK( title->buddy()->objectName() == QString::fromLatin1( expected.field ) );
                CHECK( hint->text() == expected.hint );
                CHECK( title->isVisible() );
                CHECK( hint->isVisible() );
                CHECK_FALSE( number->pixmap().isNull() );
                const auto top = title->mapTo( &dialog, QPoint() ).y();
                CHECK( top > above );
                above = top;
            }
        }
    }
}

// Each capture group has a color of its own, the Theme's, in the regex and
// in its Look up row (#1016).
SCENARIO( "The capture groups of a Naming Rule have the same color in the regex and in Look up",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );
    const auto themeName = GENERATE( QString( Theme::LightKey ), QString( Theme::DarkKey ),
                                     QString( Theme::HighContrastKey ) );
    const AppliedTheme applied( themeName );

    GIVEN( "the dialog in " + themeName.toStdString() + ", the rule State selected" )
    {
        ValueNamesDialog dialog;
        showUntilExposed( dialog );
        auto* ruleRegex = dialog.findChild<QLineEdit*>( QStringLiteral( "ruleRegex" ) );
        auto* captureGroups = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
        REQUIRE( ruleRegex != nullptr );
        REQUIRE( captureGroups != nullptr );
        REQUIRE( captureGroups->rowCount() == 2 );
        const auto& theme = Theme::active();
        const auto first = theme.captureGroupColor( 0 );
        const auto second = theme.captureGroupColor( 1 );
        REQUIRE( first != second );

        THEN( "each Look up row shows its group's number and text in the group's color" )
        {
            CHECK( captureGroups->item( 0, 0 )->text() == QStringLiteral( "(\\w+)" ) );
            CHECK( captureGroups->item( 1, 0 )->text() == QStringLiteral( "(\\d+)" ) );
            CHECK( captureGroups->item( 0, 0 )->foreground().color() == first );
            CHECK( captureGroups->item( 1, 0 )->foreground().color() == second );
            CHECK_FALSE( captureGroups->item( 0, 0 )->icon().isNull() );
            CHECK( captureGroups->item( 1, 0 )->toolTip().contains( QStringLiteral( "2" ) ) );
        }

        THEN( "the regex marks each group in the same color, group 1 left of group 2" )
        {
            const auto image = ruleRegex->grab().toImage().convertToFormat( QImage::Format_RGB32 );
            const auto [ firstLeft, firstRight ] = columnsOf( image, first );
            const auto [ secondLeft, secondRight ] = columnsOf( image, second );
            REQUIRE( firstLeft >= 0 );
            REQUIRE( secondLeft >= 0 );
            CHECK( firstRight < secondLeft );
            // Each mark is about as wide as its group's text.
            const QFontMetrics metrics( ruleRegex->font() );
            const auto width = metrics.horizontalAdvance( QStringLiteral( "(\\w+)" ) )
                               * ruleRegex->devicePixelRatio();
            CHECK( std::abs( ( firstRight - firstLeft + 1 ) - width )
                   <= 2 * ruleRegex->devicePixelRatio() );
        }

        WHEN( "the regex is typed with a third capture group" )
        {
            ruleRegex->setText( QStringLiteral( "state=(\\w+) level=(\\d+) plan=(\\d+)" ) );
            Q_EMIT ruleRegex->textEdited( ruleRegex->text() );

            THEN( "the third has a color of its own too" )
            {
                REQUIRE( captureGroups->rowCount() == 3 );
                const auto third = theme.captureGroupColor( 2 );
                CHECK( captureGroups->item( 2, 0 )->foreground().color() == third );
                const auto image
                    = ruleRegex->grab().toImage().convertToFormat( QImage::Format_RGB32 );
                CHECK( columnsOf( image, third ).first > columnsOf( image, second ).second );
            }
        }
    }
}

// A capture group's mark sits exactly under the characters of the group, to
// the pixel, wherever the line edit puts its text (#1056). Where the
// characters are is what the line edit shows when the group is selected: its
// selection covers exactly their columns.
SCENARIO( "The mark of a capture group covers exactly the columns of its characters",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );
    const AppliedTheme light{ QString( Theme::LightKey ) };

    struct Field {
        std::string name;
        bool frame = true;
        Qt::Alignment alignment = Qt::AlignLeft;
        // A regex wider than the field, scrolled to its end.
        bool scrolled = false;
    };
    const auto field = GENERATE( Field{ "framed, left aligned", true, Qt::AlignLeft, false },
                                 Field{ "without frame", false, Qt::AlignLeft, false },
                                 Field{ "right aligned", true, Qt::AlignRight, false },
                                 Field{ "centered", true, Qt::AlignHCenter, false },
                                 Field{ "scrolled to the end", true, Qt::AlignLeft, true },
                                 Field{ "scrolled, without frame", false, Qt::AlignLeft, true } );

    GIVEN( "the dialog, the rule State selected, its regex field " + field.name )
    {
        ValueNamesDialog dialog;
        showUntilExposed( dialog );
        auto* ruleRegex = dialog.findChild<QLineEdit*>( QStringLiteral( "ruleRegex" ) );
        REQUIRE( ruleRegex != nullptr );
        ruleRegex->setFrame( field.frame );
        ruleRegex->setAlignment( field.alignment );
        if ( field.scrolled ) {
            ruleRegex->setText( QStringLiteral( "state=(\\w+) " )
                                + QStringLiteral( "pad=\\S+ " ).repeated( 40 )
                                + QStringLiteral( "level=(\\d+)" ) );
            Q_EMIT ruleRegex->textEdited( ruleRegex->text() );
        }
        const auto pattern = ruleRegex->text();
        const auto group = QStringLiteral( "(\\d+)" );
        const auto start = static_cast<int>( pattern.lastIndexOf( group ) );
        const auto length = static_cast<int>( group.size() );
        REQUIRE( start > 0 );
        if ( field.scrolled ) {
            REQUIRE( QFontMetrics( ruleRegex->font() ).horizontalAdvance( pattern )
                     > ruleRegex->width() );
        }

        WHEN( "the second group is selected" )
        {
            // The cursor where the selection puts it, so that the text
            // scrolls the same way, and not drawn.
            ruleRegex->clearFocus();
            ruleRegex->setCursorPosition( start + length );
            const auto unselected
                = ruleRegex->grab().toImage().convertToFormat( QImage::Format_RGB32 );
            ruleRegex->setSelection( start, length );
            REQUIRE( ruleRegex->selectedText() == group );
            const auto selected
                = ruleRegex->grab().toImage().convertToFormat( QImage::Format_RGB32 );

            THEN( "its mark spans the columns the selection does" )
            {
                const auto characters = columnsChanged( unselected, selected );
                const auto mark = columnsOf( unselected, Theme::active().captureGroupColor( 1 ) );
                REQUIRE( characters.first >= 0 );
                REQUIRE( mark.first >= 0 );
                CHECK( mark.first == characters.first );
                CHECK( mark.second == characters.second );
            }
        }
    }
}

SCENARIO( "The capture group colors follow a Theme switch while the dialog is open",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );
    const AppliedTheme light{ QString( Theme::LightKey ) };

    GIVEN( "the dialog in Light, the rule State selected" )
    {
        ValueNamesDialog dialog;
        auto* captureGroups = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
        REQUIRE( captureGroups != nullptr );
        REQUIRE( captureGroups->item( 0, 0 )->foreground().color()
                 == Theme::active().captureGroupColor( 0 ) );

        WHEN( "the Theme is switched to Dark" )
        {
            const AppliedTheme dark{ QString( Theme::DarkKey ) };

            THEN( "the Look up rows show the Dark colors" )
            {
                CHECK( captureGroups->item( 0, 0 )->foreground().color()
                       == Theme::active().captureGroupColor( 0 ) );
                CHECK( captureGroups->item( 1, 0 )->foreground().color()
                       == Theme::active().captureGroupColor( 1 ) );
            }
        }
    }
}

// Naming Rules and Name Tables point at each other (#1016).
SCENARIO( "Edit table selects the Name Table, and Used by selects the Naming Rule",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );

    GIVEN( "the dialog, the rule State selected" )
    {
        ValueNamesDialog dialog;
        showUntilExposed( dialog );
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        auto* tables = dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) );
        auto* editors = dialog.findChild<QStackedWidget*>( QStringLiteral( "entryEditors" ) );
        auto* captureGroups = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
        REQUIRE( rules != nullptr );
        REQUIRE( tables != nullptr );
        REQUIRE( editors != nullptr );
        REQUIRE( captureGroups != nullptr );
        REQUIRE( rules->currentRow() == 0 );
        const auto editTable = [ captureGroups ]( int row ) {
            return qobject_cast<QPushButton*>( captureGroups->cellWidget( row, 2 ) );
        };
        // The texts of the Used by links, as shown.
        const auto usedBy = [ &dialog ] {
            QStringList texts;
            auto* box = dialog.findChild<QWidget*>( QStringLiteral( "usedBy" ) );
            REQUIRE( box != nullptr );
            for ( auto* link : box->findChildren<QPushButton*>() ) {
                if ( link->isVisibleTo( box ) ) {
                    texts.append( link->text() );
                }
            }
            return texts;
        };
        const auto usedByLink = [ &dialog ]( const QString& text ) -> QPushButton* {
            auto* box = dialog.findChild<QWidget*>( QStringLiteral( "usedBy" ) );
            for ( auto* link : box->findChildren<QPushButton*>() ) {
                if ( link->isVisibleTo( box ) && link->text() == text ) {
                    return link;
                }
            }
            return nullptr;
        };

        WHEN( "Edit table of capture group 2 is clicked" )
        {
            REQUIRE( editTable( 1 ) != nullptr );
            REQUIRE( editTable( 1 )->isEnabled() );
            CHECK( editTable( 1 )->text() == QStringLiteral( "Edit table" ) );
            editTable( 1 )->click();

            THEN( "its table Levels is selected in its Entry List and edited, the rule not" )
            {
                REQUIRE( tables->currentRow() == 1 );
                CHECK( tables->currentItem()->text() == QStringLiteral( "Levels" ) );
                CHECK( rules->currentRow() == -1 );
                CHECK( editors->currentWidget()->objectName() == QStringLiteral( "tableEditor" ) );
            }

            AND_THEN( "its Used by links to the rule and the capture group using it, under a "
                      "caption ending with a colon" )
            {
                CHECK( usedBy() == QStringList{ QStringLiteral( "State, group 2" ) } );
                auto* caption = dialog.findChild<QLabel*>( QStringLiteral( "usedByCaption" ) );
                REQUIRE( caption != nullptr );
                CHECK( caption->text() == QStringLiteral( "Used by:" ) );
            }

            AND_WHEN( "the link is clicked" )
            {
                auto* link = usedByLink( QStringLiteral( "State, group 2" ) );
                REQUIRE( link != nullptr );
                link->click();

                THEN( "the rule State is selected and edited again" )
                {
                    CHECK( rules->currentRow() == 0 );
                    CHECK( tables->currentRow() == -1 );
                    CHECK( editors->currentWidget()->objectName()
                           == QStringLiteral( "ruleEditor" ) );
                }
            }
        }

        WHEN( "a capture group is given no Name Table" )
        {
            auto* combo = qobject_cast<QComboBox*>( captureGroups->cellWidget( 0, 1 ) );
            REQUIRE( combo != nullptr );
            combo->setCurrentIndex( 0 );

            THEN( "its Edit table has nothing to select" )
            {
                CHECK_FALSE( editTable( 0 )->isEnabled() );
                CHECK( editTable( 0 )->text().isEmpty() );
            }
        }

        WHEN( "the rule Plan, whose table the group does not have, is selected" )
        {
            rules->setCurrentRow( 1 );

            THEN( "its Edit table has nothing to select" )
            {
                REQUIRE( captureGroups->rowCount() == 1 );
                CHECK_FALSE( editTable( 0 )->isEnabled() );
            }
        }

        WHEN( "the table no rule uses is selected" )
        {
            tables->setCurrentRow( 2 );

            THEN( "Used by says so, without a link" )
            {
                CHECK( usedBy().isEmpty() );
                auto* caption = dialog.findChild<QLabel*>( QStringLiteral( "usedByCaption" ) );
                REQUIRE( caption != nullptr );
                CHECK( caption->text() == QStringLiteral( "Used by no Naming Rule" ) );
                CHECK( caption->isVisible() );
            }
        }
    }
}

SCENARIO( "The insert buttons put {value} or {name} at the cursor of the template",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );

    GIVEN( "the dialog, the rule State selected, its template \"ab\" with the cursor in it" )
    {
        ValueNamesDialog dialog;
        auto* ruleTemplate = dialog.findChild<QLineEdit*>( QStringLiteral( "ruleTemplate" ) );
        auto* insertValue = dialog.findChild<QPushButton*>( QStringLiteral( "insertValue" ) );
        auto* insertName = dialog.findChild<QPushButton*>( QStringLiteral( "insertName" ) );
        REQUIRE( ruleTemplate != nullptr );
        REQUIRE( insertValue != nullptr );
        REQUIRE( insertName != nullptr );
        CHECK( insertValue->text() == QStringLiteral( "{value}" ) );
        CHECK( insertName->text() == QStringLiteral( "{name}" ) );
        REQUIRE( insertValue->isEnabled() );
        // Clicked, they leave the focus in the template.
        CHECK( insertValue->focusPolicy() == Qt::TabFocus );
        ruleTemplate->setText( QStringLiteral( "ab" ) );
        Q_EMIT ruleTemplate->textEdited( ruleTemplate->text() );
        ruleTemplate->setCursorPosition( 1 );

        WHEN( "{value} is clicked" )
        {
            insertValue->click();

            THEN( "it is put at the cursor, in the field and the rule, the cursor after it" )
            {
                CHECK( ruleTemplate->text() == QStringLiteral( "a{value}b" ) );
                CHECK( ruleTemplate->cursorPosition() == 8 );
                CHECK( dialog.groups()[ 0 ].rules()[ 0 ].displayTemplate
                       == QStringLiteral( "a{value}b" ) );
            }

            AND_WHEN( "the a is selected and {name} clicked" )
            {
                ruleTemplate->setSelection( 0, 1 );
                insertName->click();

                THEN( "{name} takes the place of the selection" )
                {
                    CHECK( ruleTemplate->text() == QStringLiteral( "{name}{value}b" ) );
                    CHECK( dialog.groups()[ 0 ].rules()[ 0 ].displayTemplate
                           == QStringLiteral( "{name}{value}b" ) );
                }
            }
        }
    }
}

SCENARIO( "The live example follows the sample Log Line and the template",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );

    GIVEN( "the dialog, the rule State selected" )
    {
        ValueNamesDialog dialog;
        auto* preview = dialog.findChild<QLineEdit*>( QStringLiteral( "previewInput" ) );
        auto* example = dialog.findChild<QLabel*>( QStringLiteral( "ruleExample" ) );
        REQUIRE( preview != nullptr );
        REQUIRE( example != nullptr );
        CHECK( dialog.shownExample().isEmpty() );
        CHECK_FALSE( example->text().isEmpty() );

        WHEN( "a sample Log Line is pasted" )
        {
            preview->setText( QStringLiteral( "09:41 state=on level=2" ) );

            THEN( "the example shows the first value of the rule and what it becomes" )
            {
                CHECK( dialog.shownExample() == QStringLiteral( "on becomes on (ACTIVE)" ) );
                CHECK( example->text().contains( QStringLiteral( "<u>on (ACTIVE)</u>" ) ) );
            }

            AND_WHEN( "the template is changed" )
            {
                editField( dialog, "ruleTemplate", QStringLiteral( "{name}" ) );

                THEN( "the example follows it" )
                {
                    CHECK( dialog.shownExample() == QStringLiteral( "on becomes ACTIVE" ) );
                }
            }

            AND_WHEN( "the sample changes so that its first value has no name" )
            {
                preview->setText( QStringLiteral( "09:41 state=off level=2" ) );

                THEN( "the example shows the first value that is named" )
                {
                    CHECK( dialog.shownExample() == QStringLiteral( "2 becomes 2 (EXPIRING)" ) );
                }
            }

            AND_WHEN( "the sample gives the rule no value" )
            {
                preview->setText( QStringLiteral( "09:41 nothing" ) );

                THEN( "there is no example, and the editor says why" )
                {
                    CHECK( dialog.shownExample().isEmpty() );
                    CHECK( example->text()
                           == QStringLiteral(
                               "The sample Log Line gives this rule no value to name." ) );
                }
            }
        }
    }
}

SCENARIO( "A Naming Rule with a warning shows a warning sign and the warning as its tooltip",
          "[ui][valuenames][valuenamesdialog][namingruleeditor]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { twoCaptureGroups() } );

    GIVEN( "the dialog, whose rule Plan uses a table the group does not have" )
    {
        ValueNamesDialog dialog;
        showUntilExposed( dialog );
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        REQUIRE( rules != nullptr );
        REQUIRE( rules->count() == 2 );
        const auto warning
            = QStringLiteral( "Rule \"Plan\": this group has no Name Table \"Missing\"" );

        THEN( "only its row has the warning sign, and the warning as its tooltip" )
        {
            CHECK( rules->item( 0 )->icon().isNull() );
            CHECK( rules->item( 0 )->toolTip() == QStringLiteral( "state=(\\w+) level=(\\d+)" ) );
            CHECK_FALSE( rules->item( 1 )->icon().isNull() );
            CHECK( rules->item( 1 )->toolTip() == warning );
        }

        THEN( "the sign is drawn after the rule's name in the Theme's warning color" )
        {
            const auto image
                = rules->viewport()->grab().toImage().convertToFormat( QImage::Format_RGB32 );
            const auto warningColor = Theme::active().color( ColorToken::StatusWarning );
            const auto nearWarning = [ &warningColor ]( const QColor& color ) {
                return std::abs( color.red() - warningColor.red() )
                           + std::abs( color.green() - warningColor.green() )
                           + std::abs( color.blue() - warningColor.blue() )
                       < 60;
            };
            const auto rowHasSign = [ & ]( int row ) {
                const auto rect = rules->visualItemRect( rules->item( row ) );
                const auto ratio = qRound( rules->devicePixelRatio() );
                for ( int y = rect.top() * ratio; y < ( rect.bottom() + 1 ) * ratio; ++y ) {
                    for ( int x = rect.left() * ratio; x < ( rect.right() + 1 ) * ratio; ++x ) {
                        if ( nearWarning( image.pixelColor( x, y ) ) ) {
                            return true;
                        }
                    }
                }
                return false;
            };
            CHECK( rowHasSign( 1 ) );
            CHECK_FALSE( rowHasSign( 0 ) );
        }

        WHEN( "the rule is given no table there" )
        {
            rules->setCurrentRow( 1 );
            auto* captureGroups
                = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
            auto* combo = qobject_cast<QComboBox*>( captureGroups->cellWidget( 0, 1 ) );
            REQUIRE( combo != nullptr );
            combo->setCurrentIndex( 0 );

            THEN( "the sign goes, and its tooltip is its regex again" )
            {
                CHECK( rules->item( 1 )->icon().isNull() );
                CHECK( rules->item( 1 )->toolTip() == QStringLiteral( "plan=(\\d+)" ) );
            }
        }
    }
}

SCENARIO( "The Value Names dialog fits its texts at its default size",
          "[ui][valuenames][valuenamesdialog]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );
    const bool german = GENERATE( false, true );
    GermanLabels germanLabels;
    const InstalledTranslator installed( german ? &germanLabels : nullptr );

    GIVEN( ( german ? "the dialog in German" : "the dialog in English" ) )
    {
        ValueNamesDialog dialog;
        const auto defaultSize = dialog.size();
        showUntilExposed( dialog );
        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        REQUIRE( rules != nullptr );

        THEN( "it keeps its default size, and no label or check box is cut off" )
        {
            INFO( "shown at " << dialog.width() << "x" << dialog.height() << ", minimum "
                              << dialog.minimumSizeHint().width() << "x"
                              << dialog.minimumSizeHint().height() );
            REQUIRE( dialog.size() == defaultSize );
            REQUIRE( cutOffTexts( dialog ) == QStringList{} );
        }
    }
}

SCENARIO( "The Value Names dialog exports and imports a Naming Group",
          "[ui][valuenames][valuenamesdialog][groupexchange]" )
{
    using namespace logsquirl::groupexchange;
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );
    const QTemporaryDir dir;
    REQUIRE( dir.isValid() );

    ValueNamesDialog dialog;
    auto* exportAction = dialog.findChild<QAction*>( QStringLiteral( "exportGroup" ) );
    REQUIRE( exportAction != nullptr );
    REQUIRE( dialog.findChild<QAction*>( QStringLiteral( "importGroups" ) ) != nullptr );
    REQUIRE( exportAction->isEnabled() );

    // Exported, then changed here, then imported again.
    const auto file = dir.filePath( suggestedFileName( "BAP", GroupKind::ValueNames ) );
    REQUIRE( dialog.exportShownGroup( file ) );
    const auto exported = readGroups<NamingGroup>( file );
    REQUIRE( exported.groups.size() == 1 );
    REQUIRE(
        exported.groups.front().sameAs( exampleGroup().withId( exported.groups.front().id() ) ) );

    auto* name = dialog.findChild<QLineEdit*>( QStringLiteral( "groupName" ) );
    QTest::keyClicks( name, QStringLiteral( " mine" ) );
    REQUIRE( dialog.groups().front().name() == QStringLiteral( "BAP mine" ) );

    const auto answer
        = GENERATE( ConflictAnswer::Replace, ConflictAnswer::KeepBoth, ConflictAnswer::Skip );
    int asked = 0;
    dialog.importGroupFiles( { file }, [ &asked, answer ]( const ConflictQuestion& question ) {
        ++asked;
        REQUIRE( question.kind == ConflictKind::SameId );
        return ConflictDecision{ answer, false };
    } );
    REQUIRE( asked == 1 );

    QStringList names;
    for ( const auto& group : dialog.groups() ) {
        names.append( group.name() );
    }
    switch ( answer ) {
    case ConflictAnswer::Replace:
        REQUIRE( names == QStringList{ "BAP" } );
        break;
    case ConflictAnswer::KeepBoth:
        REQUIRE( names == QStringList{ "BAP mine", "BAP" } );
        REQUIRE( dialog.groups()[ 1 ].id() != dialog.groups()[ 0 ].id() );
        break;
    case ConflictAnswer::Skip:
        REQUIRE( names == QStringList{ "BAP mine" } );
        break;
    }

    // OK keeps what was imported.
    dialog.findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Ok )->click();
    REQUIRE( ValueNamesCollection::get().ownGroups().size() == names.size() );
    QCoreApplication::processEvents();
}

SCENARIO( "A Team Naming Group exported and imported again is a group of the user's own",
          "[ui][valuenames][valuenamesdialog][teamfolder]" )
{
    using namespace logsquirl::groupexchange;
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );
    auto team = exampleGroup();
    team.setName( QStringLiteral( "Shared" ) );
    auto& collection = ValueNamesCollection::get();
    collection.setTeamGroups( { team } );
    const QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto file = dir.filePath( QStringLiteral( "Shared_valuenames.conf" ) );

    ValueNamesDialog dialog;
    dialog.showTeamGroups( { team }, false );
    dialog.groupList()->setCurrent( GroupList::Section::Team, 0 );
    REQUIRE( dialog.exportShownGroup( file ) );
    int asked = 0;
    dialog.importGroupFiles( { file }, [ &asked ]( const ConflictQuestion& ) {
        ++asked;
        return ConflictDecision{ ConflictAnswer::Skip, false };
    } );
    dialog.findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Ok )->click();

    THEN( "it has an id of its own, and its checks are its own" )
    {
        REQUIRE( asked == 0 );
        REQUIRE( collection.ownGroups().size() == 2 );
        const auto imported = collection.ownGroups()[ 1 ];
        REQUIRE( imported.name() == QStringLiteral( "Shared" ) );
        REQUIRE( imported.id() != team.id() );

        collection.setUncheckedKeys( { ValueNamesCollection::groupCheckKey( team.id() ) } );
        REQUIRE_FALSE( collection.groups().back().isEnabled() );
        REQUIRE( collection.groups()[ 1 ].id() == imported.id() );
        REQUIRE( collection.groups()[ 1 ].isEnabled() );
    }
    collection.setUncheckedKeys( {} );
    QCoreApplication::processEvents();
}

SCENARIO( "The Value Names dialog shows the Team groups below the user's own",
          "[ui][valuenames][valuenamesdialog][teamfolder]" )
{
    using logsquirl::teamfolder::GroupAction;
    using logsquirl::teamfolder::PublishRequest;
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );
    auto team = exampleGroup();
    team = team.withId( NamingGroup::createNewGroup( QStringLiteral( "x" ) ).id() );
    team.setName( QStringLiteral( "Shared" ) );

    ValueNamesDialog dialog;
    QList<PublishRequest> requests;
    QObject::connect( &dialog, &ValueNamesDialog::publishRequested, &dialog,
                      [ &requests ]( const auto& published ) { requests = published; } );
    auto* groups = dialog.groupList();
    auto* name = dialog.findChild<QLineEdit*>( QStringLiteral( "groupName" ) );
    auto* caseSensitive = dialog.findChild<QCheckBox*>( QStringLiteral( "caseSensitive" ) );
    auto* preview = dialog.findChild<QLineEdit*>( QStringLiteral( "previewInput" ) );
    auto* apply = dialog.findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Apply );
    REQUIRE_FALSE( groups->hasSection( GroupList::Section::Team ) );

    WHEN( "the Team groups are read-only" )
    {
        dialog.showTeamGroups( { team }, false );
        REQUIRE( groups->hasSection( GroupList::Section::Team ) );
        REQUIRE( groups->count( GroupList::Section::Team ) == 1 );
        REQUIRE_FALSE( groups->newTeamAction()->isVisible() );
        REQUIRE_FALSE( dialog.findChild<QAction*>( QStringLiteral( "teamShare" ) )->isVisible() );

        groups->setCurrent( GroupList::Section::Team, 0 );
        // A read-only Team group is not deleted.
        REQUIRE_FALSE( groups->deleteButton()->isEnabled() );

        THEN( "the Team group is shown and tried, but not changed" )
        {
            REQUIRE( groups->currentSection() == GroupList::Section::Team );
            REQUIRE( name->text() == QStringLiteral( "Shared" ) );
            REQUIRE( name->isReadOnly() );
            REQUIRE( dialog.findChild<QLineEdit*>( QStringLiteral( "ruleName" ) )->isReadOnly() );
            REQUIRE( dialog.findChild<QLineEdit*>( QStringLiteral( "ruleRegex" ) )->isReadOnly() );
            REQUIRE_FALSE(
                toolButtonOf( dialog, QStringLiteral( "Add Naming Rule" ) )->isEnabled() );
            REQUIRE_FALSE(
                toolButtonOf( dialog, QStringLiteral( "Add Name Table" ) )->isEnabled() );
            REQUIRE_FALSE( caseSensitive->isEnabled() );
            auto* captureGroups
                = dialog.findChild<QTableWidget*>( QStringLiteral( "captureGroups" ) );
            REQUIRE( captureGroups->rowCount() == 2 );
            for ( int row = 0; row < captureGroups->rowCount(); ++row ) {
                REQUIRE_FALSE( captureGroups->cellWidget( row, 1 )->isEnabled() );
            }
            REQUIRE( dialog.findChild<QAction*>( QStringLiteral( "exportGroup" ) )->isEnabled() );

            preview->setText( QStringLiteral( "BAP << ECU 0x15 0x14" ) );
            REQUIRE( dialog.shownPreview()
                     == QStringLiteral( "BAP << ECU Beispiel(0x15) Sample(0x14)" ) );

            apply->click();
            REQUIRE( requests.isEmpty() );
        }

        AND_WHEN( "it is copied to the user's own groups" )
        {
            dialog.findChild<QAction*>( QStringLiteral( "groupCopy" ) )->trigger();

            THEN( "the copy is one of the user's own, and can be changed" )
            {
                REQUIRE( dialog.groups().size() == 2 );
                REQUIRE( dialog.groups()[ 1 ].name() == QStringLiteral( "Shared" ) );
                REQUIRE( dialog.groups()[ 1 ].id() != team.id() );
                REQUIRE( groups->currentSection() == GroupList::Section::Own );
                REQUIRE( groups->currentRow() == 1 );
                REQUIRE_FALSE( name->isReadOnly() );
                REQUIRE( toolButtonOf( dialog, QStringLiteral( "Add Naming Rule" ) )->isEnabled() );
            }
        }
    }

    WHEN( "the Team groups can be changed" )
    {
        dialog.showTeamGroups( { team }, true, { { team.id(), QStringLiteral( "R1" ) } } );
        REQUIRE( groups->hasSection( GroupList::Section::Team ) );

        AND_WHEN( "one is renamed and Apply is clicked" )
        {
            groups->setCurrent( GroupList::Section::Team, 0 );
            REQUIRE_FALSE( name->isReadOnly() );
            QTest::keyClicks( name, QStringLiteral( " now" ) );
            apply->click();

            THEN( "the rename is published on the revision loaded, and the own groups stay" )
            {
                REQUIRE( requests.size() == 1 );
                REQUIRE( requests[ 0 ].kind == logsquirl::groupexchange::GroupKind::ValueNames );
                REQUIRE( requests[ 0 ].action == GroupAction::Rename );
                REQUIRE( requests[ 0 ].name == QStringLiteral( "Shared now" ) );
                REQUIRE( requests[ 0 ].baseRevision == QString( "R1" ) );
                REQUIRE( ValueNamesCollection::get().ownGroups().size() == 1 );
                REQUIRE( ValueNamesCollection::get().ownGroups()[ 0 ].name()
                         == QStringLiteral( "BAP" ) );
            }
        }

        AND_WHEN( "a group of the user's own is shared and a new Team group added" )
        {
            groups->setCurrent( GroupList::Section::Own, 0 );
            dialog.findChild<QAction*>( QStringLiteral( "teamShare" ) )->trigger();
            REQUIRE( groups->newTeamAction()->isVisible() );
            groups->newTeamAction()->trigger();
            apply->click();

            THEN( "both are published as new Team groups" )
            {
                REQUIRE( groups->count( GroupList::Section::Team ) == 3 );
                REQUIRE( requests.size() == 2 );
                REQUIRE( requests[ 0 ].action == GroupAction::Add );
                const auto* shared
                    = logsquirl::teamfolder::groupOfKind<NamingGroup>( requests[ 0 ].group );
                REQUIRE( shared != nullptr );
                REQUIRE( shared->id() != dialog.groups()[ 0 ].id() );
                REQUIRE( shared->rules() == dialog.groups()[ 0 ].rules() );
                REQUIRE( requests[ 1 ].action == GroupAction::Add );
            }
        }
    }
    QCoreApplication::processEvents();
}

SCENARIO( "The CSV import of a Name Table shows the separator and asks for the columns",
          "[ui][valuenames][valuenamesdialog]" )
{
    GIVEN( "CSV separated by semicolons, with no table selected" )
    {
        NameTableCsvImportDialog dialog( QStringLiteral( "a;b;c\n1;2;3\n" ), true );
        auto* target = dialog.findChild<QComboBox*>();
        REQUIRE( target != nullptr );

        THEN( "the separator shown is the semicolon, the columns are 1 and 2, into a new table" )
        {
            REQUIRE( dialog.separatorShown() == QStringLiteral( "semicolon" ) );
            const auto options = dialog.options();
            REQUIRE( options.keyColumn == 0 );
            REQUIRE( options.nameColumn == 1 );
            REQUIRE_FALSE( options.hasHeader );
            REQUIRE( options.caseSensitive );
            REQUIRE( target->count() == 1 );
            REQUIRE( dialog.target() == CsvImportTarget::NewTable );
        }

        WHEN( "the key and the name are given the same column" )
        {
            auto spins = dialog.findChildren<QSpinBox*>();
            REQUIRE( spins.size() == 2 );
            spins[ 1 ]->setValue( spins[ 0 ]->value() );

            THEN( "OK cannot be clicked" )
            {
                REQUIRE_FALSE( dialog.findChild<QDialogButtonBox*>()
                                   ->button( QDialogButtonBox::Ok )
                                   ->isEnabled() );
            }
        }
    }

    GIVEN( "a table selected" )
    {
        NameTableCsvImportDialog dialog( QStringLiteral( "a,b\n" ), false,
                                         QStringLiteral( "ECU" ) );
        auto* target = dialog.findChild<QComboBox*>();

        THEN( "the rows can also replace those of the table or be appended to them" )
        {
            REQUIRE( target->count() == 3 );
            REQUIRE( dialog.target() == CsvImportTarget::NewTable );
            target->setCurrentIndex( 1 );
            REQUIRE( dialog.target() == CsvImportTarget::ReplaceRows );
            target->setCurrentIndex( 2 );
            REQUIRE( dialog.target() == CsvImportTarget::AppendRows );
        }
    }
}

SCENARIO( "A CSV file is read in the encoding a spreadsheet saves it in",
          "[ui][valuenames][valuenamesdialog]" )
{
    const auto expected = QStringLiteral( "Tür,Öl\n" );

    WHEN( "it is UTF-16LE with a byte order mark" )
    {
        QByteArray bytes( "\xFF\xFE", 2 );
        bytes
            += QByteArray( reinterpret_cast<const char*>( expected.utf16() ), expected.size() * 2 );
        REQUIRE( decodeCsvFile( bytes ) == expected );
    }

    WHEN( "it is UTF-8 with or without a byte order mark" )
    {
        REQUIRE( decodeCsvFile( expected.toUtf8() ) == expected );
        REQUIRE( decodeCsvFile( QByteArray( "\xEF\xBB\xBF" ) + expected.toUtf8() ) == expected );
    }

    WHEN( "it is windows-1252, which is not valid UTF-8" )
    {
#ifdef Q_OS_WIN
        // Windows reads it in the system's ANSI code page, which is
        // windows-1252 only on a western system.
        if ( ::GetACP() != 1252 ) {
            SKIP( "The ANSI code page of this system is " << ::GetACP() << ", not 1252" );
        }
#endif
        // T \xFC r , \xD6 l, and the euro sign 0x80 only windows-1252 has.
        REQUIRE( decodeCsvFile( QByteArray( "T\xFCr,\xD6l \x80\n" ) )
                 == QStringLiteral( "Tür,Öl €\n" ) );
    }
}

struct ValueNamesUiTest {};

template <>
struct AbstractLogView::access_by<ValueNamesUiTest> {
    static std::unique_ptr<QMenu> contextMenu( AbstractLogView& view )
    {
        return view.createContextMenu( QPoint( view.viewport()->width() / 2, 1 ) );
    }
};

namespace {

using ViewAccess = AbstractLogView::access_by<ValueNamesUiTest>;

// A window over the Session showing a Log File with Named Values, in a tab
// that shows Value Names.
struct ValueNamesWindow {
    ValueNamesWindow( const std::shared_ptr<Session>& session, const QString& path,
                      const QString& name )
        : window( std::make_unique<MainWindow>(
              WindowSession{ session, name, 0 },
              std::make_shared<logsquirl::plugins::ApplicationPlugins>() ) )
    {
        showUntilExposed( *window );
        window->loadFileNonInteractive( path );
        CrawlerWidget* crawler = nullptr;
        REQUIRE( waitUiState( [ & ] {
            crawler = window->findChild<CrawlerWidget*>();
            return crawler != nullptr;
        } ) );
        view = &textViewOf( *crawler );
        filteredView = frontFilteredViewOf( *crawler );
        REQUIRE( filteredView != nullptr );
        REQUIRE( waitUiState( [ this ] { return view->showsValueNames(); } ) );
    }

    ~ValueNamesWindow()
    {
        window.reset();
        QTest::qWait( 50 );
    }

    ValueNamesWindow( const ValueNamesWindow& ) = delete;
    ValueNamesWindow& operator=( const ValueNamesWindow& ) = delete;

    // The window's actions with the text.
    QList<QAction*> actions( const QString& text ) const
    {
        QList<QAction*> found;
        for ( auto* candidate : window->findChildren<QAction*>() ) {
            if ( candidate->text() == text ) {
                found.append( candidate );
            }
        }
        return found;
    }

    QAction* action( const QString& text ) const
    {
        const auto found = actions( text );
        if ( found.isEmpty() ) {
            FAIL( "no action " << text.toStdString() );
        }
        return found.front();
    }

    QMenu* toolsMenu() const
    {
        for ( auto* top : window->menuBar()->actions() ) {
            if ( top->menu() != nullptr && top->text() == QStringLiteral( "&Tools" ) ) {
                return top->menu();
            }
        }
        FAIL( "no Tools menu" );
        return nullptr;
    }

    // Tools -> Value Names, as it shows when it opens.
    QMenu* toolsValueNames() const
    {
        auto* menu = submenuOf( *toolsMenu(), QStringLiteral( "Value &Names" ) );
        openMenu( *menu );
        return menu;
    }

    std::unique_ptr<MainWindow> window;
    // The Text View.
    AbstractLogView* view = nullptr;
    AbstractLogView* filteredView = nullptr;
};

QString writeLogFile( const QTemporaryDir& dir, const QString& name )
{
    const auto path = dir.filePath( name );
    QFile file( path );
    REQUIRE( file.open( QIODevice::WriteOnly ) );
    file.write( "BAP << ECU 0x15 0x14 sonstiges\nid=7\n" );
    return path;
}

std::shared_ptr<Session> valueNamesSession()
{
    auto policies = testSettingsPolicies();
    policies.presentation.showValueNames = true;
    return std::make_shared<Session>( policies, std::make_shared<LogFormatCatalog>() );
}

// Removes the selected group in the Value Names dialog about to open, and
// clicks OK.
void removeGroupInDialog()
{
    QTimer::singleShot( 0, [] {
        auto* dialog = qobject_cast<ValueNamesDialog*>( QApplication::activeModalWidget() );
        REQUIRE( dialog != nullptr );
        toolButtonOf( *dialog, QStringLiteral( "Delete Naming Group" ) )->click();
        dialog->findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Ok )->click();
    } );
}

} // namespace

SCENARIO( "Value Names are switched in a submenu of the Tools menu and the context menu, not in "
          "the sidebar",
          "[ui][valuenames][valuenamesdialog][valuenamesmenu]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );

    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto session = valueNamesSession();
    ValueNamesWindow shown( session, writeLogFile( dir, QStringLiteral( "value-names.log" ) ),
                            QStringLiteral( "Main" ) );
    auto* view = shown.view;
    auto* showValueNames = shown.action( QStringLiteral( "Show &Value Names" ) );
    REQUIRE( showValueNames->isChecked() );

    GIVEN( "the window" )
    {
        THEN( "the sidebar has no Value Names tab, and no menu has an entry showing it" )
        {
            auto* tabs = shown.window->findChild<QTabWidget*>();
            REQUIRE( tabs != nullptr );
            for ( int index = 0; index < tabs->count(); ++index ) {
                REQUIRE( tabs->tabText( index ) != QStringLiteral( "Value Names" ) );
            }
            REQUIRE( shown.actions( QStringLiteral( "Value Names Tab" ) ).isEmpty() );
        }

        THEN( "Tools -> Value Names follows Highlighters, with the tab's switch, the group and "
              "Edit Value Names..." )
        {
            const auto entries = entriesOf( *shown.toolsMenu() );
            REQUIRE( entries.indexOf( QStringLiteral( "Value &Names" ) )
                     == entries.indexOf( QStringLiteral( "&Highlighters" ) ) + 1 );
            REQUIRE( layoutOf( *shown.toolsValueNames() )
                     == QStringList{ "[x] Show &Value Names", "--", "[x] BAP", "--",
                                     "Edit Value Names..." } );
        }
    }

    WHEN( "the group is unchecked in Tools -> Value Names" )
    {
        entryOf( *shown.toolsValueNames(), QStringLiteral( "BAP" ) )->trigger();

        THEN( "the view no longer names values" )
        {
            REQUIRE( waitUiState( [ view ] { return !view->showsValueNames(); } ) );
        }
    }

    WHEN( "Show Value Names is chosen in Tools -> Value Names" )
    {
        entryOf( *shown.toolsValueNames(), QStringLiteral( "Show &Value Names" ) )->trigger();

        THEN( "View -> Show Value Names is unchecked too, and the view names nothing" )
        {
            REQUIRE_FALSE( showValueNames->isChecked() );
            REQUIRE_FALSE( view->showsValueNames() );
        }
    }

    WHEN( "the group is removed in the dialog opened by Edit Value Names..." )
    {
        removeGroupInDialog();
        entryOf( *shown.toolsValueNames(), QStringLiteral( "Edit Value Names..." ) )->trigger();

        THEN( "the view no longer names values, and the submenu lists no group" )
        {
            REQUIRE( ValueNamesCollection::get().groups().isEmpty() );
            REQUIRE_FALSE( view->showsValueNames() );
            REQUIRE( layoutOf( *shown.toolsValueNames() )
                     == QStringList{ "[x] Show &Value Names", "--", "Edit Value Names..." } );
        }
    }

    WHEN( "the dialog, opened by Tools -> Value Names..., reads other groups from the settings, "
          "and is cancelled" )
    {
        // What another instance saved: the settings hold another group than
        // this one does.
        auto stored = exampleGroup();
        stored.setName( QStringLiteral( "Stored" ) );
        storeGroups( { stored } );
        ValueNamesCollection::get().setGroups( { exampleGroup() } );
        session->applyChange( Changed::ValueNames );

        QTimer::singleShot( 0, [] {
            auto* dialog = qobject_cast<ValueNamesDialog*>( QApplication::activeModalWidget() );
            REQUIRE( dialog != nullptr );
            dialog->findChild<QDialogButtonBox*>()->button( QDialogButtonBox::Cancel )->click();
        } );
        shown.action( QStringLiteral( "Value Names..." ) )->trigger();

        THEN( "the submenu shows the groups read" )
        {
            REQUIRE(
                layoutOf( *shown.toolsValueNames() ).contains( QStringLiteral( "[x] Stored" ) ) );
        }
    }

    WHEN( "the context menu of the Filtered View is opened" )
    {
        const auto menu = ViewAccess::contextMenu( *shown.filteredView );
        auto* valueNames = submenuOf( *menu, QStringLiteral( "Value Names" ) );
        openMenu( *valueNames );

        THEN( "Value Names follows Highlighters, with the tab's switch, the group and Edit Value "
              "Names..." )
        {
            const auto entries = entriesOf( *menu );
            REQUIRE( entries.indexOf( QStringLiteral( "Value Names" ) )
                     == entries.indexOf( QStringLiteral( "Highlighters" ) ) + 1 );
            REQUIRE( layoutOf( *valueNames )
                     == QStringList{ "[x] Show Value Names", "--", "[x] BAP", "--",
                                     "Edit Value Names..." } );
        }

        AND_WHEN( "Show Value Names is chosen there" )
        {
            entryOf( *valueNames, QStringLiteral( "Show Value Names" ) )->trigger();

            THEN( "View -> Show Value Names is unchecked, and the Text View names nothing" )
            {
                REQUIRE_FALSE( showValueNames->isChecked() );
                REQUIRE_FALSE( view->showsValueNames() );
            }
        }

        AND_WHEN( "the group is unchecked there" )
        {
            entryOf( *valueNames, QStringLiteral( "BAP" ) )->trigger();

            THEN( "the Text View no longer names values" )
            {
                REQUIRE( waitUiState( [ view ] { return !view->showsValueNames(); } ) );
            }
        }
    }

    WHEN( "the context menu of the Text View is opened" )
    {
        const auto menu = ViewAccess::contextMenu( *view );
        auto* valueNames = submenuOf( *menu, QStringLiteral( "Value Names" ) );
        openMenu( *valueNames );

        THEN( "Value Names follows Highlighters, with the tab's switch, the group and Edit Value "
              "Names..." )
        {
            const auto entries = entriesOf( *menu );
            REQUIRE( entries.indexOf( QStringLiteral( "Value Names" ) )
                     == entries.indexOf( QStringLiteral( "Highlighters" ) ) + 1 );
            REQUIRE( layoutOf( *valueNames )
                     == QStringList{ "[x] Show Value Names", "--", "[x] BAP", "--",
                                     "Edit Value Names..." } );
        }

        AND_WHEN( "Show Value Names is chosen there" )
        {
            entryOf( *valueNames, QStringLiteral( "Show Value Names" ) )->trigger();

            THEN( "View -> Show Value Names is unchecked, and the view names nothing" )
            {
                REQUIRE_FALSE( showValueNames->isChecked() );
                REQUIRE_FALSE( view->showsValueNames() );
            }

            AND_WHEN( "the context menu is opened again" )
            {
                const auto again = ViewAccess::contextMenu( *view );
                auto* valueNamesAgain = submenuOf( *again, QStringLiteral( "Value Names" ) );
                openMenu( *valueNamesAgain );

                THEN( "its Show Value Names is unchecked" )
                {
                    REQUIRE( layoutOf( *valueNamesAgain ).front()
                             == QStringLiteral( "[ ] Show Value Names" ) );
                }
            }
        }

        AND_WHEN( "the group is unchecked there" )
        {
            entryOf( *valueNames, QStringLiteral( "BAP" ) )->trigger();

            THEN( "the view no longer names values, and Tools -> Value Names shows it unchecked" )
            {
                REQUIRE( waitUiState( [ view ] { return !view->showsValueNames(); } ) );
                REQUIRE(
                    layoutOf( *shown.toolsValueNames() ).contains( QStringLiteral( "[ ] BAP" ) ) );
            }
        }

        AND_WHEN( "Edit Value Names... is chosen there, and the group removed" )
        {
            removeGroupInDialog();
            entryOf( *valueNames, QStringLiteral( "Edit Value Names..." ) )->trigger();

            THEN( "the view no longer names values" )
            {
                REQUIRE( ValueNamesCollection::get().groups().isEmpty() );
                REQUIRE_FALSE( view->showsValueNames() );
            }
        }
    }
}

SCENARIO( "What the Value Names submenu or dialog of one window changes reaches the other window",
          "[ui][valuenames][valuenamesdialog][valuenamesmenu]" )
{
    const StoredValueNamesGuard guard;
    storeGroups( { exampleGroup() } );

    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto session = valueNamesSession();
    ValueNamesWindow first( session, writeLogFile( dir, QStringLiteral( "first.log" ) ),
                            QStringLiteral( "First" ) );
    ValueNamesWindow second( session, writeLogFile( dir, QStringLiteral( "second.log" ) ),
                             QStringLiteral( "Second" ) );

    WHEN( "the group is unchecked in the first window's submenu" )
    {
        entryOf( *first.toolsValueNames(), QStringLiteral( "BAP" ) )->trigger();

        THEN( "the second window's view names nothing, and its submenu shows the group "
              "unchecked" )
        {
            REQUIRE( waitUiState( [ &second ] { return !second.view->showsValueNames(); } ) );
            REQUIRE(
                layoutOf( *second.toolsValueNames() ).contains( QStringLiteral( "[ ] BAP" ) ) );
        }
    }

    WHEN( "the group is removed in the first window's dialog" )
    {
        removeGroupInDialog();
        entryOf( *first.toolsValueNames(), QStringLiteral( "Edit Value Names..." ) )->trigger();

        THEN( "the second window's submenu lists no group, and its view names nothing" )
        {
            REQUIRE( layoutOf( *second.toolsValueNames() )
                     == QStringList{ "[x] Show &Value Names", "--", "Edit Value Names..." } );
            REQUIRE_FALSE( second.view->showsValueNames() );
        }
    }
}
