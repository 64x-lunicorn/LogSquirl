/*
 * Copyright (C) 2009, 2010, 2011, 2012, 2013, 2015 Nicolas Bonnefon
 * and other contributors
 *
 * This file is part of glogg.
 *
 * glogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * glogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with glogg.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Copyright (C) 2016 -- 2019 Anton Filimonov and other contributors
 *
 * This file is part of logsquirl.
 *
 * logsquirl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * logsquirl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with logsquirl.  If not, see <http://www.gnu.org/licenses/>.
 */

// This file implements the AbstractLogView base class.
// All of the drawing and event management common to the two views is
// implemented in this class. What differs between them is the LineMapping
// each is built with: which Log Line each position shows.

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <complex>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <qchar.h>
#include <qcolor.h>
#include <qscreen.h>
#include <utility>
#include <vector>

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFileDialog>
#include <QFontMetrics>
#include <QGestureEvent>
#include <QGridLayout>
#include <QHelpEvent>
#include <QInputDialog>
#include <QMenu>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPointer>
#include <QProgressDialog>
#include <QRect>
#include <QScrollBar>
#include <QShortcut>
#include <QStringView>
#include <QToolTip>
#include <QtCore>

#include "abstractlogview.h"
#include "containers.h"
#include "fontutils.h"
#include "highlightedmatch.h"
#include "linetypes.h"
#include "plaintext.h"
#include "presentationmenu.h"

#include "active_screen.h"
#include "chartvalueproposal.h"
#include "clipboard.h"
#include "configuration.h"
#include "highlighterset.h"
#include "highlightersmenu.h"
#include "linedecorator.h"
#include "log.h"
#include "overview.h"
#include "quickfind.h"
#include "quickfindpattern.h"
#include "regularexpressionpattern.h"
#include "savelinesdialog.h"
#include "shortcuts.h"
#include "theme.h"
#include "valuenamescollection.h"
#include "valueproposal.h"
#include "wordrule.h"
#include "wrappedstring.h"

#ifdef Q_OS_WIN
#pragma warning( disable : 4244 )
#endif

namespace {

// The margin geometry has one definition, in ViewportLayout. Hit testing, the
// scrollbars and painting all read it from there.
constexpr int SeparatorWidth = ViewportLayout::SeparatorWidth;
constexpr int BulletAreaWidth = ViewportLayout::BulletAreaWidth;
constexpr int ContentMarginWidth = ViewportLayout::ContentMarginWidth;
constexpr int LineNumberPadding = ViewportLayout::LineNumberPadding;

// The advance a column is painted with. Kept fractional: the text is painted
// by counting characters at FontUtils::uniformAsciiAdvance(), so a column width
// rounded to whole pixels would put the layout's columns where no character is
// drawn -- a fraction of a pixel per column, whole characters across a
// Viewport (#352).
double columnAdvance( const QFontMetrics& fm )
{
    if ( const auto uniformAdvance = FontUtils::uniformAsciiAdvance( fm ) ) {
        return std::max( static_cast<double>( *uniformAdvance ), 1.0 );
    }
    // No uniform advance: the font is not fixed-pitch after all, and counting
    // whole pixels is as close as this gets.
    return std::max( static_cast<double>( fm.horizontalAdvance( QStringLiteral( "m" ) ) ), 1.0 );
}

// Writes the number right-aligned in at least width characters, as
// QString( "%1" ).arg( number, width ) does, into text, whose buffer is reused
// from one Log Line to the next.
void formatLineNumber( QString& text, LineNumber::UnderlyingType number, int width )
{
    std::array<char16_t, std::numeric_limits<LineNumber::UnderlyingType>::digits10 + 1> digits{};
    int digitCount = 0;
    do {
        digits[ static_cast<size_t>( digitCount++ ) ] = static_cast<char16_t>( u'0' + number % 10 );
        number /= 10;
    } while ( number != 0 );

    const int size = std::max( width, digitCount );
    text.resize( size );
    auto* out = text.data();
    std::fill_n( out, size - digitCount, QChar( QChar::Space ) );
    for ( int i = 0; i < digitCount; ++i ) {
        out[ size - 1 - i ] = QChar( digits[ static_cast<size_t>( i ) ] );
    }
}

// The display columns each Named Value of a Log Line is drawn in.
logsquirl::vector<WholeRun> namedValueColumns( const logsquirl::valuenames::ShownLine& shown )
{
    const auto displayColumns = rawToDisplayColumns( shown.text() );
    logsquirl::vector<WholeRun> columns;
    columns.reserve( static_cast<size_t>( shown.namedValues().size() ) );
    for ( qsizetype index = 0; index < shown.namedValues().size(); ++index ) {
        columns.push_back(
            WholeRun{ displayColumns[ static_cast<size_t>( shown.shownStart( index ) ) ],
                      displayColumns[ static_cast<size_t>( shown.shownEnd( index ) ) ] } );
    }
    return columns;
}

// The raw ranges of the Named Values of a Log Line, which the Line Decorator
// colors whole.
logsquirl::vector<WholeRun> namedValueRuns( const logsquirl::valuenames::ShownLine& shown )
{
    logsquirl::vector<WholeRun> runs;
    runs.reserve( static_cast<size_t>( shown.namedValues().size() ) );
    for ( const auto& value : shown.namedValues() ) {
        runs.push_back(
            WholeRun{ static_cast<int>( value.start ), static_cast<int>( value.end() ) } );
    }
    return runs;
}

// The text a Log Line is shown as with the Named Values the namer gives it.
QString shownText( const logsquirl::valuenames::ValueNamer& namer, const QString& text )
{
    const auto namedValues = namer.namedValues( text );
    return namedValues.isEmpty() ? text : logsquirl::valuenames::shownLine( text, namedValues );
}

std::unique_ptr<QPainter> pixmapPainter( QPaintDevice* paintDevice, const QFont& font )
{
    auto painter = std::make_unique<QPainter>( paintDevice );
    // LOG_DEBUG << "font: " << viewport()->font().family().toStdString();
    // LOG_DEBUG << "font painter: " << painter->font().family().toStdString();

    painter->setFont( font );
    painter->setRenderHints( QPainter::Antialiasing | QPainter::TextAntialiasing );

    return painter;
}

QFontMetrics pixmapFontMetrics( const QFont& font )
{
    QPixmap pm{ 1, 1 };
    auto devicePainter = pixmapPainter( &pm, font );
    return devicePainter->fontMetrics();
}

class LineChunk {
public:
    LineChunk( LineColumn firstCol, LineColumn endCol, QColor foreColor, QColor backColor,
               bool underlined )
        : start_{ firstCol }
        , end_{ endCol }
        , foreColor_{ foreColor }
        , backColor_{ backColor }
        , underlined_{ underlined }
    {
    }

    LineColumn start() const
    {
        return start_;
    }
    LineColumn end() const
    {
        return end_;
    }

    LineLength size() const
    {
        auto length = end_.get() - start_.get() + 1;
        return length >= 0 ? LineLength{ length } : 0_length;
    }

    QColor foreColor() const
    {
        return foreColor_;
    }

    QColor backColor() const
    {
        return backColor_;
    }

    // Whether it shows a Named Value (#647).
    bool underlined() const
    {
        return underlined_;
    }

private:
    LineColumn start_ = {};
    LineColumn end_ = {};

    QColor foreColor_;
    QColor backColor_;
    bool underlined_ = false;
};

// Utility class for syntax colouring.
// It stores the chunks of line to draw
// each chunk having a different colour
class LineDrawer {
public:
    // underlinePen is what a chunk showing a Named Value is underlined with.
    LineDrawer( const QColor& backColor, const QPen& underlinePen )
        : backColor_( backColor )
        , underlinePen_( underlinePen )
    {
    }

    // Add a chunk of line using the given colours.
    // Both first_col and last_col are included
    // An empty chunk will be ignored.
    // the first column will be set to 0 if negative
    // The column are relative to the screen
    // An underlined chunk shows a Named Value.
    void addChunk( LineColumn firstCol, LineColumn lastCol, QColor fore, QColor back,
                   bool underlined = false )
    {
        // LOG_INFO << "addChunk " << firstCol.get() << " " << lastCol.get();
        const auto length = lastCol.get() - firstCol.get() + 1;

        if ( length > 0 ) {
            chunks_.emplace_back( firstCol, lastCol, fore, back, underlined );
        }

        // LOG_INFO << "added Chunk of  " << length;
    }

    LineColumn endColumn() const
    {
        return chunks_.empty() ? 0_lcol : chunks_.back().end();
    }

    bool empty() const
    {
        return chunks_.empty();
    }

    // Draw the current line of text using the given painter,
    // in the passed block (in pixels)
    // The line must be cut to fit on the screen.
    // Only its Visual Lines firstVisualLine up to firstVisualLine +
    // visualLineCount are drawn, the first of them at initialYPos.
    // leftExtraBackgroundPx is the an extra margin to start drawing
    // the coloured // background, going all the way to the element
    // left of the line looks better.
    // uniformAsciiAdvance is FontUtils::uniformAsciiAdvance() of the painter's
    // font, worked out once for all the Log Lines painted together.
    void draw( QPainter* painter, int initialXPos, int initialYPos, int lineWidth,
               const WrappedString& wrappedLines, size_t firstVisualLine, size_t visualLineCount,
               int leftExtraBackgroundPx, std::optional<qreal> uniformAsciiAdvance )
    {
        QFontMetrics fm = painter->fontMetrics();
        const int fontHeight = fm.height();
        const int fontAscent = fm.ascent();
        const size_t endVisualLine = firstVisualLine + visualLineCount;

        int xPos = initialXPos;
        int yPos = initialYPos;
        size_t visualLine = 0;
        // LOG_INFO << "drawing chunks " << chunks_.size();
        for ( const auto& chunk : chunks_ ) {
            // Draw each chunk
            // LOG_INFO << "draw chunk: " << chunk.start().get() << " " << chunk.size().get()
            //         << " empty w: " << wrappedLines.isEmpty();
            const auto& wrappedChunks = wrappedLines.mid( chunk.start(), chunk.size() );
            bool isFirstLine = true;
            for ( const auto& chunkText : wrappedChunks ) {
                if ( !isFirstLine ) {
                    xPos = initialXPos;
                    ++visualLine;
                    if ( visualLine > firstVisualLine ) {
                        yPos += fontHeight;
                    }
                }
                isFirstLine = false;

                if ( visualLine >= endVisualLine ) {
                    // The rest is below the Viewport.
                    return;
                }

                if ( chunkText.isEmpty() || visualLine < firstVisualLine ) {
                    continue;
                }

                auto chunkWidth = FontUtils::textWidth( fm, uniformAsciiAdvance, chunkText );
                if ( xPos == initialXPos ) {
                    // First chunk, we extend the left background a bit,
                    // it looks prettier.
                    painter->fillRect( xPos - leftExtraBackgroundPx, yPos,
                                       chunkWidth + leftExtraBackgroundPx, fontHeight,
                                       chunk.backColor() );
                }
                else {
                    // other chunks...
                    painter->fillRect( xPos, yPos, chunkWidth, fontHeight, chunk.backColor() );
                }

                painter->setPen( chunk.foreColor() );
                painter->drawText(
                    xPos, yPos + fontAscent,
                    QString::fromRawData( chunkText.data(), logsquirl::isize( chunkText ) ) );

                if ( chunk.underlined() ) {
                    // A fine dotted line just below the baseline: no
                    // background, which is the Highlighters', so it shows
                    // under any of them.
                    // Drawn on whole pixels: a dot on every other one.
                    const double underlineY
                        = yPos + std::min( fontAscent + 2, fontHeight - 1 ) + 0.5;
                    const bool antialiased = painter->testRenderHint( QPainter::Antialiasing );
                    painter->setRenderHint( QPainter::Antialiasing, false );
                    painter->setPen( underlinePen_ );
                    painter->drawLine( QPointF( xPos, underlineY ),
                                       QPointF( xPos + chunkWidth, underlineY ) );
                    painter->setRenderHint( QPainter::Antialiasing, antialiased );
                }

                xPos += chunkWidth;
            }
        }

        // Draw the empty block at the end of the line
        int blankWidth = lineWidth - xPos;

        if ( blankWidth > 0 && visualLine >= firstVisualLine )
            painter->fillRect( xPos, yPos, blankWidth, fontHeight, backColor_ );
    }

private:
    logsquirl::vector<LineChunk> chunks_;
    QColor backColor_;
    QPen underlinePen_;
};

} // namespace

void DigitsBuffer::reset()
{
    LOG_DEBUG << "DigitsBuffer::reset()";

    timer_.stop();
    digits_.clear();
}

void DigitsBuffer::add( char character )
{
    LOG_DEBUG << "DigitsBuffer::add()";

    digits_.append( QChar( character ) );
    timer_.start( DigitsTimeout, this );
}

LineNumber::UnderlyingType DigitsBuffer::content()
{
    const auto result = digits_.toULongLong();
    reset();

    return result;
}

bool DigitsBuffer::isEmpty() const
{
    return digits_.isEmpty();
}

void DigitsBuffer::timerEvent( QTimerEvent* event )
{
    if ( event->timerId() == timer_.timerId() ) {
        reset();
    }
    else {
        QObject::timerEvent( event );
    }
}

AbstractLogView::AbstractLogView( const AbstractLogData* newLogData,
                                  const QuickFindPattern* const quickFindPattern,
                                  bool initialTextWrap, QWidget* parent )
    : AbstractLogView( newLogData, std::make_unique<EveryLogLine>( newLogData ), quickFindPattern,
                       initialTextWrap, parent )
{
}

