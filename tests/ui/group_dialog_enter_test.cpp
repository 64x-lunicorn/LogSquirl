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

// Enter in a group's name field or in a field of a group dialog's Entry
// Editor ends the typing and nothing more: it does not press OK, in none of
// the three group dialogs (#1014, #1053, #1060).

#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTabWidget>
#include <QTest>

#include <algorithm>
#include <utility>

#include "grouplist.h"
#include "highlighter.h"
#include "highlighteredit.h"
#include "highlightersdialog.h"
#include "highlighterset.h"
#include "highlightersetedit.h"
#include "predefinedfilters.h"
#include "predefinedfiltersdialog.h"
#include "predefinedfiltersetedit.h"
#include "shown_widget.h"
#include "valuenames_fixture.h"
#include "valuenamesdialog.h"

namespace {

// The user's Highlighter Sets and Quick Highlighters, stored again as they
// were when this goes: a dialog closed by Enter or OK stores what it shows.
class KeepHighlighterSets {
public:
    KeepHighlighterSets()
        : sets_( HighlighterSetCollection::get().highlighterSets() )
        , quick_( HighlighterSetCollection::get().quickHighlighters() )
    {
    }
    ~KeepHighlighterSets()
    {
        auto& collection = HighlighterSetCollection::get();
        collection.setHighlighterSets( sets_ );
        collection.setQuickHighlighters( quick_ );
        collection.save();
    }

    KeepHighlighterSets( const KeepHighlighterSets& ) = delete;
    KeepHighlighterSets& operator=( const KeepHighlighterSets& ) = delete;

private:
    QList<HighlighterSet> sets_;
    QList<QuickHighlighter> quick_;
};

// The name fields of the Quick Highlighters, on the dialog's second tab.
QList<QLineEdit*> quickHighlighterNames( HighlightersDialog& dialog )
{
    dialog.tabWidget->setCurrentIndex( 1 );
    QCoreApplication::processEvents();
    return dialog.tabWidget->widget( 1 )->findChildren<QLineEdit*>();
}

// The Naming Groups, the user's own and the Team's, stored again as they were
// when this goes.
class KeepNamingGroups {
public:
    KeepNamingGroups()
        : own_( ValueNamesCollection::get().ownGroups() )
        , team_( ValueNamesCollection::get().groups().mid( own_.size() ) )
    {
    }
    ~KeepNamingGroups()
    {
        auto& collection = ValueNamesCollection::get();
        collection.setTeamGroups( team_ );
        collection.setGroups( own_ );
        collection.save();
    }

    KeepNamingGroups( const KeepNamingGroups& ) = delete;
    KeepNamingGroups& operator=( const KeepNamingGroups& ) = delete;

private:
    QList<logsquirl::valuenames::NamingGroup> own_;
    QList<logsquirl::valuenames::NamingGroup> team_;
};

// The user's Filter Groups, stored again as they were when this goes.
class KeepFilterGroups {
public:
    KeepFilterGroups()
        : sets_( PredefinedFiltersCollection::get().filterSets() )
    {
    }
    ~KeepFilterGroups()
    {
        auto& collection = PredefinedFiltersCollection::get();
        collection.setFilterSets( sets_ );
        collection.save();
    }

    KeepFilterGroups( const KeepFilterGroups& ) = delete;
    KeepFilterGroups& operator=( const KeepFilterGroups& ) = delete;

private:
    QList<PredefinedFilterSet> sets_;
};

// Presses Return, Enter and the keypad's Enter in field, sent to the field
// itself, and checks after each that dialog is still open and not accepted.
void checkEnterIsNoOk( QDialog& dialog, QWidget& field )
{
    INFO( "Enter in " << field.objectName().toStdString() );
    REQUIRE( field.isEnabled() );
    for ( const auto& [ key, modifiers ] :
          { std::pair{ Qt::Key_Return, Qt::NoModifier }, std::pair{ Qt::Key_Enter, Qt::NoModifier },
            std::pair{ Qt::Key_Enter, Qt::KeypadModifier } } ) {
        QTest::keyClick( &field, key, modifiers );
        QCoreApplication::processEvents();
        CHECK( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Rejected );
    }
}

} // namespace

