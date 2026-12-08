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

// The keyboard modifiers QGuiApplication::keyboardModifiers() reports in a
// UI test (#1062). Qt keeps them as the last key or mouse event that QTest
// sent left them: a keyPress with Ctrl and no release leaves Ctrl, and so does
// a keyClick with Ctrl, as the release of the Ctrl key itself still carries
// Ctrl. Code that reads them without an event of its own, as
// QAbstractItemView::selectionCommand does, then behaves as if the key were
// held down.

#pragma once

#include <catch2/catch_test_macros.hpp>

#include <QGuiApplication>
#include <QTest>
#include <QWidget>

namespace keyboard_modifiers {

/// Sets the keyboard modifiers back to none, with a key released without
/// one on a widget of its own, so no view of the test takes it.
inline void release()
{
    if ( QGuiApplication::keyboardModifiers() == Qt::NoModifier ) {
        return;
    }
    QWidget elsewhere;
    QTest::keyRelease( &elsewhere, Qt::Key_A, Qt::NoModifier );
}

} // namespace keyboard_modifiers

/// A key pressed with modifier and not released, as Qt's keyboard modifiers
/// stay after a shortcut: pressed on a widget of its own, so no view takes
/// it. Released, with no modifier, when this goes.
class ModifierLeft {
public:
    explicit ModifierLeft( Qt::KeyboardModifier modifier )
    {
        QTest::keyPress( &elsewhere_, Qt::Key_A, modifier );
        REQUIRE( QGuiApplication::keyboardModifiers() == modifier );
    }
    ~ModifierLeft()
    {
        keyboard_modifiers::release();
    }
    ModifierLeft( const ModifierLeft& ) = delete;
    ModifierLeft& operator=( const ModifierLeft& ) = delete;

private:
    QWidget elsewhere_;
};
