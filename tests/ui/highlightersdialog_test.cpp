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

// OK in the Highlighters dialog saves the sets while one of them is selected (#872).

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QPushButton>
#include <QRect>
#include <QStringList>
#include <QTest>
#include <QToolButton>

#include <cstdlib>

#include "entry_button_bar.h"
#include "highlighter.h"
#include "highlighteredit.h"
#include "highlightersdialog.h"
#include "highlighterset.h"
#include "highlightersetedit.h"
#include "shown_widget.h"
#include "spacing.h"

namespace {

// The user's Highlighter Sets, stored again as they were when this goes.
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

// Where a widget sits in the dialog's own coordinates.
QRect geometryIn( const QWidget& ancestor, const QWidget& widget )
{
    return { widget.mapTo( &ancestor, QPoint( 0, 0 ) ), widget.size() };
}

} // namespace

// Group List, Entry List and Entry Editor side by side (#1013): the set's name
// above its Highlighters in the middle, the selected Highlighter's form in a
// framed panel on the right, as tall as the middle column (#895).
SCENARIO( "The Highlighters dialog shows Group List, Highlighters and the Highlighter's form "
          "side by side",
          "[ui][highlighters]" )
{
    const KeepHighlighterSets keep;
    auto mine = HighlighterSet::createNewSet( "Mine" );
    mine.addHighlighter( Highlighter( "ERROR", false, true, Qt::red, Qt::white ) );
    mine.addHighlighter( Highlighter( "WARN", false, true, Qt::black, Qt::yellow ) );
    HighlighterSetCollection::get().setHighlighterSets( { mine } );
    HighlighterSetCollection::get().save();

    GIVEN( "the Highlighters dialog at its default size with the user's set selected" )
    {
        HighlightersDialog dialog;
        showUntilExposed( dialog );
        dialog.groupList()->setCurrent( GroupList::Section::Own, 0 );
        // The editor selects the first Highlighter once the event loop runs.
        QCoreApplication::processEvents();

        auto* setEdit = dialog.findChild<HighlighterSetEdit*>();
        REQUIRE( setEdit != nullptr );
        auto* form = setEdit->findChild<HighlighterEdit*>();
        REQUIRE( form != nullptr );
        const QWidget& list = *setEdit->highlighterListWidget;

        const auto groupListRect = geometryIn( dialog, *dialog.groupList() );
        const auto nameRect = geometryIn( dialog, *setEdit->nameEdit );
        const auto listRect = geometryIn( dialog, list );
        const auto formRect = geometryIn( dialog, *form );

        THEN( "the Group List, the Highlighters and the form are three columns, left to right" )
        {
            CHECK( groupListRect.right() < listRect.left() );
            CHECK( listRect.right() < formRect.left() );
            CHECK( listRect.top() < formRect.bottom() );
            CHECK( formRect.top() < listRect.bottom() );
        }

        THEN( "the set's name is above its Highlighters, its label above the field" )
        {
            CHECK( geometryIn( dialog, *setEdit->nameLabel ).bottom() < nameRect.top() );
            CHECK( nameRect.bottom() < listRect.top() );
            CHECK( nameRect.right() < formRect.left() );
        }

        THEN( "the form is the Entry Editor, in a framed panel beside the set's name" )
        {
            const auto* panel = setEdit->findChild<QFrame*>( QStringLiteral( "entryEditorPanel" ) );
            REQUIRE( panel != nullptr );
            CHECK( panel->isAncestorOf( form ) );
            CHECK( geometryIn( dialog, *panel ).top() <= nameRect.top() );
        }

        THEN( "the form's pattern has its label above it and Test... beside it" )
        {
            const auto patternRect = geometryIn( dialog, *form->patternEdit );
            const auto testRect = geometryIn( dialog, *form->testPatternButton );
            CHECK( geometryIn( dialog, *form->label ).bottom() < patternRect.top() );
            CHECK( patternRect.right() < testRect.left() );
            CHECK( testRect.top() < patternRect.bottom() );
        }

        THEN( "the form's options and their values sit in two equal columns" )
        {
            const auto left = geometryIn( dialog, *form->ignoreCaseCheckBox ).left();
            const auto right = geometryIn( dialog, *form->onlyMatchCheckBox ).left();
            CHECK( left < right );
            CHECK( geometryIn( dialog, *form->label_4 ).left() == left );
            CHECK( geometryIn( dialog, *form->variateColorsCheckBox ).left() == left );
            CHECK( geometryIn( dialog, *form->foreColorButton ).left() == left );
            CHECK( geometryIn( dialog, *form->patternTypeComboBox ).left() == right );
            CHECK( geometryIn( dialog, *form->variationSpinBox ).left() == right );
            CHECK( geometryIn( dialog, *form->backColorButton ).left() == right );
            const auto columnWidth = right - left;
            CHECK( std::abs( formRect.right() + 1 - right - columnWidth ) <= Spacing::Small );
        }

        THEN( "list and form are fully visible without scrolling" )
        {
            const auto shown = dialog.rect();
            CHECK( shown.contains( listRect ) );
            CHECK( shown.contains( formRect ) );
            CHECK( form->width() >= form->minimumSizeHint().width() );
            CHECK( form->height() >= form->minimumSizeHint().height() );

            const QList<const QWidget*> fields{
                form->patternEdit,        form->testPatternButton, form->patternTypeComboBox,
                form->ignoreCaseCheckBox, form->onlyMatchCheckBox, form->variateColorsCheckBox,
                form->variationSpinBox,   form->foreColorButton,   form->backColorButton,
            };
            for ( const auto* field : fields ) {
                INFO( field->objectName().toStdString() );
                CHECK( field->isVisible() );
                CHECK( formRect.contains( geometryIn( dialog, *field ) ) );
                CHECK( field->width() >= field->minimumSizeHint().width() );
                CHECK( field->height() >= field->minimumSizeHint().height() );
            }

            // Room for more than the two Highlighters of the set.
            const auto* listWidget = setEdit->highlighterListWidget;
            CHECK( listWidget->viewport()->height() >= 5 * listWidget->sizeHintForRow( 0 ) );
        }

        WHEN( "the selected Highlighter's pattern is typed in the form" )
        {
            REQUIRE( setEdit->highlighterListWidget->currentRow() == 0 );
            form->patternEdit->setFocus();
            QTest::keyClicks( form->patternEdit, "S" );

            THEN( "the list shows the new pattern" )
            {
                CHECK( setEdit->highlighterListWidget->item( 0 )->text() == "ERRORS" );
            }
        }

        WHEN( "the second Highlighter is selected" )
        {
            setEdit->highlighterListWidget->setCurrentRow( 1 );
            QCoreApplication::processEvents();

            THEN( "the Entry Editor shows it" )
            {
                CHECK( form->patternEdit->text() == "WARN" );
                CHECK( form->patternEdit->isEnabled() );
            }
        }

        WHEN( "no Highlighter is selected" )
        {
            setEdit->highlighterListWidget->clearSelection();
            QCoreApplication::processEvents();

            THEN( "the Entry Editor is empty and disabled, as before" )
            {
                CHECK( form->patternEdit->text().isEmpty() );
                CHECK_FALSE( form->patternEdit->isEnabled() );
                CHECK_FALSE( form->testPatternButton->isEnabled() );
                CHECK_FALSE( form->foreColorButton->isEnabled() );
            }
        }
    }
}

