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

#include "valuenamesdialog.h"

#include <QAbstractButton>
#include <QAction>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QStringDecoder>
#include <QStyleOptionFrame>
#include <QTableWidget>
#include <QTextLayout>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtMath>

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <tuple>
#include <utility>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#include "buttonbar.h"
#include "entrylistdelegate.h"
#include "groupdialogcolumns.h"
#include "groupedits.h"
#include "groupexchange.h"
#include "groupimportprompt.h"
#include "iconloader.h"
#include "plaintext.h"
#include "spacing.h"
#include "textencoding.h"
#include "theme.h"
#include "valuenamer.h"
#include "valuenamescollection.h"

using logsquirl::valuenames::CsvImportOptions;
using logsquirl::valuenames::CsvImportWarning;
using logsquirl::valuenames::freeName;
using logsquirl::valuenames::GroupTable;
using logsquirl::valuenames::NameRow;
using logsquirl::valuenames::NameTable;
using logsquirl::valuenames::NamingGroup;
using logsquirl::valuenames::NamingRule;
using logsquirl::valuenames::Problem;
using logsquirl::valuenames::ruleNames;
using logsquirl::valuenames::tableNames;

namespace {

enum RuleColumn { RuleName = 0, RuleRegex = 1, RuleTemplate = 2 };
enum RowColumn { RowKey = 0, RowName = 1 };
// The columns of a rule's Look up rows: the capture group, its Name Table,
// and Edit table.
enum CaptureColumn {
    CaptureGroupColumn = 0,
    CaptureTableColumn = 1,
    CaptureEditColumn = 2,
    CaptureColumnCount = 3
};

// The side of a step's number in the rule editor, and of a capture group's.
constexpr int StepBadgeExtent = 18;
constexpr int GroupBadgeExtent = 16;
// How much of a capture group's color tints its text in the regex.
constexpr double GroupTint = 0.22;
// The height of the line under a capture group in the regex.
constexpr int GroupUnderline = 2;

// Marks the item of a capture group's Name Table choice that makes a new
// table: a table of the group may have that item's text as its name.
constexpr int NewTableRole = Qt::UserRole + 1;

QString separatorName( QChar separator )
{
    if ( separator == QLatin1Char( '\t' ) ) {
        return ValueNamesDialog::tr( "tab" );
    }
    if ( separator == QLatin1Char( ';' ) ) {
        return ValueNamesDialog::tr( "semicolon" );
    }
    return ValueNamesDialog::tr( "comma" );
}

// What is wrong with a group, told to the user. Rows are counted from 1.
// Every message takes its arguments in one arg() call: a key or a name may
// hold "%2" itself (a URL-encoded value), which a second call would replace.
QString problemMessage( const Problem& problem )
{
    switch ( problem.kind ) {
    case Problem::Kind::InvalidRuleRegex:
        return ValueNamesDialog::tr( "Rule \"%1\": the regex is not valid: %2" )
            .arg( problem.rule, problem.detail );
    case Problem::Kind::InvalidKeyRegex:
        return ValueNamesDialog::tr( "Table \"%1\", row %2: the key is not a valid regex: %3" )
            .arg( problem.table, QString::number( problem.row + 1 ), problem.detail );
    case Problem::Kind::DuplicateKey:
        return ValueNamesDialog::tr(
                   "Table \"%1\", row %2: the key \"%3\" is already in row %4, so this row "
                   "is never used" )
            .arg( problem.table, QString::number( problem.row + 1 ), problem.detail,
                  QString::number( problem.firstRow + 1 ) );
    case Problem::Kind::MissingKeyGroup:
        return ValueNamesDialog::tr(
                   "Table \"%1\", row %2: the name uses %3, but the key has no such group" )
            .arg( problem.table, QString::number( problem.row + 1 ), problem.detail );
    case Problem::Kind::UnknownTable:
        return ValueNamesDialog::tr( "Rule \"%1\": this group has no Name Table \"%2\"" )
            .arg( problem.rule, problem.detail );
    case Problem::Kind::UnknownCaptureGroup:
        return ValueNamesDialog::tr( "Rule \"%1\": the regex has no capture group %2" )
            .arg( problem.rule, problem.detail );
    case Problem::Kind::DuplicateCaptureGroup:
        return ValueNamesDialog::tr( "Rule \"%1\": capture group %2 is given a Name Table more "
                                     "than once; only the first is used" )
            .arg( problem.rule, problem.detail );
    case Problem::Kind::DuplicateRuleName:
        return ValueNamesDialog::tr( "Rule \"%1\": another rule of the group has this name" )
            .arg( problem.rule );
    case Problem::Kind::ControlCharacterInTemplate:
        return ValueNamesDialog::tr( "Rule \"%1\": the template holds a line break or control "
                                     "character, which is shown as a space" )
            .arg( problem.rule );
    case Problem::Kind::ControlCharacterInName:
        return ValueNamesDialog::tr( "Table \"%1\", row %2: the name holds a line break or "
                                     "control character, which is shown as a space" )
            .arg( problem.table, QString::number( problem.row + 1 ) );
    }
    return {};
}

QString csvWarningMessage( const CsvImportWarning& warning )
{
    switch ( warning.kind ) {
    case CsvImportWarning::Kind::DuplicateKey:
        return ValueNamesDialog::tr(
                   "CSV line %1: the key \"%2\" was already read on line %3; the first wins" )
            .arg( QString::number( warning.line ), warning.key,
                  QString::number( warning.firstLine ) );
    case CsvImportWarning::Kind::MissingColumn:
        return ValueNamesDialog::tr( "CSV line %1: no key or no name; the line is skipped" )
            .arg( warning.line );
    case CsvImportWarning::Kind::EmptyName:
        return ValueNamesDialog::tr( "CSV line %1: the name of \"%2\" is empty" )
            .arg( QString::number( warning.line ), warning.key );
    case CsvImportWarning::Kind::ControlCharacterInName:
        return ValueNamesDialog::tr( "CSV line %1: the name of \"%2\" holds a line break or "
                                     "control character, which is shown as a space" )
            .arg( QString::number( warning.line ), warning.key );
    }
    return {};
}

// The Name Tables of a rule's capture groups once its regex changed from
// oldPattern to newPattern. A table stays with its capture group: a named
// group renamed keeps it under its new name, the whole match's goes to group
// 1 when the first capture group appears, and that of a group gone goes too.
// While the new regex is not valid nothing is changed.
QList<GroupTable> adaptedGroupTables( const QList<GroupTable>& groupTables,
                                      const QString& oldPattern, const QString& newPattern )
{
    const QRegularExpression newRegex( newPattern );
    if ( !newRegex.isValid() ) {
        return groupTables;
    }
    const auto count = newRegex.captureCount();
    const auto newNames = newRegex.namedCaptureGroups();
    const QRegularExpression oldRegex( oldPattern );
    const auto oldNames = oldRegex.isValid() ? oldRegex.namedCaptureGroups() : QStringList{};

    // What a capture group of the new regex is assigned by.
    const auto keyOf = [ &newNames ]( qsizetype number ) {
        const auto name = newNames.value( number );
        return name.isEmpty() ? QString::number( number ) : name;
    };

    QList<GroupTable> adapted;
    QList<qsizetype> taken;
    for ( const auto& groupTable : groupTables ) {
        qsizetype number = -1;
        QString key;
        bool isNumber = false;
        const auto given = groupTable.group.toLongLong( &isNumber );
        if ( isNumber && given == 0 ) {
            number = count == 0 ? 0 : 1;
            key = count == 0 ? QStringLiteral( "0" ) : keyOf( 1 );
        }
        else if ( isNumber ) {
            if ( given >= 1 && given <= count ) {
                number = given;
                key = groupTable.group;
            }
        }
        else if ( const auto now = newNames.indexOf( groupTable.group ); now > 0 ) {
            number = now;
            key = groupTable.group;
        }
        else if ( const auto before = oldNames.indexOf( groupTable.group );
                  before > 0 && before <= count ) {
            number = before;
            key = keyOf( before );
        }

        if ( number < 0 || taken.contains( number ) ) {
            continue;
        }
        taken.append( number );
        adapted.append( GroupTable{ key, groupTable.table } );
    }
    return adapted;
}

// A number in a filled shape, extent pixels on each side: a step of the rule
// editor in a circle, a capture group in a rounded square of its color.
QPixmap numberBadge( const QString& number, const QColor& fill, const QColor& text,
                     const QColor& border, const QFont& font, int extent, bool round, qreal ratio )
{
    QPixmap pixmap( QSize( extent, extent ) * ratio );
    pixmap.setDevicePixelRatio( ratio );
    pixmap.fill( Qt::transparent );
    QPainter painter( &pixmap );
    painter.setRenderHint( QPainter::Antialiasing );
    painter.setPen( border.isValid() ? QPen( border, 1 ) : QPen( Qt::NoPen ) );
    painter.setBrush( fill );
    const QRectF shape( 0.5, 0.5, extent - 1.0, extent - 1.0 );
    constexpr qreal CornerRadius = 3;
    if ( round ) {
        painter.drawEllipse( shape );
    }
    else {
        painter.drawRoundedRect( shape, CornerRadius, CornerRadius );
    }
    auto numberFont = font;
    numberFont.setBold( true );
    // A number of one or two digits fits in the shape.
    numberFont.setPixelSize( std::max( 8, extent * 5 / 8 ) );
    painter.setFont( numberFont );
    painter.setPen( text );
    painter.drawText( QRectF( 0, 0, extent, extent ), Qt::AlignCenter, number );
    return pixmap;
}

// The warning sign after a Naming Rule that has a warning: a triangle with an
// exclamation mark, in the Theme's warning color.
QIcon warningSign( const QColor& color, int extent, qreal ratio )
{
    QPixmap pixmap( QSize( extent, extent ) * ratio );
    pixmap.setDevicePixelRatio( ratio );
    pixmap.fill( Qt::transparent );
    QPainter painter( &pixmap );
    painter.setRenderHint( QPainter::Antialiasing );
    // Drawn on a 16 x 16 grid.
    constexpr qreal Grid = 16;
    painter.scale( extent / Grid, extent / Grid );
    QPen pen( color, 1.6 );
    pen.setJoinStyle( Qt::RoundJoin );
    pen.setCapStyle( Qt::RoundCap );
    painter.setPen( pen );
    painter.setBrush( Qt::NoBrush );
    const QPolygonF triangle{ QPointF( 8, 2.5 ), QPointF( 14.5, 13.5 ), QPointF( 1.5, 13.5 ) };
    painter.drawPolygon( triangle );
    painter.drawLine( QPointF( 8, 6.5 ), QPointF( 8, 9.5 ) );
    painter.drawPoint( QPointF( 8, 11.6 ) );
    return QIcon( pixmap );
}

} // namespace

// The regex field of a Naming Rule (#1016): each capture group marked where
// it is written, tinted and underlined in its color. Painted over the line
// edit's own text, so that it edits, selects and scrolls as any other.
class CaptureGroupField : public QLineEdit {
public:
    struct Mark {
        qsizetype start = 0;
        qsizetype length = 0;
        QColor color;
    };

    using QLineEdit::QLineEdit;

    void setMarks( QList<Mark> marks )
    {
        marks_ = std::move( marks );
        update();
    }

protected:
    void paintEvent( QPaintEvent* event ) override;

private:
    std::optional<int> textOrigin( const QTextLine& line );

    QList<Mark> marks_;
};

