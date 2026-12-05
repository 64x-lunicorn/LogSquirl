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

#include "entrylistdelegate.h"

#include <algorithm>

#include <QApplication>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>

#include "spacing.h"
#include "theme.h"

namespace {

// Between the rows' text and their edges.
constexpr int HorizontalPadding = Spacing::Small;
constexpr int VerticalPadding = Spacing::XSmall;
// Between a name and its pattern below it: no layout spacing, but the one
// pixel that keeps two lines of text in different fonts apart, as the
// mockup's rows have them.
constexpr int LineSpacing = 1;

QFont detailFont( const QStyleOptionViewItem& option )
{
    return Theme::textRoleFont( TextRole::Secondary, option.font );
}

// The side of the icon after a name (a warning): a little smaller than its
// line.
int iconSize( const QFontMetrics& nameMetrics )
{
    return nameMetrics.ascent();
}

} // namespace

EntryListDelegate::EntryListDelegate( QObject* parent )
    : QStyledItemDelegate( parent )
    , patternFont_( defaultPatternFont() )
{
}

QFont EntryListDelegate::defaultPatternFont()
{
    return QFontDatabase::systemFont( QFontDatabase::FixedFont );
}

void EntryListDelegate::setPatternFont( const QFont& font )
{
    patternFont_ = font;
    patternFont_.setKerning( false );
    // The rows grow or shrink with the font.
    Q_EMIT sizeHintChanged( {} );
}

void EntryListDelegate::paint( QPainter* painter, const QStyleOptionViewItem& option,
                               const QModelIndex& index ) const
{
    // The row's background, selection and focus as the style draws them,
    // without its text: the text is drawn below.
    QStyleOptionViewItem item = option;
    initStyleOption( &item, index );
    const auto name = item.text;
    item.text.clear();
    // The icon is drawn after the name, not by the style before it.
    const auto icon = item.icon;
    item.icon = QIcon();
    item.features.setFlag( QStyleOptionViewItem::HasDecoration, false );
    const auto* widget = option.widget;
    auto* style = widget ? widget->style() : QApplication::style();
    style->drawControl( QStyle::CE_ItemViewItem, &item, painter, widget );

    const auto pattern = index.data( PatternRole ).toString();
    const auto detail = index.data( DetailRole ).toString();
    const bool selected = option.state.testFlag( QStyle::State_Selected );
    const auto group
        = option.state.testFlag( QStyle::State_Enabled ) ? QPalette::Normal : QPalette::Disabled;
    const auto& theme = Theme::active();
    const auto secondary = theme.color( selected ? ColorToken::HighlightedSecondaryText
                                                 : ColorToken::SecondaryText );

    painter->save();
    auto text = option.rect.adjusted( HorizontalPadding, VerticalPadding, -HorizontalPadding,
                                      -VerticalPadding );

    // The detail on the right of the name's line, the name elided before it.
    const QFontMetrics nameMetrics( item.font );
    if ( !detail.isEmpty() ) {
        const auto font = detailFont( option );
        const QFontMetrics metrics( font );
        const auto width = metrics.horizontalAdvance( detail );
        painter->setFont( font );
        painter->setPen( secondary );
        painter->drawText( QRect( text.right() - width, text.top(), width, nameMetrics.height() ),
                           Qt::AlignRight | Qt::AlignVCenter, detail );
        text.setRight( text.right() - width - Spacing::Small );
    }

    // The icon right after the name, which is elided to leave room for it.
    const auto iconExtent = iconSize( nameMetrics );
    const auto nameWidth
        = icon.isNull() ? text.width() : std::max( 0, text.width() - iconExtent - Spacing::XSmall );
    const auto shownName = nameMetrics.elidedText( name, Qt::ElideRight, nameWidth );
    painter->setFont( item.font );
    painter->setPen(
        option.palette.color( group, selected ? QPalette::HighlightedText : QPalette::Text ) );
    painter->drawText( QRect( text.left(), text.top(), nameWidth, nameMetrics.height() ),
                       Qt::AlignLeft | Qt::AlignVCenter, shownName );
    if ( !icon.isNull() ) {
        const QRect iconRect( text.left() + nameMetrics.horizontalAdvance( shownName )
                                  + Spacing::XSmall,
                              text.top() + ( nameMetrics.height() - iconExtent ) / 2, iconExtent,
                              iconExtent );
        icon.paint( painter, iconRect, Qt::AlignCenter,
                    group == QPalette::Disabled ? QIcon::Disabled : QIcon::Normal );
    }

    if ( !pattern.isEmpty() ) {
        const auto font = patternFont_;
        const QFontMetrics metrics( font );
        const auto width = option.rect.width() - 2 * HorizontalPadding;
        painter->setFont( font );
        painter->setPen( secondary );
        painter->drawText( QRect( text.left(), text.top() + nameMetrics.height() + LineSpacing,
                                  width, metrics.height() ),
                           Qt::AlignLeft | Qt::AlignVCenter,
                           metrics.elidedText( pattern, Qt::ElideRight, width ) );
    }
    painter->restore();
}

QSize EntryListDelegate::sizeHint( const QStyleOptionViewItem& option,
                                   const QModelIndex& index ) const
{
    QStyleOptionViewItem item = option;
    initStyleOption( &item, index );
    const QFontMetrics nameMetrics( item.font );
    auto height = nameMetrics.height();
    auto width = nameMetrics.horizontalAdvance( item.text );
    if ( !item.icon.isNull() ) {
        width += Spacing::XSmall + iconSize( nameMetrics );
    }
    if ( const auto detail = index.data( DetailRole ).toString(); !detail.isEmpty() ) {
        width += Spacing::Small + QFontMetrics( detailFont( option ) ).horizontalAdvance( detail );
    }
    // A row that has a pattern keeps its second line when the pattern is
    // empty, so that all rows of the list are as high; the pattern is elided
    // to the list's width rather than widening it.
    if ( index.data( PatternRole ).isValid() ) {
        height += LineSpacing + QFontMetrics( patternFont_ ).height();
    }
    return { width + 2 * HorizontalPadding, height + 2 * VerticalPadding };
}
