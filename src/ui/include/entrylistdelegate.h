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

#ifndef LOGSQUIRL_ENTRYLISTDELEGATE_H
#define LOGSQUIRL_ENTRYLISTDELEGATE_H

#include <QFont>
#include <QStyledItemDelegate>

class QListWidgetItem;

// The rows of an Entry List of a group dialog (#1014, #1015): the entry's
// name (the item's text), and below it, when there is one, its pattern in the
// Log Font (a filter's pattern, a Naming Rule's regex), or beside it, when
// there is one, a detail as secondary text (a Name Table's row count). The
// item's icon, when it has one, follows the name (a Naming Rule's warning,
// #1016).
class EntryListDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    // The item data the two optional parts are read from.
    static constexpr int PatternRole = Qt::UserRole + 40;
    static constexpr int DetailRole = Qt::UserRole + 41;

    explicit EntryListDelegate( QObject* parent = nullptr );

    // The font a pattern is shown in until the dialog is given the Log Font:
    // the system's fixed-pitch font, as the Regex Lab shows patterns.
    static QFont defaultPatternFont();

    // The font a pattern is shown in: the Log Font, which the dialog is
    // given, as the widget layer does not read the settings store (#187).
    QFont patternFont() const
    {
        return patternFont_;
    }
    void setPatternFont( const QFont& font );

    void paint( QPainter* painter, const QStyleOptionViewItem& option,
                const QModelIndex& index ) const override;
    QSize sizeHint( const QStyleOptionViewItem& option, const QModelIndex& index ) const override;

private:
    QFont patternFont_;
};

#endif
