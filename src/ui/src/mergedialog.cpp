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

#include "mergedialog.h"

#include "buttonbar.h"
#include "iconloader.h"
#include "plaintext.h"
#include "spacing.h"
#include "theme.h"

#include <algorithm>
#include <limits>

#include <QAbstractItemModel>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
constexpr int LocationRole = MergeDialog::LocationRole;
constexpr int LineCountRole = MergeDialog::LineCountRole;
constexpr int SizeRole = MergeDialog::SizeRole;
constexpr int DroppedRole = MergeDialog::DroppedRole;
constexpr int PositionRole = MergeDialog::PositionRole;

// Between the row's parts and its edges.
constexpr int HorizontalPadding = Spacing::Small;
constexpr int VerticalPadding = Spacing::XSmall;
// The drag grip: two columns of three dots.
constexpr int GripWidth = 10;
constexpr int GripDot = 2;
// The opacity an unchecked row's text is drawn with.
constexpr double DimmedOpacity = 0.45;

QString lineCountText( qint64 count )
{
    // The plural is chosen by an int; a count past it is "lines" all the same.
    const auto forPlural
        = static_cast<int>( std::min<qint64>( count, std::numeric_limits<int>::max() ) );
    return MergeDialog::tr( "%1 line(s)", nullptr, forPlural ).arg( QLocale().toString( count ) );
}

QString sizeText( qint64 bytes )
{
    return QLocale().formattedDataSize( bytes, 1, QLocale::DataSizeTraditionalFormat );
}

// The row's second line: the folder or kind of source, and the line count.
QString detailText( const QModelIndex& index )
{
    QStringList parts;
    if ( const auto location = index.data( LocationRole ).toString(); !location.isEmpty() ) {
        parts.append( location );
    }
    if ( const auto lines = index.data( LineCountRole ); lines.isValid() ) {
        parts.append( lineCountText( lines.toLongLong() ) );
    }
    return parts.join( QStringLiteral( " · " ) );
}

QFont secondaryFont( const QFont& base )
{
    return Theme::textRoleFont( TextRole::Secondary, base );
}

