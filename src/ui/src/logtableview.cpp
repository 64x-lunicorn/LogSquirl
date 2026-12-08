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

#include "logtableview.h"

#include <algorithm>
#include <climits>
#include <numeric>
#include <utility>

#include <QAction>
#include <QFileDialog>
#include <QHeaderView>
#include <QItemSelection>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPointer>
#include <QScrollBar>
#include <QShortcut>
#include <QTimer>

#include "abstractlogdata.h"
#include "abstractlogview.h"
#include "clipboard.h"
#include "columnlayout.h"
#include "configuration.h"
#include "csvexport.h"
#include "linessaver.h"
#include "logfiltereddata.h"
#include "logformattablemodel.h"
#include "logtablehighlightdelegate.h"
#include "overview.h"
#include "overviewwidget.h"
#include "presentationmenu.h"
#include "quickfind.h"
#include "quickfindpattern.h"
#include "regularexpression.h"
#include "shortcuts.h"
#include "theme.h"
#include "wordrule.h"

namespace {

// What a column is wide until auto-sizing has measured it.
constexpr int StartingColumnWidth = 120;

// How often the header shows how far a sort got.
constexpr int SortProgressIntervalMs = 100;

} // namespace

LogTableView::LogTableView( QWidget* parent )
    : LogTableView( std::make_shared<OneRowPerLogLine>(), parent )
{
}

LogTableView::LogTableView( std::shared_ptr<const RowMapping> rows, QWidget* parent )
    : QTableView( parent )
    , rows_( std::move( rows ) )
    , baseRows_( rows_ )
{
    setSelectionBehavior( QAbstractItemView::SelectRows );
    setAlternatingRowColors( true );
    setShowGrid( false );
    horizontalHeader()->setStretchLastSection( true );
    // A column header dragged to another place moves the column (Column
    // Layout); the layout is saved as the user moves and resizes columns.
    horizontalHeader()->setSectionsMovable( true );
    connect( horizontalHeader(), &QHeaderView::sectionMoved, this,
             &LogTableView::saveColumnLayout );
    // The column shown last is stretched over the remaining width by the
    // header itself, also in a resize it posts for later, whatever the user
    // gives it: a resize of that column is not a layout the user chose.
    connect( horizontalHeader(), &QHeaderView::sectionResized, this, [ this ]( int column ) {
        if ( column != lastShownColumn() ) {
            saveColumnLayout();
        }
    } );
    // A click on a header, as the header tells a click from a drag (Sort
    // Order); the indicator is the Table View's to set, so the table does
    // not sort through its model.
    horizontalHeader()->setSectionsClickable( true );
    horizontalHeader()->setSortIndicatorShown( false );
    connect( horizontalHeader(), &QHeaderView::sectionClicked, this,
             &LogTableView::cycleSortOrder );

    sorter_ = std::make_unique<TableSorter>();
    connect( sorter_.get(), &TableSorter::finished, this, &LogTableView::onSortFinished );
    sortProgressTimer_.setInterval( SortProgressIntervalMs );
    connect( &sortProgressTimer_, &QTimer::timeout, this, &LogTableView::showSortProgress );
    setHorizontalScrollBarPolicy( Qt::ScrollBarAsNeeded );
    setHorizontalScrollMode( QAbstractItemView::ScrollPerPixel );
    horizontalScrollBar()->setSingleStep( 10 );
    verticalHeader()->setVisible( false );
    setContentsMargins( 2, 0, 2, 0 );
    viewport()->setMouseTracking( true );
    viewport()->setCursor( Qt::IBeamCursor );

    // The font Log Lines are drawn in arrives through updateFont(), which
    // whoever builds this view calls before the first frame and again whenever
    // it changes: this view reads no setting for it.

    // Highlight delegate for match/mark row coloring and text highlighting:
    // it paints from the state this view holds.
    state_.quickFindPattern = std::make_shared<QuickFindPattern>();
    delegate_ = new LogTableHighlightDelegate( state_, rows_, this );
    // The settings that color Log Lines reach the delegate through
    // setDecorationPolicy(), which whoever builds this view calls before the
    // first frame and again whenever they change: this view derives no Policy
    // of its own.
    setItemDelegate( delegate_ );

    // The Color Labels follow the Theme: the delegate reads their colors as
    // it paints, so a Theme applied only repaints (ADR-0006).
    Theme::whenApplied( this, [ this ] { viewport()->update(); } );

    quickFind_ = std::make_unique<QuickFind>(
        [ this ]() { return QuickFindLines::everyLogLine( *logData_ ); },
        [ this ]( LineNumber logLine ) {
            const auto row = rows_->rowOf( logLine );
            return model_ != nullptr && row.has_value() && *row >= 0 && *row < model_->rowCount();
        } );
    // Direct: QuickFind checked that the Log Line is shown in the same call.
    connect( quickFind_.get(), &QuickFind::searchDone, this, &LogTableView::showQuickFindResult,
             Qt::DirectConnection );
    connect( quickFind_.get(), &QuickFind::notify, this, &LogTableView::notifyQuickFind );
    connect( quickFind_.get(), &QuickFind::clearNotification, this,
             &LogTableView::clearQuickFindNotification );

    setContextMenuPolicy( Qt::CustomContextMenu );
    connect( this, &QWidget::customContextMenuRequested, this, &LogTableView::showContextMenu );

    horizontalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    connect( horizontalHeader(), &QWidget::customContextMenuRequested, this,
             &LogTableView::showHeaderContextMenu );

    // Move the overview's current-view indicator along when scrolling
    connect( verticalScrollBar(), &QScrollBar::valueChanged, this,
             [ this ]() { updateOverview(); } );

    // The wheel, a drag and the scrollbar's own steps and pages move the
    // slider before its value: where it is moved to says whether the user
    // leaves the bottom.
    connect( verticalScrollBar(), &QAbstractSlider::actionTriggered, this,
             [ this ]() { leaveFollowAwayFromBottom( verticalScrollBar()->sliderPosition() ); } );
    // Following, the last Row stays in sight as the Text View's last line
    // does: a shorter viewport, a larger font or Rows added while hidden move
    // the bottom, not the user.
    connect( verticalScrollBar(), &QAbstractSlider::rangeChanged, this,
             [ this ]( int, int maximum ) {
                 if ( follow_ ) {
                     verticalScrollBar()->setValue( maximum );
                 }
             } );
}

LogTableView::~LogTableView()
{
    quickFind_->stopSearch();
    // No worker outlives the Log File it reads.
    sorter_->stopAndWait();
}

void LogTableView::setLogFormat( const LogFormatDefinition* format, AbstractLogData* logData )
{
    // A Find next or previous under way searches the Log Lines about to go
    quickFind_->stopSearch();
    // So does a sort; and the Sort Order was the Log Format's columns'.
    sorter_->stopAndWait();
    sortProgressTimer_.stop();
    sorting_.reset();
    merging_ = false;
    sortOrder_.reset();
    sortKeys_.reset();
    sortedRows_.reset();
    resortOnUpdate_ = false;
    // Matches Only stays, over the Matches as they are now.
    matchRows_.reset();
    rows_ = baseRows_;
    delegate_->setRowMapping( rows_ );
    horizontalHeader()->setSortIndicatorShown( false );

    if ( model_ ) {
        // The header loses its sections with the model: not a layout to save.
        const ApplyingLayout applying( *this );
        setModel( nullptr );
        delete model_;
        model_ = nullptr;
    }

    format_ = format;
    logData_ = logData;
    columnsNeedSizing_ = false;

    state_.selection = TableViewSelection{};

    // The overview no longer shows anything valid
    if ( overviewWidget_ ) {
        overviewWidget_->hide();
    }
    refreshMatchRows();
}

