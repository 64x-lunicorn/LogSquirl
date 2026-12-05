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

// The dialog of Merge...: which Log Files take part, in which order, and whether
// duplicate lines are dropped (#571).

#include "mergedialog.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QRadioButton>
#include <QTest>
#include <QToolButton>

#include <catch2/catch_test_macros.hpp>

namespace {

struct DialogParts {
    explicit DialogParts( const MergeDialog& dialog )
        : list( dialog.findChild<QListWidget*>() )
        , dropDuplicates( dialog.findChild<QCheckBox*>( QStringLiteral( "dropDuplicates" ) ) )
        , merge( dialog.findChild<QPushButton*>( QStringLiteral( "mergeButton" ) ) )
        , moveUp( dialog.findChild<QToolButton*>( QStringLiteral( "moveUpButton" ) ) )
        , moveDown( dialog.findChild<QToolButton*>( QStringLiteral( "moveDownButton" ) ) )
        , totals( dialog.findChild<QLabel*>( QStringLiteral( "mergeTotals" ) ) )
    {
        REQUIRE( list != nullptr );
        REQUIRE( dropDuplicates != nullptr );
        REQUIRE( merge != nullptr );
        REQUIRE( moveUp != nullptr );
        REQUIRE( moveDown != nullptr );
        REQUIRE( totals != nullptr );
    }

    QStringList names() const
    {
        QStringList shown;
        for ( int row = 0; row < list->count(); ++row ) {
            shown.append( list->item( row )->text() );
        }
        return shown;
    }

    QList<int> positions() const
    {
        QList<int> shown;
        for ( int row = 0; row < list->count(); ++row ) {
            shown.append( list->item( row )->data( MergeDialog::PositionRole ).toInt() );
        }
        return shown;
    }

    void uncheck( int row ) const
    {
        list->item( row )->setCheckState( Qt::Unchecked );
    }

    QListWidget* list;
    QCheckBox* dropDuplicates;
    QPushButton* merge;
    QToolButton* moveUp;
    QToolButton* moveDown;
    QLabel* totals;
};

std::vector<MergeCandidate> threeCandidates()
{
    return {
        { QStringLiteral( "/logs/a.log" ), QStringLiteral( "a.log" ),
          QStringLiteral( "/logs/a.log" ) },
        { QStringLiteral( "/tmp/stdin_1" ), QStringLiteral( "Standard input" ),
          QStringLiteral( "Standard input, read while logsquirl runs" ) },
        { QStringLiteral( "/logs/c.log" ), QStringLiteral( "Renamed c" ),
          QStringLiteral( "/logs/c.log" ) },
    };
}

// Three open Log Files with what their rows show: a folder or kind of source,
// a line count and a size.
std::vector<MergeCandidate> describedCandidates()
{
    auto candidates = threeCandidates();
    candidates[ 0 ].location = QStringLiteral( "/logs" );
    candidates[ 0 ].lineCount = 1000;
    candidates[ 0 ].size = 2048;
    candidates[ 1 ].location = QStringLiteral( "Standard Input" );
    candidates[ 1 ].lineCount = 20;
    candidates[ 1 ].size = 1024;
    candidates[ 2 ].location = QStringLiteral( "/logs" );
    candidates[ 2 ].lineCount = 3;
    candidates[ 2 ].size = 1024;
    return candidates;
}

// What a drop of two files onto a window with these three open offers: the
// open ones first, as the window lists its tabs, the dropped ones after them.
std::vector<MergeCandidate> dropCandidates()
{
    auto candidates = describedCandidates();
    for ( const auto* name : { "new-b.log", "new-a.log" } ) {
        MergeCandidate dropped( QStringLiteral( "/drop/" ) + QString::fromLatin1( name ),
                                QString::fromLatin1( name ),
                                QStringLiteral( "/drop/" ) + QString::fromLatin1( name ) );
        dropped.location = QStringLiteral( "/drop" );
        dropped.size = 4096;
        dropped.dropped = true;
        candidates.push_back( dropped );
    }
    return candidates;
}

QString mergeText( int count )
{
    return QApplication::translate( "MergeDialog", "Merge %n Log Files", nullptr, count );
}

QString openText( int count )
{
    return QApplication::translate( "MergeDialog", "Open %n Tabs", nullptr, count );
}

} // namespace