// The set list's buttons and the Highlighter list's buttons each say what they
// act on, and a new set is named like the glossary, through tr() (#887).
SCENARIO( "The Highlighters dialog tells a Highlighter Set's buttons from a Highlighter's",
          "[ui][highlighters]" )
{
    const KeepHighlighterSets keep;
    auto mine = HighlighterSet::createNewSet( "Mine" );
    mine.addHighlighter( Highlighter( "ERROR", false, true, Qt::red, Qt::white ) );
    HighlighterSetCollection::get().setHighlighterSets( { mine } );
    HighlighterSetCollection::get().save();

    GIVEN( "the Highlighters dialog with the user's set selected" )
    {
        HighlightersDialog dialog;
        showUntilExposed( dialog );
        dialog.groupList()->setCurrent( GroupList::Section::Own, 0 );
        QCoreApplication::processEvents();

        auto* setEdit = dialog.findChild<HighlighterSetEdit*>();
        REQUIRE( setEdit != nullptr );

        THEN( "no two buttons share a tooltip" )
        {
            QMap<QString, QStringList> buttonsByToolTip;
            for ( const auto* button : dialog.findChildren<QAbstractButton*>() ) {
                if ( !button->toolTip().isEmpty() ) {
                    buttonsByToolTip[ button->toolTip() ].append( button->objectName() );
                }
            }
            REQUIRE_FALSE( buttonsByToolTip.isEmpty() );
            for ( auto it = buttonsByToolTip.cbegin(); it != buttonsByToolTip.cend(); ++it ) {
                INFO( it.key().toStdString() << ": " << it.value().join( ", " ).toStdString() );
                CHECK( it.value().size() == 1 );
            }
        }

        THEN( "the set list's buttons name the Highlighter Set" )
        {
            const auto* groups = dialog.groupList();
            CHECK( groups->findChild<QToolButton*>( "groupNew" )->text() == "New Highlighter Set" );
            CHECK( groups->findChild<QToolButton*>( "groupDelete" )->toolTip()
                   == "Delete Highlighter Set" );
            CHECK( groups->findChild<QToolButton*>( "groupUp" )->toolTip()
                   == "Move Highlighter Set Up" );
            CHECK( groups->findChild<QToolButton*>( "groupDown" )->toolTip()
                   == "Move Highlighter Set Down" );
        }

        THEN( "the Highlighter list's buttons name the Highlighter" )
        {
            CHECK( setEdit->addHighlighterButton->toolTip() == "Add Highlighter" );
            CHECK( setEdit->removeHighlighterButton->toolTip() == "Remove Highlighter" );
            CHECK( setEdit->upHighlighterButton->toolTip() == "Move Highlighter Up" );
            CHECK( setEdit->downHighlighterButton->toolTip() == "Move Highlighter Down" );
        }

        WHEN( "a new Highlighter Set is added" )
        {
            dialog.groupList()->findChild<QToolButton*>( "groupNew" )->click();
            QCoreApplication::processEvents();

            THEN( "it is named New Highlighter Set, through tr()" )
            {
                const auto defaultName = HighlightersDialog::tr( "New Highlighter Set" );
                CHECK( defaultName == "New Highlighter Set" );
                CHECK( setEdit->nameEdit->text() == defaultName );
                CHECK( dialog.groupList()->count( GroupList::Section::Own ) == 2 );
            }
        }
    }
}