void LogTableView::updateData( bool follow, const QDate& modificationDate )
{
    if ( !format_ || !logData_ ) {
        updateOverview();
        return;
    }

    if ( !model_ ) {
        model_ = new LogFormatTableModel( *format_, logData_, rows_, this );
        // The header gets its sections from the model: not a layout to save.
        {
            const ApplyingLayout applying( *this );
            setModel( model_ );
        }

        connect( selectionModel(), &QItemSelectionModel::selectionChanged, this,
                 [ this ]() { rowSelectionChanged(); } );

        // The Column Layout is applied once the first data has arrived
        columnsNeedSizing_ = true;
    }

    const auto lineCount = logData_->getNbLine().get();
    const int lineCountInt
        = static_cast<int>( std::min( lineCount, static_cast<uint64_t>( INT_MAX ) ) );
    modificationDate_ = modificationDate;
    model_->setModificationDate( modificationDate );

    // Under a Sort Order, a Log File loaded from its start again, or one
    // with fewer Rows than sorted, is sorted anew from Log Line order; one
    // with more has them merged in, once no sort is under way.
    const auto sortedCount = sortedRows_ ? sortedRows_->rowCount( LinesCount( lineCount ) ) : 0;
    const auto baseCount = narrowedRows()->rowCount( LinesCount( lineCount ) );
    const auto wanted = sorting_ ? sorting_ : sortOrder_;
    if ( wanted && ( resortOnUpdate_ || ( sortedRows_ && baseCount < sortedCount ) ) ) {
        resortOnUpdate_ = false;
        dropSortOrder();
        model_->setLineCount( lineCountInt );
        startSort( *wanted );
    }
    else {
        resortOnUpdate_ = false;
        model_->setLineCount( lineCountInt );
        if ( sortedRows_ && !sorting_ && baseCount > sortedCount ) {
            startMerge();
        }
    }
    // New Log Lines may match where QuickFind last found nothing more.
    quickFind_->resetLimits();
    const bool hasRows = model_->rowCount() > 0;

    if ( columnsNeedSizing_ && hasRows ) {
        columnsNeedSizing_ = false;

        // The Column Layout the user saved for this Log Format wins;
        // auto-sizing the columns afterwards would throw the user's widths
        // away.
        if ( !applySavedColumnLayout() ) {
            applyDefaultColumns();
            // Defer the expensive auto-sizing so the UI stays responsive
            QTimer::singleShot( 0, this, &LogTableView::autoSizeColumns );
        }
    }

    if ( follow && hasRows ) {
        scrollToBottom();
    }

    updateOverview();
}

void LogTableView::setOverview( Overview* overview, OverviewWidget* overviewWidget )
{
    overview_ = overview;
    overviewWidget_ = overviewWidget;
    overviewWidget_->setParent( this );
    overviewWidget_->setOverview( overview_ );
    overviewWidget_->hide();

    connect( overviewWidget_, &OverviewWidget::lineClicked, this, &LogTableView::showLogLine );
}

void LogTableView::setActive( bool active )
{
    active_ = active;
    if ( !active_ && overviewWidget_ ) {
        overviewWidget_->hide();
    }
    // The Matches may have changed while the Text View was shown.
    if ( active_ ) {
        refreshMatchRows();
    }
}

void LogTableView::setQuickFindPattern( std::shared_ptr<QuickFindPattern> pattern )
{
    if ( state_.quickFindPattern ) {
        disconnect( state_.quickFindPattern.get(), nullptr, this, nullptr );
    }
    state_.quickFindPattern = std::move( pattern );
    // A new pattern may match beyond where the last one found nothing more.
    connect( state_.quickFindPattern.get(), &QuickFindPattern::patternUpdated, this,
             [ this ]() { quickFind_->resetLimits(); } );
}

void LogTableView::setSearchPattern( const RegularExpressionPattern& pattern )
{
    delegate_->setSearchPattern( pattern );
    repaintIfActive();
}

void LogTableView::setCurrentSearch( const LogFilteredData* search )
{
    state_.currentSearch = search;
    // Matches Only follows the Search now current.
    refreshMatchRows();
    repaintIfActive();
}

void LogTableView::setSearchLimits( LineNumber startLine, LineNumber endLine )
{
    state_.searchStart = startLine;
    state_.searchEnd = endLine;
    repaintIfActive();
}

void LogTableView::setColorLabels( const std::vector<QStringList>& labels )
{
    state_.setColorLabelWords( labels );
    repaintIfActive();
}

void LogTableView::setDecorationPolicy( const DecorationPolicy& policy )
{
    delegate_->setDecorationPolicy( policy );
    repaintIfActive();
}

void LogTableView::setPresentationPolicy( const PresentationPolicy& policy )
{
    // Both Presentations share the one Overview: the Table View makes room
    // for it, or takes the room back.
    if ( overview_ != nullptr ) {
        overview_->setVisible( policy.overviewVisible );
    }
    updateOverview();
}

void LogTableView::allowFollowMode( bool )
{
    // The Table View never engages follow itself.
}

void LogTableView::followSet( bool checked )
{
    follow_ = checked;
    // Following starts at the bottom, as in the Text View.
    if ( follow_ && model_ && model_->rowCount() > 0 ) {
        scrollToBottom();
    }
}

void LogTableView::leaveFollowAwayFromBottom( int position )
{
    if ( follow_ && position < verticalScrollBar()->maximum() ) {
        Q_EMIT followModeChanged( false );
    }
}

void LogTableView::updateFont( const QFont& font )
{
    setFont( font );
    // Adjust row height to fit the font
    const QFontMetrics fm( font );
    verticalHeader()->setDefaultSectionSize( fm.height() + 2 );
    horizontalHeader()->setFont( font );
}

void LogTableView::registerShortcut( const std::string& action, std::function<void()> func )
{
    const auto& config = Configuration::get();
    ShortcutAction::registerShortcut( config.shortcuts(), shortcuts_, this, Qt::WidgetShortcut,
                                      action, func );
}

void LogTableView::registerShortcuts()
{
    for ( auto& shortcut : shortcuts_ ) {
        shortcut.second->deleteLater();
    }
    shortcuts_.clear();

    // The keys of the table do the rest. Next Mark goes down the Rows and
    // previous Mark up, as in the Text View (#233), in the order shown; next
    // and previous Match the same way.
    registerShortcut( ShortcutAction::LogViewNextMark, [ this ]() { selectNextMark(); } );
    registerShortcut( ShortcutAction::LogViewPrevMark, [ this ]() { selectPreviousMark(); } );
    registerShortcut( ShortcutAction::LogViewNextMatch, [ this ]() { selectNextMatch(); } );
    registerShortcut( ShortcutAction::LogViewPrevMatch, [ this ]() { selectPreviousMatch(); } );
}

void LogTableView::selectNextMark()
{
    selectNeighbour( AbstractLogData::LineTypeFlags::Mark, true );
}

void LogTableView::selectPreviousMark()
{
    selectNeighbour( AbstractLogData::LineTypeFlags::Mark, false );
}

void LogTableView::selectNextMatch()
{
    selectNeighbour( AbstractLogData::LineTypeFlags::Match, true );
}

void LogTableView::selectPreviousMatch()
{
    selectNeighbour( AbstractLogData::LineTypeFlags::Match, false );
}

// The Marks and Matches are Log Lines; the nearest in the direction given
// is the one whose Row is nearest, whatever the Sort Order. Without a
// current Row, the first one below the top, or above the bottom.
void LogTableView::selectNeighbour( AbstractLogData::LineTypeFlags type, bool below )
{
    if ( !model_ || state_.currentSearch == nullptr ) {
        return;
    }
    const auto current = currentIndex();
    const int from = current.isValid() ? current.row() : ( below ? -1 : model_->rowCount() );

    std::optional<int> nearest;
    const auto consider = [ & ]( LineNumber logLine ) {
        const auto row = rows_->rowOf( logLine );
        if ( !row || *row >= model_->rowCount() || ( below ? *row <= from : *row >= from ) ) {
            return;
        }
        if ( !nearest || ( below ? *row < *nearest : *row > *nearest ) ) {
            nearest = row;
        }
    };
    const auto* search = state_.currentSearch;
    if ( type == AbstractLogData::LineTypeFlags::Mark ) {
        for ( const auto mark : search->getMarks() ) {
            consider( mark );
        }
    }
    else {
        // The Matches themselves: the Displayed Lines hold Marks and Context
        // Lines too.
        for ( const auto match : search->matches() ) {
            consider( LineNumber( match ) );
        }
    }

    if ( nearest ) {
        scrollTo( model_->index( *nearest, 0 ), QAbstractItemView::PositionAtCenter );
        selectRow( *nearest );
    }
}

void LogTableView::updateDecorations()
{
    // The Matches or Marks changed: Matches Only follows the Matches.
    refreshMatchRows();
    if ( active_ ) {
        viewport()->update();
        updateOverview();
    }
}

void LogTableView::rereadLogLines()
{
    if ( model_ ) {
        model_->rereadRows();
    }
}

void LogTableView::reloaded()
{
    if ( model_ ) {
        model_->rereadRows();
    }
    if ( sortOrder_ || sorting_ ) {
        // A sort under way reads Log Lines that are no more.
        sorter_->cancel();
        resortOnUpdate_ = true;
    }
}

// ---------------------------------------------------------------------------
// Sort Order
// ---------------------------------------------------------------------------