// The rows of the Merge dialog (#1021): a drag grip, the checkbox, the
// position among the checked files (a dash for an unchecked one), the name
// elided in the middle -- with a "New" badge for a dropped file -- and the
// size at the right; below the name the folder or kind of source and the line
// count. An unchecked row is dimmed.
class MergeRowDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint( QPainter* painter, const QStyleOptionViewItem& option,
                const QModelIndex& index ) const override
    {
        // Background, selection, focus and the checkbox as the style draws
        // them, the checkbox right of the grip; the rest is drawn below.
        auto item = rowOption( option, index );
        item.text.clear();
        const auto* widget = option.widget;
        auto* style = widget ? widget->style() : QApplication::style();
        auto background = item;
        background.rect = option.rect;
        background.features &= ~QStyleOptionViewItem::HasCheckIndicator;
        style->drawControl( QStyle::CE_ItemViewItem, &background, painter, widget );
        const auto checkRect
            = style->subElementRect( QStyle::SE_ItemViewItemCheckIndicator, &item, widget );
        auto check = item;
        check.rect = checkRect;
        check.state = check.state & ~QStyle::State_HasFocus;
        check.state |= index.data( Qt::CheckStateRole ).toInt() == Qt::Checked ? QStyle::State_On
                                                                               : QStyle::State_Off;
        style->drawPrimitive( QStyle::PE_IndicatorItemViewItemCheck, &check, painter, widget );

        const bool checked = index.data( Qt::CheckStateRole ).toInt() == Qt::Checked;
        const bool selected = option.state.testFlag( QStyle::State_Selected );
        const auto& theme = Theme::active();
        const auto textColor = option.palette.color(
            QPalette::Normal, selected ? QPalette::HighlightedText : QPalette::Text );
        const auto secondary = theme.color( selected ? ColorToken::HighlightedSecondaryText
                                                     : ColorToken::SecondaryText );

        painter->save();
        painter->setRenderHint( QPainter::Antialiasing );
        if ( !checked ) {
            painter->setOpacity( DimmedOpacity );
        }

        // The grip, centered on the row's height.
        const auto rect = option.rect.adjusted( HorizontalPadding, VerticalPadding,
                                                -HorizontalPadding, -VerticalPadding );
        painter->setPen( Qt::NoPen );
        painter->setBrush( secondary );
        const auto gripTop = rect.center().y() - ( 5 * GripDot ) / 2;
        for ( int column = 0; column < 2; ++column ) {
            for ( int dot = 0; dot < 3; ++dot ) {
                painter->drawEllipse( QRectF( rect.left() + 1 + column * 2 * GripDot,
                                              gripTop + dot * 2 * GripDot, GripDot, GripDot ) );
            }
        }

        const QFontMetrics nameMetrics( item.font );
        const auto detailFont = secondaryFont( item.font );
        const QFontMetrics detailMetrics( detailFont );
        const auto lineHeight = nameMetrics.height();
        const auto textTop = rect.center().y() - ( lineHeight + detailMetrics.height() ) / 2;

        // The position among the checked files.
        const auto positionWidth = nameMetrics.horizontalAdvance( QStringLiteral( "00" ) );
        const QRect positionRect( checkRect.right() + Spacing::Small, textTop, positionWidth,
                                  lineHeight );
        painter->setFont( item.font );
        painter->setPen( secondary );
        painter->drawText( positionRect, Qt::AlignRight | Qt::AlignVCenter,
                           checked ? QLocale().toString( index.data( PositionRole ).toInt() )
                                   : QStringLiteral( "-" ) );

        auto text = QRect( positionRect.right() + Spacing::Small, textTop, 0, lineHeight );
        text.setRight( rect.right() );

        // The size at the right of the name's line.
        if ( const auto size = index.data( SizeRole ); size.isValid() ) {
            const auto shown = sizeText( size.toLongLong() );
            const auto width = detailMetrics.horizontalAdvance( shown );
            painter->setFont( detailFont );
            painter->setPen( secondary );
            painter->drawText( QRect( text.right() - width, text.top(), width, lineHeight ),
                               Qt::AlignRight | Qt::AlignVCenter, shown );
            text.setRight( text.right() - width - Spacing::Small );
        }

        // The "New" badge after the name of a dropped file.
        const auto badge = MergeDialog::tr( "New" );
        const bool dropped = index.data( DroppedRole ).toBool();
        const auto badgeWidth = dropped ? detailMetrics.horizontalAdvance( badge )
                                              + 2 * Spacing::XSmall + Spacing::Small
                                        : 0;

        const auto name = index.data( Qt::DisplayRole ).toString();
        const auto elided = nameMetrics.elidedText( name, Qt::ElideMiddle,
                                                    std::max( text.width() - badgeWidth, 0 ) );
        painter->setFont( item.font );
        painter->setPen( textColor );
        painter->drawText( text, Qt::AlignLeft | Qt::AlignVCenter, elided );

        if ( dropped ) {
            const QRect badgeRect( text.left() + nameMetrics.horizontalAdvance( elided )
                                       + Spacing::Small,
                                   text.top() + ( lineHeight - detailMetrics.height() ) / 2,
                                   badgeWidth - Spacing::Small, detailMetrics.height() );
            const auto accent = selected ? textColor : theme.color( ColorToken::Link );
            painter->setPen( accent );
            painter->setBrush( Qt::NoBrush );
            painter->drawRoundedRect( QRectF( badgeRect ).adjusted( 0.5, 0.5, -0.5, -0.5 ), 3, 3 );
            painter->setFont( detailFont );
            painter->drawText( badgeRect, Qt::AlignCenter, badge );
        }

        // The folder or kind of source, and the line count, below the name.
        const auto detail = detailText( index );
        if ( !detail.isEmpty() ) {
            const QRect detailRect( text.left(), text.top() + lineHeight,
                                    rect.right() - text.left(), detailMetrics.height() );
            painter->setFont( detailFont );
            painter->setPen( secondary );
            painter->drawText(
                detailRect, Qt::AlignLeft | Qt::AlignVCenter,
                detailMetrics.elidedText( detail, Qt::ElideMiddle, detailRect.width() ) );
        }
        painter->restore();
    }

    QSize sizeHint( const QStyleOptionViewItem& option, const QModelIndex& index ) const override
    {
        const auto item = rowOption( option, index );
        const QFontMetrics nameMetrics( item.font );
        const QFontMetrics detailMetrics( secondaryFont( item.font ) );
        const auto height = nameMetrics.height() + detailMetrics.height();
        // Wide enough for a short name; a longer one is elided to the list.
        const auto width
            = GripWidth + 3 * Spacing::Small + nameMetrics.horizontalAdvance( 'x' ) * 40;
        return { width + 2 * HorizontalPadding, height + 2 * VerticalPadding };
    }

    bool editorEvent( QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option,
                      const QModelIndex& index ) override
    {
        // The checkbox is where paint() draws it, right of the grip.
        QStyleOptionViewItem shifted = option;
        shifted.rect.setLeft( option.rect.left() + HorizontalPadding + GripWidth );
        return QStyledItemDelegate::editorEvent( event, model, shifted, index );
    }

