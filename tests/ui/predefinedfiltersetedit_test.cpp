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

// The editor of a Predefined Filter group keeps what is changed in its Entry
// Editor (#1014), and edits its Entry List with the Button Bar under it
// (#1004).

#include <catch2/catch_test_macros.hpp>

#include <cstdlib>

#include <QAbstractButton>
#include <QCheckBox>
#include <QFrame>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTest>
#include <QToolButton>

#include "entry_button_bar.h"
#include "entrylistdelegate.h"
#include "grouplist.h"
#include "predefinedfilters.h"
#include "predefinedfiltersdialog.h"
#include "predefinedfiltersetedit.h"
#include "shown_widget.h"

SCENARIO( "Checking a Predefined Filter's Regex box is kept", "[ui][predefinedfilters]" )
{
    auto group = PredefinedFilterSet::createNewSet( QStringLiteral( "Group" ) );
    group.addFilter( { QStringLiteral( "Errors" ), QStringLiteral( "err.r" ), false } );

    PredefinedFilterSetEdit edit;
    edit.setFilterSet( group );
    showUntilExposed( edit );
    QSignalSpy changed( &edit, &PredefinedFilterSetEdit::changed );

    WHEN( "the Regex box of a filter is checked, and nothing else is changed" )
    {
        edit.filtersListWidget->setCurrentRow( 0 );
        edit.regexCheckBox->click();

        THEN( "the group the editor hands back reads the filter as a regular expression" )
        {
            CHECK( edit.filterSet().filters().front().useRegex );
            CHECK( changed.size() == 1 );
        }
    }
}

// The glossary calls a group of Predefined Filters a Filter Group, never a
// filter set; so does the dialog that edits them (#891).
SCENARIO( "The Predefined Filters dialog calls a group a Filter Group", "[ui][predefinedfilters]" )
{
    GIVEN( "the Predefined Filters dialog" )
    {
        PredefinedFiltersDialog dialog;

        THEN( "the editor's name field is labeled as the Filter Group's" )
        {
            REQUIRE( dialog.findChild<PredefinedFilterSetEdit*>() != nullptr );
            const auto* label = dialog.findChild<PredefinedFilterSetEdit*>()->nameLabel;
            CHECK( label->text() == QStringLiteral( "Filter Group name:" ) );
        }

        THEN( "no title, label, button or tooltip of it speaks of a set" )
        {
            static const QRegularExpression set( QStringLiteral( R"(\bsets?\b)" ),
                                                 QRegularExpression::CaseInsensitiveOption );
            QStringList texts{ dialog.windowTitle() };
            for ( const auto* widget : dialog.findChildren<QWidget*>() ) {
                texts << widget->windowTitle() << widget->toolTip();
                if ( const auto* label = qobject_cast<const QLabel*>( widget ) ) {
                    texts << label->text();
                }
                if ( const auto* box = qobject_cast<const QGroupBox*>( widget ) ) {
                    texts << box->title();
                }
                if ( const auto* button = qobject_cast<const QAbstractButton*>( widget ) ) {
                    texts << button->text();
                }
            }
            for ( const auto& text : texts ) {
                INFO( text.toStdString() );
                CHECK_FALSE( set.match( text ).hasMatch() );
            }
        }
    }
}

