/*
 * Copyright (C) 2019 Anton Filimonov and other contributors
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

#include "highlighteredit.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <qcolor.h>

#include "groupdialogcolumns.h"
#include "highlighterpresets.h"
#include "spacing.h"

namespace {
// What the Highlighter, with the pattern and options tested in the Regex Lab,
// colors of a line (Highlighter::colorLine()): the whole line, or the
// matches, as spans; nothing for a line it leaves alone. The Highlighter is
// a copy of its own, which matches on the Lab's thread.
regexlab::LineDecision highlighterDecision( Highlighter highlighter,
                                            const RegularExpressionPattern& pattern )
{
    highlighter.setPattern( pattern.pattern );
    highlighter.setIgnoreCase( !pattern.isCaseSensitive );
    highlighter.setUseRegex( !pattern.isPlainText );
    return [ highlighter = std::move( highlighter ) ](
               const QString& line ) -> std::optional<logsquirl::vector<regexlab::MatchSpan>> {
        logsquirl::vector<HighlightedMatch> matches;
        switch ( highlighter.colorLine( line, matches ) ) {
        case HighlighterMatchType::NoMatch:
            return std::nullopt;
        case HighlighterMatchType::LineMatch:
            return logsquirl::vector<regexlab::MatchSpan>{ { 0, line.size(), 0 } };
        case HighlighterMatchType::WordMatch:
            break;
        }
        logsquirl::vector<regexlab::MatchSpan> spans;
        spans.reserve( matches.size() );
        for ( const auto& match : matches ) {
            spans.push_back( { match.startColumn().get(), match.size().get(), 0 } );
        }
        return spans;
    };
}
} // namespace

HighlighterEdit::HighlighterEdit( Highlighter defaultHighlighter, QWidget* parent )
    : QWidget( parent )
    , defaultHighlighter_( std::move( defaultHighlighter ) )
{
    setupUi( this );

    QStringList regexpTypes;
    regexpTypes << tr( "Extended Regexp" ) << tr( "Fixed Strings" );
    patternTypeComboBox->addItems( regexpTypes );

    addColorPresetButtons();

    // On the spacing scale (ADR 0030): the editor sits in the margins of the
    // dialog that shows it, its rows a control spacing apart; the swatches
    // sit closer.
    verticalLayout->setContentsMargins( 0, 0, 0, 0 );
    for ( auto* layout : findChildren<QLayout*>() ) {
        if ( layout->parentWidget() == this
             && layout->objectName() != QLatin1String( "colorPresetsLayout" ) ) {
            layout->setSpacing( Spacing::ControlSpacing );
        }
    }

    reset();

    connect( patternEdit, &QLineEdit::textEdited, this, &HighlighterEdit::setPattern );
    connect( ignoreCaseCheckBox, &QCheckBox::toggled, this, &HighlighterEdit::setIgnoreCase );
    connect( onlyMatchCheckBox, &QCheckBox::toggled, this,
             &HighlighterEdit::setHighlightOnlyMatch );
    connect( variateColorsCheckBox, &QCheckBox::toggled, this, &HighlighterEdit::setVariateColors );
    connect( variationSpinBox, QOverload<int>::of( &QSpinBox::valueChanged ), this,
             &HighlighterEdit::setColorVariance );

    connect( foreColorButton, &QPushButton::clicked, this, &HighlighterEdit::changeForeColor );
    connect( backColorButton, &QPushButton::clicked, this, &HighlighterEdit::changeBackColor );
    connect( patternTypeComboBox, QOverload<int>::of( &QComboBox::currentIndexChanged ), this,
             &HighlighterEdit::setPatternType );
    connect( testPatternButton, &QPushButton::clicked, this, &HighlighterEdit::testPattern );

    // What is typed is taken at once; Enter ends the typing and does not
    // press the dialog's OK, as in the other group dialogs.
    GroupDialogColumns::endTypingOnEnter( *patternEdit );
    GroupDialogColumns::endTypingOnEnter( *variationSpinBox );
}

void HighlighterEdit::setRegexLabAccess( RegexLabAccess access )
{
    regexLabAccess_ = std::move( access );
}

void HighlighterEdit::reset()
{
    patternEdit->clear();
    patternEdit->setEnabled( false );
    testPatternButton->setEnabled( false );
    patternTypeComboBox->setEnabled( false );

    ignoreCaseCheckBox->setEnabled( false );
    onlyMatchCheckBox->setEnabled( false );
    setColorsEnabled( false );

    ignoreCaseCheckBox->setChecked( defaultHighlighter_.ignoreCase() );
    onlyMatchCheckBox->setChecked( defaultHighlighter_.highlightOnlyMatch() );
    variateColorsCheckBox->setChecked( defaultHighlighter_.variateColors() );
    variationSpinBox->setValue( defaultHighlighter_.colorVariance() );

    updateIcon( foreColorButton, defaultHighlighter_.foreColor() );
    updateIcon( backColorButton, defaultHighlighter_.backColor() );

    if ( defaultHighlighter_.useRegex() ) {
        patternTypeComboBox->setCurrentIndex( 0 );
    }
}

void HighlighterEdit::setHighlighter( Highlighter highlighter )
{
    highlighter_ = std::move( highlighter );

    patternEdit->setText( highlighter_.pattern() );
    ignoreCaseCheckBox->setChecked( highlighter_.ignoreCase() );
    onlyMatchCheckBox->setChecked( highlighter_.highlightOnlyMatch() );

    variateColorsCheckBox->setChecked( highlighter_.variateColors() );
    variationSpinBox->setValue( highlighter_.colorVariance() );

    updateIcon( foreColorButton, highlighter_.foreColor() );
    updateIcon( backColorButton, highlighter_.backColor() );

    patternEdit->setEnabled( true );
    testPatternButton->setEnabled( true );
    patternTypeComboBox->setEnabled( true );
    ignoreCaseCheckBox->setEnabled( true );
    onlyMatchCheckBox->setEnabled( true );
    setColorsEnabled( true );

    variateColorsCheckBox->setEnabled( highlighter_.highlightOnlyMatch() );
    variationSpinBox->setEnabled( highlighter_.highlightOnlyMatch() );

    // The parameter was moved into highlighter_ above.
    if ( highlighter_.useRegex() ) {
        patternTypeComboBox->setCurrentIndex( 0 );
    }
    else {
        patternTypeComboBox->setCurrentIndex( 1 );
    }
}

Highlighter HighlighterEdit::highlighter() const
{
    return highlighter_;
}

void HighlighterEdit::setPattern( const QString& pattern )
{
    highlighter_.setPattern( pattern );
    Q_EMIT changed();
}

void HighlighterEdit::setIgnoreCase( bool ignoreCase )
{
    highlighter_.setIgnoreCase( ignoreCase );
    Q_EMIT changed();
}

void HighlighterEdit::setHighlightOnlyMatch( bool onlyMatch )
{
    highlighter_.setHighlightOnlyMatch( onlyMatch );
    variateColorsCheckBox->setEnabled( onlyMatch );
    variationSpinBox->setEnabled( onlyMatch );
    Q_EMIT changed();
}

void HighlighterEdit::setVariateColors( bool variateColors )
{
    highlighter_.setVariateColors( variateColors );
    highlighter_.setColorVariance( variationSpinBox->value() );
    Q_EMIT changed();
}

void HighlighterEdit::setColorVariance( int colorVariance )
{
    highlighter_.setColorVariance( colorVariance );
    Q_EMIT changed();
}

void HighlighterEdit::changeForeColor()
{
    QColor new_color;
    if ( showColorPicker( highlighter_.foreColor(), new_color ) ) {
        highlighter_.setForeColor( new_color );
        updateIcon( foreColorButton, highlighter_.foreColor() );
        Q_EMIT changed();
    }
}

void HighlighterEdit::changeBackColor()
{
    QColor new_color;
    if ( showColorPicker( highlighter_.backColor(), new_color ) ) {
        highlighter_.setBackColor( new_color );
        updateIcon( backColorButton, highlighter_.backColor() );
        Q_EMIT changed();
    }
}

void HighlighterEdit::applyColorPreset( int index )
{
    const auto& preset = highlighterColorPresets()[ static_cast<size_t>( index ) ];
    highlighter_.setForeColor( preset.foreColor );
    highlighter_.setBackColor( preset.backColor );
    updateIcon( foreColorButton, highlighter_.foreColor() );
    updateIcon( backColorButton, highlighter_.backColor() );
    Q_EMIT changed();
}

// One row of swatches for the soft presets and one for the strong ones, above
// the buttons that pick a text or background color freely.
void HighlighterEdit::addColorPresetButtons()
{
    auto* grid = new QGridLayout;
    grid->setObjectName( QStringLiteral( "colorPresetsLayout" ) );
    grid->setSpacing( Spacing::XSmall );

    const auto& presets = highlighterColorPresets();
    for ( int i = 0; i < HighlighterColorPresetCount; ++i ) {
        const auto& preset = presets[ static_cast<size_t>( i ) ];
        auto* button = new QToolButton( this );
        button->setObjectName( QStringLiteral( "colorPresetButton%1" ).arg( i ) );
        button->setIcon( colorPresetIcon( preset, devicePixelRatioF() ) );
        button->setIconSize( QSize( 30, 18 ) );
        button->setToolTip( preset.displayName() );
        button->setAccessibleName( preset.displayName() );
        connect( button, &QToolButton::clicked, this, [ this, i ] { applyColorPreset( i ); } );

        const bool soft = i < SoftHighlighterColorPresetCount;
        grid->addWidget( button, soft ? 0 : 1, soft ? i : i - SoftHighlighterColorPresetCount );
        colorPresetButtons_.push_back( button );
    }
    grid->setColumnStretch( SoftHighlighterColorPresetCount, 1 );

    auto* presetsLabel = new QLabel( tr( "Color presets:" ), this );
    const int textColorRow = verticalLayout->indexOf( colorButtonsLayout );
    verticalLayout->insertWidget( textColorRow, presetsLabel );
    verticalLayout->insertLayout( textColorRow + 1, grid );
}

void HighlighterEdit::setColorsEnabled( bool enabled )
{
    foreColorButton->setEnabled( enabled );
    backColorButton->setEnabled( enabled );
    for ( auto* button : colorPresetButtons_ ) {
        button->setEnabled( enabled );
    }
}

void HighlighterEdit::updateIcon( QPushButton* button, const QColor& color )
{
    QPixmap pixmap( 20, 10 );
    pixmap.fill( color );
    button->setIcon( QIcon( pixmap ) );
}

bool HighlighterEdit::showColorPicker( const QColor& in, QColor& out )
{
    installHighlighterDialogColors();

    QColorDialog dialog;

    // non native dialog ensures they will have a default
    // set of colors to pick from in a pallette. For example,
    // on some linux desktops, the basic palette is missing
    dialog.setOption( QColorDialog::DontUseNativeDialog, true );
    dialog.setOption( QColorDialog::ShowAlphaChannel, true );

    dialog.setModal( true );
    dialog.setCurrentColor( in );
    dialog.exec();
    out = dialog.currentColor();

    return ( dialog.result() == QDialog::Accepted );
}

// Opens the Regex Lab over the editor, which waits for its answer: the
// Highlighter shown cannot change meanwhile, so Apply writes into the one
// tested. The Lab marks what the Highlighter colors, in its colors, and
// decides as it does: with QRegularExpression, whatever engine a Search runs
// on. A Highlighter keeps neither Inverse match nor a logical combination.
void HighlighterEdit::testPattern()
{
    using Option = RegexLabWindow::Option;

    showRegexLab(
        RegexLabOpening{ .engine = RegexpEngine::QRegularExpression,
                         .parent = this,
                         .modal = true,
                         .offerApply = true,
                         .sampleSource = regexLabAccess_.sampleSource },
        [ this ]( RegexLabWindow& lab ) {
            lab.setOptionsKept( Option::MatchCase | Option::UseRegexp );
            lab.setLineDecision(
                [ tested = highlighter_ ]( const RegularExpressionPattern& pattern ) {
                    return highlighterDecision( tested, pattern );
                },
                RegexLabWindow::MarkColors{ highlighter_.foreColor(), highlighter_.backColor() } );
            lab.setPattern( RegularExpressionPattern( highlighter_.pattern(),
                                                      !highlighter_.ignoreCase(), false, false,
                                                      !highlighter_.useRegex() ) );
        },
        this, &HighlighterEdit::applyTestedPattern );
}

// Writes what the Lab applied into the fields as if it was entered there, so
// that whatever takes in an edit takes it in.
void HighlighterEdit::applyTestedPattern( const RegularExpressionPattern& pattern )
{
    patternEdit->setText( pattern.pattern );
    setPattern( pattern.pattern );
    ignoreCaseCheckBox->setChecked( !pattern.isCaseSensitive );
    patternTypeComboBox->setCurrentIndex( pattern.isPlainText ? 1 : 0 );
}

void HighlighterEdit::setPatternType( int index )
{
    highlighter_.setUseRegex( index == 0 );
    Q_EMIT changed();
}