private:
    // The row's option as the style lays out its checkbox: right of the grip.
    QStyleOptionViewItem rowOption( const QStyleOptionViewItem& option,
                                    const QModelIndex& index ) const
    {
        QStyleOptionViewItem item = option;
        initStyleOption( &item, index );
        item.rect.setLeft( option.rect.left() + HorizontalPadding + GripWidth );
        return item;
    }
};

} // namespace

MergeDialog::MergeDialog( const std::vector<MergeCandidate>& candidates, QWidget* parent )
    : MergeDialog( candidates, Mode::FromMenu, parent )
{
}

MergeDialog::MergeDialog( const std::vector<MergeCandidate>& candidates, Mode mode,
                          QWidget* parent )
    : QDialog( parent )
    , mode_( mode )
{
    setWindowTitle( tr( "Merge Log Files" ) );

    auto* layout = new QVBoxLayout( this );
    Spacing::applyDialog( layout );

    // After a drop, the choice between one merged tab and a tab for each.
    if ( mode_ == Mode::FromDrop ) {
        mergeChoice_ = new QRadioButton( tr( "Merge" ), this );
        mergeChoice_->setObjectName( QStringLiteral( "mergeChoice" ) );
        mergeChoice_->setToolTip( tr( "One merged tab, in the order of the list" ) );
        openSeparatelyChoice_ = new QRadioButton( tr( "Open separately" ), this );
        openSeparatelyChoice_->setObjectName( QStringLiteral( "openSeparatelyChoice" ) );
        openSeparatelyChoice_->setToolTip( tr( "Every dropped file in its own tab" ) );
        mergeChoice_->setChecked( true );
        auto* choices = new QHBoxLayout;
        choices->setSpacing( Spacing::GroupSpacing );
        choices->addWidget( mergeChoice_ );
        choices->addWidget( openSeparatelyChoice_ );
        choices->addStretch();
        layout->addLayout( choices );
    }

    mergeOptions_ = new QWidget( this );
    auto* options = new QVBoxLayout( mergeOptions_ );
    options->setContentsMargins( 0, 0, 0, 0 );
    options->setSpacing( Spacing::GroupSpacing );

    auto* explanation = new QLabel(
        tr( "Check the Log Files to merge and put them in the order they are written in." ),
        mergeOptions_ );
    explanation->setWordWrap( true );

    list_ = new QListWidget( mergeOptions_ );
    list_->setSelectionMode( QAbstractItemView::SingleSelection );
    list_->setDragDropMode( QAbstractItemView::InternalMove );
    list_->setDefaultDropAction( Qt::MoveAction );
    list_->setItemDelegate( new MergeRowDelegate( list_ ) );
    list_->setUniformItemSizes( true );
    list_->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );

    // After a drop, the dropped files come first, in the order given.
    std::vector<MergeCandidate> ordered = candidates;
    if ( mode_ == Mode::FromDrop ) {
        std::stable_partition( ordered.begin(), ordered.end(),
                               []( const MergeCandidate& c ) { return c.dropped; } );
    }
    for ( const auto& candidate : ordered ) {
        auto* item = new QListWidgetItem( candidate.name, list_ );
        item->setToolTip( logsquirl::plaintext::toolTip( candidate.toolTip ) );
        item->setData( PathRole, candidate.path );
        item->setData( LocationRole, candidate.location );
        if ( candidate.lineCount.has_value() ) {
            item->setData( LineCountRole, *candidate.lineCount );
        }
        if ( candidate.size.has_value() ) {
            item->setData( SizeRole, *candidate.size );
        }
        const bool dropped = mode_ == Mode::FromDrop && candidate.dropped;
        item->setData( DroppedRole, dropped );
        item->setFlags( Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable
                        | Qt::ItemIsDragEnabled );
        item->setCheckState( mode_ == Mode::FromMenu || dropped ? Qt::Checked : Qt::Unchecked );
    }
    list_->installEventFilter( this );

    // Move Up and Move Down are small arrow buttons in the Button Bar under
    // the list (ADR 0030); Alt+Up and Alt+Down move the current row too. The
    // Return key merges, whatever has the focus.
    moveUpAction_ = new QAction( tr( "Move Up" ), this );
    moveDownAction_ = new QAction( tr( "Move Down" ), this );
    IconLoader iconLoader;
    moveUpAction_->setIcon( iconLoader.load( QStringLiteral( "icons8-up-16" ) ) );
    moveDownAction_->setIcon( iconLoader.load( QStringLiteral( "icons8-down-arrow-16" ) ) );
    auto* bar = new ButtonBar;
    bar->addButton( moveUpAction_ )->setObjectName( QStringLiteral( "moveUpButton" ) );
    bar->addButton( moveDownAction_ )->setObjectName( QStringLiteral( "moveDownButton" ) );
    bar->addStretch();

    dropDuplicates_ = new QCheckBox( tr( "Drop duplicate lines" ), mergeOptions_ );
    dropDuplicates_->setObjectName( QStringLiteral( "dropDuplicates" ) );
    dropDuplicates_->setToolTip( tr( "Leaves out a line identical to one already written, from "
                                     "any of the files." ) );

    options->addWidget( explanation );
    options->addWidget( ButtonBar::attach( list_, bar, mergeOptions_ ), 1 );
    options->addWidget( dropDuplicates_ );

    if ( mode_ == Mode::FromDrop ) {
        alsoOpenSeparately_
            = new QCheckBox( tr( "Also open the Log Files separately" ), mergeOptions_ );
        alsoOpenSeparately_->setObjectName( QStringLiteral( "alsoOpenSeparately" ) );
        alsoOpenSeparately_->setToolTip(
            tr( "Opens each dropped file in its own tab next to the merged tab." ) );
        options->addWidget( alsoOpenSeparately_ );
    }
    layout->addWidget( mergeOptions_, 1 );

    // The totals of the checked files next to the buttons.
    totals_ = new QLabel( this );
    totals_->setObjectName( QStringLiteral( "mergeTotals" ) );
    totals_->setFont( secondaryFont( totals_->font() ) );

    auto* buttons = new QDialogButtonBox( this );
    mergeButton_ = buttons->addButton( tr( "Merge" ), QDialogButtonBox::AcceptRole );
    mergeButton_->setObjectName( QStringLiteral( "mergeButton" ) );
    buttons->addButton( QDialogButtonBox::Cancel );
    mergeButton_->setDefault( true );

    auto* footer = new QHBoxLayout;
    footer->setSpacing( Spacing::GroupSpacing );
    footer->addWidget( totals_ );
    footer->addStretch();
    footer->addWidget( buttons );
    layout->addLayout( footer );

    connect( buttons, &QDialogButtonBox::accepted, this, &QDialog::accept );
    connect( buttons, &QDialogButtonBox::rejected, this, &QDialog::reject );
    connect( moveUpAction_, &QAction::triggered, this, [ this ] { moveCurrentRow( -1 ); } );
    connect( moveDownAction_, &QAction::triggered, this, [ this ] { moveCurrentRow( 1 ); } );
    connect( list_, &QListWidget::currentRowChanged, this, &MergeDialog::updateButtons );
    connect( list_, &QListWidget::itemChanged, this, &MergeDialog::updateButtons );
    // A drag moves the rows in the model.
    connect( list_->model(), &QAbstractItemModel::rowsMoved, this, &MergeDialog::updateButtons );
    if ( openSeparatelyChoice_ != nullptr ) {
        connect( openSeparatelyChoice_, &QRadioButton::toggled, this, [ this ]( bool separately ) {
            // Hidden is what plays no part in opening the files separately.
            mergeOptions_->setVisible( !separately );
            totals_->setVisible( !separately );
            updateButtons();
            adjustSize();
        } );
    }

    if ( list_->count() > 0 ) {
        list_->setCurrentRow( 0 );
    }
    list_->setFocus();
    updateButtons();
}