// The x at which the line edit starts its text, scrolled and aligned as it
// is (#1056), from public API only. The line edit does not say where its
// text starts, but it says which cursor position a click at any x gives
// (cursorPositionAt), measured from where it draws its text. The first x at
// which a click goes past the first character is found by bisection; the
// text starts at the one x from which the same line, laid out here, puts
// that click past the first character and a click one pixel left of it not.
std::optional<int> CaptureGroupField::textOrigin( const QTextLine& line )
{
    const auto clicked = [ this ]( int column ) { return cursorPositionAt( QPoint( column, 0 ) ); };
    const auto textWidth = qCeil( line.naturalTextWidth() );
    // Scrolled or aligned, the text starts at most its width left of the
    // field and at most at its right edge.
    auto low = -textWidth - 1;
    auto high = width() + textWidth + 1;
    if ( clicked( low ) > 0 || clicked( high ) == 0 ) {
        return std::nullopt;
    }
    while ( high - low > 1 ) {
        const auto middle = low + ( high - low ) / 2;
        if ( clicked( middle ) > 0 ) {
            high = middle;
        }
        else {
            low = middle;
        }
    }
    const auto past = high;
    const auto atPosition = [ &line ]( int column ) { return line.xToCursor( column ); };
    const auto firstWidth = qCeil( line.cursorToX( 1 ) );
    for ( auto origin = past - firstWidth - 1; origin <= past + 1; ++origin ) {
        if ( atPosition( past - origin ) > 0 && atPosition( past - 1 - origin ) == 0 ) {
            return origin;
        }
    }
    return std::nullopt;
}

void CaptureGroupField::paintEvent( QPaintEvent* event )
{
    QLineEdit::paintEvent( event );
    const auto shown = displayText();
    if ( marks_.isEmpty() || !isEnabled() || shown.isEmpty() ) {
        return;
    }

    // Where the text is: laid out as the line edit lays it out, in its font.
    QTextLayout layout( shown, font(), this );
    QTextOption option;
    option.setWrapMode( QTextOption::NoWrap );
    option.setFlags( QTextOption::IncludeTrailingSpaces );
    layout.setTextOption( option );
    layout.beginLayout();
    auto line = layout.createLine();
    constexpr qreal Unbounded = 1e6;
    line.setLineWidth( Unbounded );
    layout.endLayout();
    const auto origin = textOrigin( line );
    if ( !origin ) {
        return;
    }

    QStyleOptionFrame panel;
    initStyleOption( &panel );
    const auto contents = style()
                              ->subElementRect( QStyle::SE_LineEditContents, &panel, this )
                              .marginsRemoved( textMargins() );
    const QFontMetrics metrics( font() );
    const auto top = contents.top() + ( contents.height() - metrics.height() + 1 ) / 2;
    // The line below the text, inside the field if there is no room under it.
    const auto underline
        = std::min( top + metrics.height(), contents.bottom() + 1 - GroupUnderline );

    QPainter painter( this );
    painter.setClipRect( contents );
    for ( const auto& mark : std::as_const( marks_ ) ) {
        // Every column the group's characters reach into, as their selection.
        const auto left = *origin + qFloor( line.cursorToX( static_cast<int>( mark.start ) ) );
        const auto right
            = *origin + qCeil( line.cursorToX( static_cast<int>( mark.start + mark.length ) ) );
        auto tint = mark.color;
        tint.setAlphaF( static_cast<float>( GroupTint ) );
        painter.fillRect( QRect( left, top, right - left, metrics.height() ), tint );
        painter.fillRect( QRect( left, underline, right - left, GroupUnderline ), mark.color );
    }
}

QString decodeCsvFile( const QByteArray& bytes )
{
    // A byte order mark says what it is.
    if ( const auto marked = QStringConverter::encodingForData( bytes ) ) {
        QStringDecoder decoder( *marked );
        return decoder.decode( bytes );
    }

    QStringDecoder utf8( QStringDecoder::Utf8 );
    QString text = utf8.decode( bytes );
    if ( !utf8.hasError() ) {
        return text;
    }

    // Not UTF-8: what a spreadsheet saves as "CSV" is in the ANSI code page.
#ifdef Q_OS_WIN
    const auto codePage = static_cast<int>( ::GetACP() );
#else
    constexpr int codePage = 1252;
#endif
    const auto* ansi = TextEncoding::forWindowsCodePage( codePage );
    if ( ansi == nullptr ) {
        ansi = TextEncoding::forMib( TextEncoding::Latin1Mib );
    }
    return ansi->toUnicode( bytes );
}

// --- NameTableCsvImportDialog ---

NameTableCsvImportDialog::NameTableCsvImportDialog( const QString& text, bool caseSensitive,
                                                    const QString& selectedTable, QWidget* parent )
    : QDialog( parent )
    , separator_( logsquirl::valuenames::detectCsvSeparator( text ) )
    , caseSensitive_( caseSensitive )
{
    setWindowTitle( tr( "Import CSV" ) );

    const auto records = logsquirl::valuenames::csvRecords( text, separator_ );
    qsizetype columns = 2;
    for ( const auto& record : records ) {
        columns = std::max( columns, record.fields.size() );
    }

    auto* layout = new QVBoxLayout( this );
    separatorLabel_ = new QLabel( tr( "Separator detected: %1" ).arg( separatorShown() ), this );
    layout->addWidget( separatorLabel_ );

    auto* form = new QFormLayout;
    keyColumn_ = new QSpinBox( this );
    keyColumn_->setRange( 1, static_cast<int>( columns ) );
    keyColumn_->setValue( 1 );
    nameColumn_ = new QSpinBox( this );
    nameColumn_->setRange( 1, static_cast<int>( columns ) );
    nameColumn_->setValue( 2 );
    form->addRow( tr( "Key column:" ), keyColumn_ );
    form->addRow( tr( "Name column:" ), nameColumn_ );
    target_ = new QComboBox( this );
    target_->addItem( tr( "New table (named after the file)" ),
                      static_cast<int>( CsvImportTarget::NewTable ) );
    if ( !selectedTable.isEmpty() ) {
        target_->addItem( tr( "Replace the rows of \"%1\"" ).arg( selectedTable ),
                          static_cast<int>( CsvImportTarget::ReplaceRows ) );
        target_->addItem( tr( "Append to \"%1\"" ).arg( selectedTable ),
                          static_cast<int>( CsvImportTarget::AppendRows ) );
    }
    form->addRow( tr( "Import into:" ), target_ );
    layout->addLayout( form );

    sameColumns_ = new QLabel( tr( "The key and the name need different columns." ), this );
    layout->addWidget( sameColumns_ );

    hasHeader_ = new QCheckBox( tr( "The first line is a header" ), this );
    layout->addWidget( hasHeader_ );

    // The first records, as they are read.
    constexpr int PreviewRecords = 8;
    auto* preview = new QTableWidget(
        static_cast<int>( std::min<qsizetype>( records.size(), PreviewRecords ) ),
        static_cast<int>( columns ), this );
    preview->setEditTriggers( QAbstractItemView::NoEditTriggers );
    for ( int row = 0; row < preview->rowCount(); ++row ) {
        const auto& fields = records[ row ].fields;
        for ( int column = 0; column < fields.size(); ++column ) {
            preview->setItem( row, column, new QTableWidgetItem( fields[ column ] ) );
        }
    }
    layout->addWidget( preview );

    buttons_ = new QDialogButtonBox( QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this );
    connect( buttons_, &QDialogButtonBox::accepted, this, &QDialog::accept );
    connect( buttons_, &QDialogButtonBox::rejected, this, &QDialog::reject );
    layout->addWidget( buttons_ );

    connect( keyColumn_, &QSpinBox::valueChanged, this,
             &NameTableCsvImportDialog::updateAcceptable );
    connect( nameColumn_, &QSpinBox::valueChanged, this,
             &NameTableCsvImportDialog::updateAcceptable );
    updateAcceptable();
}

void NameTableCsvImportDialog::updateAcceptable()
{
    const bool same = keyColumn_->value() == nameColumn_->value();
    sameColumns_->setVisible( same );
    buttons_->button( QDialogButtonBox::Ok )->setEnabled( !same );
}

CsvImportTarget NameTableCsvImportDialog::target() const
{
    return static_cast<CsvImportTarget>( target_->currentData().toInt() );
}

CsvImportOptions NameTableCsvImportDialog::options() const
{
    CsvImportOptions options;
    options.keyColumn = keyColumn_->value() - 1;
    options.nameColumn = nameColumn_->value() - 1;
    options.hasHeader = hasHeader_->isChecked();
    options.caseSensitive = caseSensitive_;
    return options;
}

QString NameTableCsvImportDialog::separatorShown() const
{
    return separatorName( separator_ );
}

// --- ValueNamesDialog ---