// The filters of a Filter Group have the same Button Bar as the Group List;
// Test... is a push button beside the pattern in the Entry Editor, not in the
// bar (#1004, #1014).
SCENARIO( "The filters of a Filter Group have a Button Bar under them",
          "[ui][predefinedfilters][entrybar]" )
{
    auto group = PredefinedFilterSet::createNewSet( QStringLiteral( "Group" ) );
    group.addFilter( { QStringLiteral( "One" ), QStringLiteral( "one" ), false } );
    group.addFilter( { QStringLiteral( "Two" ), QStringLiteral( "two" ), false } );
    group.addFilter( { QStringLiteral( "Three" ), QStringLiteral( "three" ), false } );

    PredefinedFilterSetEdit edit;
    edit.setFilterSet( group );
    showUntilExposed( edit );
    auto* table = edit.filtersListWidget;
    const QList<QToolButton*> buttons{ edit.addFilterButton, edit.removeFilterButton,
                                       edit.upFilterButton, edit.downFilterButton };

    THEN( "Add | Remove | Move Up and Move Down sit in the bar below the filters" )
    {
        entrybuttonbar::checkEntryButtonBar(
            *table, buttons,
            { "Add Filter", "Remove Filter", "Move Filter Up", "Move Filter Down" } );
        CHECK( edit.addFilterButton->objectName() == "addFilterButton" );
        CHECK( edit.removeFilterButton->objectName() == "removeFilterButton" );
        CHECK( edit.upFilterButton->objectName() == "upFilterButton" );
        CHECK( edit.downFilterButton->objectName() == "downFilterButton" );
    }

    THEN( "Test... is a standard push button beside the pattern and outside the bar" )
    {
        auto* test = edit.findChild<QPushButton*>( "testFilterButton" );
        REQUIRE( test != nullptr );
        auto* bar = entrybuttonbar::barUnder( *table );
        REQUIRE( bar != nullptr );
        CHECK_FALSE( bar->isAncestorOf( test ) );
        CHECK( edit.filterEditor->isAncestorOf( test ) );
        const auto pattern = edit.filterPatternEdit->geometry();
        CHECK( test->geometry().left() > pattern.right() );
        // In the pattern's row: a style may make the two a pixel apart in
        // height.
        CHECK( std::abs( test->geometry().center().y() - pattern.center().y() ) <= 1 );
        dialogrules::checkStandardPushButton( *test );
    }

    THEN( "the buttons are enabled by the selected filter" )
    {
        CHECK( edit.addFilterButton->isEnabled() );
        table->setCurrentRow( 0 );
        CHECK( edit.removeFilterButton->isEnabled() );
        CHECK_FALSE( edit.upFilterButton->isEnabled() );
        CHECK( edit.downFilterButton->isEnabled() );
        table->setCurrentRow( 2 );
        CHECK( edit.upFilterButton->isEnabled() );
        CHECK_FALSE( edit.downFilterButton->isEnabled() );

        edit.reset();
        for ( const auto* button : buttons ) {
            CHECK_FALSE( button->isEnabled() );
        }
    }

    THEN( "a Team group that cannot be changed enables none of them" )
    {
        edit.setReadOnly( true );
        edit.setFilterSet( group );
        table->setCurrentRow( 1 );
        for ( const auto* button : buttons ) {
            CHECK_FALSE( button->isEnabled() );
        }
    }

    WHEN( "the buttons are clicked" )
    {
        table->setCurrentRow( 0 );
        edit.downFilterButton->click();
        CHECK( edit.filterSet().filters()[ 1 ].name == "One" );
        edit.upFilterButton->click();
        CHECK( edit.filterSet().filters()[ 0 ].name == "One" );
        edit.removeFilterButton->click();
        CHECK( edit.filterSet().filters().size() == 2 );
        edit.addFilterButton->click();

        THEN( "they move, remove and add filters" )
        {
            CHECK( edit.filterSet().filters().size() == 3 );
            CHECK( edit.filterSet().filters()[ 0 ].name == "Two" );
        }
    }
}

namespace {

PredefinedFilterSet twoFilters()
{
    auto group = PredefinedFilterSet::createNewSet( QStringLiteral( "Group" ) );
    group.addFilter( { QStringLiteral( "Errors" ), QStringLiteral( "err.r" ), false } );
    group.addFilter( { QStringLiteral( "Timeouts" ), QStringLiteral( "timed? ?out" ), true } );
    return group;
}

QRect geometryIn( const QWidget& ancestor, const QWidget& widget )
{
    return QRect( widget.mapTo( &ancestor, QPoint( 0, 0 ) ), widget.size() );
}

} // namespace