MergeDialog::Choice MergeDialog::choice() const
{
    return openSeparatelyChoice_ != nullptr && openSeparatelyChoice_->isChecked()
               ? Choice::OpenSeparately
               : Choice::Merge;
}

QStringList MergeDialog::checkedPaths() const
{
    QStringList paths;
    for ( int row = 0; row < list_->count(); ++row ) {
        const auto* item = list_->item( row );
        if ( item->checkState() == Qt::Checked ) {
            paths.append( item->data( PathRole ).toString() );
        }
    }
    return paths;
}

bool MergeDialog::dropsDuplicates() const
{
    return dropDuplicates_->isChecked();
}

bool MergeDialog::alsoOpensSeparately() const
{
    return alsoOpenSeparately_ != nullptr && alsoOpenSeparately_->isChecked();
}

bool MergeDialog::eventFilter( QObject* watched, QEvent* event )
{
    if ( watched == list_ && event->type() == QEvent::KeyPress ) {
        const auto* key = static_cast<QKeyEvent*>( event );
        const auto modifiers = key->modifiers() & ~Qt::KeypadModifier;
        if ( modifiers == Qt::AltModifier
             && ( key->key() == Qt::Key_Up || key->key() == Qt::Key_Down ) ) {
            moveCurrentRow( key->key() == Qt::Key_Up ? -1 : 1 );
            return true;
        }
    }
    return QDialog::eventFilter( watched, event );
}

