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

#include "commandpalette.h"

#include "theme.h"

#include <algorithm>
#include <optional>

#include <QApplication>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QPainter>
#include <QScreen>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

namespace {

/// Where the parts of a palette row go. The shortcut is right-aligned 8px
/// from the row's right edge and the category badge sits left of it; the
/// command name ends before the leftmost of the two, with the same gap as
/// between them, so a long name is elided instead of running under them.
struct RowLayout {
    static constexpr int EdgeMargin = 8;
    static constexpr int Gap = 16;

    RowLayout( const QStyleOptionViewItem& option, const QString& category,
               const QString& shortcut )
    {
        const auto& rect = option.rect;
        const int anchor = rect.right() + 1 - EdgeMargin;
        // The left edge of the leftmost of badge and shortcut.
        int left = anchor;

        // The shortcut's width is measured in the font it is drawn in, so the
        // gap left of it is the same with any font.
        shortcutFont = option.font;
        shortcutFont.setPointSizeF( shortcutFont.pointSizeF() * 0.9 );
        if ( !shortcut.isEmpty() ) {
            shortcutRect = rect;
            shortcutRect.setRight( anchor - 1 );
            left -= QFontMetrics( shortcutFont ).horizontalAdvance( shortcut );
        }

        badgeFont = option.font;
        badgeFont.setPointSizeF( badgeFont.pointSizeF() * 0.85 );
        if ( !category.isEmpty() ) {
            const QFontMetrics fm( badgeFont );
            const int pad = 4;
            const int badgeW = fm.boundingRect( category ).width() + 2 * pad;
            const int badgeH = fm.height() + 2;
            const int badgeY = rect.top() + ( rect.height() - badgeH ) / 2;
            const int badgeRight = shortcut.isEmpty() ? anchor : left - Gap;
            badge = QRect( badgeRight - badgeW, badgeY, badgeW, badgeH );
            left = badge.left();
        }

        if ( !category.isEmpty() || !shortcut.isEmpty() ) {
            nameEnd = left - Gap;
        }
    }

    QFont badgeFont;
    QFont shortcutFont;
    /// Empty for a row without a category.
    QRect badge;
    /// The area the shortcut is right-aligned in; empty without a shortcut.
    QRect shortcutRect;
    /// The x the name's text stays left of; unset when the row has neither
    /// badge nor shortcut, where the name ends at the row's edge.
    std::optional<int> nameEnd;
};

/// Custom delegate that renders the category badge, command name,
/// and keyboard shortcut in a single row. Its colors are read from the
/// active Theme on every paint, so a Theme switch shows on the next one.
class CommandDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint( QPainter* painter, const QStyleOptionViewItem& option,
                const QModelIndex& index ) const override
    {
        const auto category = index.data( Qt::UserRole + 1 ).toString();
        const auto shortcut = index.data( Qt::UserRole + 2 ).toString();
        const RowLayout layout( option, category, shortcut );

        // The item is drawn as QStyledItemDelegate::paint() draws it, but
        // with the name elided to end before badge and shortcut. A name that
        // fits is passed on unchanged and looks as before.
        QStyleOptionViewItem item = option;
        initStyleOption( &item, index );
        const auto* widget = option.widget;
        auto* style = widget ? widget->style() : QApplication::style();
        if ( layout.nameEnd ) {
            const auto textRect
                = style->subElementRect( QStyle::SE_ItemViewItemText, &item, widget );
            // The style insets the text by this margin within its rectangle.
            const int textMargin
                = style->pixelMetric( QStyle::PM_FocusFrameHMargin, nullptr, widget ) + 1;
            const int available = *layout.nameEnd - textRect.left() - textMargin;
            item.text = QFontMetrics( item.font )
                            .elidedText( item.text, Qt::ElideRight, std::max( available, 0 ) );
        }
        style->drawControl( QStyle::CE_ItemViewItem, &item, painter, widget );

        painter->save();

        const auto& theme = Theme::active();
        const bool selected = option.state.testFlag( QStyle::State_Selected );

        // Category badge
        if ( !category.isEmpty() ) {
            painter->setFont( layout.badgeFont );
            painter->setRenderHint( QPainter::Antialiasing );
            painter->setBrush( theme.color( ColorToken::BadgeBackground ) );
            painter->setPen( Qt::NoPen );
            painter->drawRoundedRect( layout.badge, 3, 3 );

            painter->setPen( theme.color( ColorToken::BadgeText ) );
            painter->drawText( layout.badge, Qt::AlignCenter, category );
        }

        // Shortcut text (right-aligned)
        if ( !shortcut.isEmpty() ) {
            painter->setFont( layout.shortcutFont );

            // A selected row is drawn in Highlight, an unselected one in the
            // menu fill of the palette's frame.
            painter->setPen( theme.color( selected ? ColorToken::HighlightedSecondaryText
                                                   : ColorToken::SecondaryText ) );
            painter->drawText( layout.shortcutRect, Qt::AlignVCenter | Qt::AlignRight, shortcut );
        }

        painter->restore();
    }