AbstractLogView::AbstractLogView( const AbstractLogData* newLogData,
                                  std::unique_ptr<const LineMapping> lines,
                                  const QuickFindPattern* const quickFindPattern,
                                  bool initialTextWrap, QWidget* parent )
    : QAbstractScrollArea( parent )
    , logData_( newLogData )
    , lines_( std::move( lines ) )
    , scrolling_( scrolledLines_, initialTextWrap )
    , searchEnd_( lines_->logLineCount().get() )
    , quickFindPattern_( quickFindPattern )
    , quickFind_(
          new QuickFind( [ this ]() { return lines_->quickFindLines(); },
                         [ this ]( LineNumber logLine ) { return lines_->shows( logLine ); } ) )
    , logFont_( parent ? parent->font() : QFont() )
    , pixmapFontMetrics_( pixmapFontMetrics( logFont_ ) )
{
    setViewport( nullptr );

    // The Decoration Setup is the one place that builds what the Line
    // Decorator needs. The settings that color Log Lines reach it through
    // setDecorationPolicy(), which whoever builds this view calls before it
    // is first painted and again whenever they change: this view derives no
    // Policy of its own. The QuickFind pattern outlives this view and is not
    // owned by the setup.
    decorationSetup_.setQuickFindPattern( quickFindPattern_ );
    decorationSetup_.setAnsiColors( Theme::active().ansiColors() );

    // Initialise char dimensions from the pixmap-based font metrics so that
    // updateScrollBars() computes sensible values even before the first
    // resizeEvent() (which calls updateDisplaySize()).
    charHeight_ = std::max( pixmapFontMetrics_.height(), 1 );
    charWidth_ = columnAdvance( pixmapFontMetrics_ );

    // Hovering
    setMouseTracking( true );

    // The text area cache holds a paint in the Theme's colors, the margins'
    // Tokens and the palette alike, and so does the pull-to-follow bar's; after
    // a Theme switch both are painted again. The Log Lines themselves are
    // unchanged, so nothing is expanded or wrapped again.
    Theme::whenApplied( this, [ this ] {
        // The Color Labels follow the Theme, and their colors were read when
        // the words were set, so they are read again here and every line is
        // decorated again with them (ADR-0006).
        decorationSetup_.setColorLabels( colorLabelWords_, colorLabelColors() );
        // So do the ANSI colors.
        decorationSetup_.setAnsiColors( Theme::active().ansiColors() );
        pullToFollowCache_.nb_columns_ = 0_length;
        updateDecorations();
        viewport()->update();
    } );

    connect( quickFindPattern_, SIGNAL( patternUpdated() ), this, SLOT( handlePatternUpdated() ) );
    connect( quickFind_, SIGNAL( notify( const QFNotification& ) ), this,
             SIGNAL( notifyQuickFind( const QFNotification& ) ) );
    connect( quickFind_, SIGNAL( clearNotification() ), this,
             SIGNAL( clearQuickFindNotification() ) );

    // Direct: QuickFind checked that the result's Log Line is displayed in the
    // same call, so the displayed lines cannot change before it is converted
    // to a position to scroll to.
    connect( quickFind_, &QuickFind::searchDone, this, &AbstractLogView::setQuickFindResult,
             Qt::DirectConnection );

    // Whether a pull hooked the elastic is said in the wheel turn's answer.
    connect( &scrolling_.elasticHook(), &ElasticHook::lengthChanged, this,
             qOverload<>( &AbstractLogView::repaint ) );

    // A step or a page up by the scrollbar leaves follow. Moving it to the
    // maximum it is already at changes no value, so scrollContentsBy() never
    // hears of it; scrolling still lands at the bottom Scroll Position.
    connect( verticalScrollBar(), &QAbstractSlider::actionTriggered, this, [ this ]( int action ) {
        const auto* scrollBar = verticalScrollBar();
        applyScroll( scrolling_.scrollBarActionTriggered(
            action == QAbstractSlider::SliderPageStepSub
                || action == QAbstractSlider::SliderSingleStepSub,
            scrollBar->sliderPosition(), scrollBar->value() ) );
    } );
    connect( verticalScrollBar(), &QAbstractSlider::sliderReleased, this, [ this ]() {
        const auto* scrollBar = verticalScrollBar();
        applyScroll(
            scrolling_.scrollBarReleased( scrollBar->sliderPosition(), scrollBar->value() ) );
    } );
}

LinesCount AbstractLogView::ScrolledLines::lineCount() const
{
    return view_.logData_->getNbLine();
}

QString AbstractLogView::ScrolledLines::lineText( LineNumber position ) const
{
    // Scrolling wraps the text shown: with its Value Names, while the view
    // shows them. Without, nothing but the read is done (#647).
    auto text = view_.logData_->getLineString( position );
    if ( const auto* namer = view_.shownValueNamer(); namer != nullptr ) {
        return shownText( *namer, text );
    }
    return text;
}

logsquirl::vector<QString> AbstractLogView::ScrolledLines::lineTexts( LineNumber first,
                                                                      LinesCount count ) const
{
    // Read together, as the Viewport reads them.
    auto texts = view_.logData_->getLines( first, count );
    if ( const auto* namer = view_.shownValueNamer(); namer != nullptr ) {
        for ( auto& text : texts ) {
            text = shownText( *namer, text );
        }
    }
    return texts;
}

ScrollingViewport AbstractLogView::ScrolledLines::viewport() const
{
    const auto* area = view_.viewport();
    return ScrollingViewport{ .charWidthPx = view_.charWidth_,
                              .charHeightPx = view_.charHeight_,
                              .widthPx = area->width(),
                              .heightPx = area->height(),
                              .lineNumbersVisible = view_.lineNumbersVisible_,
                              .largestDisplayLineNumber = view_.lines_->logLineCount().get() };
}

bool AbstractLogView::ScrolledLines::follows() const
{
    return view_.follow_;
}

AbstractLogView::~AbstractLogView()
{
    // Explicit cleanup: stop any in-flight QuickFind search before destruction. We must
    // delete the worker exactly once — even if stopSearch() throws — and never twice.
    if ( quickFind_ != nullptr ) {
        try {
            quickFind_->stopSearch();
        } catch ( const std::exception& e ) {
            LOG_ERROR << "Failed to stop search: " << e.what();
        } catch ( ... ) {
            LOG_ERROR << "Failed to stop search: unknown exception";
        }
        delete quickFind_;
        quickFind_ = nullptr;
    }
}

//
// Received events
//

void AbstractLogView::changeEvent( QEvent* changeEvent )
{
    QAbstractScrollArea::changeEvent( changeEvent );

    // Stop the timer if the widget becomes inactive
    if ( changeEvent->type() == QEvent::ActivationChange ) {
        if ( !isActiveWindow() )
            autoScrollTimer_.stop();
    }

    switch ( changeEvent->type() ) {
    case QEvent::ActivationChange:
    case QEvent::EnabledChange:
    case QEvent::PaletteChange:
        // The palette's colors are taken from another color group, or are
        // others: what was painted and decorated in the old ones is not kept.
        refresh( ViewportChange::Decorations );
        break;
    default:
        break;
    }
    viewport()->update();
}

void AbstractLogView::mousePressEvent( QMouseEvent* mouseEvent )
{
    // The Log Line clicked; positions stay within hit testing.
    const auto line = logLineAtY( mouseEvent->pos().y() );

    if ( mouseEvent->button() == Qt::LeftButton ) {
        // Invalidate our cache
        textAreaCache_.invalid_ = true;

        if ( line.has_value() && mouseEvent->modifiers() & Qt::ShiftModifier ) {
            selection_.selectRangeFromPrevious( *line );
            selectionCurrentEndPos_ = logLineFilePosAt( mouseEvent->pos() );
            Q_EMIT newSelection( *line, 1_lcount, 0_lcol, 0_length );
            update();
        }
        else if ( line.has_value() ) {
            if ( mouseEvent->pos().x() < viewportGeometry().bulletZoneWidthPx() ) {
                // Mark a line if it is clicked in the left margin
                // (only if click and release in the same area)
                markingClickInitiated_ = true;
                markingClickLine_ = line;
            }
            else {
                // Select the line, and start a selection
                selection_.selectLine( *line );
                Q_EMIT newSelection( *line, 1_lcount, 0_lcol, 0_length );

                // Remember the click in case we're starting a selection
                selectionStarted_ = true;
                selectionStartPos_ = logLineFilePosAt( mouseEvent->pos() );
                selectionCurrentEndPos_ = selectionStartPos_;
            }
        }
    }
    else if ( mouseEvent->button() == Qt::RightButton ) {
        const auto filePos = logLineFilePosAt( mouseEvent->pos() );

        if ( line.has_value()
             && !selection_.isPortionSelected( *line, filePos.column(), filePos.column() ) ) {
            selection_.selectLine( *line );
            Q_EMIT newSelection( *line, 1_lcount, 0_lcol, 0_length );
            textAreaCache_.invalid_ = true;
        }

        // Display the popup (blocking). Chosen entries may destroy the view,
        // and the menu with it.
        QPointer<QMenu> menu = createContextMenu( mouseEvent->pos() ).release();
        menu->exec( QCursor::pos( activeScreen( this ) ) );
        delete menu;
    }

    Q_EMIT activity();
}

void AbstractLogView::mouseMoveEvent( QMouseEvent* mouseEvent )
{
    // Selection implementation
    if ( selectionStarted_ ) {
        // Invalidate our cache
        textAreaCache_.invalid_ = true;

        const auto thisEndPos = logLineFilePosAt( mouseEvent->pos() );

        if ( thisEndPos != selectionCurrentEndPos_ ) {
            const auto lineNumber = thisEndPos.line();
            // Are we on a different line?
            if ( selectionStartPos_.line() != thisEndPos.line() ) {
                if ( thisEndPos.line() != selectionCurrentEndPos_.line() ) {
                    // This is a 'range' selection
                    selection_.selectRange( selectionStartPos_.line(), lineNumber );

                    Q_EMIT newSelection(
                        lineNumber, selection_.getSelectedLinesCount( *lines_ ),
                        0_lcol, // portion selection always starts from the first column
                        selectedTextLength() );

                    update();
                }
            }
            // So we are on the same line. Are we moving horizontaly?
            else if ( thisEndPos.column() != selectionCurrentEndPos_.column() ) {
                // This is a 'portion' selection
                selection_.selectPortion( lineNumber, selectionStartPos_.column(),
                                          thisEndPos.column() );
                auto selectionStr = getSelectedText();
                Q_EMIT newSelection( lineNumber, 1_lcount, selectionStartPos_.column(),
                                     LineLength( selectionStr.size() ) );
                update();
            }
            // On the same line, and moving vertically then
            else {
                // This is a 'line' selection
                selection_.selectLine( lineNumber );
                Q_EMIT newSelection( lineNumber, 1_lcount, 0_lcol, 0_length );
                update();
            }
            selectionCurrentEndPos_ = thisEndPos;
        }

        // Do we need to scroll while extending the selection?
        QRect visible = viewport()->rect();
        visible.setLeft( viewportGeometry().leftMarginPx() );
        if ( visible.contains( mouseEvent->pos() ) )
            autoScrollTimer_.stop();
        else if ( !autoScrollTimer_.isActive() )
            autoScrollTimer_.start( 100, this );
    }
    else {
        considerMouseHovering( mouseEvent->pos().x(), mouseEvent->pos().y() );
    }
}

void AbstractLogView::mouseReleaseEvent( QMouseEvent* mouseEvent )
{
    if ( markingClickInitiated_ ) {
        markingClickInitiated_ = false;
        const auto line = logLineAtY( mouseEvent->pos().y() );
        if ( line.has_value() && line == markingClickLine_ ) {
            // Invalidate our cache
            textAreaCache_.invalid_ = true;

            Q_EMIT markLines( { *line } );
        }
    }
    else {
        selectionStarted_ = false;
        if ( autoScrollTimer_.isActive() )
            autoScrollTimer_.stop();
        updateGlobalSelection();
    }
}

void AbstractLogView::mouseDoubleClickEvent( QMouseEvent* mouseEvent )
{
    if ( mouseEvent->button() == Qt::LeftButton ) {
        // Invalidate our cache
        textAreaCache_.invalid_ = true;

        const auto pos = logLineFilePosAt( mouseEvent->pos() );
        selectWordAtPosition( pos );
    }

    Q_EMIT activity();
}

void AbstractLogView::timerEvent( QTimerEvent* timerEvent )
{
    if ( timerEvent->timerId() == autoScrollTimer_.timerId() ) {
        QRect visible = viewport()->rect();
        visible.setLeft( viewportGeometry().leftMarginPx() );
        const QPoint globalPos = QCursor::pos( activeScreen( this ) );
        const QPoint pos = viewport()->mapFromGlobal( globalPos );
        QMouseEvent ev( QEvent::MouseMove, pos, globalPos, Qt::LeftButton, Qt::LeftButton,
                        Qt::NoModifier );
        mouseMoveEvent( &ev );
        int deltaX = qMax( pos.x() - visible.left(), visible.right() - pos.x() ) - visible.width();
        int deltaY = qMax( pos.y() - visible.top(), visible.bottom() - pos.y() ) - visible.height();
        int delta = qMax( deltaX, deltaY );

        if ( delta >= 0 ) {
            if ( delta < 7 )
                delta = 7;
            int timeout = 4900 / ( delta * delta );
            autoScrollTimer_.start( timeout, this );

            if ( deltaX > 0 )
                horizontalScrollBar()->triggerAction( pos.x() < visible.center().x()
                                                          ? QAbstractSlider::SliderSingleStepSub
                                                          : QAbstractSlider::SliderSingleStepAdd );

            if ( deltaY > 0 )
                applyScroll(
                    scrolling_.stepVisualLines( pos.y() < visible.center().y() ? -1 : 1 ) );
        }
    }
    QAbstractScrollArea::timerEvent( timerEvent );
}

void AbstractLogView::moveSelectionUp()
{
    const auto delta = qMax( LineNumber::UnderlyingType{ 1 }, digitsBuffer_.content() );
    disableFollow();
    moveSelection( LinesCount( delta ), true );
}

void AbstractLogView::moveSelectionDown()
{
    const auto delta = qMax( LineNumber::UnderlyingType{ 1 }, digitsBuffer_.content() );
    disableFollow();
    moveSelection( LinesCount( delta ), false );
}

void AbstractLogView::registerShortcut( const std::string& action, std::function<void()> func )
{
    const auto& config = Configuration::get();
    const auto& configuredShortcuts = config.shortcuts();

    ShortcutAction::registerShortcut( configuredShortcuts, shortcuts_, this, Qt::WidgetShortcut,
                                      action, func );
}

