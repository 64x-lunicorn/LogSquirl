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

#ifndef LOGSQUIRL_SPACING_H
#define LOGSQUIRL_SPACING_H

#include <array>

#include <QFormLayout>
#include <QLayout>

// The one row of spacings dialogs and panels use, in pixels (ADR 0030). Qt
// cannot set a layout's margins or spacing from the stylesheet, so layouts
// take them from here instead of writing a number of their own.
namespace Spacing {

// The scale: every margin and spacing of a dialog or panel is one of these.
inline constexpr int XSmall = 4;
inline constexpr int Small = 8;
inline constexpr int Medium = 12;
inline constexpr int Large = 16;
inline constexpr int XLarge = 24;

inline constexpr std::array<int, 5> Scale{ XSmall, Small, Medium, Large, XLarge };

// The rules.
// The margins of a dialog, on all four sides.
inline constexpr int DialogMargin = Large;
// Between two groups of controls of a dialog or panel.
inline constexpr int GroupSpacing = Medium;
// Between two controls in a row, and between a label and its control.
inline constexpr int ControlSpacing = Small;
// Between the bar buttons of a Button Bar: none, separators part the groups.
inline constexpr int ButtonBarSpacing = 0;

// The same margin on all four sides of layout.
inline void applyMargins( QLayout* layout, int margin )
{
    layout->setContentsMargins( margin, margin, margin, margin );
}

// layout is a dialog's own: the dialog margins around it, the group spacing
// between its groups.
inline void applyDialog( QLayout* layout )
{
    applyMargins( layout, DialogMargin );
    layout->setSpacing( GroupSpacing );
}

// form lays out labels and their controls: the control spacing between a
// label and its control and between two rows.
inline void applyForm( QFormLayout* form )
{
    form->setHorizontalSpacing( ControlSpacing );
    form->setVerticalSpacing( ControlSpacing );
}

} // namespace Spacing

#endif