void LogTableView::cycleSortOrder( int column )
{
    if ( !model_ || column < 0 || column >= model_->columnCount() ) {
        return;
    }
    // A click on the header being sorted by stops the sort; a click on
    // another header abandons the sort and goes on from the Sort Order the
    // Rows are in. A merge of appended Log Lines is not a sort to stop: the
    // click goes on from the Sort Order, which the merge keeps.
    if ( sorting_ && !merging_ && sorting_->column == column ) {
        stopSorting();
        return;
    }
    if ( !sortOrder_ || sortOrder_->column != column ) {
        sortBy( SortOrder{ column, Qt::AscendingOrder } );
    }
    else if ( sortOrder_->order == Qt::AscendingOrder ) {
        sortBy( SortOrder{ column, Qt::DescendingOrder } );
    }
    else {
        sortBy( std::nullopt );
    }
}

void LogTableView::sortBy( std::optional<SortOrder> order )
{
    if ( !model_ || !format_ || !logData_ ) {
        return;
    }
    if ( !order ) {
        stopSorting();
        if ( sortOrder_ ) {
            dropSortOrder();
            model_->setLineCount( static_cast<int>(
                std::min( logData_->getNbLine().get(), static_cast<uint64_t>( INT_MAX ) ) ) );
            Q_EMIT sortOrderChanged();
        }
        return;
    }
    if ( order->column < 0 || order->column >= model_->columnCount() ) {
        return;
    }
    // The Rows are in that order, or a merge keeps them in it.
    if ( sortOrder_ == order && ( !sorting_ || merging_ ) ) {
        return;
    }
    startSort( *order );
}

std::optional<LogTableView::NamedSortOrder> LogTableView::namedSortOrder() const
{
    if ( !sortOrder_ || !model_ ) {
        return std::nullopt;
    }
    return NamedSortOrder{ model_->columnName( sortOrder_->column ), sortOrder_->order };
}

void LogTableView::sortBy( const NamedSortOrder& order )
{
    if ( !model_ ) {
        return;
    }
    for ( int column = 0; column < model_->columnCount(); ++column ) {
        if ( model_->columnName( column ) == order.column ) {
            sortBy( SortOrder{ column, order.order } );
            return;
        }
    }
}

TableSortRequest LogTableView::sortRequest( const SortOrder& order ) const
{
    TableSortRequest request;
    request.logData = logData_;
    request.format = std::make_shared<const LogFormatDefinition>( *format_ );
    request.modificationDate = modificationDate_;
    request.column = order.column;
    request.order = order.order;
    request.lineCount
        = LinesCount( std::min( logData_->getNbLine().get(), static_cast<uint64_t>( INT_MAX ) ) );
    // Matches Only narrows, the Sort Order orders: the Rows sorted are the
    // narrowed ones.
    request.base = narrowedRows();
    // The keys read for the column are read again only if Log Lines went.
    if ( sortOrder_ && sortOrder_->column == order.column && sortKeys_
         && sortKeys_->size() <= request.lineCount.get() ) {
        request.keys = sortKeys_;
    }
    return request;
}

void LogTableView::startSort( const SortOrder& order )
{
    sorting_ = order;
    merging_ = false;
    sorter_->start( sortRequest( order ) );
    showSortIndicator();
    showSortProgress();
    sortProgressTimer_.start();
}

void LogTableView::startMerge()
{
    if ( !sortOrder_ || !sortKeys_ || !sortedRows_ ) {
        return;
    }
    auto request = sortRequest( *sortOrder_ );
    request.rows = sortedRows_;
    sorting_ = sortOrder_;
    merging_ = true;
    sorter_->start( std::move( request ) );
    showSortProgress();
    sortProgressTimer_.start();
}

void LogTableView::stopSorting()
{
    if ( !sorting_ ) {
        return;
    }
    sorter_->cancel();
    sorting_.reset();
    merging_ = false;
    sortProgressTimer_.stop();
    if ( model_ ) {
        model_->setHeaderNote( -1, std::nullopt );
    }
    showSortIndicator();
}

void LogTableView::showSortProgress()
{
    if ( !model_ || !sorting_ ) {
        return;
    }
    model_->setHeaderNote( sorting_->column, tr( "%1 (sorting %2%)" )
                                                 .arg( model_->columnName( sorting_->column ) )
                                                 .arg( sorter_->progress() ) );
}

void LogTableView::showSortIndicator()
{
    auto* header = horizontalHeader();
    const auto shown = sorting_ ? sorting_ : sortOrder_;
    if ( shown ) {
        header->setSortIndicator( shown->column, shown->order );
        header->setSortIndicatorShown( true );
    }
    else {
        header->setSortIndicatorShown( false );
    }
}

void LogTableView::onSortFinished( const TableSortResult& result )
{
    if ( !model_ || !sorting_ || sorting_->column != result.column
         || sorting_->order != result.order ) {
        return;
    }
    sorting_.reset();
    merging_ = false;
    sortProgressTimer_.stop();
    model_->setHeaderNote( -1, std::nullopt );

    sortKeys_ = result.keys;
    sortedRows_ = result.rows;
    sortOrder_ = SortOrder{ result.column, result.order };
    if ( result.merged ) {
        rows_ = result.rows;
        delegate_->setRowMapping( rows_ );
        model_->mergeRows( rows_, result.inserted );
        // Following sticks to the last Row of the Sort Order.
        if ( follow_ ) {
            scrollToBottom();
        }
    }
    else {
        swapRowMapping( result.rows );
    }
    showSortIndicator();
    Q_EMIT sortOrderChanged();

    // Log Lines appended while the sort ran are merged in next.
    const auto lineCount = logData_ != nullptr ? logData_->getNbLine() : LinesCount( 0 );
    if ( sortedRows_->rowCount( lineCount ) < narrowedRows()->rowCount( lineCount ) ) {
        startMerge();
    }
}

void LogTableView::dropSortOrder()
{
    sortOrder_.reset();
    sortKeys_.reset();
    sortedRows_.reset();
    if ( model_ ) {
        swapRowMapping( narrowedRows() );
    }
    else {
        rows_ = narrowedRows();
        delegate_->setRowMapping( rows_ );
    }
    showSortIndicator();
}

// ---------------------------------------------------------------------------
// Matches Only
// ---------------------------------------------------------------------------

bool LogTableView::hasSearchToNarrowTo() const
{
    return state_.currentSearch != nullptr
           && state_.currentSearch->searchState().phase != SearchSession::Phase::Idle;
}

void LogTableView::setMatchesOnly( bool on )
{
    if ( on == matchesOnly_ ) {
        return;
    }
    if ( on ) {
        if ( !hasSearchToNarrowTo() ) {
            // Nothing to narrow to: stays off, and whoever asked is told.
            Q_EMIT matchesOnlyChanged( false );
            return;
        }
        matchesOnly_ = true;
        refreshMatchRows();
    }
    else {
        matchesOnly_ = false;
        matchRows_.reset();
        if ( !model_ ) {
            rows_ = baseRows_;
            delegate_->setRowMapping( rows_ );
        }
        else if ( const auto wanted = sorting_ ? sorting_ : sortOrder_ ) {
            // Every Row again, in the Sort Order: the keys are read already.
            startSort( *wanted );
        }
        else {
            swapRowMapping( baseRows_ );
        }
    }
    Q_EMIT matchesOnlyChanged( matchesOnly_ );
}

void LogTableView::refreshMatchRows()
{
    if ( !matchesOnly_ ) {
        return;
    }
    if ( !hasSearchToNarrowTo() ) {
        // The Search was cleared: Matches Only is off.
        setMatchesOnly( false );
        return;
    }

    // Told of every change of the Matches or Marks: the Matches are compared
    // with the Rows shown in place, and copied only when they differ.
    static const std::vector<uint32_t> NoRows;
    const auto& previous = matchRows_ ? matchRows_->logLines() : NoRows;
    const auto& matches = state_.currentSearch->matches();
    if ( matchRows_ && matches.cardinality() == previous.size()
         && std::equal( previous.begin(), previous.end(), matches.begin() ) ) {
        return;
    }
    auto rows = std::make_shared<const MatchRows>( *state_.currentSearch );
    // Matches found since are appended after the ones shown: the Rows
    // shown stay, as a Sort Order's merge keeps them.
    const bool appended
        = matchRows_ && rows->logLines().size() > previous.size()
          && std::equal( previous.begin(), previous.end(), rows->logLines().begin() );
    const auto previousCount = static_cast<int>( previous.size() );
    matchRows_ = std::move( rows );

    if ( !model_ ) {
        rows_ = narrowedRows();
        delegate_->setRowMapping( rows_ );
        return;
    }
    if ( const auto wanted = sorting_ ? sorting_ : sortOrder_ ) {
        if ( appended && sortedRows_ && !sorting_ ) {
            startMerge();
        }
        else {
            // The Rows stay as they are until the sort is done.
            startSort( *wanted );
        }
        return;
    }
    if ( appended ) {
        rows_ = matchRows_;
        delegate_->setRowMapping( rows_ );
        const auto added = static_cast<int>( matchRows_->logLines().size() ) - previousCount;
        model_->mergeRows( rows_, { RowRun{ previousCount, added } } );
        if ( follow_ ) {
            scrollToBottom();
        }
        updateOverview();
    }
    else {
        swapRowMapping( matchRows_ );
    }
}