void MergeDialog::moveCurrentRow( int by )
{
    const auto row = list_->currentRow();
    const auto target = row + by;
    if ( row < 0 || target < 0 || target >= list_->count() ) {
        return;
    }
    auto* item = list_->takeItem( row );
    list_->insertItem( target, item );
    list_->setCurrentRow( target );
    updateButtons();
}

int MergeDialog::droppedCount() const
{
    int count = 0;
    for ( int row = 0; row < list_->count(); ++row ) {
        if ( list_->item( row )->data( DroppedRole ).toBool() ) {
            ++count;
        }
    }
    return count;
}

void MergeDialog::updateButtons()
{
    const auto row = list_->currentRow();
    moveUpAction_->setEnabled( row > 0 );
    moveDownAction_->setEnabled( row >= 0 && row < list_->count() - 1 );

    // The positions of the rows follow the checks and the order. Setting them
    // is no change of a row the dialog reacts to.
    {
        const QSignalBlocker blocker( list_ );
        int position = 0;
        for ( int r = 0; r < list_->count(); ++r ) {
            auto* item = list_->item( r );
            const bool isChecked = item->checkState() == Qt::Checked;
            item->setData( PositionRole, isChecked ? ++position : 0 );
        }
    }
    list_->viewport()->update();

    if ( choice() == Choice::OpenSeparately ) {
        const auto count = droppedCount();
        mergeButton_->setText( tr( "Open %n Tabs", nullptr, count ) );
        mergeButton_->setEnabled( count > 0 );
        return;
    }

    // The totals of the checked files; the line count only when every one of
    // them is known.
    int checked = 0;
    qint64 lines = 0;
    qint64 bytes = 0;
    bool linesKnown = true;
    bool sizeKnown = true;
    for ( int r = 0; r < list_->count(); ++r ) {
        const auto* item = list_->item( r );
        if ( item->checkState() != Qt::Checked ) {
            continue;
        }
        ++checked;
        const auto itemLines = item->data( LineCountRole );
        linesKnown = linesKnown && itemLines.isValid();
        lines += itemLines.toLongLong();
        const auto itemSize = item->data( SizeRole );
        sizeKnown = sizeKnown && itemSize.isValid();
        bytes += itemSize.toLongLong();
    }
    QStringList totals;
    if ( checked > 0 && linesKnown ) {
        totals.append( lineCountText( lines ) );
    }
    if ( checked > 0 && sizeKnown ) {
        totals.append( sizeText( bytes ) );
    }
    totals_->setText( totals.join( QStringLiteral( ", " ) ) );

    mergeButton_->setText( tr( "Merge %n Log Files", nullptr, checked ) );
    mergeButton_->setEnabled( checked >= 2 );
}