SCENARIO( "The Merge dialog picks and orders the Log Files to merge", "[ui][merge]" )
{
    GIVEN( "the dialog opened for three Log Files, one of them transient" )
    {
        MergeDialog dialog( threeCandidates() );
        const DialogParts parts( dialog );

        THEN( "it lists them in tab order, by tab name and with their tooltips, all checked" )
        {
            REQUIRE( parts.names() == QStringList{ "a.log", "Standard input", "Renamed c" } );
            REQUIRE( parts.list->item( 1 )->toolTip()
                     == "Standard input, read while logsquirl runs" );
            REQUIRE( parts.list->item( 2 )->toolTip() == "/logs/c.log" );
            for ( int row = 0; row < parts.list->count(); ++row ) {
                REQUIRE( parts.list->item( row )->checkState() == Qt::Checked );
            }
            REQUIRE( dialog.checkedPaths()
                     == QStringList{ "/logs/a.log", "/tmp/stdin_1", "/logs/c.log" } );
        }

        THEN( "duplicate lines are kept, and Merge is the enabled default button" )
        {
            REQUIRE_FALSE( parts.dropDuplicates->isChecked() );
            REQUIRE_FALSE( parts.dropDuplicates->toolTip().isEmpty() );
            REQUIRE_FALSE( dialog.dropsDuplicates() );
            REQUIRE( parts.merge->isEnabled() );
            REQUIRE( parts.merge->isDefault() );
        }

        THEN( "the rows can be dragged within the list" )
        {
            REQUIRE( parts.list->dragDropMode() == QAbstractItemView::InternalMove );
            REQUIRE( parts.list->dragEnabled() );
        }

        WHEN( "one file is unchecked" )
        {
            parts.uncheck( 1 );

            THEN( "it is left out, and Merge stays enabled for the other two" )
            {
                REQUIRE( dialog.checkedPaths() == QStringList{ "/logs/a.log", "/logs/c.log" } );
                REQUIRE( parts.merge->isEnabled() );
            }

            AND_WHEN( "a second one is unchecked" )
            {
                parts.uncheck( 0 );

                THEN( "Merge is disabled: one file is no merge" )
                {
                    REQUIRE_FALSE( parts.merge->isEnabled() );

                    AND_WHEN( "one of them is checked again" )
                    {
                        parts.list->item( 1 )->setCheckState( Qt::Checked );

                        THEN( "Merge is enabled again" )
                        {
                            REQUIRE( parts.merge->isEnabled() );
                        }
                    }
                }
            }
        }

        WHEN( "the last file is moved up twice with the button" )
        {
            parts.list->setCurrentRow( 2 );
            parts.moveUp->click();
            parts.moveUp->click();

            THEN( "it comes first, stays selected, and can go no higher" )
            {
                REQUIRE( parts.names() == QStringList{ "Renamed c", "a.log", "Standard input" } );
                REQUIRE( dialog.checkedPaths()
                         == QStringList{ "/logs/c.log", "/logs/a.log", "/tmp/stdin_1" } );
                REQUIRE( parts.list->currentRow() == 0 );
                REQUIRE_FALSE( parts.moveUp->isEnabled() );
                REQUIRE( parts.moveDown->isEnabled() );
            }
        }

        WHEN( "the first file is moved down with the button" )
        {
            parts.list->setCurrentRow( 0 );
            parts.moveDown->click();

            THEN( "it comes second, and keeps its check state" )
            {
                REQUIRE( parts.names() == QStringList{ "Standard input", "a.log", "Renamed c" } );
                REQUIRE( parts.list->item( 1 )->checkState() == Qt::Checked );
                REQUIRE( parts.list->currentRow() == 1 );
            }
        }

        WHEN( "an unchecked file is moved down with the button" )
        {
            parts.uncheck( 0 );
            parts.list->setCurrentRow( 0 );
            parts.moveDown->click();

            THEN( "it stays unchecked and left out" )
            {
                REQUIRE( parts.list->item( 1 )->checkState() == Qt::Unchecked );
                REQUIRE( dialog.checkedPaths() == QStringList{ "/tmp/stdin_1", "/logs/c.log" } );
            }
        }

        WHEN( "a row is moved the way a drag within the list moves it" )
        {
            // A drag within the list ends in a move of the model's rows.
            REQUIRE( parts.list->model()->moveRow( {}, 0, {}, 3 ) );

            THEN( "the order to merge in follows the list" )
            {
                REQUIRE( parts.names() == QStringList{ "Standard input", "Renamed c", "a.log" } );
                REQUIRE( dialog.checkedPaths()
                         == QStringList{ "/tmp/stdin_1", "/logs/c.log", "/logs/a.log" } );
            }
        }

        WHEN( "Drop duplicate lines is checked" )
        {
            parts.dropDuplicates->setChecked( true );

            THEN( "the dialog asks for dedup" )
            {
                REQUIRE( dialog.dropsDuplicates() );
            }
        }

        WHEN( "no row is selected" )
        {
            parts.list->setCurrentRow( -1 );

            THEN( "neither move button is enabled" )
            {
                REQUIRE_FALSE( parts.moveUp->isEnabled() );
                REQUIRE_FALSE( parts.moveDown->isEnabled() );
            }
        }
    }
}