    QSize sizeHint( const QStyleOptionViewItem& option, const QModelIndex& index ) const override
    {
        auto hint = QStyledItemDelegate::sizeHint( option, index );
        hint.setHeight( std::max( hint.height(), 32 ) );
        return hint;
    }
};

} // namespace

CommandPalette::CommandPalette( QWidget* parent )
    : QDialog( parent, Qt::Popup | Qt::FramelessWindowHint )
{
    setMinimumWidth( 560 );
    setMaximumWidth( 800 );

    // The Theme style sheet draws the palette as a popup, by object name
    // (theme.qss, "Command Palette"): the frame carries the popup border,
    // radius and menu fill, the input and the list draw no frame of their
    // own. The window around the frame stays transparent, so the rounded
    // corners show what is behind it.
    setObjectName( QStringLiteral( "commandPalette" ) );
    setAttribute( Qt::WA_TranslucentBackground );

    auto* outer = new QVBoxLayout( this );
    outer->setContentsMargins( 0, 0, 0, 0 );
    outer->setSpacing( 0 );

    auto* frame = new QFrame( this );
    frame->setObjectName( QStringLiteral( "commandPaletteFrame" ) );
    outer->addWidget( frame );

    auto* layout = new QVBoxLayout( frame );
    layout->setContentsMargins( 0, 0, 0, 0 );
    layout->setSpacing( 0 );

    input_ = new QLineEdit( frame );
    input_->setObjectName( QStringLiteral( "commandPaletteInput" ) );
    input_->setPlaceholderText( tr( "Type a command..." ) );
    input_->setClearButtonEnabled( true );
    input_->setMinimumHeight( 36 );

    auto inputFont = input_->font();
    inputFont.setPointSizeF( inputFont.pointSizeF() * 1.15 );
    input_->setFont( inputFont );

    list_ = new QListWidget( frame );
    list_->setObjectName( QStringLiteral( "commandPaletteList" ) );
    list_->setItemDelegate( new CommandDelegate( list_ ) );
    list_->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    list_->setMinimumHeight( 200 );
    list_->setMaximumHeight( 400 );

    layout->addWidget( input_ );
    layout->addWidget( list_ );

    // Connect filter updates
    connect( input_, &QLineEdit::textChanged, this, &CommandPalette::updateFilter );

    // Double-click or Enter on list
    connect( list_, &QListWidget::itemActivated, this, &CommandPalette::acceptCurrent );

    // Install event filter to capture Up/Down/Enter/Escape on the input
    input_->installEventFilter( this );
}

void CommandPalette::setCommands( std::vector<CommandEntry> commands )
{
    commands_ = std::move( commands );
    input_->clear();
    updateFilter();

    // Position at the top-centre of the parent window
    if ( parentWidget() ) {
        const auto parentRect = parentWidget()->geometry();
        const int x = parentRect.x() + ( parentRect.width() - width() ) / 2;
        const int y = parentRect.y() + 60;
        move( x, y );
    }
}

bool CommandPalette::eventFilter( QObject* obj, QEvent* event )
{
    if ( obj == input_ && event->type() == QEvent::KeyPress ) {
        auto* keyEvent = static_cast<QKeyEvent*>( event );
        const auto key = keyEvent->key();

        if ( key == Qt::Key_Down ) {
            const auto row = list_->currentRow();
            if ( row < list_->count() - 1 ) {
                list_->setCurrentRow( row + 1 );
            }
            return true;
        }
        if ( key == Qt::Key_Up ) {
            const auto row = list_->currentRow();
            if ( row > 0 ) {
                list_->setCurrentRow( row - 1 );
            }
            return true;
        }
        if ( key == Qt::Key_Return || key == Qt::Key_Enter ) {
            acceptCurrent();
            return true;
        }
        if ( key == Qt::Key_Escape ) {
            close();
            return true;
        }
    }
    return QDialog::eventFilter( obj, event );
}