SCENARIO( "OK in the Highlighters dialog saves the selected set of the user's own",
          "[ui][highlighters]" )
{
    const KeepHighlighterSets keep;
    auto mine = HighlighterSet::createNewSet( "Mine" );
    mine.addHighlighter( Highlighter( "ERROR", false, true, Qt::red, Qt::white ) );
    // The dialog starts from the sets as they are stored.
    HighlighterSetCollection::get().setHighlighterSets( { mine } );
    HighlighterSetCollection::get().save();

    GIVEN( "the Highlighters dialog with the user's set selected" )
    {
        HighlightersDialog dialog;
        showUntilExposed( dialog );
        dialog.groupList()->setCurrent( GroupList::Section::Own, 0 );
        auto* setEdit = dialog.findChild<HighlighterSetEdit*>();
        REQUIRE( setEdit != nullptr );
        REQUIRE( setEdit->nameEdit->text() == "Mine" );

        WHEN( "OK is pressed" )
        {
            dialog.buttonBox->button( QDialogButtonBox::Ok )->click();
            QCoreApplication::processEvents();

            THEN( "the set is saved and the dialog is closed" )
            {
                CHECK_FALSE( dialog.isVisible() );
                const auto sets = HighlighterSetCollection::get().highlighterSets();
                REQUIRE( sets.size() == 1 );
                CHECK( sets.front().name() == "Mine" );
            }
        }

        WHEN( "its name is typed, a Highlighter is added, and OK is pressed while the name field "
              "has the focus" )
        {
            setEdit->nameEdit->setFocus();
            QTest::keyClicks( setEdit->nameEdit, " renamed" );
            // The editor selects the new Highlighter only once the event loop runs.
            setEdit->addHighlighterButton->click();
            REQUIRE( setEdit->nameEdit->hasFocus() );
            dialog.buttonBox->button( QDialogButtonBox::Ok )->click();
            QCoreApplication::processEvents();

            THEN( "the set is saved as typed and the dialog is closed" )
            {
                CHECK_FALSE( dialog.isVisible() );
                const auto sets = HighlighterSetCollection::get().highlighterSets();
                REQUIRE( sets.size() == 1 );
                CHECK( sets.front().name() == "Mine renamed" );
            }
        }
    }
}