void AbstractLogView::registerShortcuts()
{
    LOG_INFO << "Reloading shortcuts";

    for ( auto& shortcut : shortcuts_ ) {
        shortcut.second->deleteLater();
    }

    shortcuts_.clear();

    registerShortcut( ShortcutAction::LogViewSelectionUp, [ this ]() { moveSelectionUp(); } );
    registerShortcut( ShortcutAction::LogViewSelectionDown, [ this ]() { moveSelectionDown(); } );

    registerShortcut( ShortcutAction::LogViewScrollUp,
                      [ this ]() { applyScroll( scrolling_.stepPage( false ) ); } );
    registerShortcut( ShortcutAction::LogViewScrollDown,
                      [ this ]() { applyScroll( scrolling_.stepPage( true ) ); } );
    registerShortcut( ShortcutAction::LogViewScrollLeft, [ this ]() {
        horizontalScrollBar()->triggerAction( QScrollBar::SliderPageStepSub );
    } );
    registerShortcut( ShortcutAction::LogViewScrollRight, [ this ]() {
        horizontalScrollBar()->triggerAction( QScrollBar::SliderPageStepAdd );
    } );

    registerShortcut( ShortcutAction::LogViewJumpToTop, [ this ]() {
        const auto first = lines_->logLineAt( 0_lnum );
        if ( first.has_value() ) {
            selectAndDisplayLine( *first );
        }
    } );
    registerShortcut( ShortcutAction::LogViewJumpToBottom, [ this ]() {
        const bool wasAtBottom = scrolling_.position() == scrolling_.bottomScrollPosition();
        if ( !wasAtBottom ) {
            const auto last = lastShownLogLine();
            if ( last.has_value() ) {
                selectAndDisplayLine( *last );
            }
            jumpToBottom();
        }
        else {
            applyScroll( scrolling_.engageFollow() );
        }
    } );

    registerShortcut( ShortcutAction::LogViewJumpToStartOfLine,
                      [ this ]() { jumpToStartOfLine(); } );
    registerShortcut( ShortcutAction::LogViewJumpToEndOfLine, [ this ]() { jumpToEndOfLine(); } );
    registerShortcut( ShortcutAction::LogViewJumpToRightOfScreen,
                      [ this ]() { jumpToRightOfScreen(); } );

    registerShortcut( ShortcutAction::LogViewQfForward, [ this ]() { Q_EMIT searchNext(); } );
    registerShortcut( ShortcutAction::LogViewQfBackward, [ this ]() { Q_EMIT searchPrevious(); } );
    registerShortcut( ShortcutAction::LogViewQfSelectedForward,
                      [ this ]() { findNextSelected(); } );
    registerShortcut( ShortcutAction::LogViewQfSelectedBackward,
                      [ this ]() { findPreviousSelected(); } );

    registerShortcut( ShortcutAction::LogViewMark, [ this ]() { markSelected(); } );

    // Next Mark goes down and previous Mark up, in either view (#233).
    registerShortcut( ShortcutAction::LogViewNextMark, [ this ]() { selectMark( true ); } );
    registerShortcut( ShortcutAction::LogViewPrevMark, [ this ]() { selectMark( false ); } );
    // Next and previous Match the same way, past the Marks and Context Lines.
    registerShortcut( ShortcutAction::LogViewNextMatch, [ this ]() { selectMatch( true ); } );
    registerShortcut( ShortcutAction::LogViewPrevMatch, [ this ]() { selectMatch( false ); } );

    registerShortcut( ShortcutAction::LogViewJumpToLineNumber, [ this ]() {
        // Without a typed number there is no line to go to (#614).
        if ( digitsBuffer_.isEmpty() ) {
            return;
        }
        // The number counts the lines the view shows, from 1; 0 counts as 1.
        const auto number = digitsBuffer_.content();
        const auto position = LineNumber( number > 0 ? number - 1 : 0 );
        const auto logLine = lines_->logLineAt( position );
        if ( logLine.has_value() ) {
            selectAndDisplayLine( *logLine );
        }
        else if ( const auto last = lastShownLogLine(); last.has_value() ) {
            selectAndDisplayLine( *last );
        }
    } );

    registerShortcut( ShortcutAction::LogViewExitView, [ this ]() { Q_EMIT exitView(); } );

    registerShortcut( ShortcutAction::LogViewSendSelectionToScratchpad,
                      [ this ]() { Q_EMIT sendSelectionToScratchpad(); } );

    registerShortcut( ShortcutAction::LogViewReplaceScratchpadWithSelection,
                      [ this ]() { Q_EMIT replaceScratchpadWithSelection(); } );

    registerShortcut( ShortcutAction::LogViewAddToSearch, [ this ]() { addToSearch(); } );
    registerShortcut( ShortcutAction::LogViewExcludeFromSearch,
                      [ this ]() { excludeFromSearch(); } );
    registerShortcut( ShortcutAction::LogViewReplaceSearch, [ this ]() { replaceSearch(); } );

    // The line shown above or below the end of the selection.
    const auto extendSelection = [ this ]( int64_t delta ) {
        const auto end = selectionCurrentEndPos_.line();
        const auto newLine = shownLogLineMovedBy( end, delta );
        if ( !newLine.has_value() || *newLine == end ) {
            // Reached the begin or the end
            return;
        }
        selectAndDisplayRange( FilePosition( *newLine, selectionCurrentEndPos_.column() ) );
    };
    registerShortcut( ShortcutAction::LogViewSelectLinesUp,
                      [ extendSelection ]() { extendSelection( -1 ); } );
    registerShortcut( ShortcutAction::LogViewSelectLinesDown,
                      [ extendSelection ]() { extendSelection( 1 ); } );
}

void AbstractLogView::keyPressEvent( QKeyEvent* keyEvent )
{
    LOG_DEBUG << "keyPressEvent received " << keyEvent->text();

    const auto text = keyEvent->text();

    if ( keyEvent->modifiers() == Qt::NoModifier && text.size() == 1 ) {
        const auto character = text.at( 0 ).toLatin1();
        if ( character >= '0' && character <= '9' ) {
            // 0 opens a count as well as going to the start of the line, and
            // every digit after it reaches the view (see isCountDigit()).
            if ( digitsBuffer_.isEmpty() && character == '0' ) {
                jumpToStartOfLine();
            }
            // Adds the digit to the timed buffer
            digitsBuffer_.add( character );
            keyEvent->accept();
        }
    }
    else {
        keyEvent->ignore();
    }

    if ( keyEvent->isAccepted() ) {
        Q_EMIT activity();
    }
    else {
        // Only pass bare keys to the superclass this is so that
        // shortcuts such as Ctrl+Alt+Arrow are handled by the parent.
        if ( keyEvent->modifiers() == Qt::NoModifier
             || keyEvent->modifiers() == Qt::KeypadModifier ) {
            // The scroll area would step its scrollbar, which counts whole Log
            // Lines; the view steps in Visual Lines instead.
            switch ( keyEvent->key() ) {
            case Qt::Key_Up:
                applyScroll( scrolling_.stepVisualLines( -1 ) );
                break;
            case Qt::Key_Down:
                applyScroll( scrolling_.stepVisualLines( 1 ) );
                break;
            case Qt::Key_PageUp:
                applyScroll( scrolling_.stepPage( false ) );
                break;
            case Qt::Key_PageDown:
                applyScroll( scrolling_.stepPage( true ) );
                break;
            default:
                QAbstractScrollArea::keyPressEvent( keyEvent );
                return;
            }
            keyEvent->accept();
        }
    }
}

void AbstractLogView::wheelEvent( QWheelEvent* wheelEvent )
{
    Q_EMIT activity();

    const auto phase = [ wheelEvent ]() {
        switch ( wheelEvent->phase() ) {
        case Qt::ScrollBegin:
            return WheelPhase::Begin;
        case Qt::ScrollUpdate:
            return WheelPhase::Update;
        case Qt::ScrollEnd:
            return WheelPhase::End;
        case Qt::ScrollMomentum:
            return WheelPhase::Momentum;
        case Qt::NoScrollPhase:
            break;
        }
        return WheelPhase::None;
    }();
    const WheelTurn turn{ .angleDeltaX = wheelEvent->angleDelta().x(),
                          .angleDeltaY = wheelEvent->angleDelta().y(),
                          .pixelDeltaX = wheelEvent->pixelDelta().x(),
                          .pixelDeltaY = wheelEvent->pixelDelta().y(),
                          .fastScrollHeld = wheelEvent->modifiers().testFlag( Qt::AltModifier ),
                          .pageHeld = wheelEvent->modifiers().testFlag( Qt::ShiftModifier ),
                          .phase = phase,
                          .linesPerNotch = QApplication::wheelScrollLines() };

    const auto yDelta = turn.pixels();
    if ( yDelta == 0 ) {
        QAbstractScrollArea::wheelEvent( wheelEvent );
        return;
    }

    if ( wheelEvent->modifiers().testFlag( Qt::ControlModifier ) ) {
        Q_EMIT changeFontSize( yDelta > 0 );
        return;
    }

    const auto answer = scrolling_.turnWheel( turn );
    applyScroll( answer );
    if ( answer.scrollHorizontally ) {
        QAbstractScrollArea::wheelEvent( wheelEvent );
    }
}

void AbstractLogView::resizeEvent( QResizeEvent* )
{
    if ( logData_ == nullptr )
        return;

    LOG_DEBUG << "resizeEvent received";

    updateDisplaySize();
}

bool AbstractLogView::isCountDigit( const QKeyEvent& keyEvent ) const
{
    const auto text = keyEvent.text();
    return !digitsBuffer_.isEmpty() && keyEvent.modifiers() == Qt::NoModifier && text.size() == 1
           && text.at( 0 ) >= u'0' && text.at( 0 ) <= u'9';
}

bool AbstractLogView::event( QEvent* e )
{
    LOG_DEBUG << "Event! Type: " << e->type();

    // A count and the Crawler Widget's shortcuts share the bare digits (#600,
    // docs/adr/0016): 1 to 9 are its visibility and search button shortcuts,
    // which fire before this view sees the key. A count therefore starts with
    // 0, which no default shortcut takes; while the count is being typed, the
    // view takes the digits it would otherwise lose to those shortcuts.
    if ( e->type() == QEvent::ShortcutOverride && isCountDigit( *static_cast<QKeyEvent*>( e ) ) ) {
        e->accept();
        return true;
    }

    // Make sure we ignore the gesture events as
    // they seem to be accepted by default.
    if ( e->type() == QEvent::Gesture ) {
        const auto gestureEvent = static_cast<QGestureEvent*>( e );
        if ( gestureEvent ) {
            const auto gestures = gestureEvent->gestures();
            for ( QGesture* gesture : gestures ) {
                LOG_DEBUG << "Gesture: " << gesture->gestureType();
                gestureEvent->ignore( gesture );
            }

            // Ensure the event is sent up to parents who might care
            return false;
        }
    }

    return QAbstractScrollArea::event( e );
}

bool AbstractLogView::viewportEvent( QEvent* e )
{
    if ( e->type() == QEvent::ToolTip && showsValueNames() ) {
        // Over a Named Value, where its name came from (#647). Without Value
        // Names shown the tooltip is the base class's, as any other view's.
        const auto* helpEvent = static_cast<QHelpEvent*>( e );
        const auto toolTip = valueNameToolTipAt( helpEvent->pos() );
        if ( toolTip.isEmpty() ) {
            QToolTip::hideText();
            e->ignore();
        }
        else {
            QToolTip::showText( helpEvent->globalPos(), toolTip, viewport() );
        }
        return true;
    }
    return QAbstractScrollArea::viewportEvent( e );
}

void AbstractLogView::scrollContentsBy( int dx, int dy )
{
    LOG_DEBUG << "scrollContentsBy received " << dy << "position " << verticalScrollBar()->value();

    scrolling_.scrollBarMoved( verticalScrollBar()->value(), dx );
    scrollPositionMoved();
}

void AbstractLogView::applyScroll( const ScrollAnswer& answer )
{
    switch ( answer.followChange ) {
    case FollowChange::Leave:
        Q_EMIT followModeChanged( false );
        break;
    case FollowChange::Engage:
        Q_EMIT followModeChanged( true );
        break;
    case FollowChange::None:
        break;
    }

    if ( answer.scrolled ) {
        if ( verticalScrollBar()->value() != answer.scrollBarValue ) {
            // scrollContentsBy() follows, and keeps this Scroll Position.
            verticalScrollBar()->setValue( answer.scrollBarValue );
        }
        else {
            scrollPositionMoved();
        }
    }

    if ( answer.redraw ) {
        updateDecorations();
    }
}

void AbstractLogView::scrollPositionMoved()
{
    updateOverviewPosition();

    // Are we hovering over a new line?
    const auto mousePos = mapFromGlobal( QCursor::pos( activeScreen( this ) ) );
    considerMouseHovering( mousePos.x(), mousePos.y() );

    // Redraw
    update();
}

void AbstractLogView::updateOverviewPosition()
{
    if ( overview_ == nullptr ) {
        return;
    }
    // The lines the Viewport shows, as its layout has them: under text
    // wrapping, fewer than it has rows.
    const auto shown = viewportLayout().shownLines();
    if ( shown.has_value() ) {
        // The overview takes the line after the last one shown.
        overview_->updateCurrentPosition( shown->first, shown->last + 1_lcount );
    }
    else {
        overview_->updateCurrentPosition( scrolling_.position().lineNumber,
                                          scrolling_.position().lineNumber );
    }
}

void AbstractLogView::paintEvent( QPaintEvent* paintEvent )
{
    const QRect invalidRect = paintEvent->rect();
    if ( ( invalidRect.isEmpty() ) || ( logData_ == nullptr ) )
        return;

    const auto scrollPosition = scrolling_.position();
    const auto firstColumn = scrolling_.firstColumn();
    LOG_DEBUG << "paintEvent received, scrollPosition=" << scrollPosition.lineNumber << ":"
              << scrollPosition.visualLineIndex << " rect: " << invalidRect.topLeft().x() << ", "
              << invalidRect.topLeft().y() << ", " << invalidRect.bottomRight().x() << ", "
              << invalidRect.bottomRight().y();

#ifdef GLOGG_PERF_MEASURE_FPS
    static uint32_t maxline = logData_->getNbLine();
    if ( !perfCounter_.addEvent() && logData_->getNbLine() > maxline ) {
        LOG_WARNING << "Redraw per second: " << perfCounter_.readAndReset()
                    << " lines: " << logData_->getNbLine();
        perfCounter_.addEvent();
        maxline = logData_->getNbLine();
    }
#endif

    auto start = std::chrono::system_clock::now();

    // Can we use our cache?
    // The layout can change without the view being told, as when a Filtered
    // View's Log File grows wider line numbers: the key tells.
    if ( textAreaCache_.invalid_ || ( textAreaCache_.first_column_ != firstColumn )
         || ( textAreaCache_.scroll_position_ != scrollPosition )
         || !( textAreaCache_.content_key_ == currentViewportContentKey() ) ) {
        // Only scrolled: what is still in view is moved, not painted again.
        if ( textAreaCache_.invalid_ || textAreaCache_.first_column_ != firstColumn
             || !scrollTextArea( scrollPosition ) ) {
            // Full redraw
            drawTextArea( &textAreaCache_.pixmap_ );
        }

        // A Log Line shown with Value Names wider than the scrollbar reaches:
        // it is widened once this paint is done.
        if ( widestShownLine_ > scrolledWidth_ ) {
            QMetaObject::invokeMethod(
                this, [ this ] { updateScrollBars(); }, Qt::QueuedConnection );
        }

        textAreaCache_.invalid_ = false;
        textAreaCache_.scroll_position_ = scrollPosition;
        textAreaCache_.first_column_ = firstColumn;
        textAreaCache_.content_key_ = viewportContentKey_;

        LOG_DEBUG << "End of writing "
                  << std::chrono::duration_cast<std::chrono::microseconds>(
                         std::chrono::system_clock::now() - start )
                         .count();
    }
    else {
        // Use the cache as is: nothing to do!
    }

    // The same geometry hit testing places the text by.
    const auto pullToFollow
        = viewportGeometry().pullToFollowGeometry( scrolling_.pullToFollowState() );

    if ( pullToFollow.barHeightPx && ( pullToFollowCache_.nb_columns_ != getNbVisibleCols() ) ) {
        LOG_DEBUG << "Drawing pull to follow bar";
        pullToFollowCache_.pixmap_
            = drawPullToFollowBar( viewport()->width(), viewport()->devicePixelRatio() );
        pullToFollowCache_.nb_columns_ = getNbVisibleCols();
    }

    QPainter devicePainter( viewport() );
    devicePainter.drawPixmap( 0, pullToFollow.textTopPx, textAreaCache_.pixmap_ );

    // Draw the "pull to follow" zone if needed
    if ( pullToFollow.barHeightPx ) {
        devicePainter.drawPixmap( 0, pullToFollow.barTopPx, pullToFollowCache_.pixmap_ );
    }

    LOG_DEBUG << "End of repaint "
              << std::chrono::duration_cast<std::chrono::microseconds>(
                     std::chrono::system_clock::now() - start )
                     .count();
}