void LogTableView::swapRowMapping( std::shared_ptr<const RowMapping> rows )
{
    // What is selected, as Log Lines: the Rows are about to move.
    const auto current = currentIndex();
    const auto currentLogLine
        = current.isValid() ? std::optional( rows_->logLineAt( current.row() ) ) : std::nullopt;
    const auto selected = selectedLogLines( LinesCount( SelectionKept ) );
    // Every Row selected is every Row selected afterwards, however many.
    int selectedRows = 0;
    for ( const auto& range : selectionModel()->selection() ) {
        selectedRows += range.bottom() - range.top() + 1;
    }
    const bool allSelected = model_->rowCount() > 0 && selectedRows >= model_->rowCount();
    state_.selection.clearInCell();

    rows_ = std::move( rows );
    delegate_->setRowMapping( rows_ );
    model_->setRowMapping( rows_ );

    if ( allSelected ) {
        selectAll();
    }
    QItemSelection selection;
    const int lastColumn = model_->columnCount() - 1;
    for ( const auto logLine : selected ) {
        const auto row = rows_->rowOf( logLine );
        if ( row && *row < model_->rowCount() ) {
            selection.select( model_->index( *row, 0 ), model_->index( *row, lastColumn ) );
        }
    }
    if ( !selection.isEmpty() && !allSelected ) {
        selectionModel()->select( selection, QItemSelectionModel::ClearAndSelect );
    }
    if ( currentLogLine ) {
        if ( const auto row = rows_->rowOf( *currentLogLine ); row && *row < model_->rowCount() ) {
            selectionModel()->setCurrentIndex( model_->index( *row, 0 ),
                                               QItemSelectionModel::NoUpdate );
            scrollTo( model_->index( *row, 0 ), QAbstractItemView::PositionAtCenter );
        }
    }
    updateOverview();
}

void LogTableView::repaintIfActive()
{
    if ( active_ ) {
        viewport()->update();
    }
}

// Position the overview (minimap) widget beside the Rows and update its
// current-view indicator. Mirrors what AbstractLogView::refreshOverview /
// updateDisplaySize do.
void LogTableView::updateOverview()
{
    if ( !overviewWidget_ ) {
        return;
    }

    const bool shouldShow = active_ && overview_ && overview_->isVisible();
    if ( !shouldShow ) {
        overviewWidget_->hide();
        return;
    }

    // Place the overview widget at the right edge of the table view,
    // spanning the full height below the header.
    const int headerHeight = horizontalHeader()->isVisible() ? horizontalHeader()->height() : 0;
    const int overviewHeight = height() - headerHeight;

    if ( overviewHeight <= 0 ) {
        overviewWidget_->hide();
        return;
    }

    overviewWidget_->setGeometry( width() - AbstractLogView::OverviewWidth - 1, headerHeight,
                                  AbstractLogView::OverviewWidth, overviewHeight );
    overviewWidget_->show();
    overviewWidget_->raise();

    if ( model_ ) {
        const int firstVisibleRow = verticalScrollBar()->value();
        const int rowHeight = verticalHeader()->defaultSectionSize();
        const int visibleRows = ( rowHeight > 0 ) ? ( overviewHeight / rowHeight ) : 1;
        const int lastVisibleRow = firstVisibleRow + visibleRows;

        overview_->updateCurrentPosition( rows_->logLineAt( firstVisibleRow ),
                                          rows_->logLineAt( lastVisibleRow ) );
    }

    overviewWidget_->update();
}

void LogTableView::highlightOverviewLine( LineNumber line )
{
    if ( overviewWidget_ ) {
        overviewWidget_->highlightLine( line );
    }
}

void LogTableView::removeOverviewHighlight()
{
    if ( overviewWidget_ ) {
        overviewWidget_->removeHighlight();
    }
}

std::optional<int> LogTableView::rowShowing( LineNumber line ) const
{
    if ( !model_ ) {
        return std::nullopt;
    }
    const auto row = rows_->rowOf( line );
    if ( !row || *row < 0 || *row >= model_->rowCount() ) {
        return std::nullopt;
    }
    return row;
}

bool LogTableView::canShowLogLine( LineNumber line ) const
{
    return rowShowing( line ).has_value();
}

void LogTableView::showLogLine( LineNumber line )
{
    const auto row = rowShowing( line );
    if ( !row ) {
        return;
    }
    scrollTo( model_->index( *row, 0 ), QAbstractItemView::PositionAtCenter );
    selectRow( *row );
}

QItemSelectionModel::SelectionFlags LogTableView::selectionCommand( const QModelIndex& index,
                                                                    const QEvent* event ) const
{
    // Without an event this view selects a Row itself: Go to line, a
    // plugin's go-to, a Find, Ctrl+Home. QTableView would read the keyboard
    // modifiers Qt last saw: with a Ctrl left from a shortcut no Row ended up
    // selected, with a Shift every Row from the anchor to it.
    if ( event == nullptr ) {
        return QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows;
    }
    return QTableView::selectionCommand( index, event );
}

void LogTableView::showLogLinePortion( LineNumber line, LinesCount, LineColumn, LineLength )
{
    showLogLine( line );
}

OptionalLineNumber LogTableView::logLineAt( const QPoint& pos ) const
{
    const auto index = indexAt( pos );
    if ( !model_ || !index.isValid() ) {
        return std::nullopt;
    }
    return rows_->logLineAt( index.row() );
}

TableViewSelection LogTableView::selection() const
{
    auto selection = state_.selection;
    std::vector<int> rows;
    if ( model_ && selectionModel() ) {
        const auto indexes = selectionModel()->selectedRows();
        rows.reserve( static_cast<size_t>( indexes.size() ) );
        for ( const auto& index : indexes ) {
            rows.push_back( index.row() );
        }
        // In the order shown, not the order they were selected in.
        std::ranges::sort( rows );
    }
    selection.setRows( std::move( rows ) );
    return selection;
}

QString LogTableView::selectedText() const
{
    return model_ ? selection().selectedText( *model_ ) : QString{};
}

logsquirl::vector<LineNumber> LogTableView::selectedLogLines() const
{
    return selection().selectedLogLines( *rows_ );
}

logsquirl::vector<LineNumber> LogTableView::selectedLogLines( LinesCount limit ) const
{
    logsquirl::vector<LineNumber> lines;
    if ( !model_ || !selectionModel() || limit.get() == 0 ) {
        return lines;
    }
    // The selected rows from the selection's ranges, in order: never every
    // row of a huge selection, as selectedRows() would list them (#663).
    std::vector<std::pair<int, int>> ranges;
    for ( const auto& range : selectionModel()->selection() ) {
        ranges.emplace_back( range.top(), range.bottom() );
    }
    std::ranges::sort( ranges );
    int next = 0;
    for ( const auto& [ top, bottom ] : ranges ) {
        for ( auto row = std::max( top, next ); row <= bottom; ++row ) {
            lines.push_back( rows_->logLineAt( row ) );
            if ( lines.size() == limit.get() ) {
                return lines;
            }
        }
        next = std::max( next, bottom + 1 );
    }
    return lines;
}

// A new Row selection: tell the holder the Log Line now selected.
void LogTableView::rowSelectionChanged()
{
    if ( !model_ ) {
        return;
    }

    const auto lines = selectedLogLines();
    if ( lines.empty() ) {
        return;
    }

    Q_EMIT newSelection( lines.front(), 1_lcount, 0_lcol, 0_length );

    updateOverview();
}

bool LogTableView::handlesMouse() const
{
    return active_ && model_;
}

void LogTableView::showInCellSelection()
{
    viewport()->update();
}