SCENARIO( "Enter in a group's name field or in a field of its Entry Editor does not press OK",
          "[ui][groupDialogColumns][highlighters][predefinedfilters][valuenames]" )
{
    SECTION( "Highlighters: the pattern, the color variance, the set's name and the Quick "
             "Highlighters' names" )
    {
        const KeepHighlighterSets keep;
        auto mine = HighlighterSet::createNewSet( "Mine" );
        // Highlighting only the match enables the color variance.
        mine.addHighlighter( Highlighter( "ERROR", false, true, Qt::red, Qt::white ) );
        HighlighterSetCollection::get().setHighlighterSets( { mine } );
        HighlighterSetCollection::get().save();

        HighlightersDialog dialog;
        showUntilExposed( dialog );
        dialog.groupList()->setCurrent( GroupList::Section::Own, 0 );
        // The editor selects the first Highlighter once the event loop runs.
        QCoreApplication::processEvents();
        auto* setEdit = dialog.findChild<HighlighterSetEdit*>();
        REQUIRE( setEdit != nullptr );
        auto* form = setEdit->findChild<HighlighterEdit*>();
        REQUIRE( form != nullptr );
        REQUIRE( setEdit->highlighterListWidget->currentRow() == 0 );

        const QSignalSpy patternFinished( form->patternEdit, &QLineEdit::editingFinished );
        QTest::keyClicks( form->patternEdit, "S" );
        checkEnterIsNoOk( dialog, *form->patternEdit );
        // The field still takes Enter as the end of its editing.
        CHECK( patternFinished.count() >= 1 );
        form->variationSpinBox->selectAll();
        QTest::keyClicks( form->variationSpinBox, "42" );
        checkEnterIsNoOk( dialog, *form->variationSpinBox );

        // What was typed before Enter is taken all the same.
        CHECK( setEdit->highlighterListWidget->item( 0 )->text() == "ERRORS" );
        CHECK( form->highlighter().pattern() == "ERRORS" );
        CHECK( form->highlighter().colorVariance() == 42 );

        // The Highlighter Set's name.
        QTest::keyClicks( setEdit->nameEdit, " renamed" );
        checkEnterIsNoOk( dialog, *setEdit->nameEdit );
        CHECK( setEdit->nameEdit->text() == "Mine renamed" );
        CHECK( setEdit->highlighters().name() == "Mine renamed" );

        // Every Quick Highlighter's name.
        const auto quickNames = quickHighlighterNames( dialog );
        REQUIRE_FALSE( quickNames.isEmpty() );
        CHECK( quickNames.size() == HighlighterSetCollection::get().quickHighlighters().size() );
        for ( auto* quickName : quickNames ) {
            const auto typed = quickName->text() + QStringLiteral( " x" );
            QTest::keyClicks( quickName, " x" );
            checkEnterIsNoOk( dialog, *quickName );
            CHECK( quickName->text() == typed );
        }
    }

    SECTION( "Predefined Filters: the Filter Group's name, the filter's name and pattern" )
    {
        const KeepFilterGroups keep;
        auto group = PredefinedFilterSet::createNewSet( QStringLiteral( "Group" ) );
        group.addFilter( { QStringLiteral( "Errors" ), QStringLiteral( "err.r" ), false } );

        PredefinedFiltersDialog dialog;
        showUntilExposed( dialog );
        auto* edit = dialog.findChild<PredefinedFilterSetEdit*>();
        REQUIRE( edit != nullptr );
        edit->setFilterSet( group );
        edit->filtersListWidget->setCurrentRow( 0 );

        checkEnterIsNoOk( dialog, *edit->filterNameEdit );
        checkEnterIsNoOk( dialog, *edit->filterPatternEdit );

        // The Filter Group's name; what was typed before Enter is kept.
        QTest::keyClicks( edit->nameEdit, " renamed" );
        checkEnterIsNoOk( dialog, *edit->nameEdit );
        CHECK( edit->nameEdit->text() == "Group renamed" );
        CHECK( edit->filterSet().name() == "Group renamed" );
    }

    SECTION( "Value Names: the Naming Group's name, a rule's fields, a table's name and the "
             "sample Log Line" )
    {
        // The dialog starts from the groups as they are stored.
        const KeepNamingGroups keep;
        auto& collection = ValueNamesCollection::get();
        collection.setTeamGroups( {} );
        collection.setGroups( { valuenamesfixture::exampleGroup() } );
        collection.save();

        ValueNamesDialog dialog;
        showUntilExposed( dialog );
        const auto field = [ &dialog ]( const char* name ) -> QLineEdit& {
            auto* found = dialog.findChild<QLineEdit*>( QString::fromLatin1( name ) );
            REQUIRE( found != nullptr );
            return *found;
        };
        dialog.groupList()->setCurrent( GroupList::Section::Own, 0 );

        // The Naming Group's name; what was typed before Enter is kept.
        auto& groupName = field( "groupName" );
        QTest::keyClicks( &groupName, " renamed" );
        checkEnterIsNoOk( dialog, groupName );
        CHECK( groupName.text() == "BAP renamed" );

        auto* rules = dialog.findChild<QListWidget*>( QStringLiteral( "rulesList" ) );
        REQUIRE( rules != nullptr );
        rules->setCurrentRow( 0 );
        checkEnterIsNoOk( dialog, field( "ruleName" ) );
        checkEnterIsNoOk( dialog, field( "ruleRegex" ) );
        checkEnterIsNoOk( dialog, field( "ruleTemplate" ) );
        checkEnterIsNoOk( dialog, field( "previewInput" ) );

        auto* tables = dialog.findChild<QListWidget*>( QStringLiteral( "tablesList" ) );
        REQUIRE( tables != nullptr );
        tables->setCurrentRow( 0 );
        checkEnterIsNoOk( dialog, field( "tableName" ) );
    }

    SECTION( "Value Names: Enter makes a Naming Group's name unique and the dialog stays open" )
    {
        const KeepNamingGroups keep;
        auto& collection = ValueNamesCollection::get();
        collection.setTeamGroups( {} );
        collection.setGroups(
            { valuenamesfixture::exampleGroup(),
              logsquirl::valuenames::NamingGroup::createNewGroup( QStringLiteral( "Other" ) ) } );
        collection.save();

        ValueNamesDialog dialog;
        showUntilExposed( dialog );
        dialog.groupList()->setCurrent( GroupList::Section::Own, 1 );
        auto* groupName = dialog.findChild<QLineEdit*>( QStringLiteral( "groupName" ) );
        REQUIRE( groupName != nullptr );
        REQUIRE( groupName->text() == "Other" );

        // The first group's name, typed into the second's.
        groupName->selectAll();
        QTest::keyClicks( groupName, "BAP" );
        checkEnterIsNoOk( dialog, *groupName );
        CHECK( groupName->text() == "BAP (2)" );
        CHECK( dialog.groupList()->name( GroupList::Section::Own, 1 ) == "BAP (2)" );
    }
}