void AbstractLogView::setLineMapping( std::unique_ptr<const LineMapping> lines )
{
    lines_ = std::move( lines );
    // Each position may show another Log Line now.
    rereadLogLines();
}

const LineMapping& AbstractLogView::lineMapping() const
{
    return *lines_;
}

void AbstractLogView::setOverview( Overview* overview, OverviewWidget* overviewWidget )
{
    overview_ = overview;
    overviewWidget_ = overviewWidget;

    if ( overviewWidget_ ) {
        connect( overviewWidget_, &OverviewWidget::lineClicked, this,
                 &AbstractLogView::jumpToLine );
    }
    refreshOverview();
}

OptionalLineNumber AbstractLogView::getViewPosition() const
{
    const auto selectedLine = selection_.selectedLine();
    if ( selectedLine.has_value() ) {
        return selectedLine;
    }

    // The middle of the lines the Viewport shows: under text wrapping a long
    // Log Line fills rows that would otherwise hold the Log Lines below it.
    const auto shown = viewportLayout().shownLines();
    if ( !shown.has_value() ) {
        return std::nullopt;
    }
    const auto middle = shown->first + LinesCount( ( shown->last.get() - shown->first.get() ) / 2 );
    return lines_->logLineAt( middle );
}

void AbstractLogView::selectMark( bool after )
{
    const auto from = getViewPosition();
    if ( !from.has_value() ) {
        return;
    }

    const auto mark = after ? lines_->shownMarkAfter( *from ) : lines_->shownMarkBefore( *from );
    if ( mark.has_value() ) {
        selectAndDisplayLine( *mark );
    }
}

void AbstractLogView::selectMatch( bool after )
{
    const auto from = getViewPosition();
    if ( !from.has_value() ) {
        return;
    }

    const auto match = after ? lines_->shownMatchAfter( *from ) : lines_->shownMatchBefore( *from );
    if ( match.has_value() ) {
        selectAndDisplayLine( *match );
    }
}

OptionalLineNumber AbstractLogView::lastShownLogLine() const
{
    const auto count = logData_->getNbLine();
    if ( count.get() == 0 ) {
        return std::nullopt;
    }
    return lines_->logLineAt( LineNumber( count.get() - 1 ) );
}

OptionalLineNumber AbstractLogView::shownLogLineMovedBy( LineNumber logLine, int64_t delta ) const
{
    const auto count = logData_->getNbLine().get();
    if ( count == 0 ) {
        return std::nullopt;
    }

    const auto position = static_cast<int64_t>( lines_->nearestPositionOf( logLine ).get() );
    const auto moved
        = std::clamp<int64_t>( position + delta, 0, static_cast<int64_t>( count ) - 1 );
    return lines_->logLineAt( LineNumber( static_cast<LineNumber::UnderlyingType>( moved ) ) );
}

void AbstractLogView::searchUsingFunction( QuickFindSearchFn searchFunction )
{
    disableFollow();
    ( quickFind_->*searchFunction )( selection_, quickFindPattern_->getMatcher() );
}

void AbstractLogView::setQuickFindResult( bool hasMatch, const Portion& portion )
{
    if ( portion.isValid() ) {
        LOG_DEBUG << "search " << portion.line();
        // Selected first: the view scrolls sideways to the end of the
        // Selection (#749).
        selection_.selectPortion( portion );
        // The Visual Line holding the start of the found text, at the
        // position its Log Line is shown.
        displayPosition(
            FilePosition{ lines_->nearestPositionOf( portion.line() ), portion.startColumn() } );
        Q_EMIT newSelection( portion.line(), 1_lcount, 0_lcol, 0_length );
    }
    else if ( !hasMatch ) {
        selection_.clear();
    }
}

void AbstractLogView::searchForward()
{
    searchUsingFunction( &QuickFind::searchForward );
}

void AbstractLogView::searchBackward()
{
    searchUsingFunction( &QuickFind::searchBackward );
}

void AbstractLogView::incrementallySearchForward()
{
    searchUsingFunction( &QuickFind::incrementallySearchForward );
}

void AbstractLogView::incrementallySearchBackward()
{
    searchUsingFunction( &QuickFind::incrementallySearchBackward );
}

void AbstractLogView::incrementalSearchAbort()
{
    selection_ = quickFind_->incrementalSearchAbort();
    Q_EMIT changeQuickFind( "", QuickFindMux::Forward );
}

void AbstractLogView::incrementalSearchStop()
{
    auto oldSelection = quickFind_->incrementalSearchStop();
    if ( selection_.isEmpty() ) {
        selection_ = oldSelection;
    }
}

void AbstractLogView::allowFollowMode( bool allow )
{
    scrolling_.allowFollow( allow );
}

void AbstractLogView::setSearchPattern( const RegularExpressionPattern& pattern )
{
    searchPattern_ = pattern;
    decorationSetup_.setSearchPattern( pattern );
    updateDecorations();
}

void AbstractLogView::setColorLabels( const std::vector<QStringList>& labels )
{
    colorLabelWords_ = labels;
    // The colors are read here, with the words: a repaint builds no
    // Highlighter, so a later change to them arrives by setting the words
    // again.
    decorationSetup_.setColorLabels( colorLabelWords_, colorLabelColors() );
    updateDecorations();
}

void AbstractLogView::setDecorationPolicy( const DecorationPolicy& policy )
{
    const bool ansiColorsChanged
        = policy.showAnsiColors != decorationSetup_.policy().showAnsiColors;
    decorationSetup_.setPolicy( policy );
    if ( ansiColorsChanged ) {
        // The Log Lines in the Viewport are read again, with their ANSI
        // colors or without: only those, not the Log File, and no Search.
        refresh( ViewportChange::Text );
    }
    else {
        updateDecorations();
    }
}

void AbstractLogView::setPresentationPolicy( const PresentationPolicy& policy )
{
    // Nothing is repainted: what this Policy says reaches the view only when
    // it is scrolled, and scrolling reads it from there each time.
    scrolling_.setPresentationPolicy( policy );
}

void AbstractLogView::followSet( bool checked )
{
    follow_ = checked;
    applyScroll( scrolling_.followSet( checked ) );
}

void AbstractLogView::valueNamesShownSet( bool shown )
{
    if ( shown == valueNamesShown_ ) {
        return;
    }
    valueNamesShown_ = shown;
    renameLogLines();
}

void AbstractLogView::applyValueNamesChange()
{
    // A view showing no Value Names has nothing named to drop.
    if ( valueNamesShown_ ) {
        renameLogLines();
    }
}

void AbstractLogView::renameLogLines()
{
    // What scrolling counted and the Viewport read was named with another
    // namer, or none. The Log Line at the top stays.
    widestShownLine_ = 0_length;
    rereadLogLines();
    updateScrollBars();
}

bool AbstractLogView::showsValueNames() const
{
    return shownValueNamer() != nullptr;
}

const logsquirl::valuenames::ValueNamer* AbstractLogView::shownValueNamer() const
{
    if ( !valueNamesShown_ ) {
        return nullptr;
    }
    const auto& namer = ValueNamesCollection::get().namer();
    return namer.isEmpty() ? nullptr : &namer;
}

uint64_t AbstractLogView::valueNamesKey() const
{
    return shownValueNamer() != nullptr ? ValueNamesCollection::get().generation() : 0;
}

ShownColumns AbstractLogView::shownColumnsOf( LineNumber logLine ) const
{
    return shownColumnsOf(
        logLine, [ this, logLine ] { return lines_->logFile().getLineString( logLine ); } );
}

ShownColumns AbstractLogView::shownColumnsOf( LineNumber logLine,
                                              const std::function<QString()>& readLine ) const
{
    const auto* namer = shownValueNamer();
    if ( namer != nullptr ) {
        if ( const auto* onScreen = viewportLogLineOf( logLine ); onScreen != nullptr ) {
            return ShownColumns{ onScreen->text, onScreen->shown };
        }
    }
    return ShownColumns{ namer, readLine };
}

LineNumber AbstractLogView::logLineAtPosition( LineNumber position ) const
{
    return lines_->logLineAt( position ).value_or( position );
}

const AbstractLogView::ViewportLogLine*
AbstractLogView::viewportLogLineOf( LineNumber logLine ) const
{
    // The key holds the view's own generation, which refresh() of the text
    // bumps once a change of the Log File or of the Displayed Lines reaches
    // the view, the count of Log Lines shown, and the Value Names' (#745). A
    // Log File rewritten with as many Log Lines, before the change reaches
    // the view, is served as it is on screen.
    if ( !viewportContent_.has_value()
         || !( viewportContentKey_ == currentViewportContentKey() ) ) {
        return nullptr;
    }
    const auto& logLines = viewportContent_->logLines;
    const auto found = std::find_if( logLines.begin(), logLines.end(),
                                     [ logLine ]( const ViewportLogLine& viewportLogLine ) {
                                         return viewportLogLine.lineNumber == logLine;
                                     } );
    return found != logLines.end() ? &*found : nullptr;
}

QString AbstractLogView::valueNameToolTipAt( const QPoint& pos ) const
{
    // The character under the point, found as a click finds it.
    const auto position = viewportLayout().textPositionAtPoint( pos.x(), pos.y() );
    if ( !position.has_value() ) {
        return {};
    }
    const auto value = shownColumnsOf( logLineAtPosition( position->line() ) )
                           .namedValueShownAt( position->column() );
    if ( !value.has_value() ) {
        return {};
    }

    return valueNameToolTip( *value );
}

QString AbstractLogView::valueNameToolTip( const logsquirl::valuenames::NamedValue& value )
{
    //: The tooltip over a Named Value: the raw value, its name, the Name Table,
    //: the Naming Rule and the Naming Group it came from.
    return logsquirl::plaintext::toolTip(
        tr( "%1 → %2 · table %3 · rule %4 · group %5" )
            .arg( value.value, value.name, value.table, value.rule, value.group ) );
}

void AbstractLogView::textWrapSet( bool checked )
{
    // The Log Line at the top stays.
    scrolling_.setTextWrap( checked );
    updateScrollBars();
    // No need to drop the Viewport's text here: it is kept only for the text
    // wrapping it was wrapped with, so the new one reads and wraps it again.
    updateDecorations();
}

void AbstractLogView::refreshOverview()
{
    // assert() is stripped from release builds, so a stale call would crash on the
    // ->show()/->hide() lines below. Guard explicitly instead.
    if ( overviewWidget_ == nullptr ) {
        LOG_WARNING << "refreshOverview called before overviewWidget_ was set";
        return;
    }

    // Create space for the Overview if needed
    if ( ( getOverview() != nullptr ) && getOverview()->isVisible() ) {
        setViewportMargins( 0, 0, OverviewWidth, 0 );
        overviewWidget_->show();
    }
    else {
        setViewportMargins( 0, 0, 0, 0 );
        overviewWidget_->hide();
    }
}

void AbstractLogView::setOverviewVisible( bool visible )
{
    if ( overview_ ) {
        overview_->setVisible( visible );
    }
    refreshOverview();
}

// Reset the QuickFind when the pattern is changed.
void AbstractLogView::handlePatternUpdated()
{
    LOG_DEBUG << "AbstractLogView::handlePatternUpdated()";

    quickFind_->resetLimits();
    updateDecorations();
}

// OR the current selection with the current search expression
void AbstractLogView::addToSearch()
{
    if ( selection_.isPortion() ) {
        LOG_DEBUG << "AbstractLogView::addToSearch()";
        Q_EMIT addToSearch( getSelectedText() );
    }
    else {
        LOG_ERROR << "AbstractLogView::addToSearch called for a wrong type of selection";
    }
}

// Replace the current search expression with the current selection
void AbstractLogView::replaceSearch()
{
    if ( selection_.isPortion() ) {
        LOG_DEBUG << "AbstractLogView::replaceSearch()";
        Q_EMIT replaceSearch( getSelectedText() );
    }
    else {
        LOG_ERROR << "AbstractLogView::replaceSearch called for a wrong type of selection";
    }
}

void AbstractLogView::excludeFromSearch()
{
    if ( selection_.isPortion() ) {
        LOG_DEBUG << "AbstractLogView::excludeFromSearch()";
        Q_EMIT excludeFromSearch( getSelectedText() );
    }
    else {
        LOG_ERROR << "AbstractLogView::excludeFromSearch called for a wrong type of selection";
    }
}

// Ask for a Highlighter of the text selected within a Log Line (#896)
void AbstractLogView::highlightThis()
{
    if ( selection_.isPortion() ) {
        const auto line = selection_.getLines( *lines_ ).front();
        Q_EMIT highlightThisRequested( getSelectedText(),
                                       lines_->logFile().getExpandedLineString( line ) );
    }
}

// Ask for a Predefined Filter of the text selected within a Log Line (#897)
void AbstractLogView::addAsPredefinedFilter()
{
    if ( selection_.isPortion() ) {
        Q_EMIT addAsPredefinedFilterRequested( getSelectedText() );
    }
}

// Find next occurrence of the selected text (*)
void AbstractLogView::findNextSelected()
{
    // Use the selected 'word' and search forward
    if ( selection_.isPortion() ) {
        Q_EMIT changeQuickFind( getSelectedText(), QuickFindMux::Forward );
        Q_EMIT searchNext();
    }
}

// Find next previous of the selected text (#)
void AbstractLogView::findPreviousSelected()
{
    if ( selection_.isPortion() ) {
        Q_EMIT changeQuickFind( getSelectedText(), QuickFindMux::Backward );
        Q_EMIT searchNext();
    }
}

// Copy the selection to the clipboard
void AbstractLogView::copy()
{
    sendSelectionToClipboard( [ this ] { return getSelectedText(); } );
}

// Copy the selection as the view shows it to the clipboard
void AbstractLogView::copyAsShown()
{
    sendSelectionToClipboard( [ this ] { return getSelectedTextAsShown(); } );
}

// Copy the selection with line numbers to the clipboard
void AbstractLogView::copyWithLineNumbers()
{
    sendSelectionToClipboard( [ this ] { return selectedText( true ); } );
}

void AbstractLogView::markSelected()
{
    auto lines = selection_.getLines( *lines_ );
    if ( !lines.empty() ) {
        Q_EMIT markLines( lines );
    }
}

void AbstractLogView::saveToFile()
{
    auto start = 0_lnum;
    const auto totalLines = logData_->getNbLine();
    auto end = LineNumber{ totalLines.get() };

    saveLinesToFile( start, end );
}

void AbstractLogView::saveSelectedToFile()
{
    const auto selectedLines = selection_.getLines( *lines_ );
    if ( selectedLines.empty() ) {
        return;
    }

    // A save writes positions: from the first selected line shown through
    // the last.
    const auto start = lines_->nearestPositionOf( selectedLines.front() );
    const auto end = lines_->nearestPositionOf( selectedLines.back() ) + 1_lcount;
    saveLinesToFile( start, end );
}