ValueNamesDialog::ValueNamesDialog( QWidget* parent )
    : QDialog( parent )
{
    setWindowTitle( tr( "Value Names" ) );
    resize( 1120, 760 );

    auto* mainLayout = new QVBoxLayout( this );
    auto* splitter = new QSplitter( Qt::Horizontal, this );
    mainLayout->addWidget( splitter, 1 );

    // --- Left: the Naming Groups ---
    groupList_ = new GroupList( logsquirl::groupexchange::GroupKind::ValueNames );

    // --- Middle: the selected group's name, its rules and its tables ---
    groupEditor_ = new QWidget;
    auto* groupNameLabel = new QLabel( tr( "Naming Group name:" ), groupEditor_ );
    groupName_ = new QLineEdit( groupEditor_ );
    groupName_->setObjectName( QStringLiteral( "groupName" ) );
    groupNameLabel->setBuddy( groupName_ );

    // The Naming Rules, in the order in which overlapping rules win: a row
    // each, its name and below it its regex.
    rulesList_ = new QListWidget( groupEditor_ );
    rulesList_->setObjectName( QStringLiteral( "rulesList" ) );
    rulesDelegate_ = new EntryListDelegate( rulesList_ );
    rulesList_->setItemDelegate( rulesDelegate_ );
    rulesList_->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    // The Button Bar under the rules, the same as under the Group List
    // (#1004).
    addRuleAction_ = new QAction( tr( "Add Naming Rule" ), this );
    removeRuleAction_ = new QAction( tr( "Remove Naming Rule" ), this );
    upRuleAction_ = new QAction( tr( "Move Naming Rule Up" ), this );
    downRuleAction_ = new QAction( tr( "Move Naming Rule Down" ), this );
    auto* ruleBar = new ButtonBar;
    const auto ruleButtons = ruleBar->addEntryButtons( addRuleAction_, removeRuleAction_,
                                                       upRuleAction_, downRuleAction_ );
    addRuleButton_ = ruleButtons[ 0 ];
    addRuleButton_->setObjectName( QStringLiteral( "addRuleButton" ) );
    removeRuleButton_ = ruleButtons[ 1 ];
    removeRuleButton_->setObjectName( QStringLiteral( "removeRuleButton" ) );
    upRuleButton_ = ruleButtons[ 2 ];
    upRuleButton_->setObjectName( QStringLiteral( "upRuleButton" ) );
    downRuleButton_ = ruleButtons[ 3 ];
    downRuleButton_->setObjectName( QStringLiteral( "downRuleButton" ) );

    // The Name Tables: a row each, its name and its row count. They are only
    // added and removed; the order is of no use.
    tablesList_ = new QListWidget( groupEditor_ );
    tablesList_->setObjectName( QStringLiteral( "tablesList" ) );
    tablesList_->setItemDelegate( new EntryListDelegate( tablesList_ ) );
    tablesList_->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    addRowAction_ = new QAction( tr( "Add a row" ), this );
    removeRowAction_ = new QAction( tr( "Remove the selected rows" ), this );
    pasteAction_ = new QAction( tr( "Paste rows" ), this );
    pasteAction_->setToolTip( tr( "Adds the rows copied from a spreadsheet: key, then name." ) );
    importCsvAction_ = new QAction( tr( "Import CSV..." ), this );
    exportCsvAction_ = new QAction( tr( "Export CSV..." ), this );
    addTableAction_ = new QAction( tr( "Add Name Table" ), this );
    removeTableAction_ = new QAction( tr( "Remove Name Table" ), this );
    auto* tableBar = new ButtonBar;
    tableBar->addButton( addTableAction_ )->setObjectName( QStringLiteral( "addTableButton" ) );
    tableBar->addSeparator();
    tableBar->addButton( removeTableAction_ )
        ->setObjectName( QStringLiteral( "removeTableButton" ) );
    tableBar->addStretch();
    // Pasting rows and importing a CSV file make a new table while none is
    // selected, so they are here too, not only under a table's rows.
    auto* tablesMenu = new QMenu( this );
    tablesMenu->addAction( pasteAction_ );
    tablesMenu->addSeparator();
    tablesMenu->addAction( importCsvAction_ );
    tablesMoreButton_ = tableBar->addMenuButton( QIcon(), tr( "More" ), tablesMenu );
    tablesMoreButton_->setObjectName( QStringLiteral( "tablesMore" ) );

    // --- Right: the Entry Editor of the selected rule or table ---
    auto* entryEditor = new QWidget;
    auto* entryEditorLayout = new QVBoxLayout( entryEditor );
    entryEditorLayout->setContentsMargins( 0, 0, 0, 0 );
    entryEditorLayout->setSpacing( Spacing::GroupSpacing );
    entryEditors_ = new QStackedWidget( entryEditor );
    entryEditors_->setObjectName( QStringLiteral( "entryEditors" ) );
    entryEditorLayout->addWidget( entryEditors_, 1 );
    noEntry_ = new QWidget( entryEditors_ );
    entryEditors_->addWidget( noEntry_ );

    // Between a field with its label and the next: the group spacing, of
    // which the layout's control spacing is already there.
    constexpr int BetweenFieldGroups = Spacing::GroupSpacing - Spacing::ControlSpacing;
    const auto labeled = []( const QString& text, QWidget* field, QWidget* owner ) {
        auto* label = new QLabel( text, owner );
        label->setBuddy( field );
        return label;
    };

    // A rule: its name, then the three steps a rule takes (#1016), each
    // numbered, with a hint, and its fields below it: Find, its regex with
    // Test... beside it; Look up, the Name Table of each capture group; Show
    // as, its template with buttons that insert the placeholders, and an
    // example from the sample Log Line.
    ruleEditor_ = new QWidget( entryEditors_ );
    ruleEditor_->setObjectName( QStringLiteral( "ruleEditor" ) );
    auto* ruleLayout = new QVBoxLayout( ruleEditor_ );
    ruleLayout->setContentsMargins( 0, 0, 0, 0 );
    ruleLayout->setSpacing( Spacing::ControlSpacing );
    ruleName_ = new QLineEdit( ruleEditor_ );
    ruleName_->setObjectName( QStringLiteral( "ruleName" ) );
    ruleLayout->addWidget( labeled( tr( "Name:" ), ruleName_, ruleEditor_ ) );
    ruleLayout->addWidget( ruleName_ );

    // A step's heading: its number, its name, which names the field, and
    // its hint; below it, indented under the name, its fields.
    const auto addStep = [ this, ruleLayout ]( const char* stepName, const QString& title,
                                               const QString& hint, QWidget* field ) {
        auto* heading = new QHBoxLayout;
        heading->setSpacing( Spacing::ControlSpacing );
        auto* badge = new QLabel( ruleEditor_ );
        badge->setObjectName( QString::fromLatin1( stepName ) + QStringLiteral( "Number" ) );
        badge->setProperty( "stepNumber", stepBadges_.size() + 1 );
        stepBadges_.append( badge );
        auto* titleLabel = new QLabel( title, ruleEditor_ );
        titleLabel->setObjectName( QString::fromLatin1( stepName ) );
        titleLabel->setBuddy( field );
        auto titleFont = titleLabel->font();
        titleFont.setBold( true );
        titleLabel->setFont( titleFont );
        auto* hintLabel = new QLabel( hint, ruleEditor_ );
        hintLabel->setObjectName( QString::fromLatin1( stepName ) + QStringLiteral( "Hint" ) );
        hintLabel->setWordWrap( true );
        Theme::setTextRole( *hintLabel, TextRole::Secondary );
        heading->addWidget( badge, 0, Qt::AlignTop );
        heading->addWidget( titleLabel, 0, Qt::AlignTop );
        heading->addWidget( hintLabel, 1, Qt::AlignTop );
        ruleLayout->addSpacing( BetweenFieldGroups );
        ruleLayout->addLayout( heading );
        auto* fields = new QVBoxLayout;
        fields->setSpacing( Spacing::ControlSpacing );
        fields->setContentsMargins( StepBadgeExtent + Spacing::ControlSpacing, 0, 0, 0 );
        ruleLayout->addLayout( fields );
        return fields;
    };

    // 1. Find: the regex, each capture group marked in its color.
    ruleRegex_ = new CaptureGroupField( ruleEditor_ );
    ruleRegex_->setObjectName( QStringLiteral( "ruleRegex" ) );
    testRuleButton_ = new QPushButton( tr( "Test..." ), ruleEditor_ );
    testRuleButton_->setObjectName( QStringLiteral( "testRuleButton" ) );
    testRuleButton_->setToolTip( tr( "Test the regex of the rule on Log Lines in the Regex Lab" ) );
    auto* findFields
        = addStep( "findStep", tr( "Find:" ),
                   tr( "a regex; each capture group is one value to name" ), ruleRegex_ );
    auto* regexRow = new QHBoxLayout;
    regexRow->setSpacing( Spacing::ControlSpacing );
    regexRow->addWidget( ruleRegex_, 1 );
    regexRow->addWidget( testRuleButton_ );
    findFields->addLayout( regexRow );

    // 2. Look up: which Name Table each capture group is looked up in, a row
    // each -- the group in its color, the choice of its table, and Edit
    // table, which selects that table.
    captureGroups_ = new QTableWidget( 0, CaptureColumnCount, ruleEditor_ );
    captureGroups_->setObjectName( QStringLiteral( "captureGroups" ) );
    captureGroups_->setHorizontalHeaderLabels( { tr( "Capture group" ), tr( "Name Table" ), {} } );
    captureGroups_->setEditTriggers( QAbstractItemView::NoEditTriggers );
    captureGroups_->setSelectionMode( QAbstractItemView::NoSelection );
    captureGroups_->setFocusPolicy( Qt::NoFocus );
    captureGroups_->setShowGrid( false );
    captureGroups_->setTextElideMode( Qt::ElideMiddle );
    captureGroups_->horizontalHeader()->setSectionResizeMode( CaptureGroupColumn,
                                                              QHeaderView::ResizeToContents );
    captureGroups_->horizontalHeader()->setSectionResizeMode( CaptureTableColumn,
                                                              QHeaderView::Stretch );
    captureGroups_->horizontalHeader()->setSectionResizeMode( CaptureEditColumn,
                                                              QHeaderView::ResizeToContents );
    // A long capture group is elided rather than pushing its table aside.
    constexpr int CaptureGroupChars = 24;
    captureGroups_->horizontalHeader()->setMaximumSectionSize(
        CaptureGroupChars
        * QFontMetrics( EntryListDelegate::defaultPatternFont() ).averageCharWidth() );
    captureGroups_->verticalHeader()->hide();
    auto* lookUpFields = addStep( "lookUpStep", tr( "Look up:" ),
                                  tr( "each capture group in a Name Table" ), captureGroups_ );
    lookUpFields->addWidget( captureGroups_ );
    ruleLayout->setStretchFactor( lookUpFields, 1 );

    // 3. Show as: the template, the buttons that insert its placeholders at
    // the cursor, and what the first value of the sample becomes.
    ruleTemplate_ = new QLineEdit( ruleEditor_ );
    ruleTemplate_->setObjectName( QStringLiteral( "ruleTemplate" ) );
    ruleTemplate_->setPlaceholderText( NamingRule::defaultTemplate() );
    auto* showAsFields
        = addStep( "showAsStep", tr( "Show as:" ),
                   tr( "what the Text View shows in place of the value" ), ruleTemplate_ );
    auto* templateRow = new QHBoxLayout;
    templateRow->setSpacing( Spacing::ControlSpacing );
    templateRow->addWidget( ruleTemplate_, 1 );
    // The placeholders are not translated: the template is written with them.
    for ( const auto& [ button, placeholder, buttonName, tip ] :
          { std::tuple{ &insertValueButton_, QStringLiteral( "{value}" ), "insertValue",
                        tr( "Insert {value}, the raw value, at the cursor" ) },
            std::tuple{ &insertNameButton_, QStringLiteral( "{name}" ), "insertName",
                        tr( "Insert {name}, the name from the Name Table, at the cursor" ) } } ) {
        *button = new QPushButton( placeholder, ruleEditor_ );
        ( *button )->setObjectName( QString::fromLatin1( buttonName ) );
        ( *button )->setToolTip( tip );
        // Clicked, it leaves the focus, the cursor and the selection in the
        // template.
        ( *button )->setFocusPolicy( Qt::TabFocus );
        templateRow->addWidget( *button );
        connect( *button, &QPushButton::clicked, this,
                 [ this, text = placeholder ] { insertPlaceholder( text ); } );
    }
    showAsFields->addLayout( templateRow );
    ruleExample_ = new QLabel( ruleEditor_ );
    ruleExample_->setObjectName( QStringLiteral( "ruleExample" ) );
    ruleExample_->setTextFormat( Qt::RichText );
    ruleExample_->setWordWrap( true );
    Theme::setTextRole( *ruleExample_, TextRole::Secondary );
    showAsFields->addWidget( ruleExample_ );
    entryEditors_->addWidget( ruleEditor_ );

    // A table: its name, how its keys match, and its rows with a Button Bar
    // under them: Add, Remove, and More with Paste rows and the CSV files.
    tableEditor_ = new QWidget( entryEditors_ );
    tableEditor_->setObjectName( QStringLiteral( "tableEditor" ) );
    auto* tableLayout = new QVBoxLayout( tableEditor_ );
    tableLayout->setContentsMargins( 0, 0, 0, 0 );
    tableLayout->setSpacing( Spacing::ControlSpacing );
    tableName_ = new QLineEdit( tableEditor_ );
    tableName_->setObjectName( QStringLiteral( "tableName" ) );
    tableLayout->addWidget( labeled( tr( "Name:" ), tableName_, tableEditor_ ) );
    tableLayout->addWidget( tableName_ );
    caseSensitive_ = new QCheckBox( tr( "Keys are case-sensitive" ), tableEditor_ );
    caseSensitive_->setObjectName( QStringLiteral( "caseSensitive" ) );
    // Its option in the two equal columns of the form style (ADR 0030).
    auto* tableOptions = new QGridLayout;
    tableOptions->setHorizontalSpacing( Spacing::ControlSpacing );
    tableOptions->setColumnStretch( 0, 1 );
    tableOptions->setColumnStretch( 1, 1 );
    tableOptions->addWidget( caseSensitive_, 0, 0, Qt::AlignTop );
    // Beside it, the rules that use the table, each a link that selects the
    // rule (#1016).
    usedBy_ = new QWidget( tableEditor_ );
    usedBy_->setObjectName( QStringLiteral( "usedBy" ) );
    auto* usedByLayout = new QHBoxLayout( usedBy_ );
    usedByLayout->setContentsMargins( 0, 0, 0, 0 );
    usedByLayout->setSpacing( Spacing::ControlSpacing );
    usedByCaption_ = new QLabel( usedBy_ );
    usedByCaption_->setObjectName( QStringLiteral( "usedByCaption" ) );
    usedByCaption_->setWordWrap( true );
    Theme::setTextRole( *usedByCaption_, TextRole::Secondary );
    usedByLayout->addWidget( usedByCaption_, 0, Qt::AlignTop );
    usedByLinks_ = new QVBoxLayout;
    usedByLinks_->setSpacing( Spacing::ControlSpacing );
    usedByLayout->addLayout( usedByLinks_, 1 );
    tableOptions->addWidget( usedBy_, 0, 1, Qt::AlignTop );
    tableLayout->addLayout( tableOptions );
    rowsTable_ = new QTableWidget( 0, 2, tableEditor_ );
    rowsTable_->setObjectName( QStringLiteral( "rowsTable" ) );
    rowsTable_->setHorizontalHeaderLabels( { tr( "Key regex" ), tr( "Name" ) } );
    rowsTable_->horizontalHeader()->setSectionResizeMode( QHeaderView::Stretch );
    rowsTable_->setSelectionBehavior( QAbstractItemView::SelectRows );
    editTriggers_ = rowsTable_->editTriggers();
    auto* rowsMenu = new QMenu( this );
    rowsMenu->addAction( pasteAction_ );
    rowsMenu->addSeparator();
    rowsMenu->addAction( importCsvAction_ );
    rowsMenu->addAction( exportCsvAction_ );
    auto* rowBar = new ButtonBar;
    rowBar->addButton( addRowAction_ )->setObjectName( QStringLiteral( "addRowButton" ) );
    rowBar->addSeparator();
    rowBar->addButton( removeRowAction_ )->setObjectName( QStringLiteral( "removeRowButton" ) );
    rowBar->addStretch();
    rowsMoreButton_ = rowBar->addMenuButton( QIcon(), tr( "More" ), rowsMenu );
    rowsMoreButton_->setObjectName( QStringLiteral( "rowsMore" ) );
    tableLayout->addWidget( ButtonBar::attach( rowsTable_, rowBar, tableEditor_ ), 1 );
    entryEditors_->addWidget( tableEditor_ );

    // The preview of a sample Log Line and the warnings of the group, below
    // whichever entry is edited.
    auto* previewLine = new QFrame( entryEditor );
    previewLine->setFrameShape( QFrame::HLine );
    previewLine->setFrameShadow( QFrame::Sunken );
    entryEditorLayout->addWidget( previewLine );
    auto* previewLayout = new QVBoxLayout;
    previewLayout->setSpacing( Spacing::ControlSpacing );
    previewInput_ = new QLineEdit( entryEditor );
    previewInput_->setObjectName( QStringLiteral( "previewInput" ) );
    previewInput_->setPlaceholderText(
        tr( "Paste a sample Log Line here: all rules of the group run on it, "
            "checked or not" ) );
    previewLayout->addWidget( labeled( tr( "Preview:" ), previewInput_, entryEditor ) );
    previewLayout->addWidget( previewInput_ );
    previewResult_ = new QLabel( entryEditor );
    previewResult_->setObjectName( QStringLiteral( "previewResult" ) );
    previewResult_->setTextFormat( Qt::RichText );
    previewResult_->setTextInteractionFlags( Qt::TextSelectableByMouse );
    previewResult_->setWordWrap( true );
    previewLayout->addWidget( previewResult_ );
    warnings_ = new QListWidget( entryEditor );
    warnings_->setObjectName( QStringLiteral( "warnings" ) );
    // A few warnings are seen at once; more scroll, so that the editor
    // above keeps its room.
    constexpr int ShownWarnings = 6;
    warnings_->setMaximumHeight( ShownWarnings * warnings_->fontMetrics().lineSpacing() );
    previewLayout->addWidget( warnings_ );
    entryEditorLayout->addLayout( previewLayout );

    GroupDialogColumns::layOutGroup(
        *groupEditor_, groupNameLabel, groupName_,
        { GroupDialogColumns::EntryList{
              tr( "Naming Rules" ), ButtonBar::attach( rulesList_, ruleBar, groupEditor_ ), 3 },
          GroupDialogColumns::EntryList{
              tr( "Name Tables" ), ButtonBar::attach( tablesList_, tableBar, groupEditor_ ), 2 } },
        entryEditor );
    GroupDialogColumns::layOutDialog( *splitter, *groupList_, *groupEditor_ );

    buttonBox_ = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Apply, this );
    mainLayout->addWidget( buttonBox_ );

    connect( groupList_, &GroupList::currentChanged, this, &ValueNamesDialog::groupSelected );
    connect( groupList_, &GroupList::newRequested, this, &ValueNamesDialog::addGroup );
    connect( groupList_, &GroupList::deleteRequested, this, &ValueNamesDialog::deleteGroup );
    connect( groupList_, &GroupList::moveRequested, this, &ValueNamesDialog::moveGroup );
    connect( groupList_, &GroupList::shareRequested, this, &ValueNamesDialog::shareGroup );
    connect( groupList_, &GroupList::copyRequested, this, &ValueNamesDialog::copyGroup );
    connect( groupList_, &GroupList::exportRequested, this, &ValueNamesDialog::exportGroup );
    connect( groupList_, &GroupList::importRequested, this, &ValueNamesDialog::importGroups );
    connect( groupName_, &QLineEdit::textEdited, this, &ValueNamesDialog::groupRenamed );
    connect( groupName_, &QLineEdit::editingFinished, this, &ValueNamesDialog::groupNameFinished );
    // Enter ends the typing and is no OK (#1060). The field sees it first, so
    // it still says its editing is finished, and the name is made unique.
    GroupDialogColumns::endTypingOnEnter( *groupName_ );

    connect( addRuleAction_, &QAction::triggered, this, &ValueNamesDialog::addRule );
    connect( removeRuleAction_, &QAction::triggered, this, &ValueNamesDialog::removeRule );
    connect( upRuleAction_, &QAction::triggered, this, &ValueNamesDialog::moveRuleUp );
    connect( downRuleAction_, &QAction::triggered, this, &ValueNamesDialog::moveRuleDown );
    connect( rulesList_, &QListWidget::currentRowChanged, this, &ValueNamesDialog::ruleSelected );
    for ( const auto& [ field, column ] :
          { std::pair{ ruleName_, RuleName },
            std::pair{ static_cast<QLineEdit*>( ruleRegex_ ), RuleRegex },
            std::pair{ ruleTemplate_, RuleTemplate } } ) {
        connect( field, &QLineEdit::textEdited, this,
                 [ this, column ]( const QString& text ) { ruleFieldEdited( column, text ); } );
        connect( field, &QLineEdit::editingFinished, this, &ValueNamesDialog::ruleFieldFinished );
        field->installEventFilter( this );
    }
    connect( testRuleButton_, &QPushButton::clicked, this, &ValueNamesDialog::testRule );

    connect( addTableAction_, &QAction::triggered, this, &ValueNamesDialog::addTable );
    connect( removeTableAction_, &QAction::triggered, this, &ValueNamesDialog::removeTable );
    connect( tablesList_, &QListWidget::currentRowChanged, this, &ValueNamesDialog::tableSelected );
    connect( tableName_, &QLineEdit::textEdited, this, &ValueNamesDialog::tableNameEdited );
    connect( tableName_, &QLineEdit::editingFinished, this, &ValueNamesDialog::tableNameFinished );
    tableName_->installEventFilter( this );
    connect( caseSensitive_, &QCheckBox::toggled, this, &ValueNamesDialog::caseSensitivityChanged );
    connect( addRowAction_, &QAction::triggered, this, &ValueNamesDialog::addRow );
    connect( removeRowAction_, &QAction::triggered, this, &ValueNamesDialog::removeRows );
    connect( rowsTable_, &QTableWidget::itemChanged, this, &ValueNamesDialog::rowEdited );
    connect( importCsvAction_, &QAction::triggered, this, &ValueNamesDialog::importCsv );
    connect( exportCsvAction_, &QAction::triggered, this, &ValueNamesDialog::exportCsv );
    connect( pasteAction_, &QAction::triggered, this, &ValueNamesDialog::paste );

    connect( previewInput_, &QLineEdit::textChanged, this, &ValueNamesDialog::showPreviewLine );
    previewInput_->installEventFilter( this );
    connect( buttonBox_, &QDialogButtonBox::clicked, this, &ValueNamesDialog::resolveDialog );

    setLogFont( EntryListDelegate::defaultPatternFont() );
    // Before the rules are listed: a rule with a warning shows its sign.
    loadIcons();

    // A copy: OK and Apply hand it back, Cancel drops it.
    groups_ = ValueNamesCollection::getSynced().ownGroups();
    populateGroups( groups_.isEmpty() ? -1 : 0 );

    // The icons and the colors of the capture groups follow the Theme.
    Theme::whenApplied( this, [ this ] {
        loadIcons();
        populateCaptureGroups();
        updatePreview();
    } );
}