SCENARIO( "After Enter in the Highlighters dialog OK still stores the changes and Cancel or "
          "Escape discard them",
          "[ui][groupDialogColumns][highlighters]" )
{
    const KeepHighlighterSets keep;
    auto mine = HighlighterSet::createNewSet( "Mine" );
    mine.addHighlighter( Highlighter( "ERROR", false, true, Qt::red, Qt::white ) );
    auto& stored = HighlighterSetCollection::get();
    stored.setHighlighterSets( { mine } );
    stored.save();
    const auto quickBefore = stored.quickHighlighters();
    REQUIRE_FALSE( quickBefore.isEmpty() );

    HighlightersDialog dialog;
    showUntilExposed( dialog );
    dialog.groupList()->setCurrent( GroupList::Section::Own, 0 );
    QCoreApplication::processEvents();
    auto* setEdit = dialog.findChild<HighlighterSetEdit*>();
    REQUIRE( setEdit != nullptr );
    auto* form = setEdit->findChild<HighlighterEdit*>();
    REQUIRE( form != nullptr );
    REQUIRE( setEdit->highlighterListWidget->currentRow() == 0 );

    // Each field typed in and ended with Enter.
    QTest::keyClicks( setEdit->nameEdit, " renamed" );
    QTest::keyClick( setEdit->nameEdit, Qt::Key_Return );
    QTest::keyClicks( form->patternEdit, "S" );
    QTest::keyClick( form->patternEdit, Qt::Key_Return );
    const auto quickNames = quickHighlighterNames( dialog );
    REQUIRE_FALSE( quickNames.isEmpty() );
    QTest::keyClicks( quickNames.front(), " x" );
    QTest::keyClick( quickNames.front(), Qt::Key_Return );
    QCoreApplication::processEvents();
    REQUIRE( dialog.isVisible() );

    const auto storedSet = [] {
        const auto sets = HighlighterSetCollection::get().highlighterSets();
        REQUIRE( sets.size() == 1 );
        REQUIRE( sets.front().highlighters().size() == 1 );
        return sets.front();
    };
    const auto storedQuickName = [] {
        const auto quick = HighlighterSetCollection::get().quickHighlighters();
        REQUIRE_FALSE( quick.isEmpty() );
        return quick.front().name;
    };

    SECTION( "OK stores what was typed" )
    {
        dialog.buttonBox->button( QDialogButtonBox::Ok )->click();
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Accepted );
        const auto set = storedSet();
        CHECK( set.name() == "Mine renamed" );
        CHECK( set.highlighters().front().pattern() == "ERRORS" );
        CHECK( storedQuickName() == quickBefore.front().name + QStringLiteral( " x" ) );
    }

    SECTION( "Cancel discards it" )
    {
        dialog.buttonBox->button( QDialogButtonBox::Cancel )->click();
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Rejected );
        const auto set = storedSet();
        CHECK( set.name() == "Mine" );
        CHECK( set.highlighters().front().pattern() == "ERROR" );
        CHECK( storedQuickName() == quickBefore.front().name );
    }

    SECTION( "Escape discards it" )
    {
        QTest::keyClick( quickNames.front(), Qt::Key_Escape );
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Rejected );
        const auto set = storedSet();
        CHECK( set.name() == "Mine" );
        CHECK( set.highlighters().front().pattern() == "ERROR" );
        CHECK( storedQuickName() == quickBefore.front().name );
    }
}