void AbstractLogView::saveSelectedTo( const QString& filename )
{
    const auto selectedLines = selection_.getLines( *lines_ );
    if ( selectedLines.empty() ) {
        return;
    }

    saveLinesTo( filename, lines_->nearestPositionOf( selectedLines.front() ),
                 lines_->nearestPositionOf( selectedLines.back() ) + 1_lcount );
}

OptionalLineNumber AbstractLogView::logLineAtPoint( const QPoint& pos ) const
{
    return logLineAtY( pos.y() );
}

void AbstractLogView::saveLinesToFile( LineNumber begin, LineNumber end )
{
    // Only a tab showing Value Names has any to save with; any other asks
    // with the platform's own dialog, as it always did.
    if ( !offersSaveWithValueNames() ) {
        const auto filename = QFileDialog::getSaveFileName( this, "Save content" );
        if ( filename.isEmpty() ) {
            return;
        }
        saveLinesTo( filename, begin, end );
        return;
    }

    const auto dialog = SaveLinesDialog::create( this );
    if ( dialog->exec() != QDialog::Accepted || dialog->selectedFiles().isEmpty() ) {
        return;
    }
    saveLinesTo( dialog->selectedFiles().front(), begin, end,
                 SaveLinesDialog::withValueNames( *dialog ) );
}

bool AbstractLogView::offersSaveWithValueNames() const
{
    return showsValueNames();
}

void AbstractLogView::saveLinesTo( const QString& filename, LineNumber begin, LineNumber end,
                                   bool withValueNames )
{
    // The lines are read through a copy of what the view displays now; with
    // Value Names, through a copy of the namer, which the save may read off
    // the UI thread while the Value Names change.
    auto readLines = linesToSave();
    if ( const auto* namer = shownValueNamer(); withValueNames && namer != nullptr ) {
        readLines = [ readRaw = std::move( readLines ), shownNamer = *namer ]( LineNumber first,
                                                                               LinesCount count ) {
            auto texts = readRaw( first, count );
            for ( auto& text : texts ) {
                text = shownText( shownNamer, text );
            }
            return texts;
        };
    }
    saveLinesWithProgress( this, filename, std::move( readLines ), begin, end,
                           logData_->getDisplayEncoding() );
}

DisplayedLinesReader AbstractLogView::linesToSave() const
{
    return lines_->linesToSave();
}

void AbstractLogView::updateSearchLimits()
{
    updateDecorations();

    Q_EMIT changeSearchLimits( searchStart_, searchEnd_ );
}

void AbstractLogView::setSearchStart( LineNumber logLine )
{
    searchStart_ = logLine;
    updateSearchLimits();
}

void AbstractLogView::setSearchEnd( LineNumber logLine )
{
    // The end is the Log Line after the last one searched.
    searchEnd_ = logLine + 1_lcount;
    updateSearchLimits();
}

void AbstractLogView::setSelectionStart()
{
    selectionStart_ = selection_.selectedLine();
}

void AbstractLogView::setSelectionEnd()
{
    const auto selectionEnd = selection_.selectedLine();

    if ( selectionStart_ && selectionEnd ) {
        selection_.selectRange( *selectionStart_, *selectionEnd );
        selectionStart_ = {};

        updateDecorations();
    }
}

//
// Public functions
//

void AbstractLogView::updateData( LinesChange change )
{
    LOG_DEBUG << "AbstractLogView::updateData";

    // Past the Log Lines there are now, the view goes back to the top.
    if ( scrolling_.dataChanged( change ) ) {
        verticalScrollBar()->setValue( 0 );
        horizontalScrollBar()->setValue( 0 );
    }

    // Not rereadLogLines(): scrolling was told already what changed. Before
    // anything below asks for the Viewport, so it reads its Log Lines once.
    refresh( ViewportChange::Text );

    // Crop selection if it become out of range: it holds Log Lines, so it is
    // cropped to the Log File's.
    const auto logLineCount = lines_->logLineCount();
    selection_.crop( logLineCount.get() > 0 ? LineNumber( logLineCount.get() - 1 ) : 0_lnum );

    // Adapt the scroll bars to the new content
    updateScrollBars();

    // Reset the QuickFind in case we have new stuff to search into
    quickFind_->resetLimits();

    applyScroll( scrolling_.jumpToBottomIfFollowing() );

    updateOverviewPosition();
}

void AbstractLogView::updateFont( const QFont& font )
{
    logFont_ = FontUtils::validatedFixedPitchFont( font );
    // Still set on the widget, for its children and anything that reads it;
    // the text area no longer depends on it surviving a repolish.
    setFont( logFont_ );
    pixmapFontMetrics_ = pixmapFontMetrics( logFont_ );
    updateDisplaySize();
    update();
}

void AbstractLogView::updateDisplaySize()
{
    // Font is assumed to be mono-space (is restricted by options dialog)
    charHeight_ = std::max( pixmapFontMetrics_.height(), 1 );
    charWidth_ = columnAdvance( pixmapFontMetrics_ );

    // A new width re-wraps the Log Line at the top, keeping the character
    // that was first on the top row there. Whether the view was at the bottom
    // is taken from before the new size, font or margins moved it.
    const bool wasAtBottom = scrolling_.viewportChanged();

    // Update the scroll bars
    updateScrollBars();
    verticalScrollBar()->setPageStep( static_cast<int>( getNbVisibleLines().get() ) );

    applyScroll( scrolling_.jumpToBottomIfFollowing( wasAtBottom ) );

    LOG_DEBUG << "viewport.width()=" << viewport()->width();
    LOG_DEBUG << "viewport.height()=" << viewport()->height();
    LOG_DEBUG << "width()=" << width();
    LOG_DEBUG << "height()=" << height();

    if ( overviewWidget_ )
        overviewWidget_->setGeometry( viewport()->width() + 2, 1, OverviewWidth - 1,
                                      viewport()->height() );

    // Our text area cache is now invalid
    textAreaCache_.invalid_ = true;
    textAreaCache_.pixmap_ = QPixmap{
        static_cast<int>( std::ceil( viewport()->width() * viewport()->devicePixelRatio() ) ),
        static_cast<int>( std::ceil( static_cast<int>( getNbVisibleLines().get() ) * charHeight_
                                     * viewport()->devicePixelRatio() ) )
    };
    textAreaCache_.pixmap_.setDevicePixelRatio( viewport()->devicePixelRatio() );
}

LineNumber AbstractLogView::getTopLine() const
{
    return scrolling_.position().lineNumber;
}

ScrollPosition AbstractLogView::scrollPosition() const
{
    return scrolling_.position();
}

Selection AbstractLogView::selectionCoveringNamedValues() const
{
    if ( !selection_.isPortion() ) {
        return selection_;
    }
    auto covering = selection_;
    const auto line = selection_.getLines( *lines_ ).front();
    covering.selectPortion(
        shownColumnsOf( line ).covering( selection_.getPortionForLine( line ) ) );
    return covering;
}

QString AbstractLogView::getSelectedText() const
{
    return selectedText( false );
}

QString AbstractLogView::selectedText( bool lineNumbers ) const
{
    // Never half a raw value (#647).
    return selectionCoveringNamedValues().getSelectedText( *lines_, *logData_, lineNumbers );
}

QString AbstractLogView::getSelectedTextAsShown() const
{
    if ( selection_.isPortion() ) {
        const auto line = selection_.getLines( *lines_ ).front();
        return shownColumnsOf( line ).textShown( selection_.getPortionForLine( line ) );
    }

    // Each Log Line read by the Selection, as shown: without Value Names
    // shown, as read, which is what Copy gives.
    return selection_.getSelectedText(
        *lines_, *logData_, false, [ this ]( LineNumber logLine, const QString& text ) {
            return shownColumnsOf( logLine, [ &text ] { return text; } ).textShown();
        } );
}

bool AbstractLogView::isPartialSelection() const
{
    return selection_.isPortion();
}

void AbstractLogView::selectAll()
{
    const auto first = lines_->logLineAt( 0_lnum );
    const auto last = lastShownLogLine();
    if ( first.has_value() && last.has_value() ) {
        selection_.selectRange( *first, *last );
    }
    updateDecorations();
}

void AbstractLogView::trySelectLine( LineNumber lineToSelect )
{
    selectAndDisplayLine( lineToSelect );
}

void AbstractLogView::selectAndDisplayLine( LineNumber logLine )
{
    disableFollow();
    // A Log Line not shown selects the nearest one shown.
    const auto line = lines_->nearestShownLogLine( logLine ).value_or( logLine );
    selection_.selectLine( line );
    selectionStartPos_ = FilePosition{ line, 0_lcol };
    selectionCurrentEndPos_ = selectionStartPos_;
    displayLine( line );
    Q_EMIT newSelection( line, 1_lcount, 0_lcol, 0_length );
}

void AbstractLogView::selectPortionAndDisplayLine( LineNumber logLine, LinesCount nLines,
                                                   LineColumn startCol, LineLength nSymbols )
{
    disableFollow();
    const auto line = lines_->nearestShownLogLine( logLine ).value_or( logLine );
    selection_.selectLine( line );
    selectionStartPos_ = FilePosition{ line, startCol };
    selectionCurrentEndPos_ = FilePosition{ line, startCol + nSymbols };
    displayLine( line );
    Q_EMIT newSelection( line, nLines, startCol, nSymbols );
}

// The difference between this function and displayLine() is quite
// subtle: this one always jump, even if the line passed is visible.
void AbstractLogView::jumpToLine( LineNumber logLine )
{
    // Its first Visual Line in the middle if possible, counted in Visual
    // Lines: a long Log Line above it would otherwise push it off (#544).
    applyScroll( scrolling_.centre( lines_->nearestPositionOf( logLine ) ) );
}

void AbstractLogView::showAtTop( LineNumber logLine )
{
    applyScroll( scrolling_.scrollTo( ScrollPosition{ lines_->nearestPositionOf( logLine ), 0 } ) );
}

void AbstractLogView::setLineNumbersVisible( bool lineNumbersVisible )
{
    if ( lineNumbersVisible_ == lineNumbersVisible ) {
        return;
    }

    lineNumbersVisible_ = lineNumbersVisible;
    // Line numbers take their columns from the text, which re-wraps it.
    updateDisplaySize();
}

void AbstractLogView::updateDecorations()
{
    refresh( ViewportChange::Decorations );
}

void AbstractLogView::rereadLogLines()
{
    // Nothing scrolling counted for the Log Lines holds any longer.
    scrolling_.linesReread();
    refresh( ViewportChange::Text );
}

void AbstractLogView::refresh( ViewportChange change )
{
    switch ( change ) {
    case ViewportChange::Text:
        // The Log Lines are read, expanded and wrapped again when the Viewport
        // is next asked for, by painting or hit testing.
        ++viewportGeneration_;
        // The Log Lines a selection holds may read differently.
        selectedTextLength_.forget();
        [[fallthrough]];
    case ViewportChange::Decorations:
        // Painted again from the Log Lines the Viewport holds, each decorated
        // again.
        ++decorationGeneration_;
        textAreaCache_.invalid_ = true;
        break;
    }
    update();
}

void AbstractLogView::setSearchLimits( LineNumber startLine, LineNumber endLine )
{
    searchStart_ = startLine;
    searchEnd_ = endLine;

    updateDecorations();
}

//
// Private functions
//

// The viewport layout without the Visual Lines. Everything it answers -- margins,
// visible counts, scroll ranges -- is pure arithmetic over the widget's own
// geometry, so this is cheap enough to build on every call.
ViewportLayout AbstractLogView::viewportGeometry() const
{
    return scrolling_.geometry();
}

// The viewport layout including the Visual Lines in the Viewport. They come from the
// Log File, never from a paint, so a click or a hover before the first paint
// resolves correctly.
const ViewportLayout& AbstractLogView::viewportLayout() const
{
    const auto geometry = viewportGeometry();
    const auto& content = viewportContent();

    if ( !viewportLayout_.has_value() || viewportLayoutContentBuild_ != viewportContentBuilds_
         || !( viewportLayout_->input() == geometry.input() ) ) {
        viewportLayout_.emplace( geometry.input(), content.visualLines );
        viewportLayoutContentBuild_ = viewportContentBuilds_;
    }

    return *viewportLayout_;
}

AbstractLogView::ViewportContentKey AbstractLogView::currentViewportContentKey() const
{
    return ViewportContentKey{ .scrollPosition = scrolling_.position(),
                               .firstColumn = scrolling_.firstColumn(),
                               .totalLines = logData_->getNbLine(),
                               .viewportWidth = viewport()->width(),
                               .viewportHeight = viewport()->height(),
                               .charWidth = charWidth_,
                               .charHeight = charHeight_,
                               .textWrap = scrolling_.textWrap(),
                               .lineNumbersVisible = lineNumbersVisible_,
                               .lineNumberAreaWidth = viewportGeometry().lineNumberAreaWidthPx(),
                               .generation = viewportGeneration_,
                               .valueNames = valueNamesKey() };
}

const AbstractLogView::ViewportContent& AbstractLogView::viewportContent() const
{
    const auto key = currentViewportContentKey();

    if ( !viewportContent_.has_value() || !( viewportContentKey_ == key ) ) {
        // After a scroll the Log Lines still in the Viewport are kept, with
        // their Decorations; anything else reads them all again.
        std::optional<ViewportContent> previous;
        if ( viewportContent_.has_value() && key.onlyScrolledFrom( viewportContentKey_ ) ) {
            previous = std::move( viewportContent_ );
        }
        viewportContentKey_ = key;
        viewportContent_ = buildViewportContent( std::move( previous ) );
        ++viewportContentBuilds_;
    }

    return *viewportContent_;
}