ValueNamesDialog::~ValueNamesDialog()
{
    // ~QDialog hides the dialog after the groups are gone, which takes the
    // focus from a field and finishes its editing.
    for ( auto* field : std::initializer_list<QLineEdit*>{ groupName_, ruleName_, ruleRegex_,
                                                           ruleTemplate_, tableName_ } ) {
        disconnect( field, &QLineEdit::editingFinished, this, nullptr );
    }
}

void ValueNamesDialog::loadIcons()
{
    loadListEditIcons( addRuleAction_, removeRuleAction_, upRuleAction_, downRuleAction_ );
    // The tables and rows are only added and removed.
    QAction unusedUp;
    QAction unusedDown;
    loadListEditIcons( addTableAction_, removeTableAction_, &unusedUp, &unusedDown );
    loadListEditIcons( addRowAction_, removeRowAction_, &unusedUp, &unusedDown );
    const auto more = IconLoader().load( QStringLiteral( "more-16" ) );
    rowsMoreButton_->setIcon( more );
    tablesMoreButton_->setIcon( more );

    // The numbers of the rule editor's steps, and the sign of a rule with a
    // warning, in the Theme's colors.
    const auto& theme = Theme::active();
    const auto ratio = devicePixelRatioF();
    for ( auto* badge : std::as_const( stepBadges_ ) ) {
        badge->setPixmap( numberBadge(
            badge->property( "stepNumber" ).toString(), theme.color( ColorToken::Panel ),
            theme.color( ColorToken::WindowText ), theme.color( ColorToken::Border ), font(),
            StepBadgeExtent, true, ratio ) );
    }
    warningIcon_ = warningSign( theme.color( ColorToken::StatusWarning ),
                                QFontMetrics( rulesList_->font() ).ascent(), ratio );
}

void ValueNamesDialog::setLogFont( const QFont& font )
{
    rulesDelegate_->setPatternFont( font );
    const auto logFont = rulesDelegate_->patternFont();
    for ( auto* widget : std::initializer_list<QWidget*>{
              ruleRegex_, previewInput_, previewResult_, insertValueButton_, insertNameButton_ } ) {
        widget->setFont( logFont );
    }
    // The capture groups of the Look up rows are written in it too.
    populateCaptureGroups();
}

void ValueNamesDialog::setRegexLabAccess( RegexLabAccess access )
{
    regexLabAccess_ = std::move( access );
}

// --- What is selected ---

NamingGroup* ValueNamesDialog::currentGroup()
{
    if ( teamRow_ >= 0 && teamRow_ < teamEdits_.groups().size() ) {
        return &teamEdits_.groups()[ teamRow_ ];
    }
    return groupRow_ >= 0 && groupRow_ < groups_.size() ? &groups_[ groupRow_ ] : nullptr;
}

const NamingGroup* ValueNamesDialog::currentGroup() const
{
    if ( teamRow_ >= 0 && teamRow_ < teamEdits_.groups().size() ) {
        return &teamEdits_.groups()[ teamRow_ ];
    }
    return groupRow_ >= 0 && groupRow_ < groups_.size() ? &groups_[ groupRow_ ] : nullptr;
}

bool ValueNamesDialog::editable() const
{
    return teamRow_ < 0 || teamEdits_.isEditable();
}

const NameTable* ValueNamesDialog::currentTable() const
{
    const auto* group = currentGroup();
    if ( group == nullptr || tableRow_ < 0 || tableRow_ >= group->tables().size() ) {
        return nullptr;
    }
    return &group->tables()[ tableRow_ ];
}

