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

// Enter in a field of a group dialog's Entry Editor ends the typing and
// nothing more: it does not press OK, in none of the three group dialogs
// (#1014, #1053).

#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <QDialog>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTest>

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

// The user's Highlighter Sets, stored again as they were when this goes: a
// dialog closed by Enter stores what it shows.
class KeepHighlighterSets {
public:
    KeepHighlighterSets()
        : sets_( HighlighterSetCollection::get().highlighterSets() )
    {
    }
    ~KeepHighlighterSets()
    {
        auto& collection = HighlighterSetCollection::get();
        collection.setHighlighterSets( sets_ );
        collection.save();
    }

    KeepHighlighterSets( const KeepHighlighterSets& ) = delete;
    KeepHighlighterSets& operator=( const KeepHighlighterSets& ) = delete;

private:
    QList<HighlighterSet> sets_;
};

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

SCENARIO( "Enter in a field of a group dialog's Entry Editor does not press OK",
          "[ui][groupDialogColumns][highlighters][predefinedfilters][valuenames]" )
{
    SECTION( "Highlighters: the pattern and the color variance" )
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
    }

    SECTION( "Predefined Filters: the filter's name and pattern" )
    {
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
    }

    SECTION( "Value Names: a rule's fields, a table's name and the sample Log Line" )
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
}