AbstractLogView::ViewportContent
AbstractLogView::buildViewportContent( std::optional<ViewportContent> previous ) const
{
    ViewportContent content;

    const auto geometry = viewportGeometry();
    const auto linesInFile = logData_->getNbLine();
    if ( linesInFile.get() == 0 ) {
        return content;
    }

    const auto scrollPosition = geometry.clampScrollPosition( scrolling_.position(), linesInFile );
    // Every Log Line is at least one Visual Line, so this many Log Lines
    // always fill the Viewport.
    const auto nbLines = qMin( geometry.visibleLines(),
                               linesInFile - LinesCount( scrollPosition.lineNumber.get() ) );
    const auto visibleColumns = geometry.visibleColumns();
    // The Visual Lines from the Scroll Position down to the bottom of the
    // Viewport, and no more, however many a Log Line wraps into.
    const auto maxVisualLines = static_cast<size_t>( geometry.visibleLines().get() );

    // The Log Lines the previous content holds, by position: they were read,
    // expanded and wrapped for the same text and width.
    const auto kept = [ &previous ]( LineNumber position ) -> ViewportLogLine* {
        if ( !previous.has_value() || previous->logLines.empty() ) {
            return nullptr;
        }
        const auto first = previous->logLines.front().position;
        if ( position < first ) {
            return nullptr;
        }
        const auto index = position.get() - first.get();
        return index < previous->logLines.size() ? &previous->logLines[ index ] : nullptr;
    };

    content.logLines.reserve( nbLines.get() );
    content.visualLines.reserve( maxVisualLines );

    // Log Lines not kept, read together as far as the next one kept. With
    // their ANSI colors only while they are shown: that read parses them.
    const bool readsAnsiColors = decorationSetup_.policy().showAnsiColors;
    // The namer of the Value Names shown; none, and nothing named, while
    // the view shows none (#647).
    const auto* namer = shownValueNamer();
    logsquirl::vector<QString> readLines;
    logsquirl::vector<AnsiColoredText> readColoredLines;
    LineNumber readFrom{ 0 };

    for ( size_t index = 0; index < nbLines.get() && content.visualLines.size() < maxVisualLines;
          ++index ) {
        const auto position = scrollPosition.lineNumber + LinesCount( index );

        if ( auto* keptLine = kept( position ); keptLine == nullptr ) {
            if ( readLines.empty() || position.get() - readFrom.get() >= readLines.size() ) {
                auto count = 1_lcount;
                while ( index + count.get() < nbLines.get()
                        && kept( position + count ) == nullptr ) {
                    count = count + 1_lcount;
                }
                if ( readsAnsiColors ) {
                    readColoredLines = logData_->getAnsiColoredLines( position, count );
                    readLines.clear();
                    readLines.reserve( readColoredLines.size() );
                    for ( auto& coloredLine : readColoredLines ) {
                        readLines.push_back( std::move( coloredLine.text ) );
                    }
                }
                else {
                    readLines = logData_->getLines( position, count );
                }
                readFrom = position;
            }
            if ( position.get() - readFrom.get() >= readLines.size() ) {
                // The Log File holds fewer Log Lines than it said.
                break;
            }
        }

        auto logLine = [ & ]() {
            if ( auto* keptLine = kept( position ); keptLine != nullptr ) {
                return std::move( *keptLine );
            }
            const auto readIndex = position.get() - readFrom.get();
            auto& text = readLines[ readIndex ];
            logsquirl::valuenames::ShownLine shown;
            logsquirl::vector<WholeRun> valueColumns;
            if ( namer != nullptr ) {
                if ( auto namedValues = namer->namedValues( text ); !namedValues.isEmpty() ) {
                    shown = logsquirl::valuenames::ShownLine{ text, std::move( namedValues ) };
                    valueColumns = namedValueColumns( shown );
                }
            }
            auto wrapped
                = scrolling_.wrap( shown.hasNamedValues() ? shown.text() : text, visibleColumns );
            if ( shown.hasNamedValues() ) {
                widestShownLine_ = std::max(
                    widestShownLine_, LineLength{ logsquirl::isize( wrapped.unwrappedLine() ) } );
            }
            auto ansiColors = readsAnsiColors && readIndex < readColoredLines.size()
                                  ? std::move( readColoredLines[ readIndex ].spans )
                                  : logsquirl::vector<AnsiColorSpan>{};
            return ViewportLogLine{ .position = position,
                                    .lineNumber = logLineAtPosition( position ),
                                    .text = std::move( text ),
                                    .ansiColors = std::move( ansiColors ),
                                    .shown = std::move( shown ),
                                    .namedValueColumns = std::move( valueColumns ),
                                    .wrapped = std::move( wrapped ),
                                    .firstVisualLine = 0,
                                    .visualLineCount = 0,
                                    .decorated = std::nullopt };
        }();

        const auto& wrappedLine = logLine.wrapped;
        const auto lineLength = LineLength{ type_safe::narrow_cast<LineLength::UnderlyingType>(
            wrappedLine.unwrappedLine().size() ) };

        const auto wrappedCount = wrappedLine.wrappedLinesCount();
        const auto visualLineLength = [ &wrappedLine ]( size_t wrappedLineIndex ) {
            return LineLength{ type_safe::narrow_cast<LineLength::UnderlyingType>(
                wrappedLine.wrappedLineLength( wrappedLineIndex ) ) };
        };

        // Only the Log Line at the top can start partway through. A Visual Line
        // a re-wrap has left past its end shows its last one; the Scroll
        // Position itself is corrected where the view scrolls, not here.
        const auto firstVisualLine
            = index == 0 ? std::min( scrollPosition.visualLineIndex, wrappedCount - 1 ) : 0;

        LineColumn visualLineStart = 0_lcol;
        for ( size_t wrappedLineIndex = 0; wrappedLineIndex < firstVisualLine;
              ++wrappedLineIndex ) {
            visualLineStart += visualLineLength( wrappedLineIndex );
        }

        size_t visualLineCount = 0;
        for ( auto wrappedLineIndex = firstVisualLine;
              wrappedLineIndex < wrappedCount && content.visualLines.size() < maxVisualLines;
              ++wrappedLineIndex ) {
            const auto length = visualLineLength( wrappedLineIndex );
            content.visualLines.push_back(
                VisualLine{ position, wrappedLineIndex, visualLineStart, length, lineLength } );
            visualLineStart += length;
            ++visualLineCount;
        }

        logLine.firstVisualLine = firstVisualLine;
        logLine.visualLineCount = visualLineCount;
        content.logLines.push_back( std::move( logLine ) );
    }

    return content;
}

AbstractLogView::DecorationKey AbstractLogView::decorationKey( LineNumber logLine ) const
{
    const auto portion = selection_.getPortionForLine( logLine );
    const bool lineSelected = selection_.isLineSelected( logLine );
    return DecorationKey{ .generation = decorationGeneration_,
                          .palette = viewport()->palette().cacheKey(),
                          .colorGroup = viewport()->palette().currentColorGroup(),
                          .selectedAsWhole = lineSelected && !selection_.isSingleLine(),
                          .selectedAsSingleLine = lineSelected && selection_.isSingleLine(),
                          .selectionStart
                          = portion.isValid() ? portion.startColumn() : LineColumn{ -1 },
                          .selectionEnd
                          = portion.isValid() ? portion.endColumn() : LineColumn{ -1 },
                          .valueNames = valueNamesKey() };
}

// Returns the number of lines visible in the viewport
LinesCount AbstractLogView::getNbVisibleLines() const
{
    return viewportGeometry().visibleLines();
}

// Returns the number of columns visible in the viewport
LineLength AbstractLogView::getNbVisibleCols() const
{
    return viewportGeometry().visibleColumns();
}

// Converts the mouse y coordinate to the line number in the file
OptionalLineNumber AbstractLogView::convertCoordToLine( int yPos ) const
{
    return viewportLayout().lineAtPoint( yPos );
}

// Converts the mouse x, y coordinates to the char coordinates (in the file)
FilePosition AbstractLogView::convertCoordToFilePos( const QPoint& pos ) const
{
    return viewportLayout().filePositionAtPoint( pos.x(), pos.y() );
}

OptionalLineNumber AbstractLogView::logLineAtY( int yPos ) const
{
    const auto position = convertCoordToLine( yPos );
    if ( !position.has_value() ) {
        return std::nullopt;
    }
    return lines_->logLineAt( *position );
}

FilePosition AbstractLogView::logLineFilePosAt( const QPoint& pos ) const
{
    const auto position = convertCoordToFilePos( pos );
    const auto logLine = logLineAtPosition( position.line() );
    // The column is the text shown's; a position is in the display columns of
    // the raw text. A point on a Named Value is at its start, so a selection
    // from or to it takes in all of it (#647).
    return FilePosition{ logLine, shownColumnsOf( logLine ).rawColumn(
                                      position.column(), logsquirl::valuenames::Snap::ToStart ) };
}

void AbstractLogView::displayLine( LineNumber logLine )
{
    displayPosition( FilePosition{ lines_->nearestPositionOf( logLine ), 0_lcol } );
}

// Makes the widget adjust itself to display the passed position.
// Doing so, it may throw itself a scrollContents event.
void AbstractLogView::displayPosition( FilePosition position )
{
    const auto target = scrolling_.visualLineOf( position );
    if ( viewportLayout().showsWholeVisualLine( target ) ) {
        // The view stays; only the selection is painted anew.
        updateDecorations();
    }
    else {
        applyScroll( scrolling_.scrollTo( target ) );
    }

    const auto logLine = lines_->logLineAt( position.line() );
    const auto portion = logLine.has_value() ? selection_.getPortionForLine( *logLine ) : Portion{};
    if ( portion.isValid() ) {
        // The portion is in the display columns of the raw text; scrolled to
        // is the text shown (#647).
        const auto endColumn
            = shownColumnsOf( portion.line() )
                  .shownColumn( portion.endColumn(), logsquirl::valuenames::Snap::ToEnd )
                  .get();
        horizontalScrollBar()->setValue(
            type_safe::narrow_cast<int>( endColumn - getNbVisibleCols().get() + 1 ) );
    }
}

// Move the selection up and down by the passed number of lines
void AbstractLogView::moveSelection( LinesCount delta, bool isDeltaNegative )
{
    LOG_DEBUG << "AbstractLogView::moveSelection delta=" << delta;

    auto selection = selection_.getLines( *lines_ );
    // The selection moves by lines shown, from the first line shown when
    // nothing is selected.
    OptionalLineNumber newLine;
    if ( selection.empty() ) {
        newLine = shownLogLineMovedBy( 0_lnum, 0 );
    }
    else if ( isDeltaNegative ) {
        newLine = shownLogLineMovedBy( selection.front(), -static_cast<int64_t>( delta.get() ) );
    }
    else {
        newLine = shownLogLineMovedBy( selection.back(), static_cast<int64_t>( delta.get() ) );
    }

    if ( !newLine.has_value() ) {
        return;
    }

    // Select and display the new line
    selection_.selectLine( *newLine );
    displayLine( *newLine );
    selectionStartPos_ = FilePosition{ *newLine, 0_lcol };
    selectionCurrentEndPos_ = selectionStartPos_;
    Q_EMIT newSelection( *newLine, selection_.getSelectedLinesCount( *lines_ ), 0_lcol,
                         selectedTextLength() );
}

// Make the start of the lines visible
void AbstractLogView::jumpToStartOfLine()
{
    horizontalScrollBar()->setValue( 0 );
}

LineLength AbstractLogView::maxLineLength( const logsquirl::vector<LineNumber>& lines ) const
{
    const auto& logFile = lines_->logFile();
    const auto* namer = shownValueNamer();
    auto longest = 0_length;
    for ( const auto line : lines ) {
        // As shown, with its Value Names (#647).
        longest
            = std::max( longest, namer == nullptr ? logFile.getLineLength( line )
                                                  : getUntabifiedLength( shownText(
                                                        *namer, logFile.getLineString( line ) ) ) );
    }
    return longest;
}

// Make the end of the lines in the selection visible
void AbstractLogView::jumpToEndOfLine()
{
    const auto selection = selection_.getLines( *lines_ );
    horizontalScrollBar()->setValue( type_safe::narrow_cast<int>( maxLineLength( selection ).get()
                                                                  - getNbVisibleCols().get() ) );
}

// Make the end of the lines on the screen visible
void AbstractLogView::jumpToRightOfScreen()
{
    logsquirl::vector<LineNumber> visibleLines;
    if ( const auto shown = viewportLayout().shownLines(); shown.has_value() ) {
        visibleLines.reserve( shown->last.get() - shown->first.get() + 1 );
        for ( auto position = shown->first; position <= shown->last; ++position ) {
            const auto logLine = lines_->logLineAt( position );
            if ( logLine.has_value() ) {
                visibleLines.push_back( *logLine );
            }
        }
    }
    horizontalScrollBar()->setValue( type_safe::narrow_cast<int>(
        maxLineLength( visibleLines ).get() - getNbVisibleCols().get() ) );
}

// Jump to the last line
void AbstractLogView::jumpToBottom()
{
    applyScroll( scrolling_.jumpToBottom() );
}

// Select the word under the given position
void AbstractLogView::selectWordAtPosition( const FilePosition& pos )
{
    const int clickPos = type_safe::narrow_cast<int>( pos.column().get() );

    // A Named Value is a word as a whole, whatever it shows (#647).
    if ( const auto value = shownColumnsOf( pos.line() ).namedValueAt( pos ) ) {
        selection_.selectPortion( *value );
        updateGlobalSelection();
        updateDecorations();
        return;
    }

    const QString line = lines_->logFile().getExpandedLineString( pos.line() );

    const auto word = wordAt( line, clickPos );
    if ( !word ) {
        return;
    }

    const auto [ wordStart, wordEnd ] = *word;
    selection_.selectPortion(
        pos.line(), LineColumn{ type_safe::narrow_cast<LineColumn::UnderlyingType>( wordStart ) },
        LineColumn{ type_safe::narrow_cast<LineColumn::UnderlyingType>( wordEnd - 1 ) } );
    updateGlobalSelection();
    updateDecorations();
}

// Update the system global (middle click) selection (X11 only)
void AbstractLogView::updateGlobalSelection()
{
    // Updating it only for "non-trivial" (range or portion) selections
    if ( selection_.isSingleLine() ) {
        return;
    }
    // Where there is no selection clipboard, the selected text is not built.
    sendTextToSelectionClipboard( QApplication::clipboard(),
                                  [ this ]() { return getSelectedText(); } );
}

LineLength AbstractLogView::selectedTextLength()
{
    return selectedTextLength_.of( selectionCoveringNamedValues(), *lines_, *logData_ );
}

void AbstractLogView::selectAndDisplayRange( FilePosition pos )
{
    disableFollow();
    selection_.selectRange( selectionStartPos_.line(), pos.line() );
    selectionCurrentEndPos_ = pos;
    displayLine( pos.line() );
    Q_EMIT newSelection( pos.line(), selection_.getSelectedLinesCount( *lines_ ), 0_lcol,
                         selectedTextLength() );
}