void LogTableView::mousePressEvent( QMouseEvent* event )
{
    if ( handlesMouse() ) {
        Q_EMIT activity();
    }

    if ( handlesMouse() && event->button() == Qt::LeftButton ) {
        const auto index = indexAt( event->pos() );
        if ( index.isValid() ) {
            const int charPos = charAtX( index, event->pos().x() );

            // Shift-click extends the existing selection within its cell,
            // any other click starts a new one
            const bool extended
                = ( event->modifiers() & Qt::ShiftModifier )
                  && state_.selection.extendInCell( index.row(), index.column(), charPos );
            if ( !extended ) {
                state_.selection.startInCell( index.row(), index.column(), charPos );
            }
            selectionDragging_ = true;
            showInCellSelection();
        }
    }

    // QTableView selects the Row too
    QTableView::mousePressEvent( event );
}

void LogTableView::mouseMoveEvent( QMouseEvent* event )
{
    if ( handlesMouse() ) {
        const auto index = indexAt( event->pos() );

        // Hover highlight
        const int newHoverRow = index.isValid() ? index.row() : -1;
        if ( newHoverRow != state_.hoverRow ) {
            const int oldHoverRow = std::exchange( state_.hoverRow, newHoverRow );
            updateRow( oldHoverRow );
            updateRow( state_.hoverRow );
        }

        // Drag to extend the in-cell selection, within the same cell only
        if ( selectionDragging_ && index.isValid()
             && state_.selection.extendInCell( index.row(), index.column(),
                                               charAtX( index, event->pos().x() ) ) ) {
            showInCellSelection();
        }
    }

    QTableView::mouseMoveEvent( event );
}

void LogTableView::mouseReleaseEvent( QMouseEvent* event )
{
    if ( handlesMouse() && event->button() == Qt::LeftButton && selectionDragging_ ) {
        selectionDragging_ = false;
        // A click without a drag selects no characters
        if ( !state_.selection.hasInCellSelection() ) {
            state_.selection.clearInCell();
            showInCellSelection();
        }
    }

    QTableView::mouseReleaseEvent( event );
}

void LogTableView::mouseDoubleClickEvent( QMouseEvent* event )
{
    if ( handlesMouse() && event->button() == Qt::LeftButton ) {
        const auto index = indexAt( event->pos() );
        if ( index.isValid() ) {
            selectWordAt( index, characterAtX( index, event->pos().x() ) );
            // Consumed, to prevent default editing
            return;
        }
    }

    QTableView::mouseDoubleClickEvent( event );
}

bool LogTableView::viewportEvent( QEvent* event )
{
    if ( event->type() == QEvent::Resize ) {
        stretchLastColumn();
        updateOverview();
    }
    else if ( event->type() == QEvent::Leave && handlesMouse() && state_.hoverRow >= 0 ) {
        const int oldHoverRow = std::exchange( state_.hoverRow, -1 );
        updateRow( oldHoverRow );
    }

    return QTableView::viewportEvent( event );
}

// QTableView tells the accessibility clients of every selection and every
// current Row. On macOS, Qt answers that by building an accessibility element
// for every Row anew, seconds for a Log File of millions of Log Lines, and
// every view keeps the Table View on its Log Line, so every click in any view
// paid for it. Both go to QAbstractItemView, which repaints, and skip the
// events.
void LogTableView::selectionChanged( const QItemSelection& selected,
                                     const QItemSelection& deselected )
{
    // Skipping QTableView is the point (see above).
    QAbstractItemView::selectionChanged( selected, // NOLINT(bugprone-parent-virtual-call)
                                         deselected );
}

void LogTableView::currentChanged( const QModelIndex& current, const QModelIndex& previous )
{
    // Skipping QTableView is the point (see above).
    QAbstractItemView::currentChanged( current, // NOLINT(bugprone-parent-virtual-call)
                                       previous );
}

void LogTableView::keyPressEvent( QKeyEvent* event )
{
    if ( active_ ) {
        Q_EMIT activity();

        if ( event->matches( QKeySequence::Copy ) ) {
            copySelection();
            return;
        }
        // Esc stops a sort under way, the Rows staying as they are; not a
        // merge of appended Log Lines, which keeps the Sort Order.
        if ( event->key() == Qt::Key_Escape && sorting_ && !merging_ ) {
            stopSorting();
            return;
        }
        // 'm' to mark/unmark lines (same as text view)
        if ( event->key() == Qt::Key_M && event->modifiers() == Qt::NoModifier ) {
            markSelection();
            return;
        }
        // Ctrl+Home = jump to first row, Ctrl+End = jump to last row
        if ( event->key() == Qt::Key_Home && event->modifiers() == Qt::ControlModifier ) {
            if ( model_ && model_->rowCount() > 0 ) {
                scrollToTop();
                leaveFollowAwayFromBottom( verticalScrollBar()->value() );
                selectRow( 0 );
            }
            return;
        }
        if ( event->key() == Qt::Key_End && event->modifiers() == Qt::ControlModifier ) {
            if ( model_ && model_->rowCount() > 0 ) {
                scrollToBottom();
                selectRow( model_->rowCount() - 1 );
            }
            return;
        }
    }

    // Page Up, the arrow keys and Home may move the Rows; a key that moves
    // nothing, Shift alone among them, leaves follow as it is.
    const int before = verticalScrollBar()->value();
    QTableView::keyPressEvent( event );
    if ( verticalScrollBar()->value() != before ) {
        leaveFollowAwayFromBottom( verticalScrollBar()->value() );
    }
}

void LogTableView::paintEvent( QPaintEvent* event )
{
    const auto paintPass = delegate_->paintPass();
    QTableView::paintEvent( event );
}

void LogTableView::updateRow( int row )
{
    // A Row scrolled out of sight lies outside the viewport, and nothing of
    // it is repainted.
    if ( row >= 0 ) {
        viewport()->update(
            QRect( 0, rowViewportPosition( row ), viewport()->width(), rowHeight( row ) ) );
    }
}

int LogTableView::charAtX( const QModelIndex& index, int pixelX ) const
{
    return LogTableHighlightDelegate::charIndexAtX( index.data( Qt::DisplayRole ).toString(),
                                                    QFontMetrics( font() ),
                                                    visualRect( index ).left(), pixelX );
}

int LogTableView::characterAtX( const QModelIndex& index, int pixelX ) const
{
    return LogTableHighlightDelegate::characterAtX( index.data( Qt::DisplayRole ).toString(),
                                                    QFontMetrics( font() ),
                                                    visualRect( index ).left(), pixelX );
}

// Select the word holding the character at charPos in a cell, as the Text
// View does; a character right of the text counts as the last one.
void LogTableView::selectWordAt( const QModelIndex& index, int charPos )
{
    const auto cellText = index.data( Qt::DisplayRole ).toString();
    if ( cellText.isEmpty() ) {
        return;
    }

    const auto word
        = wordAt( cellText, std::min( charPos, static_cast<int>( cellText.size() ) - 1 ) );
    if ( !word ) {
        return;
    }

    state_.selection.selectInCell( index.row(), index.column(), word->first, word->second );
    showInCellSelection();
}

void LogTableView::showContextMenu( const QPoint& pos )
{
    // Chosen entries may destroy the Table View, and the menu with it.
    QPointer<QMenu> menu = createContextMenu( pos ).release();
    menu->exec( viewport()->mapToGlobal( pos ) );
    delete menu;
}

void LogTableView::showHeaderContextMenu( const QPoint& pos )
{
    if ( !model_ ) {
        return;
    }
    const auto* header = horizontalHeader();
    // Chosen entries may destroy the Table View, and the menu with it.
    QPointer<QMenu> menu = createHeaderMenu( header->logicalIndexAt( pos ) ).release();
    menu->exec( header->mapToGlobal( pos ) );
    delete menu;
}

std::unique_ptr<QMenu> LogTableView::createHeaderMenu( int column )
{
    auto menu = std::make_unique<QMenu>( this );
    if ( !model_ ) {
        return menu;
    }
    addMatchesOnlyEntry( *menu );
    menu->addSeparator();
    addCountValuesEntry( *menu, column );
    menu->addSeparator();
    addColumnEntries( *menu );
    menu->addSeparator();
    addResetColumnsEntry( *menu );
    return menu;
}

// Matches Only, checked while it is on; without a Search to narrow to, only
// an entry that is on can be switched (off).
void LogTableView::addMatchesOnlyEntry( QMenu& menu )
{
    auto* entry = menu.addAction( tr( "Matches Only" ) );
    entry->setCheckable( true );
    entry->setChecked( matchesOnly_ );
    entry->setEnabled( matchesOnly_ || hasSearchToNarrowTo() );
    connect( entry, &QAction::toggled, this, &LogTableView::setMatchesOnly );
}