void ValueNamesDialog::changeRules( const std::function<void( QList<NamingRule>& )>& change )
{
    auto* group = currentGroup();
    if ( group == nullptr || !editable() ) {
        return;
    }
    auto rules = group->rules();
    change( rules );
    group->setRules( rules );
}

void ValueNamesDialog::changeTables( const std::function<void( QList<NameTable>& )>& change )
{
    auto* group = currentGroup();
    if ( group == nullptr || !editable() ) {
        return;
    }
    auto tables = group->tables();
    change( tables );
    group->setTables( tables );
}

// --- Naming Groups ---

void ValueNamesDialog::populateGroups( int selectRow )
{
    groupList_->setOwnGroups( GroupList::namesOf( groups_ ) );
    groupList_->setCurrent( GroupList::Section::Own, selectRow );
}

void ValueNamesDialog::groupSelected( GroupList::Section section, int row )
{
    // One group is shown at a time; what was changed in the one shown before
    // stays in this dialog's copy until OK, Apply or Cancel.
    groupRow_ = section == GroupList::Section::Own ? row : -1;
    teamRow_ = section == GroupList::Section::Team ? row : -1;
    showGroup();
}

void ValueNamesDialog::showGroup()
{
    csvWarnings_.clear();

    const auto* group = currentGroup();
    groupEditor_->setEnabled( group != nullptr );
    groupName_->setText( group != nullptr ? group->name() : QString{} );
    groupName_->setReadOnly( !editable() );
    rowsTable_->setEditTriggers( editable() ? editTriggers_ : QAbstractItemView::NoEditTriggers );
    // The first rule is edited, or the first table when there is no rule.
    const auto hasRules = group != nullptr && !group->rules().isEmpty();
    const auto hasTables = group != nullptr && !group->tables().isEmpty();
    populateTables( !hasRules && hasTables ? 0 : -1 );
    populateRules( hasRules ? 0 : -1 );
    updateButtons();
    updatePreview();
}

void ValueNamesDialog::groupRenamed( const QString& name )
{
    auto* group = currentGroup();
    if ( group == nullptr || !editable() ) {
        return;
    }
    group->setName( name );
    if ( teamRow_ >= 0 ) {
        groupList_->setName( GroupList::Section::Team, teamRow_, name );
    }
    else {
        groupList_->setName( GroupList::Section::Own, groupRow_, name );
    }
}

void ValueNamesDialog::groupNameFinished()
{
    makeGroupNamesUnique();
    if ( const auto* group = currentGroup();
         group != nullptr && groupName_->text() != group->name() ) {
        groupName_->setText( group->name() );
    }
}

void ValueNamesDialog::makeGroupNamesUnique()
{
    // The user's own groups among themselves, and the Team groups.
    const auto makeUnique = [ this ]( QList<NamingGroup>& groups, GroupList::Section section ) {
        QStringList taken;
        for ( int row = 0; row < groups.size(); ++row ) {
            auto& group = groups[ row ];
            auto name = group.name().trimmed();
            if ( name.isEmpty() ) {
                name = tr( "New Naming Group" );
            }
            name = freeName( name, taken );
            taken.append( name );
            if ( name != group.name() ) {
                group.setName( name );
                groupList_->setName( section, row, name );
            }
        }
    };
    makeUnique( groups_, GroupList::Section::Own );
    if ( teamEdits_.isEditable() ) {
        makeUnique( teamEdits_.groups(), GroupList::Section::Team );
    }
}

void ValueNamesDialog::addGroup( GroupList::Section section )
{
    if ( section == GroupList::Section::Team ) {
        if ( !teamEdits_.isEditable() ) {
            return;
        }
        auto& teamGroups = teamEdits_.groups();
        teamGroups.append( NamingGroup::createNewGroup(
            freeName( tr( "New Naming Group" ), teamEdits_.names() ) ) );
        groupList_->setTeamGroups( teamEdits_.names(), true );
        groupList_->setCurrent( section, static_cast<int>( teamGroups.size() ) - 1 );
        return;
    }

    QStringList taken;
    for ( const auto& group : groups_ ) {
        taken.append( group.name() );
    }
    groups_.append( NamingGroup::createNewGroup( freeName( tr( "New Naming Group" ), taken ) ) );
    populateGroups( static_cast<int>( groups_.size() ) - 1 );
}

void ValueNamesDialog::deleteGroup( GroupList::Section section, int row )
{
    if ( section == GroupList::Section::Team ) {
        // The Group List asked whether it goes for the whole team.
        if ( !teamEdits_.isEditable() || row < 0 || row >= teamEdits_.groups().size() ) {
            return;
        }
        teamEdits_.groups().removeAt( row );
        groupList_->setTeamGroups( teamEdits_.names(), true );
        return;
    }

    if ( section != GroupList::Section::Own || row < 0 || row >= groups_.size() ) {
        return;
    }
    groups_.removeAt( row );
    populateGroups( std::min( row, static_cast<int>( groups_.size() ) - 1 ) );
}

void ValueNamesDialog::moveGroup( int row, int offset )
{
    const auto to = row + offset;
    if ( row < 0 || row >= groups_.size() || to < 0 || to >= groups_.size() ) {
        return;
    }
    groups_.move( row, to );
    populateGroups( to );
}

// --- Naming Rules ---

void ValueNamesDialog::populateRules( int selectRow )
{
    updating_ = true;
    const auto* group = currentGroup();
    const auto ruleCount = group != nullptr ? static_cast<int>( group->rules().size() ) : 0;
    rulesList_->clear();
    for ( int row = 0; row < ruleCount; ++row ) {
        rulesList_->addItem( new QListWidgetItem );
        updateRuleRow( row );
    }
    rulesList_->setCurrentRow( selectRow );
    ruleRow_ = selectRow;
    if ( selectRow >= 0 ) {
        deselectTable();
    }
    regexEditStart_.reset();
    populateRuleFields();
    updating_ = false;

    populateCaptureGroups();
    showEntryEditor();
    updateButtons();
}

void ValueNamesDialog::updateRuleRow( int row )
{
    const auto* group = currentGroup();
    auto* item = rulesList_->item( row );
    if ( group == nullptr || item == nullptr || row >= group->rules().size() ) {
        return;
    }
    const auto& rule = group->rules()[ row ];
    item->setText( rule.name );
    item->setData( EntryListDelegate::PatternRole, rule.pattern );
    // A rule that a warning of the group names shows the warning sign, and
    // the warning as its tooltip (#1016).
    const auto warnings = ruleWarnings_.value( rule.name );
    item->setIcon( warnings.isEmpty() ? QIcon() : warningIcon_ );
    item->setToolTip( warnings.isEmpty() ? rule.pattern : warnings.join( QLatin1Char( '\n' ) ) );
}

void ValueNamesDialog::ruleSelected()
{
    if ( updating_ ) {
        return;
    }
    ruleRow_ = rulesList_->currentRow();
    regexEditStart_.reset();
    updating_ = true;
    if ( ruleRow_ >= 0 ) {
        csvWarnings_.clear();
        deselectTable();
    }
    populateRuleFields();
    updating_ = false;
    populateCaptureGroups();
    showEntryEditor();
    updateButtons();
    updatePreview();
}

void ValueNamesDialog::ruleFieldEdited( int column, const QString& text )
{
    if ( updating_ || ruleRow_ < 0 ) {
        return;
    }
    const auto row = ruleRow_;
    // The regex is adapted from what it was when this edit began: a capture
    // group gone for a few keystrokes keeps its Name Table.
    if ( column == RuleRegex && !regexEditStart_.has_value() ) {
        if ( const auto* group = currentGroup(); group != nullptr && row < group->rules().size() ) {
            regexEditStart_ = group->rules()[ row ];
        }
    }
    editRule( row, column, text );
    // Its row in the Entry List shows it at once.
    updateRuleRow( row );
}

void ValueNamesDialog::ruleFieldFinished()
{
    regexEditStart_.reset();
    // Ended by the dialog filling the fields itself: they show the rule.
    if ( updating_ ) {
        return;
    }
    // The field and the row show the rule as kept: a name made unique, the
    // default template for none.
    updating_ = true;
    populateRuleFields();
    updating_ = false;
    updateRuleRow( ruleRow_ );
}

void ValueNamesDialog::populateRuleFields()
{
    const auto* group = currentGroup();
    const bool selected = group != nullptr && ruleRow_ >= 0 && ruleRow_ < group->rules().size();
    const auto rule = selected ? group->rules()[ ruleRow_ ] : NamingRule{};
    const auto fill = [ & ]( QLineEdit* field, const QString& text ) {
        if ( field->text() != text ) {
            field->setText( text );
        }
        field->setEnabled( selected );
        field->setReadOnly( !editable() );
    };
    fill( ruleName_, selected ? rule.name : QString{} );
    fill( ruleRegex_, selected ? rule.pattern : QString{} );
    fill( ruleTemplate_, selected ? rule.displayTemplate : QString{} );
    // A rule of a group that cannot be changed is still tested, without
    // Apply.
    testRuleButton_->setEnabled( selected );
    insertValueButton_->setEnabled( selected && editable() );
    insertNameButton_->setEnabled( selected && editable() );
}

void ValueNamesDialog::insertPlaceholder( const QString& placeholder )
{
    if ( ruleRow_ < 0 || ruleTemplate_->isReadOnly() || !ruleTemplate_->isEnabled() ) {
        return;
    }
    // At the cursor, in place of what is selected, as if typed (#1016).
    ruleTemplate_->insert( placeholder );
    ruleFieldEdited( RuleTemplate, ruleTemplate_->text() );
    ruleTemplate_->setFocus();
}

// A rule or a table is selected, never both: selecting one takes the
// selection from the other list.
void ValueNamesDialog::deselectRule()
{
    const QSignalBlocker blocker( rulesList_ );
    rulesList_->setCurrentRow( -1 );
    ruleRow_ = -1;
    regexEditStart_.reset();
    const auto wasUpdating = std::exchange( updating_, true );
    populateRuleFields();
    updating_ = wasUpdating;
    populateCaptureGroups();
}

void ValueNamesDialog::deselectTable()
{
    const QSignalBlocker blocker( tablesList_ );
    tablesList_->setCurrentRow( -1 );
    tableRow_ = -1;
    populateRows();
}

void ValueNamesDialog::showEntryEditor()
{
    if ( ruleRow_ >= 0 ) {
        entryEditors_->setCurrentWidget( ruleEditor_ );
    }
    else if ( currentTable() != nullptr ) {
        entryEditors_->setCurrentWidget( tableEditor_ );
    }
    else {
        entryEditors_->setCurrentWidget( noEntry_ );
    }
}

// Opens the Regex Lab over the dialog, which waits for its answer, with the
// selected rule's regex read as the rule reads it: a regular expression,
// case-sensitive, with QRegularExpression, both shown fixed. Apply writes the
// regex back as if it was typed in its field.
void ValueNamesDialog::testRule()
{
    using Option = RegexLabWindow::Option;

    const auto* group = currentGroup();
    if ( group == nullptr || ruleRow_ < 0 || ruleRow_ >= group->rules().size() ) {
        return;
    }
    const auto row = ruleRow_;
    const RegularExpressionPattern tested( group->rules()[ row ].pattern, true, false, false,
                                           false );
    showRegexLab(
        RegexLabOpening{ .engine = RegexpEngine::QRegularExpression,
                         .parent = this,
                         .modal = true,
                         .offerApply = editable(),
                         .sampleSource = regexLabAccess_.sampleSource },
        [ &tested ]( RegexLabWindow& lab ) {
            lab.setOptionsKept( {}, Option::MatchCase | Option::UseRegexp );
            lab.setPattern( tested );
        },
        this,
        [ this, row ]( const RegularExpressionPattern& pattern ) {
            applyTestedRule( row, pattern.pattern );
        } );
}