// The Entry List shows a filter's name and its pattern; the Entry Editor
// edits the selected one (#1014).
SCENARIO( "A filter is shown in the Entry List and edited in the Entry Editor",
          "[ui][predefinedfilters]" )
{
    PredefinedFilterSetEdit edit;
    edit.setFilterSet( twoFilters() );
    showUntilExposed( edit );
    auto* list = edit.filtersListWidget;
    QSignalSpy changed( &edit, &PredefinedFilterSetEdit::changed );

    THEN( "each row shows the filter's name, and its pattern below it in the Log Font" )
    {
        REQUIRE( list->count() == 2 );
        CHECK( list->item( 1 )->text() == "Timeouts" );
        CHECK( list->item( 1 )->data( EntryListDelegate::PatternRole ).toString()
               == "timed? ?out" );
        auto* delegate = qobject_cast<EntryListDelegate*>( list->itemDelegate() );
        REQUIRE( delegate != nullptr );
        const auto row = list->visualItemRect( list->item( 0 ) );
        CHECK( row.height()
               >= list->fontMetrics().height() + QFontMetrics( delegate->patternFont() ).height() );

        AND_THEN( "the pattern's row and field take the Log Font the dialog is given" )
        {
            QFont logFont( QStringLiteral( "Courier" ), 17 );
            edit.setLogFont( logFont );
            CHECK( delegate->patternFont().family() == logFont.family() );
            CHECK( delegate->patternFont().pointSize() == 17 );
            CHECK( edit.filterPatternEdit->font().pointSize() == 17 );
        }
    }

    THEN( "no filter is edited until one is selected" )
    {
        CHECK_FALSE( edit.filterEditor->isEnabled() );
        CHECK( edit.filterNameEdit->text().isEmpty() );
    }

    WHEN( "a filter is selected" )
    {
        list->setCurrentRow( 1 );

        THEN( "the Entry Editor shows its name, its pattern and whether it is a regex" )
        {
            CHECK( edit.filterEditor->isEnabled() );
            CHECK( edit.filterNameEdit->text() == "Timeouts" );
            CHECK( edit.filterPatternEdit->text() == "timed? ?out" );
            CHECK( edit.regexCheckBox->isChecked() );
            CHECK( changed.isEmpty() );
        }

        AND_WHEN( "its name and pattern are edited" )
        {
            edit.filterNameEdit->selectAll();
            QTest::keyClicks( edit.filterNameEdit, "Slow" );
            edit.filterPatternEdit->selectAll();
            QTest::keyClicks( edit.filterPatternEdit, "slow" );

            THEN( "its row and the group the editor hands back change at once" )
            {
                CHECK( list->item( 1 )->text() == "Slow" );
                CHECK( list->item( 1 )->data( EntryListDelegate::PatternRole ).toString()
                       == "slow" );
                const auto filters = edit.filterSet().filters();
                CHECK( filters[ 1 ].name == "Slow" );
                CHECK( filters[ 1 ].pattern == "slow" );
                CHECK( filters[ 1 ].useRegex );
                CHECK( filters[ 0 ].name == "Errors" );
                CHECK_FALSE( changed.isEmpty() );
            }
        }

        AND_WHEN( "another filter is selected" )
        {
            list->setCurrentRow( 0 );

            THEN( "the Entry Editor shows that one, and nothing is changed" )
            {
                CHECK( edit.filterNameEdit->text() == "Errors" );
                CHECK_FALSE( edit.regexCheckBox->isChecked() );
                CHECK( changed.isEmpty() );
                CHECK( edit.filterSet().filters()[ 1 ].useRegex );
            }
        }
    }

    WHEN( "a filter is added" )
    {
        edit.addFilterButton->click();

        THEN( "it is selected, empty, and its name is entered first" )
        {
            CHECK( list->count() == 3 );
            CHECK( list->currentRow() == 2 );
            CHECK( edit.filterEditor->isEnabled() );
            CHECK( edit.filterNameEdit->text().isEmpty() );
            CHECK( edit.filterNameEdit->hasFocus() );
        }
    }
}