// Count values counts the field of the column, wherever the layout shows it.
void LogTableView::addCountValuesEntry( QMenu& menu, int column )
{
    const auto fieldName = model_->headerData( column, Qt::Horizontal ).toString();
    // The elapsed time is no field of the Log Format: there is nothing to count.
    if ( fieldName.isEmpty() || model_->isElapsedColumn( column ) ) {
        return;
    }
    auto* count = menu.addAction( tr( "Count values" ) );
    connect( count, &QAction::triggered, this,
             [ this, fieldName ] { Q_EMIT countValuesRequested( fieldName ); } );
}

// Every column with a check mark, in the shown order; one column always
// stays shown, so the last checked entry is disabled.
void LogTableView::addColumnEntries( QMenu& menu )
{
    const auto layout = columnLayout();
    const bool oneShown = layout.shownColumns().size() == 1;
    for ( const auto column : layout.order ) {
        auto* entry = menu.addAction( model_->headerData( column, Qt::Horizontal ).toString() );
        entry->setCheckable( true );
        entry->setChecked( !layout.isHidden( column ) );
        entry->setEnabled( !( oneShown && entry->isChecked() ) );
        connect( entry, &QAction::toggled, this,
                 [ this, column ]( bool shown ) { setColumnShown( column, shown ); } );
    }
}

void LogTableView::addResetColumnsEntry( QMenu& menu )
{
    auto* reset = menu.addAction( tr( "Reset columns" ) );
    connect( reset, &QAction::triggered, this, &LogTableView::resetColumns );
}

void LogTableView::setColumnShown( int column, bool shown )
{
    if ( !model_ || column < 0 || column >= model_->columnCount()
         || isColumnHidden( column ) == !shown ) {
        return;
    }
    // One column always stays shown.
    if ( !shown && columnLayout().shownColumns().size() <= 1 ) {
        return;
    }
    if ( !shown ) {
        // The column's width is kept for when it is shown again: a hidden
        // column's section is 0 wide.
        saveColumnLayout();
    }
    {
        const ApplyingLayout applying( *this );
        setColumnHidden( column, !shown );
        stretchLastColumn();
    }
    saveColumnLayout();
}

void LogTableView::valueNamesShownSet( bool shown )
{
    valueNamesShown_ = shown;
}

std::unique_ptr<QMenu> LogTableView::createContextMenu( const QPoint& pos )
{
    const auto currentSelection = selection();

    PresentationMenu::Report report;
    report.selectedLogLines = currentSelection.selectedLogLines( *rows_ );
    report.textWithinLogLine = currentSelection.hasInCellSelection();
    if ( model_ && ( report.textWithinLogLine || report.selectedLogLines.size() == 1 ) ) {
        report.selectedText = currentSelection.selectedText( *model_ );
    }
    report.logLineUnderCursor = logLineAt( pos );
    report.hasUnmarkedLogLines
        = std::any_of( report.selectedLogLines.begin(), report.selectedLogLines.end(),
                       [ this ]( LineNumber line ) {
                           return !rows_->lineType( state_.currentSearch, line )
                                       .testFlag( AbstractLogData::LineTypeFlags::Mark );
                       } );
    report.colorLabels = state_.colorLabelWords();
    report.valueNamesSwitchedOn = valueNamesShown_;

    PresentationMenu::Entries entries;
    entries.highlightersChange = [ this ]() { Q_EMIT highlightersChange(); };
    entries.showValueNames = [ this ]( bool shown ) { Q_EMIT showValueNamesRequested( shown ); };
    entries.valueNamesChange = [ this ]() { Q_EMIT valueNamesChange(); };
    entries.editValueNames = [ this ]() { Q_EMIT editValueNamesRequested(); };
    entries.addColorLabel = [ this ]( size_t label ) { Q_EMIT addColorLabel( label ); };
    entries.clearColorLabels = [ this ]() { Q_EMIT clearColorLabels(); };
    entries.mark = [ this ]() { markSelection(); };
    entries.copy = [ this ]() { copySelection(); };
    entries.copyWithLineNumbers = [ this ]() { copySelectionWithLineNumbers(); };
    entries.sendToScratchpad = [ this ]() { Q_EMIT sendSelectionToScratchpad(); };
    entries.replaceScratchpad = [ this ]() { Q_EMIT replaceScratchpadWithSelection(); };
    entries.findNext = [ this ]() { findSelected( true ); };
    entries.findPrevious = [ this ]() { findSelected( false ); };
    entries.replaceSearch = [ this ]() { Q_EMIT replaceSearch( selectedText() ); };
    entries.addToSearch = [ this ]() { Q_EMIT addToSearch( selectedText() ); };
    entries.excludeFromSearch = [ this ]() { Q_EMIT excludeFromSearch( selectedText() ); };
    // The cell under the cursor, when it shows a value of a field: the
    // Search narrowed to the Log Lines whose field has it (#798). The
    // elapsed time is no field, a Log Line the Log Format does not parse has
    // none (its last cell shows it whole), and a column whose name a Field
    // Term cannot write is not offered.
    if ( const auto cell = indexAt( pos ); model_ && cell.isValid()
                                           && !model_->isElapsedColumn( cell.column() )
                                           && model_->rowMatchesFormat( cell.row() ) ) {
        const auto value = cell.data( Qt::DisplayRole ).toString();
        const auto column = model_->columnName( cell.column() );
        if ( !value.isEmpty() && isFieldName( column ) ) {
            report.columnUnderCursor = column;
            entries.searchValueInColumn
                = [ this, column, value ]() { Q_EMIT searchValueInColumn( column, value ); };
        }
    }
    entries.setSearchStart = [ this ]( LineNumber logLine ) {
        const auto end = state_.searchEnd.value_or(
            LineNumber( logData_ != nullptr ? logData_->getNbLine().get() : 0 ) );
        Q_EMIT changeSearchLimits( logLine, end );
    };
    // The end is the Log Line after the last one searched.
    entries.setSearchEnd = [ this ]( LineNumber logLine ) {
        Q_EMIT changeSearchLimits( state_.searchStart, logLine + 1_lcount );
    };
    entries.clearSearchLimits = [ this ]() { Q_EMIT clearSearchLimits(); };
    entries.saveSplitterPosition = [ this ]() { Q_EMIT saveDefaultSplitterSizes(); };
    entries.saveToFile = [ this ]() { saveToFile(); };
    entries.saveSelectedToFile = [ this ]() { saveSelectedToFile(); };
    if ( model_ && format_ ) {
        entries.exportAsCsv = [ this ]() { exportAsCsv(); };
    }
    // The Rows the menu opens on, and the characters selected in a cell
    // (#859).
    entries.plugins = pluginContextMenuEntries(
        *this, pluginContextMenu_, logsquirl::plugins::PluginLogView::Table,
        report.selectedLogLines,
        report.textWithinLogLine && model_ ? std::optional( report.selectedText ) : std::nullopt );

    return PresentationMenu::create( this, report, entries );
}

void LogTableView::setPluginContextMenu( PluginContextMenuSource source )
{
    pluginContextMenu_ = std::move( source );
}

void LogTableView::findSelected( bool forward )
{
    const auto inCell = state_.selection.inCell();
    if ( !model_ || !logData_ || !state_.selection.hasInCellSelection() || !inCell ) {
        return;
    }

    // The search starts from the Row holding the selected characters; which
    // Rows are selected is left as it is.
    selectionModel()->setCurrentIndex( model_->index( inCell->row, inCell->column ),
                                       QItemSelectionModel::NoUpdate );

    // What AbstractLogView::findNextSelected() does: the QuickFind bar takes
    // the pattern and the direction and runs the search in the view that has
    // the focus, which this one takes first.
    setFocus( Qt::OtherFocusReason );
    Q_EMIT changeQuickFind( selectedText(),
                            forward ? QuickFindMux::Forward : QuickFindMux::Backward );
    Q_EMIT searchNext();
}

Selection LogTableView::quickFindStart() const
{
    Selection from;
    const auto current = currentIndex();
    if ( !model_ || !current.isValid() ) {
        return from;
    }

    const auto logLine = rows_->logLineAt( current.row() );
    const auto inCell = state_.selection.inCell();
    if ( inCell && state_.selection.hasInCellSelection() && inCell->row == current.row() ) {
        const auto cells = cellsInLogLine( inCell->row );
        const auto* span = cells ? cells->spanOf( inCell->column ) : nullptr;
        if ( cells && span ) {
            const auto start = std::min( inCell->startChar, inCell->endChar );
            const auto end = std::min( std::max( inCell->startChar, inCell->endChar ),
                                       span->end - span->start );
            if ( start < end ) {
                from.selectPortion( logLine,
                                    LineColumn{ cells->displayColumnOf( span->start + start ) },
                                    LineColumn{ cells->displayColumnOf( span->start + end ) - 1 } );
                return from;
            }
        }
    }

    from.selectLine( logLine );
    return from;
}