void ValueNamesDialog::applyTestedRule( int row, const QString& pattern )
{
    const auto* group = currentGroup();
    if ( group == nullptr || !editable() || row < 0 || row >= group->rules().size() ) {
        return;
    }
    regexEditStart_.reset();
    editRule( row, RuleRegex, pattern );
    updateRuleRow( row );
    if ( row == ruleRow_ ) {
        updating_ = true;
        populateRuleFields();
        updating_ = false;
    }
}

QString ValueNamesDialog::editRule( int row, int column, QString text )
{
    bool patternChanged = false;

    changeRules( [ & ]( QList<NamingRule>& rules ) {
        if ( row < 0 || row >= rules.size() ) {
            return;
        }
        auto& rule = rules[ row ];
        switch ( column ) {
        case RuleName:
            // Unique in the group: the warnings tell the rules apart by name.
            text = text.trimmed();
            if ( text.isEmpty() ) {
                text = tr( "Rule" );
            }
            text = freeName( text, ruleNames( rules, row ) );
            rule.name = text;
            break;
        case RuleRegex: {
            patternChanged = rule.pattern != text;
            const auto& from = regexEditStart_.has_value() ? *regexEditStart_ : rule;
            rule.groupTables = adaptedGroupTables( from.groupTables, from.pattern, text );
            rule.pattern = text;
            break;
        }
        case RuleTemplate:
            if ( text.isEmpty() ) {
                text = NamingRule::defaultTemplate();
            }
            rule.displayTemplate = text;
            break;
        default:
            break;
        }
    } );

    if ( patternChanged && row == ruleRow_ ) {
        populateCaptureGroups();
    }
    updatePreview();
    return text;
}

void ValueNamesDialog::addRule()
{
    auto* group = currentGroup();
    if ( group == nullptr || !editable() ) {
        return;
    }
    logsquirl::valuenames::addRule( *group, NamingRule{}, tr( "Rule" ) );
    const auto row = static_cast<int>( group->rules().size() ) - 1;
    populateRules( row );
    ruleRegex_->setFocus();
    updatePreview();
}

void ValueNamesDialog::removeRule()
{
    const auto* group = currentGroup();
    if ( group == nullptr || ruleRow_ < 0 || ruleRow_ >= group->rules().size() ) {
        return;
    }
    const auto row = ruleRow_;
    changeRules( [ row ]( QList<NamingRule>& rules ) { rules.removeAt( row ); } );
    populateRules( std::min( row, static_cast<int>( group->rules().size() ) - 1 ) );
    updatePreview();
}

void ValueNamesDialog::moveRuleUp()
{
    moveRule( -1 );
}

void ValueNamesDialog::moveRuleDown()
{
    moveRule( 1 );
}

void ValueNamesDialog::moveRule( int offset )
{
    const auto* group = currentGroup();
    const auto from = ruleRow_;
    const auto to = from + offset;
    if ( group == nullptr || from < 0 || to < 0 || to >= group->rules().size() ) {
        return;
    }
    changeRules( [ from, to ]( QList<NamingRule>& rules ) { rules.move( from, to ); } );
    populateRules( to );
    updatePreview();
}

void ValueNamesDialog::populateCaptureGroups()
{
    captureGroups_->setRowCount( 0 );
    ruleRegex_->setMarks( {} );
    const auto* group = currentGroup();
    if ( group == nullptr || ruleRow_ < 0 || ruleRow_ >= group->rules().size() ) {
        return;
    }
    const auto rule = group->rules()[ ruleRow_ ];
    const QRegularExpression regex( rule.pattern );
    if ( !regex.isValid() ) {
        return;
    }

    struct CaptureGroup {
        // Its number, 0 for the whole match.
        int number = 0;
        // As written in the regex, or "whole match".
        QString text;
        // Its number, and its name if it has one, as the warnings give it.
        QString label;
        // What the rule names it by: its name if it has one, else its number.
        QString key;
        // Its number, when it is named.
        QString numbered;
    };
    QList<CaptureGroup> captureGroups;
    const auto count = regex.captureCount();
    if ( count == 0 ) {
        captureGroups.append( CaptureGroup{
            0, tr( "whole match" ), tr( "whole match" ), QStringLiteral( "0" ), {} } );
    }
    const auto names = regex.namedCaptureGroups();
    // Where each group is written, which the regex field marks in the color
    // its Look up row shows it in (#1016).
    const auto spans = logsquirl::valuenames::captureGroupSpans( rule.pattern );
    const auto& theme = Theme::active();
    QList<CaptureGroupField::Mark> marks;
    for ( int number = 1; number <= count; ++number ) {
        const auto name = names.value( number );
        const auto numberText = QString::number( number );
        const auto span = spans.value( number - 1 );
        const auto text
            = span.length > 0 ? rule.pattern.mid( span.start, span.length ) : numberText;
        if ( span.length > 0 ) {
            marks.append( CaptureGroupField::Mark{
                span.start, span.length,
                theme.captureGroupColor( static_cast<std::size_t>( number - 1 ) ) } );
        }
        if ( name.isEmpty() ) {
            captureGroups.append( CaptureGroup{ number, text, numberText, numberText, {} } );
        }
        else {
            captureGroups.append( CaptureGroup{ number, text,
                                                QStringLiteral( "%1 (%2)" ).arg( numberText, name ),
                                                name, numberText } );
        }
    }
    ruleRegex_->setMarks( marks );

    const auto ratio = devicePixelRatioF();
    captureGroups_->setRowCount( static_cast<int>( captureGroups.size() ) );
    for ( int row = 0; row < captureGroups.size(); ++row ) {
        const auto& captureGroup = captureGroups[ row ];
        // Its number and its text, in the color of its mark in the regex.
        const auto color = theme.captureGroupColor(
            static_cast<std::size_t>( std::max( captureGroup.number, 1 ) - 1 ) );
        auto* item = new QTableWidgetItem( captureGroup.text );
        item->setFlags( Qt::ItemIsEnabled );
        item->setForeground( color );
        item->setFont( rulesDelegate_->patternFont() );
        if ( captureGroup.number > 0 ) {
            item->setIcon( QIcon( numberBadge( QString::number( captureGroup.number ), color,
                                               theme.color( ColorToken::Base ), QColor(), font(),
                                               GroupBadgeExtent, false, ratio ) ) );
            item->setToolTip( tr( "Capture group %1" ).arg( captureGroup.label ) );
        }
        else {
            item->setToolTip(
                tr( "The regex has no capture group: its whole match is looked up" ) );
        }
        captureGroups_->setItem( row, CaptureGroupColumn, item );

        auto* combo = new QComboBox( captureGroups_ );
        combo->setObjectName( QStringLiteral( "captureGroupTable" ) );
        combo->addItem( tr( "(none)" ), QString{} );
        for ( const auto& table : group->tables() ) {
            combo->addItem( table.name, table.name );
        }
        auto chosen = rule.tableFor( captureGroup.key );
        if ( chosen.isEmpty() && !captureGroup.numbered.isEmpty() ) {
            chosen = rule.tableFor( captureGroup.numbered );
        }
        auto index = combo->findData( chosen );
        if ( index < 0 && !chosen.isEmpty() ) {
            // A table the group does not have: shown, so that it is not lost
            // unseen. The warnings tell of it.
            combo->addItem( chosen, chosen );
            index = combo->count() - 1;
        }
        // After the group's tables: a table made for this capture group (#886).
        combo->addItem( tr( "New Name Table..." ) );
        combo->setItemData( combo->count() - 1, true, NewTableRole );
        combo->setCurrentIndex( std::max( index, 0 ) );
        combo->setEnabled( editable() );

        // Edit table selects the chosen table in its Entry List; there is
        // none to edit, and it shows nothing, while no table of the group is
        // chosen. (The view shows a cell widget whatever it was set to.)
        auto* editTable = new QPushButton( captureGroups_ );
        editTable->setObjectName( QStringLiteral( "editTable" ) );
        editTable->setProperty( "linkButton", true );
        editTable->setCursor( Qt::PointingHandCursor );
        const auto showEditTable = [ this, editTable, combo ] {
            const auto table = combo->currentData().toString();
            const auto* shown = currentGroup();
            const bool exists
                = !table.isEmpty() && shown != nullptr && shown->table( table ) != nullptr;
            editTable->setText( exists ? tr( "Edit table" ) : QString() );
            editTable->setEnabled( exists );
            editTable->setToolTip( exists ? tr( "Select the Name Table %1" ).arg( table )
                                          : QString() );
        };
        showEditTable();
        connect( editTable, &QPushButton::clicked, this,
                 [ this, combo ] { selectTable( combo->currentData().toString() ); } );

        connect( combo, &QComboBox::currentIndexChanged, this,
                 [ this, combo, showEditTable, key = captureGroup.key,
                   numbered = captureGroup.numbered ] {
                     if ( combo->currentData( NewTableRole ).toBool() ) {
                         newTableForCaptureGroup( key, numbered );
                     }
                     else {
                         captureGroupTableChosen( key, numbered, combo->currentData().toString() );
                         showEditTable();
                     }
                 } );
        captureGroups_->setCellWidget( row, CaptureTableColumn, combo );
        captureGroups_->setCellWidget( row, CaptureEditColumn, editTable );
    }
}

void ValueNamesDialog::selectTable( const QString& name )
{
    const auto* group = currentGroup();
    if ( group == nullptr ) {
        return;
    }
    for ( int row = 0; row < group->tables().size(); ++row ) {
        if ( group->tables()[ row ].name == name ) {
            // As if clicked in its Entry List: the rule is deselected.
            tablesList_->setCurrentRow( row );
            tablesList_->setFocus();
            return;
        }
    }
}

void ValueNamesDialog::selectRule( int row )
{
    const auto* group = currentGroup();
    if ( group == nullptr || row < 0 || row >= group->rules().size() ) {
        return;
    }
    rulesList_->setCurrentRow( row );
    rulesList_->setFocus();
}