void CommandPalette::updateFilter()
{
    const auto pattern = input_->text().trimmed();

    list_->clear();

    // Score and collect matching entries
    struct ScoredEntry {
        int index;
        int score;
    };

    std::vector<ScoredEntry> matches;
    matches.reserve( commands_.size() );

    for ( int i = 0; i < static_cast<int>( commands_.size() ); ++i ) {
        auto& cmd = commands_[ static_cast<size_t>( i ) ];

        if ( pattern.isEmpty() ) {
            matches.push_back( { i, 0 } );
            continue;
        }

        // Match against name and category
        const auto nameScore = fuzzyScore( pattern, cmd.name );
        const auto catScore = fuzzyScore( pattern, cmd.category + " " + cmd.name );

        const auto best = ( nameScore >= 0 && catScore >= 0 ) ? std::min( nameScore, catScore )
                          : ( nameScore >= 0 )                ? nameScore
                          : ( catScore >= 0 )                 ? catScore
                                                              : -1;

        if ( best >= 0 ) {
            matches.push_back( { i, best } );
        }
    }

    // Sort by score (lower = better)
    std::sort( matches.begin(), matches.end(),
               []( const ScoredEntry& a, const ScoredEntry& b ) { return a.score < b.score; } );

    // Populate list widget
    for ( const auto& m : matches ) {
        const auto& cmd = commands_[ static_cast<size_t>( m.index ) ];
        auto* item = new QListWidgetItem( cmd.name, list_ );
        item->setData( Qt::UserRole, m.index );
        item->setData( Qt::UserRole + 1, cmd.category );
        item->setData( Qt::UserRole + 2, cmd.shortcut );
    }

    if ( list_->count() > 0 ) {
        list_->setCurrentRow( 0 );
    }
}

void CommandPalette::acceptCurrent()
{
    const auto* item = list_->currentItem();
    if ( !item ) {
        return;
    }

    const auto idx = item->data( Qt::UserRole ).toInt();
    if ( idx >= 0 && idx < static_cast<int>( commands_.size() ) ) {
        // Copy the action callable before close() — the action may indirectly
        // mutate or replace commands_ (e.g. by re-opening the palette), which
        // would invalidate any reference into the underlying vector.
        auto action = commands_[ static_cast<size_t>( idx ) ].action;
        close();
        if ( action ) {
            action();
        }
    }
}

int CommandPalette::fuzzyScore( const QString& pattern, const QString& text )
{
    if ( pattern.isEmpty() ) {
        return 0;
    }

    const auto patternLen = pattern.length();
    const auto textLen = text.length();

    int patternIdx = 0;
    int score = 0;
    int lastMatchPos = -1;
    bool prevMatched = false;

    for ( int textIdx = 0; textIdx < textLen && patternIdx < patternLen; ++textIdx ) {
        if ( pattern[ patternIdx ].toLower() == text[ textIdx ].toLower() ) {
            // Bonus for consecutive matches
            if ( prevMatched ) {
                score -= 5;
            }

            // Bonus for match at word boundary (start, after space/separator)
            if ( textIdx == 0 || text[ textIdx - 1 ] == ' ' || text[ textIdx - 1 ] == '/'
                 || text[ textIdx - 1 ] == ':' || text[ textIdx - 1 ] == '.'
                 || text[ textIdx - 1 ] == '_' || text[ textIdx - 1 ] == '-' ) {
                score -= 10;
            }

            // Bonus for exact case match
            if ( pattern[ patternIdx ] == text[ textIdx ] ) {
                score -= 1;
            }

            // Penalty for gap between matches
            if ( lastMatchPos >= 0 ) {
                const auto gap = textIdx - lastMatchPos - 1;
                score += gap;
            }

            lastMatchPos = textIdx;
            patternIdx++;
            prevMatched = true;
        }
        else {
            prevMatched = false;
        }
    }

    // All pattern characters must be found
    if ( patternIdx < patternLen ) {
        return -1;
    }

    // Penalty for remaining unmatched text length
    score += static_cast<int>( ( textLen - patternLen ) / 3 );

    return score;
}