std::optional<LogTableView::CellsInLogLine> LogTableView::cellsInLogLine( int row ) const
{
    auto spans = model_->columnSpans( row );
    if ( !spans ) {
        return std::nullopt;
    }
    const auto rawLine
        = model_->index( row, 0 ).data( LogFormatTableModel::RawLineRole ).toString();

    // QuickFind reads the Log Line as the Log File expands it: with its tabs
    // expanded, or as it is when the Log File expands none.
    auto displayColumns = rawToDisplayColumns( rawLine );
    const auto expandedLength = logData_->getExpandedLineString( rows_->logLineAt( row ) ).size();
    if ( expandedLength != displayColumns.back() ) {
        std::iota( displayColumns.begin(), displayColumns.end(), 0 );
    }
    return CellsInLogLine{ std::move( *spans ), std::move( displayColumns ) };
}

void LogTableView::searchUsing( QuickFindSearch search )
{
    if ( model_ && logData_ ) {
        ( quickFind_.get()->*search )( quickFindStart(), state_.quickFindPattern->getMatcher() );
    }
}

void LogTableView::searchForward()
{
    searchUsing( &QuickFind::searchForward );
}

void LogTableView::searchBackward()
{
    searchUsing( &QuickFind::searchBackward );
}

void LogTableView::incrementallySearchForward()
{
    searchUsing( &QuickFind::incrementallySearchForward );
}

void LogTableView::incrementallySearchBackward()
{
    searchUsing( &QuickFind::incrementallySearchBackward );
}

void LogTableView::incrementalSearchStop()
{
    // The Row of the match stays selected; without one, the Row the search
    // started from still is.
    quickFind_->incrementalSearchStop();
}

void LogTableView::incrementalSearchAbort()
{
    const auto initial = quickFind_->incrementalSearchAbort();
    if ( const auto line = initial.selectedLine() ) {
        state_.selection.clearInCell();
        showInCellSelection();
        showLogLine( *line );
    }
    // As the Text View does: the QuickFind bar forgets the pattern.
    Q_EMIT changeQuickFind( "", QuickFindMux::Forward );
}

void LogTableView::showQuickFindResult( bool hasMatch, const Portion& logLinePortion )
{
    if ( !hasMatch || !logLinePortion.isValid() || !model_ ) {
        return;
    }

    const auto row = rows_->rowOf( logLinePortion.line() );
    if ( !row ) {
        return;
    }

    state_.selection.clearInCell();
    if ( const auto cells = cellsInLogLine( *row ) ) {
        selectCellHolding( *row, *cells, logLinePortion );
    }
    else {
        // A JSON or logfmt Log Format places its fields nowhere in the Log
        // Line: the first cell the pattern matches holds the match.
        const auto matcher = state_.quickFindPattern->getMatcher();
        for ( int column = 0; column < model_->columnCount(); ++column ) {
            if ( isColumnHidden( column ) ) {
                continue;
            }
            const auto cellText = model_->index( *row, column ).data( Qt::DisplayRole ).toString();
            if ( matcher.isLineMatching( cellText ) ) {
                const auto [ start, end ] = matcher.getLastMatch();
                state_.selection.selectInCell( *row, column, static_cast<int>( start.get() ),
                                               static_cast<int>( end.get() ) + 1 );
                break;
            }
        }
    }
    showInCellSelection();

    showLogLine( logLinePortion.line() );
}

void LogTableView::selectCellHolding( int row, const CellsInLogLine& cells,
                                      const Portion& logLinePortion )
{
    const auto matchStart = logLinePortion.startColumn().get<int>();
    const auto matchEnd = logLinePortion.endColumn().get<int>() + 1;
    for ( int column = 0; column < model_->columnCount(); ++column ) {
        const auto* span = cells.spanOf( column );
        if ( span == nullptr || isColumnHidden( column )
             || cells.displayColumnOf( span->start ) > matchStart
             || matchEnd > cells.displayColumnOf( span->end ) ) {
            continue;
        }
        // The characters of the cell the match covers: a match beginning or
        // ending inside a tab's expansion covers the tab.
        auto start = span->start;
        while ( start + 1 < span->end && cells.displayColumnOf( start + 1 ) <= matchStart ) {
            ++start;
        }
        auto end = start + 1;
        while ( end < span->end && cells.displayColumnOf( end ) < matchEnd ) {
            ++end;
        }
        state_.selection.selectInCell( row, column, start - span->start, end - span->start );
        return;
    }
}

// Copy the selected text: the characters selected inside a cell, or else the
// selected Rows with their cells separated by tabs. Copied as the Text View
// copies (sendSelectionToClipboard).
void LogTableView::copySelection()
{
    sendSelectionToClipboard( [ this ] { return selectedText(); } );
}

// Copy the selected Rows with their line numbers prepended.
void LogTableView::copySelectionWithLineNumbers()
{
    if ( !model_ ) {
        return;
    }

    sendSelectionToClipboard( [ this ] {
        const auto lines = selectedLogLines();

        QStringList copied;
        copied.reserve( static_cast<qsizetype>( lines.size() ) );
        const int colCount = model_->columnCount();

        for ( const auto& line : lines ) {
            const auto row = rows_->rowOf( line ).value_or( -1 );
            QStringList cells;
            cells.reserve( colCount );
            for ( int c = 0; c < colCount; ++c ) {
                cells << model_->index( row, c ).data( Qt::DisplayRole ).toString();
            }
            // 1-based line number
            copied << QString( "%1\t%2" ).arg( line.get() + 1 ).arg( cells.join( '\t' ) );
        }

        return copied.join( '\n' );
    } );
}

void LogTableView::saveToFile()
{
    if ( !model_ || !logData_ ) {
        return;
    }

    const auto filename = QFileDialog::getSaveFileName( this, "Save content" );
    if ( filename.isEmpty() ) {
        return;
    }

    // The save writes positions [0, number of Rows): position n is the
    // Log Line of Row n.
    const auto end = LineNumber( static_cast<uint64_t>( model_->rowCount() ) );
    auto readLines = [ logFile = logData_, rows = rows_ ]( LineNumber first, LinesCount count ) {
        logsquirl::vector<QString> text;
        text.reserve( static_cast<size_t>( count.get() ) );
        for ( auto position = first.get(); position < first.get() + count.get(); ++position ) {
            text.push_back(
                logFile->getLineString( rows->logLineAt( static_cast<int>( position ) ) ) );
        }
        return text;
    };

    saveLinesWithProgress( this, filename, std::move( readLines ), 0_lnum, end,
                           logData_->getDisplayEncoding() );
}

void LogTableView::saveSelectedToFile()
{
    if ( selectedLogLines().empty() ) {
        return;
    }

    const auto filename = QFileDialog::getSaveFileName( this, "Save content" );
    if ( !filename.isEmpty() ) {
        saveSelectedTo( filename );
    }
}

void LogTableView::saveSelectedTo( const QString& filename )
{
    auto lines = selectedLogLines();
    if ( !logData_ || lines.empty() ) {
        return;
    }

    std::sort( lines.begin(), lines.end() );
    lines.erase( std::unique( lines.begin(), lines.end() ), lines.end() );

    // The save writes positions [0, number of selected Log Lines): position n
    // is the n-th selected Log Line.
    const auto end = LineNumber( static_cast<uint64_t>( lines.size() ) );
    auto readLines = [ logFile = logData_, lines ]( LineNumber first, LinesCount count ) {
        logsquirl::vector<QString> text;
        text.reserve( static_cast<size_t>( count.get() ) );
        for ( auto position = first.get(); position < first.get() + count.get(); ++position ) {
            text.push_back( logFile->getLineString( lines[ static_cast<size_t>( position ) ] ) );
        }
        return text;
    };

    saveLinesWithProgress( this, filename, std::move( readLines ), 0_lnum, end,
                           logData_->getDisplayEncoding() );
}

void LogTableView::setLogFilePath( const QString& path )
{
    logFilePath_ = path;
}

std::vector<CsvColumn> LogTableView::csvColumns() const
{
    std::vector<CsvColumn> columns{ CsvColumn::lineNumber( tr( "Line" ) ) };
    if ( format_ ) {
        const auto tableColumns = CsvColumn::ofTable( *format_, columnLayout() );
        columns.insert( columns.end(), tableColumns.begin(), tableColumns.end() );
    }
    return columns;
}