namespace {

QString linesText( qint64 count )
{
    return QApplication::translate( "MergeDialog", "%1 line(s)", nullptr,
                                    static_cast<int>( count ) )
        .arg( QLocale().toString( count ) );
}

QString sizeText( qint64 bytes )
{
    return QLocale().formattedDataSize( bytes, 1, QLocale::DataSizeTraditionalFormat );
}

} // namespace

SCENARIO( "The Merge dialog shows each Log File clearly and names the count it merges",
          "[ui][merge][mergedialog]" )
{
    GIVEN( "the dialog opened from the menu for three Log Files with their folders, line "
           "counts and sizes" )
    {
        MergeDialog dialog( describedCandidates() );
        const DialogParts parts( dialog );
        REQUIRE( dialog.mode() == MergeDialog::Mode::FromMenu );

        THEN( "it offers no choice to open separately and no extra checkbox" )
        {
            REQUIRE( dialog.findChild<QRadioButton*>() == nullptr );
            REQUIRE( dialog.findChild<QCheckBox*>( QStringLiteral( "alsoOpenSeparately" ) )
                     == nullptr );
            REQUIRE( dialog.choice() == MergeDialog::Choice::Merge );
            REQUIRE_FALSE( dialog.alsoOpensSeparately() );
        }

        THEN( "each row holds its name, folder or kind of source, line count, size and its "
              "position, the tooltip the full name and path" )
        {
            const auto* row = parts.list->item( 1 );
            REQUIRE( row->text() == "Standard input" );
            REQUIRE( row->data( MergeDialog::LocationRole ).toString() == "Standard Input" );
            REQUIRE( row->data( MergeDialog::LineCountRole ).toLongLong() == 20 );
            REQUIRE( row->data( MergeDialog::SizeRole ).toLongLong() == 1024 );
            REQUIRE( row->toolTip() == "Standard input, read while logsquirl runs" );
            REQUIRE( parts.positions() == QList<int>{ 1, 2, 3 } );
        }

        THEN( "the Merge button names the count, and the footer the totals of the checked files" )
        {
            REQUIRE( parts.merge->text() == mergeText( 3 ) );
            REQUIRE( parts.totals->text() == linesText( 1023 ) + ", " + sizeText( 4096 ) );
        }

        THEN( "a row with a long name is drawn without trouble" )
        {
            parts.list->item( 0 )->setText( QString( 300, QLatin1Char( 'n' ) ) );
            dialog.resize( 420, 360 );
            QImage image( dialog.size(), QImage::Format_ARGB32 );
            dialog.render( &image );
            REQUIRE_FALSE( image.isNull() );
        }

        WHEN( "the second file is unchecked" )
        {
            parts.uncheck( 1 );

            THEN( "it has no position, the others count on, and button and footer follow" )
            {
                REQUIRE( parts.positions() == QList<int>{ 1, 0, 2 } );
                REQUIRE( parts.merge->text() == mergeText( 2 ) );
                REQUIRE( parts.totals->text() == linesText( 1003 ) + ", " + sizeText( 3072 ) );
            }
        }

        WHEN( "Alt+Up is pressed on the last row" )
        {
            parts.list->setCurrentRow( 2 );
            QTest::keyClick( parts.list, Qt::Key_Up, Qt::AltModifier );

            THEN( "the row moves up and stays current, and the positions follow the order" )
            {
                REQUIRE( parts.names() == QStringList{ "a.log", "Renamed c", "Standard input" } );
                REQUIRE( parts.list->currentRow() == 1 );
                REQUIRE( dialog.checkedPaths()
                         == QStringList{ "/logs/a.log", "/logs/c.log", "/tmp/stdin_1" } );
            }
        }

        WHEN( "Alt+Down is pressed on the first row" )
        {
            parts.list->setCurrentRow( 0 );
            QTest::keyClick( parts.list, Qt::Key_Down, Qt::AltModifier );

            THEN( "the row moves down and stays current" )
            {
                REQUIRE( parts.names() == QStringList{ "Standard input", "a.log", "Renamed c" } );
                REQUIRE( parts.list->currentRow() == 1 );
            }
        }
    }
}