std::unique_ptr<QMenu> AbstractLogView::createContextMenu( const QPoint& pos )
{
    PresentationMenu::Report report;

    const auto lines = selection_.getLines( *lines_ );
    report.selectedLogLines = lines;
    report.textWithinLogLine = selection_.isPortion();
    if ( selection_.isPortion() || selection_.isSingleLine() ) {
        report.selectedText = getSelectedText();
    }
    report.showsValueNames = showsValueNames();
    report.valueNamesSwitchedOn = valueNamesShown_;

    report.logLineUnderCursor = logLineAtY( pos.y() );

    report.hasUnmarkedLogLines = std::any_of( lines.begin(), lines.end(), [ this ]( auto line ) {
        return !lines_->lineType( line ).testFlag( AbstractLogData::LineTypeFlags::Mark );
    } );
    report.colorLabels = colorLabelWords_;
    report.selectionStartSet = selectionStart_.has_value();
    report.drawnLikeTextView = true;

    PresentationMenu::Entries entries;
    entries.highlightersChange = [ this ]() { Q_EMIT highlightersChange(); };
    entries.showValueNames = [ this ]( bool shown ) { Q_EMIT showValueNamesRequested( shown ); };
    entries.valueNamesChange = [ this ]() { Q_EMIT valueNamesChange(); };
    entries.editValueNames = [ this ]() { Q_EMIT editValueNamesRequested(); };
    entries.addColorLabel = [ this ]( size_t label ) { Q_EMIT addColorLabel( label ); };
    entries.clearColorLabels = [ this ]() { Q_EMIT clearColorLabels(); };
    entries.mark = [ this ]() { markSelected(); };
    entries.copy = [ this ]() { copy(); };
    entries.copyWithLineNumbers = [ this ]() { copyWithLineNumbers(); };
    entries.copyAsShown = [ this ]() { copyAsShown(); };
    entries.sendToScratchpad = [ this ]() { Q_EMIT sendSelectionToScratchpad(); };
    entries.replaceScratchpad = [ this ]() { Q_EMIT replaceScratchpadWithSelection(); };
    entries.findNext = [ this ]() { findNextSelected(); };
    entries.findPrevious = [ this ]() { findPreviousSelected(); };
    entries.replaceSearch = [ this ]() { replaceSearch(); };
    entries.addToSearch = [ this ]() { addToSearch(); };
    entries.excludeFromSearch = [ this ]() { excludeFromSearch(); };
    entries.highlightThis = [ this ]() { highlightThis(); };
    entries.addAsPredefinedFilter = [ this ]() { addAsPredefinedFilter(); };
    entries.setSearchStart = [ this ]( LineNumber logLine ) { setSearchStart( logLine ); };
    entries.setSearchEnd = [ this ]( LineNumber logLine ) { setSearchEnd( logLine ); };
    entries.clearSearchLimits = [ this ]() { Q_EMIT clearSearchLimits(); };
    entries.setSelectionStart = [ this ]() { setSelectionStart(); };
    entries.setSelectionEnd = [ this ]() { setSelectionEnd(); };
    entries.saveSplitterPosition = [ this ]() { Q_EMIT saveDefaultSplitterSizes(); };
    entries.saveToFile = [ this ]() { saveToFile(); };
    entries.saveSelectedToFile = [ this ]() { saveSelectedToFile(); };
    entries.exportAsCsv = exportAsCsvAction();
    const auto valueToName = valueToNameAt( pos );
    report.hasValueToName = valueToName.has_value();
    if ( valueToName.has_value() && valueToName->captured.has_value() ) {
        const auto& captured = *valueToName->captured;
        const auto& collection = ValueNamesCollection::get();
        report.capturedValue = PresentationMenu::Report::CapturedValue{
            captured.value, captured.table, captured.named(),
            captured.groupIndex >= collection.groups().size() - collection.teamGroupCount()
        };
    }
    entries.nameValue = [ this, valueToName ]() {
        if ( valueToName.has_value() ) {
            Q_EMIT nameValueRequested( valueToName->logLine, valueToName->start,
                                       valueToName->length );
        }
    };
    // The number selected as the menu opens, charted (#898).
    std::optional<TextInLogLine> numberToChart;
    if ( auto selected = selectionInLogLine() ) {
        if ( const auto number
             = logsquirl::chart::numberSelected( selected->logLine, selected->range ) ) {
            numberToChart = TextInLogLine{ std::move( selected->logLine ), *number };
        }
    }
    report.selectionIsNumber = numberToChart.has_value();
    entries.chartThisValue = [ this, numberToChart ]() {
        if ( numberToChart.has_value() ) {
            Q_EMIT chartThisValueRequested( numberToChart->logLine, numberToChart->range.start,
                                            numberToChart->range.length );
        }
    };
    // The Log Lines the menu opens on: a right-click outside the selection
    // has selected the one under the pointer (#859).
    entries.plugins = pluginContextMenuEntries(
        *this, pluginContextMenu_, pluginLogView(), lines,
        report.textWithinLogLine ? std::optional( report.selectedText ) : std::nullopt );

    return PresentationMenu::create( this, report, entries );
}

namespace {

// The character of the raw Log Line drawn at a display column, given the
// display column each character starts at (rawToDisplayColumns()): a column
// inside an expanded tab is the tab's, one past the end the line's length.
qsizetype rawCharacterAt( const logsquirl::vector<int>& displayColumns, qsizetype displayColumn )
{
    const auto next = std::upper_bound(
        displayColumns.begin(), displayColumns.end(),
        static_cast<int>( std::min<qsizetype>( displayColumn, MaxExpandedLineLength ) ) );
    return std::clamp<qsizetype>( std::distance( displayColumns.begin(), next ) - 1, 0,
                                  static_cast<qsizetype>( displayColumns.size() ) - 1 );
}

} // namespace

std::optional<AbstractLogView::TextInLogLine> AbstractLogView::selectionInLogLine() const
{
    if ( !selection_.isPortion() ) {
        return std::nullopt;
    }
    // Never half a raw value: a Named Value selected in part is whole.
    const auto line = selection_.getLines( *lines_ ).front();
    const auto portion = selectionCoveringNamedValues().getPortionForLine( line );
    if ( !portion.isValid() ) {
        return std::nullopt;
    }
    auto text = lines_->logFile().getLineString( line );
    const auto columns = rawToDisplayColumns( text );
    const auto start = rawCharacterAt( columns, portion.startColumn().get() );
    const auto end
        = std::min( rawCharacterAt( columns, portion.endColumn().get() ) + 1, text.size() );
    return TextInLogLine{ std::move( text ), logsquirl::valuenames::LineRange{
                                                 start, std::max<qsizetype>( end - start, 0 ) } };
}

std::optional<AbstractLogView::ValueToName>
AbstractLogView::valueToNameAt( const QPoint& pos ) const
{
    // The Naming Rule is matched against the raw Log Line, tabs included:
    // what is pointed at, in display columns, is taken back to its raw
    // characters (#883).
    std::optional<ValueToName> valueToName;
    // What is pointed at, when "Name this value..." proposes a Naming Rule
    // for it: a number, a UUID, a word or a selection that is not only
    // blanks (#957).
    std::optional<logsquirl::valuenames::LineRange> proposable;
    if ( selection_.isPortion() ) {
        if ( auto selected = selectionInLogLine() ) {
            proposable = selected->range;
            valueToName = ValueToName{ std::move( selected->logLine ), selected->range.start,
                                       selected->range.length };
        }
    }
    else if ( logLineAtY( pos.y() ).has_value() ) {
        // The column a click there finds, a Named Value's start on one.
        const auto position = logLineFilePosAt( pos );
        auto text = lines_->logFile().getLineString( position.line() );
        const auto column = rawCharacterAt( rawToDisplayColumns( text ), position.column().get() );
        // On a blank or a separator, the column alone: a Naming Rule may
        // capture it all the same (#885).
        proposable = logsquirl::valuenames::valueTextAt( text, column );
        const auto range = proposable.value_or( logsquirl::valuenames::LineRange{ column, 1 } );
        valueToName = ValueToName{ std::move( text ), range.start, range.length };
    }
    if ( !valueToName.has_value() ) {
        return std::nullopt;
    }

    // A value a Naming Rule already captures is named in its Name Table
    // (#885), whatever it is.
    valueToName->captured = logsquirl::valuenames::capturedValueIn(
        ValueNamesCollection::get().groups(), valueToName->logLine, valueToName->start,
        valueToName->length );
    if ( !valueToName->captured.has_value()
         && !( proposable.has_value()
               && logsquirl::valuenames::proposeNaming( valueToName->logLine, *proposable )
                      .has_value() ) ) {
        return std::nullopt;
    }
    return valueToName;
}

std::function<void()> AbstractLogView::exportAsCsvAction()
{
    return {};
}

logsquirl::plugins::PluginLogView AbstractLogView::pluginLogView() const
{
    return logsquirl::plugins::PluginLogView::Text;
}

void AbstractLogView::setPluginContextMenu( PluginContextMenuSource source )
{
    pluginContextMenu_ = std::move( source );
}

logsquirl::vector<LineNumber> AbstractLogView::selectedLogLines() const
{
    return selection_.getLines( *lines_ );
}

logsquirl::vector<LineNumber> AbstractLogView::selectedLogLines( LinesCount limit ) const
{
    return selection_.getLines( *lines_, limit );
}

logsquirl::vector<LineNumber> AbstractLogView::logLinesAroundViewPosition( LinesCount count ) const
{
    logsquirl::vector<LineNumber> logLines;
    const auto center = getViewPosition();
    // The view shows a position for each line of its data.
    const auto positions = logData_->getNbLine().get();
    if ( !center.has_value() || positions == 0 || count.get() == 0 ) {
        return logLines;
    }

    const auto wanted = std::min( count.get(), positions );
    const auto centerPosition = lines_->nearestPositionOf( *center ).get();
    const auto first = std::min( centerPosition > wanted / 2 ? centerPosition - wanted / 2 : 0,
                                 positions - wanted );

    logLines.reserve( wanted );
    for ( auto position = first; position < first + wanted; ++position ) {
        if ( const auto logLine = lines_->logLineAt( LineNumber( position ) ) ) {
            logLines.push_back( *logLine );
        }
    }
    return logLines;
}

void AbstractLogView::considerMouseHovering( int xPos, int yPos )
{
    const auto line = logLineAtY( yPos );
    if ( ( xPos < viewportGeometry().leftMarginPx() ) && ( line.has_value() ) ) {
        // Mouse moved in the margin, send event up
        // (possibly to highlight the overview)
        if ( line != lastHoveredLine_ ) {
            LOG_DEBUG << "Mouse moved in margin line: " << *line;
            Q_EMIT mouseHoveredOverLine( *line );
            lastHoveredLine_ = line;
        }
    }
    else {
        if ( lastHoveredLine_.has_value() ) {
            Q_EMIT mouseLeftHoveringZone();
            lastHoveredLine_ = {};
        }
    }
}

void AbstractLogView::updateScrollBars()
{
    // The margin arithmetic the ranges need lives in the layout, so this is
    // right even before the first paint.
    // A Log Line shown with Value Names may be wider than the widest raw one;
    // the Viewport tells how wide those it has shown are (#647).
    scrolledWidth_ = std::max( logData_->getMaxLength(), widestShownLine_ );
    const auto ranges = scrolling_.updateScrollBarRanges( scrolledWidth_ );

    // Lowering the maximum below the scrollbar's value moves the view to the
    // bottom Scroll Position, through scrollContentsBy().
    verticalScrollBar()->setRange( 0, ranges.verticalMaximum );

    horizontalScrollBar()->setRange( 0, ranges.horizontalMaximum );
    horizontalScrollBar()->setPageStep( ranges.horizontalPageStep );

    applyScroll( scrolling_.keepAboveBottom() );
}

bool AbstractLogView::scrollTextArea( ScrollPosition scrollPosition )
{
    auto& pixmap = textAreaCache_.pixmap_;
    const auto before = textAreaCache_.scroll_position_;
    if ( scrolling_.textWrap() || pixmap.isNull() || before.visualLineIndex != 0
         || scrollPosition.visualLineIndex != 0 ) {
        return false;
    }

    // Moved in device pixels, so a row must be a whole number of them.
    const auto pixelRatio = pixmap.devicePixelRatio();
    const auto rowHeightPx = static_cast<double>( charHeight_ ) * pixelRatio;
    const auto rowDevicePx = static_cast<int>( std::lround( rowHeightPx ) );
    const int rows = static_cast<int>( getNbVisibleLines().get() );
    if ( rowDevicePx <= 0 || std::abs( rowHeightPx - rowDevicePx ) > 1e-6
         || pixmap.height() != rows * rowDevicePx
         || !qFuzzyCompare( pixelRatio, viewport()->devicePixelRatio() ) ) {
        return false;
    }

    const auto rowsMoved = static_cast<int64_t>( scrollPosition.lineNumber.get() )
                           - static_cast<int64_t>( before.lineNumber.get() );
    if ( rowsMoved == 0 || std::abs( rowsMoved ) >= rows ) {
        return false;
    }

    // The Log Lines still in view must be the ones painted, read for the same
    // text and layout and decorated the same.
    const auto& content = viewportContent();
    if ( !viewportContentKey_.onlyScrolledFrom( textAreaCache_.content_key_ ) ) {
        return false;
    }
    const auto keptFirst = rowsMoved > 0 ? 0 : static_cast<int>( -rowsMoved );
    const auto keptEnd = rowsMoved > 0 ? rows - static_cast<int>( rowsMoved ) : rows;
    for ( int row = keptFirst; row < keptEnd && row < logsquirl::isize( content.logLines );
          ++row ) {
        const auto& logLine = content.logLines[ static_cast<size_t>( row ) ];
        if ( !logLine.decorated.has_value()
             || !( logLine.decorated->key == decorationKey( logLine.lineNumber ) ) ) {
            return false;
        }
    }

    const auto shiftPx = static_cast<int>( -rowsMoved ) * rowDevicePx;
    pixmap.scroll( 0, shiftPx, pixmap.rect() );

    // The rows that came into view. The first and the last row are painted
    // again too: the margins' lines start and end in them, and moved
    // elsewhere those ends would show.
    if ( rowsMoved > 0 ) {
        drawTextArea( &pixmap, 0, 1 );
        drawTextArea( &pixmap, keptEnd - 1, rows );
    }
    else {
        drawTextArea( &pixmap, 0, keptFirst + 1 );
        drawTextArea( &pixmap, rows - 1, rows );
    }
    return true;
}

std::optional<qreal> AbstractLogView::uniformAsciiAdvance( const QPainter& painter )
{
    // The painter's metrics follow its font and its device's resolution.
    const auto* device = painter.device();
    const auto& font = painter.font();
    auto& cache = uniformAsciiAdvanceCache_;
    if ( !cache.has_value() || cache->font != font || cache->logicalDpiX != device->logicalDpiX()
         || cache->logicalDpiY != device->logicalDpiY() ) {
        cache = UniformAsciiAdvanceCache{ .font = font,
                                          .logicalDpiX = device->logicalDpiX(),
                                          .logicalDpiY = device->logicalDpiY(),
                                          .advance = FontUtils::uniformAsciiAdvance(
                                              painter.fontMetrics() ) };
    }
    return cache->advance;
}