CsvExportDialog::Setup LogTableView::csvExportSetup() const
{
    CsvExportDialog::Setup setup;
    setup.hasSelection = !selectedLogLines().empty();
    setup.columns = csvDialogColumns( csvColumns(), 1 );
    if ( !logFilePath_.isEmpty() ) {
        setup.proposedFileName = logFilePath_ + QStringLiteral( ".csv" );
    }
    return setup;
}

void LogTableView::exportAsCsv()
{
    if ( !model_ || !format_ || !logData_ ) {
        return;
    }
    if ( const auto choices = CsvExportDialog::ask( this, csvExportSetup() ) ) {
        exportCsvTo( *choices );
    }
}

void LogTableView::exportCsvTo( const CsvExportDialog::Choices& choices )
{
    if ( !model_ || !format_ || !logData_ || choices.fileName.isEmpty()
         || choices.columns.empty() ) {
        return;
    }

    // The Log Lines are copied here, on the UI thread: the export reads them
    // off it.
    CsvExport csvExport;
    if ( choices.selectedRowsOnly ) {
        // In the order shown, as selectedLogLines() lists them.
        csvExport.logLines = selectedLogLines();
    }
    else {
        const auto rowCount = model_->rowCount();
        csvExport.logLines.reserve( static_cast<size_t>( rowCount ) );
        for ( int row = 0; row < rowCount; ++row ) {
            csvExport.logLines.push_back( rows_->logLineAt( row ) );
        }
    }
    if ( csvExport.logLines.empty() ) {
        return;
    }

    applyCsvChoices( csvExport, choices, csvColumns() );
    csvExport.format = std::make_shared<const LogFormatDefinition>( *format_ );
    csvExport.modificationDate = modificationDate_;
    csvExport.logData = logData_;

    exportCsvWithProgress( this, choices.fileName, std::move( csvExport ) );
}

// Mark or unmark the Log Lines of the selected Rows.
void LogTableView::markSelection()
{
    const auto lines = selectedLogLines();
    if ( lines.empty() ) {
        return;
    }

    Q_EMIT markLines( lines );

    // Repaint so mark colors update
    viewport()->update();
}

ColumnLayout LogTableView::columnLayout() const
{
    ColumnLayout layout;
    if ( !model_ ) {
        return layout;
    }
    const auto* header = horizontalHeader();
    const int columnCount = model_->columnCount();
    const auto count = static_cast<size_t>( columnCount );
    layout.order.reserve( count );
    layout.hidden.assign( count, false );
    layout.widths.assign( count, 0 );
    for ( int visual = 0; visual < columnCount; ++visual ) {
        layout.order.push_back( header->logicalIndex( visual ) );
    }
    for ( int column = 0; column < columnCount; ++column ) {
        const auto index = static_cast<size_t>( column );
        layout.hidden[ index ] = isColumnHidden( column );
        // A hidden column's section is 0 wide: its width is not known here.
        layout.widths[ index ] = header->sectionSize( column );
    }
    return layout;
}

QStringList LogTableView::columnNames() const
{
    QStringList names;
    if ( model_ ) {
        const int columnCount = model_->columnCount();
        names.reserve( columnCount );
        for ( int column = 0; column < columnCount; ++column ) {
            names << model_->headerData( column, Qt::Horizontal ).toString();
        }
    }
    return names;
}

void LogTableView::saveColumnLayout()
{
    if ( applyingColumnLayout_ || !format_ || !model_ ) {
        return;
    }
    storeColumnLayout( *format_, columnNames(), columnLayout() );
}

bool LogTableView::applySavedColumnLayout()
{
    if ( !format_ || !model_ ) {
        return false;
    }
    const auto saved = loadColumnLayout( *format_, columnNames() );
    if ( !saved ) {
        return false;
    }
    applyColumnLayout( *saved );
    return true;
}

void LogTableView::applyColumnLayout( const ColumnLayout& layout )
{
    if ( !model_ || layout.columnCount() != model_->columnCount() ) {
        return;
    }
    const ApplyingLayout applying( *this );
    auto* header = horizontalHeader();
    const int columnCount = layout.columnCount();
    // The widths first: a column hidden afterwards keeps the width it was
    // given for when it is shown again.
    for ( int column = 0; column < columnCount; ++column ) {
        const int width = layout.widths[ static_cast<size_t>( column ) ];
        if ( width > 0 ) {
            setColumnWidth( column, width );
        }
    }
    // One column always stays shown.
    const bool leavesOneShown = !layout.shownColumns().empty();
    for ( int column = 0; column < columnCount; ++column ) {
        setColumnHidden( column, leavesOneShown && layout.isHidden( column ) );
    }
    for ( int visual = 0; visual < columnCount; ++visual ) {
        const int from = header->visualIndex( layout.order[ static_cast<size_t>( visual ) ] );
        if ( from != visual ) {
            header->moveSection( from, visual );
        }
    }
    stretchLastColumn();
}

void LogTableView::applyDefaultColumns()
{
    if ( !model_ ) {
        return;
    }
    auto layout = ColumnLayout::defaultsFor( model_->columnCount() );
    std::ranges::fill( layout.widths, StartingColumnWidth );
    applyColumnLayout( layout );
}

void LogTableView::resetColumns()
{
    if ( !model_ || !format_ ) {
        return;
    }
    const ApplyingLayout applying( *this );
    dropColumnLayout( *format_ );
    applyDefaultColumns();
    autoSizeColumns();
}

int LogTableView::lastShownColumn() const
{
    if ( !model_ ) {
        return -1;
    }
    const auto* header = horizontalHeader();
    for ( int visual = model_->columnCount() - 1; visual >= 0; --visual ) {
        const int column = header->logicalIndex( visual );
        if ( !isColumnHidden( column ) ) {
            return column;
        }
    }
    return -1;
}

// Stretch the column shown last to fill any remaining viewport space.
void LogTableView::stretchLastColumn()
{
    const int lastCol = lastShownColumn();
    if ( lastCol < 0 ) {
        return;
    }

    const ApplyingLayout applying( *this );
    const auto* header = horizontalHeader();
    const int colCount = model_->columnCount();
    int usedWidth = 0;
    for ( int i = 0; i < colCount; ++i ) {
        // A hidden column's section is 0 wide
        usedWidth += header->sectionSize( i );
    }
    const int viewportWidth = viewport()->width();
    if ( usedWidth < viewportWidth ) {
        const int currentLast = header->sectionSize( lastCol );
        setColumnWidth( lastCol, currentLast + ( viewportWidth - usedWidth ) );
    }
}

// Compute column widths by sampling rows from the model data.
// Measures actual text width with the view's font metrics to ensure no clipping.
void LogTableView::autoSizeColumns()
{
    if ( !model_ ) {
        return;
    }

    const int colCount = model_->columnCount();
    const int rowCount = model_->rowCount();
    if ( colCount <= 0 || rowCount <= 0 ) {
        return;
    }

    // Sample a small number of rows from the beginning of the file to find
    // the maximum text width per column.  We only read from the start because
    // those lines are already in the OS page cache (Format Recognition reads the
    // first 50).  Reading from the middle/end of a multi-GB file causes heavy
    // random I/O that freezes the UI.  The column widths are approximate —
    // the user can resize manually if needed.
    const int sampleRows = std::min( rowCount, 50 );
    const auto fm = fontMetrics();
    // The delegate's padding on both sides, plus a little margin so the
    // widest cell does not sit flush against the column edge.
    constexpr int cellMargin = 8;
    constexpr int cellPadding = 2 * LogTableHighlightDelegate::HorizontalTextPadding + cellMargin;

    QVector<int> maxWidths( colCount, 0 );

    // Start with header text widths as minimum
    for ( int col = 0; col < colCount; ++col ) {
        const auto headerText = model_->headerData( col, Qt::Horizontal ).toString();
        maxWidths[ col ] = fm.horizontalAdvance( headerText ) + cellPadding;
    }

    // Measure cell content widths from the first N rows
    for ( int row = 0; row < sampleRows; ++row ) {
        for ( int col = 0; col < colCount; ++col ) {
            const auto text = model_->index( row, col ).data( Qt::DisplayRole ).toString();
            if ( !text.isEmpty() ) {
                const int textWidth = fm.horizontalAdvance( text ) + cellPadding;
                if ( textWidth > maxWidths[ col ] ) {
                    maxWidths[ col ] = textWidth;
                }
            }
        }
    }

    // A hidden column takes its width for when it is shown again.
    const ApplyingLayout applying( *this );
    for ( int col = 0; col < colCount; ++col ) {
        setColumnWidth( col, maxWidths[ col ] );
    }

    stretchLastColumn();
}