// A Team or plugin group that cannot be changed shows its filters read-only,
// as its table did (#1014).
SCENARIO( "A Filter Group that cannot be changed cannot be edited in the Entry Editor",
          "[ui][predefinedfilters]" )
{
    PredefinedFilterSetEdit edit;
    edit.setReadOnly( true );
    edit.setFilterSet( twoFilters() );
    showUntilExposed( edit );
    QSignalSpy changed( &edit, &PredefinedFilterSetEdit::changed );
    edit.filtersListWidget->setCurrentRow( 1 );

    THEN( "the filter is shown, its fields cannot be changed, and Test... still tests it" )
    {
        CHECK( edit.filterNameEdit->text() == "Timeouts" );
        CHECK( edit.filterNameEdit->isReadOnly() );
        CHECK( edit.filterPatternEdit->isReadOnly() );
        CHECK_FALSE( edit.regexCheckBox->isEnabled() );
        CHECK( edit.testFilterButton->isEnabled() );
    }

    WHEN( "keys are typed into its fields" )
    {
        QTest::keyClicks( edit.filterNameEdit, "x" );
        QTest::keyClicks( edit.filterPatternEdit, "x" );

        THEN( "nothing is changed" )
        {
            CHECK( edit.filterSet().filters()[ 1 ].name == "Timeouts" );
            CHECK( changed.isEmpty() );
        }
    }
}

// Group List, Entry List with its Button Bar, and Entry Editor side by side,
// built by the shared builder (#1014).
SCENARIO( "The Predefined Filters dialog shows Group List, filters and the filter's editor "
          "side by side",
          "[ui][predefinedfilters]" )
{
    PredefinedFiltersDialog dialog;
    showUntilExposed( dialog );
    auto* edit = dialog.findChild<PredefinedFilterSetEdit*>();
    REQUIRE( edit != nullptr );
    edit->setFilterSet( twoFilters() );
    edit->filtersListWidget->setCurrentRow( 0 );

    const auto groupListRect = geometryIn( dialog, *dialog.findChild<GroupList*>() );
    const auto nameRect = geometryIn( dialog, *edit->nameEdit );
    const auto listRect = geometryIn( dialog, *edit->filtersListWidget );
    const auto editorRect = geometryIn( dialog, *edit->filterEditor );

    THEN( "the Group List, the filters and the Entry Editor are three columns, left to right" )
    {
        CHECK( groupListRect.right() < listRect.left() );
        CHECK( listRect.right() < editorRect.left() );
        CHECK( nameRect.bottom() < listRect.top() );
        CHECK( nameRect.right() < editorRect.left() );
    }

    THEN( "the Entry Editor is in the framed panel of the shared builder" )
    {
        const auto* panel = edit->findChild<QFrame*>( QStringLiteral( "entryEditorPanel" ) );
        REQUIRE( panel != nullptr );
        CHECK( panel->isAncestorOf( edit->filterEditor ) );
        const auto* title = edit->findChild<QLabel*>( QStringLiteral( "entryListTitle" ) );
        REQUIRE( title != nullptr );
        CHECK( title->text() == "Filters" );
    }

    THEN( "the Entry Editor's labels end with a colon, the pattern's above it" )
    {
        CHECK( edit->filterNameLabel->text() == "Name:" );
        CHECK( edit->filterPatternLabel->text() == "Matching Pattern:" );
        CHECK( geometryIn( dialog, *edit->filterPatternLabel ).bottom()
               < geometryIn( dialog, *edit->filterPatternEdit ).top() );
    }
}

// Enter in a field of the Entry Editor ends the typing, as it ended a cell's
// edit before, and does not press OK (#1014).
SCENARIO( "Enter in the filter's Entry Editor does not close the Predefined Filters dialog",
          "[ui][predefinedfilters]" )
{
    PredefinedFiltersDialog dialog;
    showUntilExposed( dialog );
    auto* edit = dialog.findChild<PredefinedFilterSetEdit*>();
    REQUIRE( edit != nullptr );
    edit->setFilterSet( twoFilters() );
    edit->filtersListWidget->setCurrentRow( 0 );

    for ( auto* field : { edit->filterNameEdit, edit->filterPatternEdit } ) {
        QTest::keyClick( field, Qt::Key_Return );
        QTest::keyClick( field, Qt::Key_Enter );
    }

    CHECK( dialog.isVisible() );
    CHECK( dialog.result() == QDialog::Rejected );
}