// The Highlighters of a set have the same Button Bar as the Group List;
// Test... stays a standard push button beside the pattern it tests (#1004).
SCENARIO( "The Highlighters of a set have a Button Bar under them", "[ui][highlighters][entrybar]" )
{
    auto set = HighlighterSet::createNewSet( "Mine" );
    set.addHighlighter( Highlighter( "ERROR", false, true, Qt::red, Qt::white ) );
    set.addHighlighter( Highlighter( "WARN", false, true, Qt::black, Qt::yellow ) );
    set.addHighlighter( Highlighter( "INFO", false, true, Qt::black, Qt::green ) );

    HighlighterSetEdit setEdit;
    setEdit.setHighlighters( set );
    showUntilExposed( setEdit );
    // The editor selects the first Highlighter once the event loop runs.
    QCoreApplication::processEvents();
    auto* list = setEdit.highlighterListWidget;
    const QList<QToolButton*> buttons{ setEdit.addHighlighterButton,
                                       setEdit.removeHighlighterButton, setEdit.upHighlighterButton,
                                       setEdit.downHighlighterButton };

    THEN( "Add | Remove | Move Up and Move Down sit in the bar below the Highlighters" )
    {
        entrybuttonbar::checkEntryButtonBar( *list, buttons,
                                             { "Add Highlighter", "Remove Highlighter",
                                               "Move Highlighter Up", "Move Highlighter Down" } );
        CHECK( setEdit.addHighlighterButton->objectName() == "addHighlighterButton" );
        CHECK( setEdit.removeHighlighterButton->objectName() == "removeHighlighterButton" );
        CHECK( setEdit.upHighlighterButton->objectName() == "upHighlighterButton" );
        CHECK( setEdit.downHighlighterButton->objectName() == "downHighlighterButton" );
    }

    THEN( "Test... is a standard push button right of the pattern" )
    {
        auto* form = setEdit.findChild<HighlighterEdit*>();
        REQUIRE( form != nullptr );
        const auto* test = form->testPatternButton;
        const auto* pattern = form->patternEdit;
        CHECK( test->parentWidget() == pattern->parentWidget() );
        CHECK( test->x() > pattern->geometry().right() );
        CHECK( std::abs( test->geometry().center().y() - pattern->geometry().center().y() ) <= 2 );
        dialogrules::checkStandardPushButton( *test );
    }

    THEN( "the buttons are enabled by the selected Highlighter" )
    {
        CHECK( setEdit.addHighlighterButton->isEnabled() );
        list->setCurrentRow( 0 );
        CHECK( setEdit.removeHighlighterButton->isEnabled() );
        CHECK_FALSE( setEdit.upHighlighterButton->isEnabled() );
        CHECK( setEdit.downHighlighterButton->isEnabled() );
        list->setCurrentRow( 2 );
        CHECK( setEdit.upHighlighterButton->isEnabled() );
        CHECK_FALSE( setEdit.downHighlighterButton->isEnabled() );

        setEdit.reset();
        for ( const auto* button : buttons ) {
            CHECK_FALSE( button->isEnabled() );
        }
    }

    WHEN( "the buttons are clicked" )
    {
        list->setCurrentRow( 0 );
        setEdit.downHighlighterButton->click();
        QTest::qWait( 20 );
        CHECK( setEdit.highlighters().highlighters()[ 1 ].pattern() == "ERROR" );
        setEdit.removeHighlighterButton->click();
        QTest::qWait( 20 );
        setEdit.addHighlighterButton->click();
        QTest::qWait( 20 );

        THEN( "they move, remove and add Highlighters" )
        {
            const auto highlighters = setEdit.highlighters().highlighters();
            REQUIRE( highlighters.size() == 3 );
            CHECK( highlighters[ 0 ].pattern() == "WARN" );
            CHECK( highlighters[ 1 ].pattern() == "INFO" );
            CHECK( highlighters[ 2 ].pattern() == "New Highlighter" );
        }
    }
}