void AbstractLogView::drawTextArea( QPaintDevice* paintDevice, int firstRow,
                                    std::optional<int> endRow )
{
    // LOG_DEBUG << "devicePixelRatio: " << viewport()->devicePixelRatio();
    // LOG_DEBUG << "viewport size: " << viewport()->size().width();
    // LOG_DEBUG << "pixmap size: " << textPixmap.width();
    // Repaint the viewport
    auto painter = pixmapPainter( paintDevice, logFont_ );
    // LOG_DEBUG << "font: " << viewport()->font().family().toStdString();
    // LOG_DEBUG << "font painter: " << painter->font().family().toStdString();

    const int fontHeight = charHeight_;
    const int fontAscent = painter->fontMetrics().ascent();
    const auto asciiAdvance = uniformAsciiAdvance( *painter );
    const LineLength nbVisibleCols = getNbVisibleCols();
    const bool textWrap = scrolling_.textWrap();
    const auto firstColumn = scrolling_.firstColumn();

    const int paintDeviceHeight
        = static_cast<int>( std::floor( paintDevice->height() / viewport()->devicePixelRatio() ) );
    const int paintDeviceWidth
        = static_cast<int>( std::floor( paintDevice->width() / viewport()->devicePixelRatio() ) );

    const QPalette& palette = viewport()->palette();
    const HighlighterSet& highlighterSet = HighlighterSetCollection::get().currentActiveSet();

    // The margins are the Theme's; read at every repaint, so a Theme switch
    // reaches them (see the refresh registered in the constructor).
    const Theme& theme = Theme::active();
    const QColor marginColor = theme.color( ColorToken::ViewportMargin );
    const QColor marginBorderColor = theme.color( ColorToken::ViewportMarginBorder );
    const QBrush normalBulletBrush = QBrush( theme.color( ColorToken::Bullet ) );
    // What a Log Line is -- Match, Mark, or both -- is shown in the colors
    // defined once beside the Line Decorator, so the gutter bullets here and
    // the Table View's row backgrounds cannot drift apart.
    static const QBrush matchBulletBrush = QBrush( LineStatusColors::match() );
    static const QBrush markBrush = QBrush( LineStatusColors::mark() );
    static const QBrush markedMatchBrush = QBrush( LineStatusColors::markedMatch() );

    // Layout constants moved to anonymous namespace (see top of file).

    // The layout owns the margin arithmetic; painting only reads it.
    const auto layout = viewportGeometry();

    // The Log Lines to draw, already expanded and wrapped into the same Visual
    // Lines hit testing resolves points against. Painting builds none of its own.
    const auto& content = viewportContent();

    LOG_DEBUG << "drawing " << content.logLines.size() << " Log Lines";
    LOG_DEBUG << "Height: " << paintDeviceHeight;

    // Rows outside [firstRow, endRow) keep what they show.
    const int lastRow = endRow.value_or( std::numeric_limits<int>::max() / fontHeight );
    if ( firstRow > 0 || endRow.has_value() ) {
        painter->setClipRect( 0, firstRow * fontHeight, paintDeviceWidth,
                              ( lastRow - firstRow ) * fontHeight );
    }

    painter->fillRect( 0, 0, paintDeviceWidth, paintDeviceHeight,
                       palette.color( QPalette::Window ) );

    // First draw the bullet left margin
    painter->setPen( marginBorderColor );
    painter->fillRect( 0, 0, BulletAreaWidth, paintDeviceHeight, marginColor );

    // Column at which the content should start (pixels)
    const int contentStartPosX = layout.bulletZoneWidthPx();

    // Update the length of line numbers
    const int nbDigitsInLineNumber = layout.lineNumberDigits();
    QString lineNumberText;
    lineNumberText.reserve( nbDigitsInLineNumber );
    const auto lineNumberTextColor = theme.color( ColorToken::LineNumberText );

    // Draw the line numbers area
    int lineNumberAreaStartX = 0;
    if ( lineNumbersVisible_ ) {
        const auto lineNumberAreaWidth = layout.lineNumberAreaWidthPx();
        lineNumberAreaStartX = contentStartPosX;

        painter->fillRect( contentStartPosX - SeparatorWidth, 0,
                           lineNumberAreaWidth + SeparatorWidth, paintDeviceHeight, marginColor );

        painter->drawLine( contentStartPosX + lineNumberAreaWidth - SeparatorWidth, 0,
                           contentStartPosX + lineNumberAreaWidth - SeparatorWidth,
                           paintDeviceHeight );
    }
    else {
        painter->fillRect( contentStartPosX - SeparatorWidth, 0, SeparatorWidth + 1,
                           paintDeviceHeight, marginBorderColor );
        // contentStartPosX += SEPARATOR_WIDTH;
    }

    painter->drawLine( BulletAreaWidth, 0, BulletAreaWidth, paintDeviceHeight - 1 );

    // The Line Decorator owns every colour decision: the line's own
    // colours, and which of the ANSI colors, whole-line Highlighter, main
    // search, Color Labels, QuickFind and selection wins where, in that
    // order from low to high. It is constructed once per
    // repaint with the stable context, not once per line. That context is
    // built by the Decoration Setup, the one module that builds one for
    // either Presentation -- painting reads no setting and builds no
    // Highlighter itself. Only what the setup cannot know before the
    // repaint is passed in: the active Highlighter Set, the Search Limits --
    // Log Lines, as every Line Verdict is decided for a Log Line -- and this
    // view's palette.
    //
    // Every source it matches works against the raw line, so its Decoration
    // is in raw columns too -- the loop below moves a line's selection from
    // display to raw columns before decorating, and the finished Decoration
    // to display columns once afterwards. Tab expansion stays this view's
    // step.
    const auto linePalette = LinePalette::fromPalette( palette );
    // A Named Value is underlined with dots in the palette's text color, one
    // pixel on and one off (#647).
    QPen valueNameUnderline( palette.color( QPalette::Text ) );
    valueNameUnderline.setWidth( 1 );
    valueNameUnderline.setCapStyle( Qt::FlatCap );
    valueNameUnderline.setDashPattern( { 1.0, 1.0 } );

    const LineDecorator lineDecorator{ decorationSetup_.context(
        highlighterSet, SearchLimits{ searchStart_, searchEnd_ }, linePalette,
        LineStatusDisplay::InGutter ) };

    // Position in pixel of the base line of the line to print
    int yPos = 0;
    // The row of the Visual Line drawn at yPos.
    int row = 0;
    for ( const auto& viewportLogLine : content.logLines ) {
        const auto lineNumber = viewportLogLine.lineNumber;
        const QString& logLine = viewportLogLine.text;

        const int lineRows = static_cast<int>( viewportLogLine.visualLineCount );
        if ( row + lineRows <= firstRow || row >= lastRow ) {
            // Not painted, so not decorated either.
            row += lineRows;
            yPos += fontHeight * lineRows;
            continue;
        }
        row += lineRows;

        const int xPos = layout.textOriginX();

        const auto& wrappedLineView = viewportLogLine.wrapped;
        const QStringView expandedLine = wrappedLineView.unwrappedLine();

        // A Log Line is decorated once for as long as nothing its Decoration
        // depends on changes, however often it is painted as the view scrolls.
        const auto key = decorationKey( lineNumber );
        if ( !viewportLogLine.decorated.has_value()
             || !( viewportLogLine.decorated->key == key ) ) {
            const auto lineType = lines_->lineType( lineNumber );
            const auto verdict = lineDecorator.verdictFor( LogLine{ lineNumber, logLine }, lineType,
                                                           key.selectedAsWhole );

            // Is there something selected in the line? Selection columns come
            // from mouse/pixel positions against the rendered (tab-expanded)
            // text, so they are moved to raw columns for the Line Decorator.
            const auto selectionPortion = selection_.getPortionForLine( lineNumber );
            std::optional<HighlightedMatch> rawSelection;
            if ( selectionPortion.isValid() ) {
                rawSelection = inRawColumns(
                    logLine,
                    HighlightedMatch{ selectionPortion.startColumn(), selectionPortion.size(),
                                      palette.color( QPalette::HighlightedText ),
                                      palette.color( QPalette::Highlight ) } );
            }

            // The ANSI colors were read with the Log Line; they are resolved
            // against the Theme here, once for as long as this Decoration
            // holds, and are the lowest source.
            const auto ansiColors
                = decorationSetup_.ansiColorsFor( viewportLogLine.ansiColors, linePalette );

            // A Log Line shown with Value Names is decorated as the Log File
            // holds it, each Named Value colored as a whole, and moved to the
            // text shown before its tabs are expanded (#647).
            const auto& shown = viewportLogLine.shown;
            viewportLogLine.decorated = DecoratedLogLine{
                key, lineType,
                shown.hasNamedValues()
                    ? lineDecorator
                          .decorate( logLine, verdict, rawSelection, ansiColors,
                                     namedValueRuns( shown ) )
                          .inColumns( [ &shown ]( int rawColumn ) {
                              return static_cast<int>( shown.toShown(
                                  rawColumn, logsquirl::valuenames::Snap::ToStart ) );
                          } )
                          .inDisplayColumns( shown.text(), LineLength{ expandedLine.size() } )
                    : lineDecorator.decorate( logLine, verdict, rawSelection, ansiColors )
                          .inDisplayColumns( logLine, LineLength{ expandedLine.size() } )
            };
        }

        using LineTypeFlags = AbstractLogData::LineTypeFlags;
        const auto currentLineType = viewportLogLine.decorated->lineType;
        const auto& decoration = viewportLogLine.decorated->decoration;
        const auto& lineColors = decoration.lineColors();

        // Only the Visual Lines in the Viewport are drawn: the Log Line at the
        // top can start partway through, the one at the bottom can be cut off.
        const auto firstVisualLine = viewportLogLine.firstVisualLine;
        const auto visualLineCount = viewportLogLine.visualLineCount;
        const bool showsFirstVisualLine = firstVisualLine == 0;
        const bool showsLastVisualLine
            = firstVisualLine + visualLineCount == wrappedLineView.wrappedLinesCount();
        const auto finalLineHeight = fontHeight * static_cast<int>( visualLineCount );

        painter->fillRect( xPos - ContentMarginWidth, yPos,
                           viewport()->width() - xPos + ContentMarginWidth, finalLineHeight,
                           lineColors.backColor );

        // The Decoration covers the whole text; only the part of it in view
        // is drawn, each span as it is.
        LineDrawer lineDrawer( lineColors.backColor, valueNameUnderline );
        const auto firstVisibleColumn
            = std::clamp( textWrap ? 0_lcol : firstColumn, 0_lcol,
                          LineColumn{ logsquirl::isize( expandedLine ) } );
        const auto lastVisibleColumn = textWrap ? LineColumn{ logsquirl::isize( expandedLine ) }
                                                : firstColumn + nbVisibleCols;
        // The Named Values, in the display columns they are drawn in, are
        // underlined (#647).
        const auto& valueColumns = viewportLogLine.namedValueColumns;
        auto nextValue = valueColumns.begin();
        for ( const auto& span : decoration.spans() ) {
            if ( span.size() == 0_length || span.endColumn() < firstVisibleColumn
                 || span.startColumn() > lastVisibleColumn ) {
                continue;
            }
            const auto first = std::max( span.startColumn(), firstVisibleColumn );
            const auto last = std::min( span.endColumn(), lastVisibleColumn );
            if ( valueColumns.empty() ) {
                lineDrawer.addChunk( first, last, span.foreColor(), span.backColor() );
                continue;
            }

            // The span split where Named Values start and end.
            auto column = first.get();
            while ( column <= last.get() ) {
                while ( nextValue != valueColumns.end() && nextValue->end <= column ) {
                    ++nextValue;
                }
                if ( nextValue == valueColumns.end() || nextValue->start > last.get() ) {
                    lineDrawer.addChunk( LineColumn{ column }, last, span.foreColor(),
                                         span.backColor() );
                    break;
                }
                if ( nextValue->start > column ) {
                    lineDrawer.addChunk( LineColumn{ column }, LineColumn{ nextValue->start - 1 },
                                         span.foreColor(), span.backColor() );
                    column = nextValue->start;
                }
                const auto valueLast
                    = std::min<LineColumn::UnderlyingType>( last.get(), nextValue->end - 1 );
                lineDrawer.addChunk( LineColumn{ column }, LineColumn{ valueLast },
                                     span.foreColor(), span.backColor(), true );
                column = valueLast + 1;
            }
        }
        lineDrawer.draw( painter.get(), xPos, yPos, viewport()->width(), wrappedLineView,
                         firstVisualLine, visualLineCount, ContentMarginWidth, asciiAdvance );

        if ( key.selectedAsSingleLine || key.selectionStart >= 0_lcol ) {
            auto selectionPen = QPen( palette.color( QPalette::Highlight ) );
            selectionPen.setWidth( 1 );
            painter->setPen( selectionPen );
            if ( showsFirstVisualLine ) {
                painter->drawLine( xPos - ContentMarginWidth + 1, yPos, viewport()->width() - 1,
                                   yPos );
            }
            if ( showsLastVisualLine ) {
                painter->drawLine( xPos - ContentMarginWidth + 1, yPos + finalLineHeight - 1,
                                   viewport()->width() - 1, yPos + finalLineHeight - 1 );
            }
        }

        const int lineTopY = yPos;
        yPos += finalLineHeight;

        if ( !showsFirstVisualLine ) {
            // The bullet and the line number sit beside a Log Line's first
            // Visual Line, which is above the Viewport.
            continue;
        }

        // Then draw the bullet
        painter->setPen( theme.color( ColorToken::BulletOutline ) );
        const int circleSize = 3;
        const int arrowHeight = 4;
        const int middleXLine = BulletAreaWidth / 2;
        const int middleYLine = lineTopY + ( fontHeight / 2 );

        if ( currentLineType.testFlag( LineTypeFlags::Mark ) ) {
            // A pretty arrow if the line is marked
            const QPointF points[ 7 ] = {
                QPointF( 1, middleYLine - 2 ),
                QPointF( middleXLine, middleYLine - 2 ),
                QPointF( middleXLine, middleYLine - arrowHeight ),
                QPointF( BulletAreaWidth - 1, middleYLine ),
                QPointF( middleXLine, middleYLine + arrowHeight ),
                QPointF( middleXLine, middleYLine + 2 ),
                QPointF( 1, middleYLine + 2 ),
            };

            painter->setBrush( currentLineType.testFlag( LineTypeFlags::Match ) ? markedMatchBrush
                                                                                : markBrush );
            painter->drawPolygon( points, 7 );
        }
        else {
            // For pretty circles
            painter->setRenderHint( QPainter::Antialiasing );

            QBrush brush = normalBulletBrush;
            if ( currentLineType.testFlag( LineTypeFlags::Match ) )
                brush = matchBulletBrush;
            painter->setBrush( brush );
            painter->drawEllipse( middleXLine - circleSize, middleYLine - circleSize,
                                  circleSize * 2, circleSize * 2 );
        }

        // Draw the line number
        if ( lineNumbersVisible_ ) {
            // Shown from 1.
            formatLineNumber( lineNumberText, lineNumber.get() + 1, nbDigitsInLineNumber );
            painter->setPen( lineNumberTextColor );
            painter->drawText( lineNumberAreaStartX + LineNumberPadding, lineTopY + fontAscent,
                               lineNumberText );
        }
    } // For each line
}

// Draw the "pull to follow" bar and return a pixmap.
// The width is passed in "logic" pixels.
QPixmap AbstractLogView::drawPullToFollowBar( int width, qreal pixelRatio )
{
    static constexpr int barWidth = 40;
    QPixmap pixmap( static_cast<int>( width * pixelRatio ), static_cast<int>( barWidth * 6.0 ) );
    pixmap.setDevicePixelRatio( pixelRatio );
    pixmap.fill( this->palette().color( this->backgroundRole() ) );
    const int nbBars = width / ( barWidth * 2 ) + 1;

    QPainter painter( &pixmap );
    painter.setPen( Qt::NoPen );
    painter.setBrush( Theme::active().color( ColorToken::PullToFollowStripe ) );

    for ( int i = 0; i < nbBars; ++i ) {
        QPoint points[ 4 ] = { { ( i * 2 + 1 ) * barWidth, 0 },
                               { 0, ( i * 2 + 1 ) * barWidth },
                               { 0, ( i + 1 ) * 2 * barWidth },
                               { ( i + 1 ) * 2 * barWidth, 0 } };
        painter.drawConvexPolygon( points, 4 );
    }

    return pixmap;
}

void AbstractLogView::disableFollow()
{
    applyScroll( scrolling_.leaveFollow() );
}