SCENARIO( "After Enter in a Filter Group's name OK still stores the changes and Cancel or "
          "Escape discard them",
          "[ui][groupDialogColumns][predefinedfilters]" )
{
    const KeepFilterGroups keep;
    const auto group = PredefinedFilterSet::createNewSet( QStringLiteral( "Group" ) );
    auto& stored = PredefinedFiltersCollection::get();
    stored.setFilterSets( { group } );
    stored.save();

    PredefinedFiltersDialog dialog;
    showUntilExposed( dialog );
    // The Default group comes first.
    const auto sets = stored.filterSets();
    const auto row = static_cast<int>(
        std::find_if( sets.cbegin(), sets.cend(),
                      [ &group ]( const auto& set ) { return set.id() == group.id(); } )
        - sets.cbegin() );
    REQUIRE( row < sets.size() );
    dialog.groupList()->setCurrent( GroupList::Section::Own, row );
    auto* edit = dialog.findChild<PredefinedFilterSetEdit*>();
    REQUIRE( edit != nullptr );
    REQUIRE( edit->nameEdit->text() == "Group" );

    // The name typed in and ended with Enter.
    QTest::keyClicks( edit->nameEdit, " renamed" );
    QTest::keyClick( edit->nameEdit, Qt::Key_Return );
    QCoreApplication::processEvents();
    REQUIRE( dialog.isVisible() );

    const auto storedName = [ &group ] {
        const auto storedSets = PredefinedFiltersCollection::get().filterSets();
        const auto found
            = std::find_if( storedSets.cbegin(), storedSets.cend(),
                            [ &group ]( const auto& set ) { return set.id() == group.id(); } );
        REQUIRE( found != storedSets.cend() );
        return found->name();
    };

    SECTION( "OK stores what was typed" )
    {
        dialog.buttonBox->button( QDialogButtonBox::Ok )->click();
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Accepted );
        CHECK( storedName() == "Group renamed" );
    }

    SECTION( "Cancel discards it" )
    {
        dialog.buttonBox->button( QDialogButtonBox::Cancel )->click();
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Rejected );
        CHECK( storedName() == "Group" );
    }

    SECTION( "Escape discards it" )
    {
        QTest::keyClick( edit->nameEdit, Qt::Key_Escape );
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Rejected );
        CHECK( storedName() == "Group" );
    }
}

SCENARIO( "After Enter in a Naming Group's name OK still stores the changes and Cancel or "
          "Escape discard them",
          "[ui][groupDialogColumns][valuenames]" )
{
    const KeepNamingGroups keep;
    auto& stored = ValueNamesCollection::get();
    stored.setTeamGroups( {} );
    stored.setGroups( { valuenamesfixture::exampleGroup() } );
    stored.save();

    ValueNamesDialog dialog;
    showUntilExposed( dialog );
    dialog.groupList()->setCurrent( GroupList::Section::Own, 0 );
    auto* groupName = dialog.findChild<QLineEdit*>( QStringLiteral( "groupName" ) );
    REQUIRE( groupName != nullptr );
    REQUIRE( groupName->text() == "BAP" );

    // The name typed in and ended with Enter.
    QTest::keyClicks( groupName, " renamed" );
    QTest::keyClick( groupName, Qt::Key_Return );
    QCoreApplication::processEvents();
    REQUIRE( dialog.isVisible() );

    auto* buttons = dialog.findChild<QDialogButtonBox*>();
    REQUIRE( buttons != nullptr );
    const auto storedName = [] {
        const auto groups = ValueNamesCollection::get().ownGroups();
        REQUIRE( groups.size() == 1 );
        return groups.front().name();
    };

    SECTION( "OK stores what was typed" )
    {
        buttons->button( QDialogButtonBox::Ok )->click();
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Accepted );
        CHECK( storedName() == "BAP renamed" );
    }

    SECTION( "Cancel discards it" )
    {
        buttons->button( QDialogButtonBox::Cancel )->click();
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Rejected );
        CHECK( storedName() == "BAP" );
    }

    SECTION( "Escape discards it" )
    {
        QTest::keyClick( groupName, Qt::Key_Escape );
        QCoreApplication::processEvents();
        CHECK_FALSE( dialog.isVisible() );
        CHECK( dialog.result() == QDialog::Rejected );
        CHECK( storedName() == "BAP" );
    }
}