SCENARIO( "The Merge dialog opened for a drop offers to merge the dropped files or open them "
          "separately",
          "[ui][merge][mergedialog]" )
{
    GIVEN( "the dialog opened for a drop of two files while three Log Files are open" )
    {
        MergeDialog dialog( dropCandidates(), MergeDialog::Mode::FromDrop );
        const DialogParts parts( dialog );
        auto* mergeChoice = dialog.findChild<QRadioButton*>( QStringLiteral( "mergeChoice" ) );
        auto* openSeparately
            = dialog.findChild<QRadioButton*>( QStringLiteral( "openSeparatelyChoice" ) );
        auto* alsoOpen = dialog.findChild<QCheckBox*>( QStringLiteral( "alsoOpenSeparately" ) );
        REQUIRE( mergeChoice != nullptr );
        REQUIRE( openSeparately != nullptr );
        REQUIRE( alsoOpen != nullptr );
        REQUIRE( dialog.mode() == MergeDialog::Mode::FromDrop );

        THEN( "Merge is preselected, and the dropped files come first in the order of the drop, "
              "checked and marked New, the open ones after them unchecked" )
        {
            REQUIRE( mergeChoice->isChecked() );
            REQUIRE( dialog.choice() == MergeDialog::Choice::Merge );
            REQUIRE( parts.names()
                     == QStringList{ "new-b.log", "new-a.log", "a.log", "Standard input",
                                     "Renamed c" } );
            REQUIRE( dialog.checkedPaths() == QStringList{ "/drop/new-b.log", "/drop/new-a.log" } );
            REQUIRE( parts.list->item( 0 )->data( MergeDialog::DroppedRole ).toBool() );
            REQUIRE( parts.list->item( 1 )->data( MergeDialog::DroppedRole ).toBool() );
            REQUIRE_FALSE( parts.list->item( 2 )->data( MergeDialog::DroppedRole ).toBool() );
            REQUIRE( parts.positions() == QList<int>{ 1, 2, 0, 0, 0 } );
        }

        THEN( "the Merge button names the two files, and the footer their size: their lines are "
              "not counted yet" )
        {
            REQUIRE( parts.merge->text() == mergeText( 2 ) );
            REQUIRE( parts.merge->isEnabled() );
            REQUIRE( parts.totals->text() == sizeText( 8192 ) );
        }

        THEN( "Also open the Log Files separately is offered, unchecked" )
        {
            REQUIRE_FALSE( alsoOpen->isChecked() );
            REQUIRE_FALSE( dialog.alsoOpensSeparately() );
        }

        WHEN( "an open Log File is checked too and moved first" )
        {
            parts.list->item( 3 )->setCheckState( Qt::Checked );
            parts.list->setCurrentRow( 3 );
            QTest::keyClick( parts.list, Qt::Key_Up, Qt::AltModifier );
            QTest::keyClick( parts.list, Qt::Key_Up, Qt::AltModifier );
            QTest::keyClick( parts.list, Qt::Key_Up, Qt::AltModifier );

            THEN( "it is merged first, and the button counts three" )
            {
                REQUIRE( dialog.checkedPaths()
                         == QStringList{ "/tmp/stdin_1", "/drop/new-b.log", "/drop/new-a.log" } );
                REQUIRE( parts.merge->text() == mergeText( 3 ) );
            }
        }

        WHEN( "Also open the Log Files separately is checked" )
        {
            alsoOpen->setChecked( true );

            THEN( "the dialog asks for that beside the merge" )
            {
                REQUIRE( dialog.alsoOpensSeparately() );
                REQUIRE( dialog.choice() == MergeDialog::Choice::Merge );
            }
        }

        WHEN( "Open separately is chosen" )
        {
            dialog.show();
            REQUIRE( QTest::qWaitForWindowExposed( &dialog ) );
            openSeparately->setChecked( true );

            THEN( "the list and the options are hidden, and the button opens a tab for each "
                  "dropped file" )
            {
                REQUIRE( dialog.choice() == MergeDialog::Choice::OpenSeparately );
                REQUIRE_FALSE( parts.list->isVisible() );
                REQUIRE_FALSE( parts.dropDuplicates->isVisible() );
                REQUIRE_FALSE( alsoOpen->isVisible() );
                REQUIRE_FALSE( parts.totals->isVisible() );
                REQUIRE( parts.merge->text() == openText( 2 ) );
                REQUIRE( parts.merge->isEnabled() );
            }

            AND_WHEN( "Merge is chosen again" )
            {
                mergeChoice->setChecked( true );

                THEN( "the list is back, as it was" )
                {
                    REQUIRE( parts.list->isVisible() );
                    REQUIRE( parts.merge->text() == mergeText( 2 ) );
                }
            }
        }
    }

    GIVEN( "the dialog opened from the menu with candidates marked dropped" )
    {
        MergeDialog dialog( dropCandidates() );
        const DialogParts parts( dialog );

        THEN( "it keeps their order, checks them all and marks none New" )
        {
            REQUIRE( parts.names().front() == "a.log" );
            REQUIRE( dialog.checkedPaths().size() == 5 );
            REQUIRE_FALSE( parts.list->item( 3 )->data( MergeDialog::DroppedRole ).toBool() );
        }
    }
}
