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

// The editor of a Predefined Filter group keeps what is changed in its table,
// and edits it with the Button Bar under it (#1004).

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QToolButton>

#include "entry_button_bar.h"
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
        auto* regex = edit.filtersTableWidget->cellWidget( 0, 2 )->findChild<QCheckBox*>();
        REQUIRE( regex != nullptr );
        regex->click();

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
// Test... is a push button below them, beside the bar, not in it (#1004).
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
    auto* table = edit.filtersTableWidget;
    const QList<QToolButton*> buttons{ edit.addFilterButton, edit.removeFilterButton,
                                       edit.upFilterButton, edit.downFilterButton };

    THEN( "Add | Remove | Move Up and Move Down sit in the bar below the filters" )
    {
        entrybuttonbar::checkEntryButtonBar(
            *table, buttons,
            { "New Filter", "Delete Filter", "Move Filter Up", "Move Filter Down" } );
        CHECK( edit.addFilterButton->objectName() == "addFilterButton" );
        CHECK( edit.removeFilterButton->objectName() == "removeFilterButton" );
        CHECK( edit.upFilterButton->objectName() == "upFilterButton" );
        CHECK( edit.downFilterButton->objectName() == "downFilterButton" );
    }

    THEN( "Test... is a standard push button below the bar and outside it" )
    {
        auto* test = edit.findChild<QPushButton*>( "testFilterButton" );
        REQUIRE( test != nullptr );
        auto* bar = entrybuttonbar::barUnder( *table );
        REQUIRE( bar != nullptr );
        CHECK_FALSE( bar->isAncestorOf( test ) );
        CHECK( test->mapTo( &edit, QPoint( 0, 0 ) ).y()
               > bar->mapTo( &edit, QPoint( 0, bar->height() - 1 ) ).y() );
        entrybuttonbar::checkStandardPushButton( *test );
    }

    THEN( "the buttons are enabled by the selected filter" )
    {
        CHECK( edit.addFilterButton->isEnabled() );
        table->setCurrentCell( 0, 0 );
        CHECK( edit.removeFilterButton->isEnabled() );
        CHECK_FALSE( edit.upFilterButton->isEnabled() );
        CHECK( edit.downFilterButton->isEnabled() );
        table->setCurrentCell( 2, 0 );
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
        table->setCurrentCell( 1, 0 );
        for ( const auto* button : buttons ) {
            CHECK_FALSE( button->isEnabled() );
        }
    }

    WHEN( "the buttons are clicked" )
    {
        table->setCurrentCell( 0, 0 );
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