void ValueNamesDialog::updateUsedBy()
{
    // The links shown so far go: the rules have changed or another table
    // is selected.
    while ( auto* item = usedByLinks_->takeAt( 0 ) ) {
        if ( auto* widget = item->widget() ) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    const auto* group = currentGroup();
    const auto* table = currentTable();
    if ( group == nullptr || table == nullptr ) {
        usedByCaption_->clear();
        return;
    }

    // One link per rule and capture group that use the table, in the order
    // of the rules.
    int links = 0;
    for ( int row = 0; row < group->rules().size(); ++row ) {
        const auto& rule = group->rules()[ row ];
        for ( const auto& groupTable : rule.groupTables ) {
            if ( groupTable.table != table->name ) {
                continue;
            }
            const auto text = groupTable.group == QStringLiteral( "0" )
                                  ? tr( "%1, whole match" ).arg( rule.name )
                                  : tr( "%1, group %2" ).arg( rule.name, groupTable.group );
            auto* link = new QPushButton( text, usedBy_ );
            link->setObjectName( QStringLiteral( "usedByLink" ) );
            link->setProperty( "linkButton", true );
            link->setCursor( Qt::PointingHandCursor );
            link->setToolTip( tr( "Select the Naming Rule %1" ).arg( rule.name ) );
            connect( link, &QPushButton::clicked, this, [ this, row ] { selectRule( row ); } );
            usedByLinks_->addWidget( link, 0, Qt::AlignLeft );
            // Shown with the editor, or at once if it is shown already.
            link->show();
            ++links;
        }
    }
    usedByCaption_->setText( links > 0 ? tr( "Used by:" ) : tr( "Used by no Naming Rule" ) );
}

void ValueNamesDialog::captureGroupTableChosen( const QString& group, const QString& numbered,
                                                const QString& table )
{
    const auto row = ruleRow_;
    changeRules( [ & ]( QList<NamingRule>& rules ) {
        if ( row < 0 || row >= rules.size() ) {
            return;
        }
        auto& groupTables = rules[ row ].groupTables;
        groupTables.removeIf( [ & ]( const GroupTable& groupTable ) {
            return groupTable.group == group
                   || ( !numbered.isEmpty() && groupTable.group == numbered );
        } );
        if ( !table.isEmpty() ) {
            groupTables.append( GroupTable{ group, table } );
        }
    } );
    updatePreview();
}

void ValueNamesDialog::newTableForCaptureGroup( const QString& group, const QString& numbered )
{
    auto* namingGroup = currentGroup();
    if ( namingGroup == nullptr || !editable() ) {
        return;
    }
    // Named after a named capture group, made unique; an unnamed one's
    // table gets a new table's name.
    NameTable table;
    if ( !numbered.isEmpty() ) {
        table.name = group;
    }
    const auto name = logsquirl::valuenames::addTable( *namingGroup, table );
    captureGroupTableChosen( group, numbered, name );

    // The table is selected for editing, in place of the rule; the combo box
    // that chose it goes with the capture groups shown again: deleted later,
    // as a table view's cell widgets are.
    populateTables( static_cast<int>( namingGroup->tables().size() ) - 1 );
    // Its rows can be filled in at once, its name changed in its field.
    tableName_->setFocus();
    tableName_->selectAll();
}

// --- Name Tables ---

void ValueNamesDialog::populateTables( int selectRow )
{
    updating_ = true;
    tablesList_->clear();
    if ( const auto* group = currentGroup() ) {
        for ( int row = 0; row < group->tables().size(); ++row ) {
            tablesList_->addItem( new QListWidgetItem );
            updateTableRow( row );
        }
    }
    tablesList_->setCurrentRow( selectRow );
    tableRow_ = selectRow;
    if ( selectRow >= 0 ) {
        deselectRule();
    }
    updating_ = false;

    populateRows();
    showEntryEditor();
    updateButtons();
}

void ValueNamesDialog::updateTableRow( int row )
{
    const auto* group = currentGroup();
    auto* item = tablesList_->item( row );
    if ( group == nullptr || item == nullptr || row < 0 || row >= group->tables().size() ) {
        return;
    }
    const auto& table = group->tables()[ row ];
    item->setText( table.name );
    item->setData( EntryListDelegate::DetailRole,
                   tr( "%n row(s)", nullptr, static_cast<int>( table.rows.size() ) ) );
}

void ValueNamesDialog::tableSelected()
{
    if ( updating_ ) {
        return;
    }
    tableRow_ = tablesList_->currentRow();
    csvWarnings_.clear();
    if ( tableRow_ >= 0 ) {
        deselectRule();
    }
    populateRows();
    showEntryEditor();
    updateButtons();
    updatePreview();
}

void ValueNamesDialog::tableNameEdited( const QString& text )
{
    if ( updating_ || currentTable() == nullptr ) {
        return;
    }
    // Renamed as it is typed: the list and the rules follow at once. The
    // field shows what was typed until editing is finished.
    renameTable( tableRow_, text );
    updateTableRow( tableRow_ );
}

void ValueNamesDialog::tableNameFinished()
{
    // The field shows the name as kept: unique in the group, never empty.
    // Ended by the dialog filling the field itself, it shows that already.
    if ( const auto* table = currentTable();
         !updating_ && table != nullptr && tableName_->text() != table->name ) {
        updating_ = true;
        tableName_->setText( table->name );
        updating_ = false;
    }
}

QString ValueNamesDialog::renameTable( int row, const QString& text )
{
    const auto* group = currentGroup();
    if ( group == nullptr || row < 0 || row >= group->tables().size() ) {
        return text;
    }
    if ( !editable() ) {
        return group->tables()[ row ].name;
    }

    // Unique in the group: the rules find their tables by name.
    auto name = text.trimmed();
    if ( name.isEmpty() ) {
        name = logsquirl::valuenames::newTableName( tableNames( group->tables(), row ) );
    }
    name = freeName( name, tableNames( group->tables(), row ) );
    const auto oldName = group->tables()[ row ].name;
    if ( name == oldName ) {
        return name;
    }

    changeTables( [ & ]( QList<NameTable>& tables ) { tables[ row ].name = name; } );
    // The rules that used the table use it under its new name.
    changeRules( [ & ]( QList<NamingRule>& rules ) {
        for ( auto& rule : rules ) {
            for ( auto& groupTable : rule.groupTables ) {
                if ( groupTable.table == oldName ) {
                    groupTable.table = name;
                }
            }
        }
    } );

    populateCaptureGroups();
    updatePreview();
    return name;
}

void ValueNamesDialog::addTable()
{
    auto* group = currentGroup();
    if ( group == nullptr || !editable() ) {
        return;
    }
    logsquirl::valuenames::addTable( *group, NameTable{} );
    const auto row = static_cast<int>( group->tables().size() ) - 1;
    populateTables( row );
    populateCaptureGroups();
    // Named at once, in the field beside the list.
    tableName_->setFocus();
    tableName_->selectAll();
    updatePreview();
}

void ValueNamesDialog::removeTable()
{
    const auto* group = currentGroup();
    if ( currentTable() == nullptr ) {
        return;
    }
    const auto row = tableRow_;
    const auto removedName = currentTable()->name;
    changeTables( [ row ]( QList<NameTable>& tables ) { tables.removeAt( row ); } );
    // The rules that used it use no table there any more, as a rename
    // follows into them.
    changeRules( [ & ]( QList<NamingRule>& rules ) {
        for ( auto& rule : rules ) {
            rule.groupTables.removeIf(
                [ & ]( const GroupTable& groupTable ) { return groupTable.table == removedName; } );
        }
    } );
    populateTables( std::min( row, static_cast<int>( group->tables().size() ) - 1 ) );
    populateCaptureGroups();
    updatePreview();
}

void ValueNamesDialog::caseSensitivityChanged( bool caseSensitive )
{
    if ( updating_ || currentTable() == nullptr ) {
        return;
    }
    const auto row = tableRow_;
    changeTables( [ row, caseSensitive ]( QList<NameTable>& tables ) {
        tables[ row ].caseSensitive = caseSensitive;
    } );
    updatePreview();
}

void ValueNamesDialog::populateRows()
{
    const auto wasUpdating = std::exchange( updating_, true );
    const auto* table = currentTable();
    const auto rows = table != nullptr ? table->rows : QList<NameRow>{};
    rowsTable_->setRowCount( static_cast<int>( rows.size() ) );
    for ( int row = 0; row < rows.size(); ++row ) {
        rowsTable_->setItem( row, RowKey, new QTableWidgetItem( rows[ row ].key ) );
        rowsTable_->setItem( row, RowName, new QTableWidgetItem( rows[ row ].name ) );
    }
    tableName_->setText( table != nullptr ? table->name : QString{} );
    tableName_->setEnabled( table != nullptr );
    updateTableRow( tableRow_ );
    tableName_->setReadOnly( !editable() );
    caseSensitive_->setChecked( table != nullptr && table->caseSensitive );
    caseSensitive_->setEnabled( table != nullptr && editable() );
    rowsTable_->setEnabled( table != nullptr );
    updateUsedBy();
    updating_ = wasUpdating;
}

void ValueNamesDialog::rowEdited( QTableWidgetItem* item )
{
    if ( updating_ || item == nullptr || currentTable() == nullptr ) {
        return;
    }
    const auto tableRow = tableRow_;
    const auto row = item->row();
    const auto column = item->column();
    const auto text = item->text();
    changeTables( [ & ]( QList<NameTable>& tables ) {
        auto& rows = tables[ tableRow ].rows;
        if ( row < 0 || row >= rows.size() ) {
            return;
        }
        if ( column == RowKey ) {
            rows[ row ].key = text;
        }
        else {
            rows[ row ].name = text;
        }
    } );
    updatePreview();
}

void ValueNamesDialog::addRow()
{
    const auto* table = currentTable();
    if ( table == nullptr ) {
        return;
    }
    const auto tableRow = tableRow_;
    changeTables(
        [ tableRow ]( QList<NameTable>& tables ) { tables[ tableRow ].rows.append( NameRow{} ); } );
    populateRows();
    const auto row = rowsTable_->rowCount() - 1;
    rowsTable_->selectRow( row );
    rowsTable_->editItem( rowsTable_->item( row, RowKey ) );
}

void ValueNamesDialog::removeRows()
{
    if ( currentTable() == nullptr ) {
        return;
    }
    QList<int> rows;
    for ( const auto& index : rowsTable_->selectionModel()->selectedRows() ) {
        rows.append( index.row() );
    }
    std::sort( rows.begin(), rows.end(), std::greater<>() );
    const auto tableRow = tableRow_;
    changeTables( [ & ]( QList<NameTable>& tables ) {
        for ( const auto row : rows ) {
            tables[ tableRow ].rows.removeAt( row );
        }
    } );
    populateRows();
    updatePreview();
}

void ValueNamesDialog::importCsvText( const QString& text, const CsvImportOptions& options,
                                      CsvImportTarget target, const QString& newTableName )
{
    const auto* group = currentGroup();
    if ( group == nullptr ) {
        return;
    }
    const auto imported = logsquirl::valuenames::importCsv( text, options );

    if ( target == CsvImportTarget::NewTable || currentTable() == nullptr ) {
        changeTables( [ & ]( QList<NameTable>& tables ) {
            NameTable table;
            const auto taken = tableNames( tables );
            table.name = newTableName.isEmpty() ? logsquirl::valuenames::newTableName( taken )
                                                : freeName( newTableName, taken );
            table.caseSensitive = options.caseSensitive;
            table.rows = imported.rows;
            tables.append( table );
        } );
        populateTables( static_cast<int>( group->tables().size() ) - 1 );
        populateCaptureGroups();
    }
    else {
        const auto tableRow = tableRow_;
        const bool append = target == CsvImportTarget::AppendRows;
        changeTables( [ & ]( QList<NameTable>& tables ) {
            auto& rows = tables[ tableRow ].rows;
            if ( !append ) {
                rows.clear();
            }
            rows.append( imported.rows );
        } );
        populateRows();
    }
    showCsvWarnings( imported.warnings );
    updatePreview();
}

QString ValueNamesDialog::exportCsvText() const
{
    const auto* table = currentTable();
    return table != nullptr ? logsquirl::valuenames::exportCsv( table->rows ) : QString{};
}

void ValueNamesDialog::pasteRows( const QString& text )
{
    const auto* group = currentGroup();
    if ( group == nullptr ) {
        return;
    }
    if ( currentTable() == nullptr ) {
        changeTables( []( QList<NameTable>& tables ) {
            NameTable table;
            table.name = logsquirl::valuenames::newTableName( tableNames( tables ) );
            tables.append( table );
        } );
        populateTables( static_cast<int>( group->tables().size() ) - 1 );
        populateCaptureGroups();
    }

    CsvImportOptions options;
    options.caseSensitive = currentTable()->caseSensitive;
    const auto imported = logsquirl::valuenames::importCsv( text, options );
    const auto tableRow = tableRow_;
    changeTables(
        [ & ]( QList<NameTable>& tables ) { tables[ tableRow ].rows.append( imported.rows ); } );
    populateRows();
    showCsvWarnings( imported.warnings );
    updatePreview();
}

void ValueNamesDialog::importCsv()
{
    if ( currentGroup() == nullptr ) {
        return;
    }
    const auto file = QFileDialog::getOpenFileName(
        this, tr( "Import CSV" ), {}, tr( "CSV files (*.csv *.tsv *.txt);;All files (*)" ) );
    if ( file.isEmpty() ) {
        return;
    }
    QFile input( file );
    if ( !input.open( QIODevice::ReadOnly ) ) {
        logsquirl::plaintext::warning( this, tr( "Import CSV" ),
                                       tr( "The file %1 could not be read." ).arg( file ) );
        return;
    }
    const auto text = decodeCsvFile( input.readAll() );

    const auto* table = currentTable();
    NameTableCsvImportDialog options( text, table != nullptr && table->caseSensitive,
                                      table != nullptr ? table->name : QString{}, this );
    if ( options.exec() != QDialog::Accepted ) {
        return;
    }
    importCsvText( text, options.options(), options.target(),
                   QFileInfo( file ).completeBaseName() );
}

void ValueNamesDialog::exportCsv()
{
    const auto* table = currentTable();
    if ( table == nullptr ) {
        return;
    }
    const auto file = QFileDialog::getSaveFileName( this, tr( "Export CSV" ),
                                                    table->name + QStringLiteral( ".csv" ),
                                                    tr( "CSV files (*.csv);;All files (*)" ) );
    if ( file.isEmpty() ) {
        return;
    }
    QFile output( file );
    if ( !output.open( QIODevice::WriteOnly | QIODevice::Truncate )
         || output.write( exportCsvText().toUtf8() ) < 0 ) {
        logsquirl::plaintext::warning( this, tr( "Export CSV" ),
                                       tr( "The file %1 could not be written." ).arg( file ) );
    }
}

void ValueNamesDialog::paste()
{
    pasteRows( QGuiApplication::clipboard()->text() );
}

void ValueNamesDialog::showCsvWarnings( const QList<CsvImportWarning>& warnings )
{
    csvWarnings_.clear();
    for ( const auto& warning : warnings ) {
        csvWarnings_.append( csvWarningMessage( warning ) );
    }
}

// --- Preview and warnings ---

void ValueNamesDialog::updatePreview()
{
    warnings_->clear();
    ruleWarnings_.clear();
    const auto* group = currentGroup();
    if ( group == nullptr ) {
        previewNamer_ = {};
        showPreviewLine();
        return;
    }

    for ( const auto& problem : logsquirl::valuenames::validate( *group ) ) {
        const auto message = problemMessage( problem );
        warnings_->addItem( message );
        if ( !problem.rule.isEmpty() ) {
            ruleWarnings_[ problem.rule ].append( message );
        }
    }
    warnings_->addItems( csvWarnings_ );
    // The rows of the rules show which have a warning.
    for ( int row = 0; row < rulesList_->count(); ++row ) {
        updateRuleRow( row );
    }
    updateUsedBy();

    // The group checked or not: the preview shows what the group does.
    auto previewed = *group;
    previewed.setEnabled( true );
    previewNamer_ = logsquirl::valuenames::ValueNamer( { previewed } );

    showPreviewLine();
}

void ValueNamesDialog::showRuleExample(
    const QList<logsquirl::valuenames::NamedValue>& namedValues )
{
    shownExample_.clear();
    const auto* group = currentGroup();
    if ( group == nullptr || ruleRow_ < 0 || ruleRow_ >= group->rules().size() ) {
        ruleExample_->clear();
        return;
    }
    if ( previewInput_->text().isEmpty() ) {
        ruleExample_->setText(
            tr( "A sample Log Line in the preview below shows what a value becomes." ) );
        return;
    }
    // The first value the sample gives for the rule, and what it is shown as.
    const auto& ruleName = group->rules()[ ruleRow_ ].name;
    const auto first = std::find_if(
        namedValues.begin(), namedValues.end(),
        [ &ruleName ]( const auto& namedValue ) { return namedValue.rule == ruleName; } );
    if ( first == namedValues.end() ) {
        ruleExample_->setText( tr( "The sample Log Line gives this rule no value to name." ) );
        return;
    }
    shownExample_ = tr( "%1 becomes %2" ).arg( first->value, first->shown );
    ruleExample_->setText(
        tr( "%1 becomes %2" )
            .arg( first->value.toHtmlEscaped(),
                  QStringLiteral( "<u>%1</u>" ).arg( first->shown.toHtmlEscaped() ) ) );
}

void ValueNamesDialog::showPreviewLine()
{
    const auto sample = previewInput_->text();
    if ( sample.isEmpty() || currentGroup() == nullptr ) {
        shownPreview_ = sample;
        previewResult_->clear();
        showRuleExample( {} );
        return;
    }

    const auto namedValues = previewNamer_.namedValues( sample );
    shownPreview_ = logsquirl::valuenames::shownLine( sample, namedValues );
    showRuleExample( namedValues );

    // The Named Values underlined, as the views mark them.
    QString html = QStringLiteral( "<span style=\"white-space: pre-wrap\">" );
    qsizetype position = 0;
    for ( const auto& namedValue : namedValues ) {
        html += sample.mid( position, namedValue.start - position ).toHtmlEscaped();
        html += QStringLiteral( "<u>" ) + namedValue.shown.toHtmlEscaped()
                + QStringLiteral( "</u>" );
        position = namedValue.end();
    }
    html += sample.mid( position ).toHtmlEscaped() + QStringLiteral( "</span>" );
    previewResult_->setText( html );
}

bool ValueNamesDialog::eventFilter( QObject* watched, QEvent* event )
{
    // Enter in the sample Log Line is no OK; in the fields of a Name Table
    // or a rule it ends the edit, and is no OK either.
    if ( event->type() == QEvent::KeyPress ) {
        const auto key = static_cast<QKeyEvent*>( event )->key();
        if ( key == Qt::Key_Return || key == Qt::Key_Enter ) {
            if ( watched == tableName_ ) {
                tableNameFinished();
                return true;
            }
            if ( watched == ruleName_ || watched == ruleRegex_ || watched == ruleTemplate_ ) {
                ruleFieldFinished();
                return true;
            }
            if ( watched == previewInput_ ) {
                return true;
            }
        }
    }
    return QDialog::eventFilter( watched, event );
}

void ValueNamesDialog::updateButtons()
{
    const auto* group = currentGroup();

    // A Team group that is read-only is shown, and its rows exported.
    const bool canChange = group != nullptr && editable();
    const auto ruleCount = group != nullptr ? static_cast<int>( group->rules().size() ) : 0;
    const bool ruleSelected = canChange && ruleRow_ >= 0 && ruleRow_ < ruleCount;
    addRuleAction_->setEnabled( canChange );
    removeRuleAction_->setEnabled( ruleSelected );
    upRuleAction_->setEnabled( ruleSelected && ruleRow_ > 0 );
    downRuleAction_->setEnabled( ruleSelected && ruleRow_ < ruleCount - 1 );

    const bool tableSelected = currentTable() != nullptr;
    addTableAction_->setEnabled( canChange );
    removeTableAction_->setEnabled( canChange && tableSelected );
    addRowAction_->setEnabled( canChange && tableSelected );
    removeRowAction_->setEnabled( canChange && tableSelected );
    importCsvAction_->setEnabled( canChange );
    pasteAction_->setEnabled( canChange );
    exportCsvAction_->setEnabled( tableSelected );
}

// --- OK / Apply / Cancel ---

void ValueNamesDialog::resolveDialog( QAbstractButton* button )
{
    const auto role = buttonBox_->buttonRole( button );
    if ( role == QDialogButtonBox::RejectRole ) {
        reject();
        return;
    }
    if ( role != QDialogButtonBox::AcceptRole && role != QDialogButtonBox::ApplyRole ) {
        return;
    }

    groupNameFinished();
    auto& collection = ValueNamesCollection::get();
    const bool changed = collection.setGroups( groups_ );
    collection.save();
    if ( changed ) {
        Q_EMIT valueNamesChanged();
    }

    // What was done to the Team groups goes to the team. They come back
    // through the Team Folder's sync, not from here.
    if ( teamEdits_.isEditable() ) {
        const auto requests = teamEdits_.takeRequests();
        if ( !requests.isEmpty() ) {
            Q_EMIT publishRequested( requests );
        }
    }

    if ( role == QDialogButtonBox::AcceptRole ) {
        accept();
    }
}

// --- Export / Import ---

bool ValueNamesDialog::exportShownGroup( const QString& file )
{
    const auto* group = currentGroup();
    return group != nullptr && logsquirl::groupexchange::writeGroup( file, *group );
}

void ValueNamesDialog::exportGroup()
{
    // The file is named after the group: its name as it will be kept.
    groupNameFinished();
    const auto* group = currentGroup();
    if ( group == nullptr ) {
        return;
    }
    using namespace logsquirl::groupexchange;

    const auto proposed
        = QDir( exportFolder() )
              .filePath( suggestedFileName( group->name(), GroupKind::ValueNames ) );
    auto file = QFileDialog::getSaveFileName( this, tr( "Export Naming Group" ), proposed,
                                              tr( "Value Names (*.conf)" ) );
    if ( file.isEmpty() ) {
        return;
    }
    file = withConfSuffix( file );

    if ( !exportShownGroup( file ) ) {
        logsquirl::plaintext::warning( this, tr( "Export Naming Group" ),
                                       tr( "The file %1 could not be written." ).arg( file ) );
        return;
    }
    rememberExportFolder( file );
}

void ValueNamesDialog::importGroupFiles(
    const QStringList& files, const logsquirl::groupexchange::ConflictResolver& resolver )
{
    using namespace logsquirl::groupexchange;
    groupNameFinished();
    const auto title = tr( "Import Naming Groups" );
    // A group of a Team group's id -- one exported from the Team groups --
    // is a copy of it: its checks are its own.
    ImportSession session( resolver, idsOf( teamEdits_.groups() ) );

    // The imported groups are only in this dialog's copy: OK / Apply take
    // them over, Cancel discards them.
    for ( const auto& file : files ) {
        reportImportError( this, title, file, importFile( file, groups_, session ) );
    }

    // Shows the list as it is now; a replaced group is read again from it.
    const auto row = groupRow_;
    populateGroups( row >= 0 ? row : static_cast<int>( groups_.size() ) - 1 );
}

void ValueNamesDialog::importGroups()
{
    const auto files = QFileDialog::getOpenFileNames(
        this, tr( "Select one or more files to open" ), {}, tr( "Value Names (*.conf)" ) );
    if ( files.isEmpty() ) {
        return;
    }
    importGroupFiles( files,
                      logsquirl::groupexchange::askUser( this, tr( "Import Naming Groups" ) ) );
}

// --- Team groups ---

void ValueNamesDialog::showTeamGroups( const QList<NamingGroup>& groups, bool editable,
                                       const QHash<QString, QString>& revisions )
{
    teamEdits_.reset( groups, editable, revisions );
    // A Team group shown is not any more: the list says so.
    groupList_->setTeamGroups( teamEdits_.names(), editable );
}

void ValueNamesDialog::updateTeamRevisions( const QStringList& ids,
                                            const QHash<QString, QString>& revisions )
{
    teamEdits_.updateRevisions( ids, revisions );
}

void ValueNamesDialog::shareGroup( int row )
{
    if ( !teamEdits_.isEditable() || row < 0 || row >= groups_.size() ) {
        return;
    }
    teamEdits_.share( groups_.at( row ) );
    groupList_->setTeamGroups( teamEdits_.names(), true );
    // The Team copy is shown; the group of the user's own stays as it is.
    groupList_->setCurrent( GroupList::Section::Team,
                            static_cast<int>( teamEdits_.groups().size() ) - 1 );
}

void ValueNamesDialog::copyGroup( GroupList::Section section, int row )
{
    // Naming Groups have no Plugin groups.
    if ( section != GroupList::Section::Team || row < 0 || row >= teamEdits_.groups().size() ) {
        return;
    }
    // A copy of the user's own is checked, as everything new is.
    groups_.append( teamEdits_.copyFor( row, groups_ ).withChecked() );
    populateGroups( static_cast<int>( groups_.size() ) - 1 );
}
