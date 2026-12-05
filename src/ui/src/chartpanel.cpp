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

#include "chartpanel.h"

#include <algorithm>

#include <QAction>
#include <QComboBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTabBar>
#include <QTimer>

#include "buttonbar.h"
#include "chartseriesdialog.h"
#include "charttemplategenerator.h"
#include "chartwizarddialog.h"
#include "configuration.h"
#include "iconloader.h"
#include "logdata.h"
#include "logformatdefinition.h"
#include "plaintext.h"
#include "spacing.h"
#include "theme.h"

ChartPanel::ChartPanel( QWidget* parent )
    : QWidget( parent )
{
    // The chart is the first tab; a Value Count is a tab of its own.
    // Margins and spacings on the spacing scale (ADR 0030, #1005): the panel
    // fills its place to the edges.
    auto* panelLayout = new QVBoxLayout( this );
    panelLayout->setContentsMargins( 0, 0, 0, 0 );
    panelLayout->setSpacing( 0 );
    tabs_ = new QTabWidget;
    tabs_->setDocumentMode( true );
    tabs_->setTabsClosable( true );
    connect( tabs_, &QTabWidget::tabCloseRequested, this, &ChartPanel::closeValueCountTab );
    panelLayout->addWidget( tabs_ );

    auto* chartPage = new QWidget;
    auto* layout = new QVBoxLayout( chartPage );
    layout->setContentsMargins( 0, 0, 0, 0 );
    layout->setSpacing( 0 );

    // The row of controls above the chart (ADR 0030, #1005): the series list
    // with the actions on its series as bar buttons beside it, the rarely
    // used presets in their More menu; Wizard, Templates and Fit are push
    // buttons. A row, not a tool bar: nothing goes into an overflow menu.
    auto* controls = new QWidget;
    controls->setObjectName( QStringLiteral( "chartControls" ) );
    auto* row = new QHBoxLayout( controls );
    row->setContentsMargins( Spacing::Small, Spacing::XSmall, Spacing::Small, Spacing::XSmall );
    row->setSpacing( Spacing::ControlSpacing );

    seriesCombo_ = new QComboBox;
    seriesCombo_->setObjectName( QStringLiteral( "chartSeriesCombo" ) );
    seriesCombo_->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
    seriesCombo_->setToolTip( tr( "Select series to edit or remove" ) );
    connect( seriesCombo_, QOverload<int>::of( &QComboBox::currentIndexChanged ), this,
             &ChartPanel::onSeriesComboChanged );
    row->addWidget( seriesCombo_, 1 );

    // A bar button outside a Button Bar, as Float and Close beside the
    // sidebar's tabs: a Button Bar is attached under a list, and this list
    // is a combo box.
    auto* barButtons = new QHBoxLayout;
    barButtons->setSpacing( Spacing::ButtonBarSpacing );
    const auto barButton = [ controls, barButtons ]( QAction* action, const QString& name ) {
        auto* button = ButtonBar::makeBarButton( action->icon(), action->text(), controls );
        button->setObjectName( name );
        button->setProperty( "barButton", true );
        button->setDefaultAction( action );
        connect( action, &QAction::changed, button,
                 [ button, action ] { button->setAccessibleName( action->text() ); } );
        barButtons->addWidget( button );
        return button;
    };

    addAction_ = new QAction( tr( "Add Series" ), this );
    connect( addAction_, &QAction::triggered, this, &ChartPanel::addSeries );
    addButton_ = barButton( addAction_, QStringLiteral( "chartAddSeries" ) );

    editAction_ = new QAction( tr( "Edit Series" ), this );
    editAction_->setEnabled( false );
    connect( editAction_, &QAction::triggered, this, &ChartPanel::editSeries );
    editButton_ = barButton( editAction_, QStringLiteral( "chartEditSeries" ) );

    removeAction_ = new QAction( tr( "Remove Series" ), this );
    removeAction_->setEnabled( false );
    connect( removeAction_, &QAction::triggered, this, &ChartPanel::removeSeries );
    removeButton_ = barButton( removeAction_, QStringLiteral( "chartRemoveSeries" ) );

    auto* moreMenu = new QMenu( this );
    moreMenu->setToolTipsVisible( true );
    savePresetAction_ = moreMenu->addAction( tr( "Save Preset..." ) );
    savePresetAction_->setToolTip( tr( "Save current series as a reusable preset" ) );
    connect( savePresetAction_, &QAction::triggered, this, &ChartPanel::savePreset );

    loadPresetAction_ = moreMenu->addAction( tr( "Load Preset..." ) );
    loadPresetAction_->setToolTip( tr( "Load a saved preset" ) );
    connect( loadPresetAction_, &QAction::triggered, this, &ChartPanel::loadPreset );

    deletePresetAction_ = moreMenu->addAction( tr( "Delete Preset..." ) );
    deletePresetAction_->setToolTip( tr( "Delete a saved preset" ) );
    connect( deletePresetAction_, &QAction::triggered, this, &ChartPanel::deletePreset );

    moreMenu->addSeparator();

    exportPresetAction_ = moreMenu->addAction( tr( "Export..." ) );
    exportPresetAction_->setToolTip( tr( "Export current series to a JSON file" ) );
    connect( exportPresetAction_, &QAction::triggered, this, &ChartPanel::exportPreset );

    importPresetAction_ = moreMenu->addAction( tr( "Import..." ) );
    importPresetAction_->setToolTip( tr( "Import series from a JSON file" ) );
    connect( importPresetAction_, &QAction::triggered, this, &ChartPanel::importPreset );

    moreButton_ = ButtonBar::makeBarButton( QIcon(), tr( "More" ), controls );
    moreButton_->setObjectName( QStringLiteral( "chartMore" ) );
    moreButton_->setProperty( "barButton", true );
    moreButton_->setMenu( moreMenu );
    moreButton_->setPopupMode( QToolButton::InstantPopup );
    barButtons->addWidget( moreButton_ );
    row->addLayout( barButtons );

    row->addSpacing( Spacing::GroupSpacing );

    wizardButton_ = new QPushButton( tr( "Wizard..." ), controls );
    wizardButton_->setObjectName( QStringLiteral( "chartWizardButton" ) );
    wizardButton_->setAutoDefault( false );
    wizardButton_->setToolTip(
        tr( "Guided chart builder — pick fields from the detected log format" ) );
    wizardButton_->setVisible( false );
    connect( wizardButton_, &QPushButton::clicked, this, &ChartPanel::addSeriesWizard );
    row->addWidget( wizardButton_ );

    // Format-aware quick-add templates (hidden until a format is set): a
    // push button that opens its menu.
    templatesMenu_ = new QMenu( this );
    templatesButton_ = new QPushButton( tr( "Templates" ), controls );
    templatesButton_->setObjectName( QStringLiteral( "chartTemplatesButton" ) );
    templatesButton_->setAutoDefault( false );
    templatesButton_->setToolTip(
        tr( "Add pre-configured chart series from the detected log format" ) );
    templatesButton_->setMenu( templatesMenu_ );
    templatesButton_->setVisible( false );
    row->addWidget( templatesButton_ );

    auto* fitButton = new QPushButton( tr( "Fit" ), controls );
    fitButton->setObjectName( QStringLiteral( "chartFitButton" ) );
    fitButton->setAutoDefault( false );
    fitButton->setToolTip( tr( "Fit chart to data bounds" ) );
    connect( fitButton, &QPushButton::clicked, this, &ChartPanel::fitView );
    row->addWidget( fitButton );

    layout->addWidget( controls );
    loadIcons();
    Theme::whenApplied( this, [ this ] { loadIcons(); } );

    // Progress bar shown during async extraction.
    progressBar_ = new QProgressBar;
    progressBar_->setTextVisible( true );
    progressBar_->setFormat( tr( "Extracting chart data… %p%" ) );
    progressBar_->setMaximumHeight( 16 );
    progressBar_->setVisible( false );
    layout->addWidget( progressBar_ );

    // Chart rendering area.
    chartWidget_ = new ChartWidget;
    connect( chartWidget_, &ChartWidget::lineSelected, this, &ChartPanel::lineSelected );
    layout->addWidget( chartWidget_, 1 );

    tabs_->addTab( chartPage, tr( "Chart" ) );
    // The chart is not closed.
    tabs_->tabBar()->setTabButton( 0, QTabBar::RightSide, nullptr );
    tabs_->tabBar()->setTabButton( 0, QTabBar::LeftSide, nullptr );

    connect( &extraction_, &ChartExtraction::started, this, &ChartPanel::onExtractionStarted );
    connect( &extraction_, &ChartExtraction::extracted, this, &ChartPanel::onExtracted );

    progressTimer_.setInterval( 100 );
    connect( &progressTimer_, &QTimer::timeout, this, &ChartPanel::showProgress );
}

ChartPanel::~ChartPanel() = default;

void ChartPanel::setLogData( const std::shared_ptr<LogData>& logData )
{
    logData_ = logData;
    extraction_.setLogData( logData );
}

void ChartPanel::countFieldValues( const QString& fieldName )
{
    if ( !logData_ || !format_ ) {
        return;
    }
    // The tab counts with the Log Format as it is now.
    addValueCountTab( tr( "field %1" ).arg( fieldName ), [ format = *format_, fieldName ] {
        return fieldValueOf( format, fieldName );
    } );
}

void ChartPanel::countCaptureGroupValues( const QRegularExpression& regexp, int group,
                                          const QString& description )
{
    if ( !logData_ ) {
        return;
    }
    addValueCountTab( description,
                      [ regexp, group ] { return captureGroupValueOf( regexp, group ); } );
}

void ChartPanel::addValueCountTab( const QString& description,
                                   ValueCountTab::ValueOfLineFactory valueOfLine )
{
    auto* tab = new ValueCountTab( logData_, description, std::move( valueOfLine ) );
    connect( tab, &ValueCountTab::valueClicked, this, &ChartPanel::searchRequested );
    const auto index = tabs_->addTab( tab, tr( "Values of %1" ).arg( description ) );
    tabs_->setCurrentIndex( index );
}

void ChartPanel::closeValueCountTab( int index )
{
    auto* tab = qobject_cast<ValueCountTab*>( tabs_->widget( index ) );
    if ( tab == nullptr ) {
        return;
    }
    // Stops the count at once; the worker is not waited for here.
    tab->stop();
    tabs_->removeTab( index );
    tab->deleteLater();
}

void ChartPanel::setLogFormat( const LogFormatDefinition* format )
{
    format_ = format;
    // The extraction reads the timestamp field with a copy of the Log Format
    // on its worker thread.
    extraction_.setLogFormat( format_ ? std::make_shared<const LogFormatDefinition>( *format_ )
                                      : nullptr );
    wizardButton_->setVisible( format_ != nullptr );
    rebuildTemplatesMenu();
}

void ChartPanel::extractData()
{
    if ( !logData_ || series_.isEmpty() ) {
        return;
    }

    // A Timestamp without a year takes the year of when the Log File was last
    // written, as the lookup and the Table View read it (ADR 0010).
    extraction_.setModificationDate( logData_->getLastModifiedDate().date() );
    extraction_.update();
}

void ChartPanel::logFileTruncated()
{
    extraction_.restart();
}

void ChartPanel::setUpdateDelay( std::chrono::milliseconds delay )
{
    extraction_.setUpdateDelay( delay );
}

// ---------------------------------------------------------------------------
// Async extraction
// ---------------------------------------------------------------------------

void ChartPanel::seriesChanged()
{
    extraction_.setSeries( series_ );
    extractData();
    showProgress();
}

void ChartPanel::onExtractionStarted()
{
    // Appending a few Log Lines is extracted in no time: showing progress for
    // it would only flicker.
    constexpr uint64_t linesWorthProgress = 100'000;
    if ( extraction_.linesToExtract().get() >= linesWorthProgress ) {
        progressBar_->setRange( 0, 100 );
        progressBar_->setValue( 0 );
        progressBar_->setVisible( true );
        progressTimer_.start();
    }
}

void ChartPanel::showProgress()
{
    if ( !extraction_.isExtracting() ) {
        progressTimer_.stop();
        progressBar_->setVisible( false );
        return;
    }
    progressBar_->setValue( std::min( extraction_.progress(), 99 ) );
}

void ChartPanel::onExtracted( bool fromStart )
{
    progressTimer_.stop();
    progressBar_->setVisible( false );

    for ( qsizetype i = 0; i < series_.size(); ++i ) {
        series_[ i ].points = extraction_.points( i );
    }

    // Only an extraction from the first Log Line may have other series or
    // other points for the Log Lines extracted before; an incremental one only
    // appends, so it leaves a view the user zoomed or panned to alone.
    chartWidget_->setSeriesList( series_, fromStart ? ChartWidget::Change::Series
                                                    : ChartWidget::Change::AppendedPoints );
}

QVector<ChartSeriesDefinition> ChartPanel::seriesDefinitions() const
{
    return series_;
}

namespace {

// The color a series added with others before it gets: from the series
// palette of the Theme applied now. The series keeps it (#1009).
QColor seriesColor( qsizetype seriesBefore )
{
    return Theme::active().seriesColor( static_cast<std::size_t>( seriesBefore ) );
}

// Gives each of defs that was stored without a color the color it gets as a
// series added after seriesBefore others and those of defs before it. A
// stored color is kept, whatever the Theme.
void colorUncolored( QVector<ChartSeriesDefinition>& defs, qsizetype seriesBefore )
{
    for ( qsizetype i = 0; i < defs.size(); ++i ) {
        if ( !defs[ i ].color.isValid() ) {
            defs[ i ].color = seriesColor( seriesBefore + i );
        }
    }
}

} // namespace

void ChartPanel::setSeriesDefinitions( const QVector<ChartSeriesDefinition>& defs )
{
    series_ = defs;
    colorUncolored( series_, 0 );
    for ( auto& s : series_ ) {
        s.compilePattern();
    }
    rebuildSeriesCombo();
    extraction_.setSeries( series_ );
}

bool ChartPanel::addProposedSeries( const QString& name, const QString& pattern )
{
    ChartSeriesDefinition proposed;
    proposed.name = name;
    proposed.pattern = pattern;
    proposed.captureGroup = 1;
    return addSeriesFromDialog( proposed );
}

bool ChartPanel::addSeriesFromDialog( ChartSeriesDefinition proposed )
{
    proposed.color = seriesColor( series_.size() );

    ChartSeriesDialog dlg( this );
    dlg.setSeries( proposed );
    dlg.setFormatDefaults( format_ );
    if ( dlg.exec() != QDialog::Accepted ) {
        return false;
    }
    series_.append( dlg.series() );
    rebuildSeriesCombo();
    seriesChanged();
    return true;
}

void ChartPanel::addFilterFrequencySeries( const QStringList& patterns, bool matchCase )
{
    auto colorIdx = series_.size();
    for ( const auto& pat : patterns ) {
        if ( pat.trimmed().isEmpty() ) {
            continue;
        }
        ChartSeriesDefinition def;
        def.id = QUuid::createUuid().toString( QUuid::WithoutBraces );
        def.name = tr( "Filter: %1" ).arg( pat );
        def.color = seriesColor( colorIdx );
        def.pattern = pat;
        def.captureGroup = 0; // count mode: Y = 1 per match
        def.matchCase = matchCase;
        def.compilePattern();
        if ( def.compiledRegex.isValid() ) {
            series_.append( def );
            colorIdx++;
        }
    }
    rebuildSeriesCombo();
    seriesChanged();
}

// ---------------------------------------------------------------------------
// Slots
// ---------------------------------------------------------------------------

void ChartPanel::addSeries()
{
    addSeriesFromDialog( ChartSeriesDefinition{} );
}

void ChartPanel::addSeriesWizard()
{
    if ( !format_ ) {
        return;
    }

    ChartWizardDialog dlg( format_, this );
    dlg.setProposedColor( seriesColor( series_.size() ) );
    if ( dlg.exec() == QDialog::Accepted ) {
        series_.append( dlg.series() );
        rebuildSeriesCombo();
        seriesChanged();
    }
}

void ChartPanel::editSeries()
{
    const int idx = seriesCombo_->currentIndex();
    if ( idx < 0 || idx >= series_.size() ) {
        return;
    }

    ChartSeriesDialog dlg( this );
    dlg.setSeries( series_[ idx ] );
    if ( dlg.exec() == QDialog::Accepted ) {
        auto updated = dlg.series();
        // Preserve the original ID, and the Match case the dialog does not
        // show.
        updated.id = series_[ idx ].id;
        updated.matchCase = series_[ idx ].matchCase;
        updated.compilePattern();
        series_[ idx ] = std::move( updated );
        rebuildSeriesCombo();
        seriesChanged();
    }
}

void ChartPanel::removeSeries()
{
    const int idx = seriesCombo_->currentIndex();
    if ( idx < 0 || idx >= series_.size() ) {
        return;
    }
    series_.removeAt( idx );
    rebuildSeriesCombo();
    seriesChanged();
}

void ChartPanel::fitView()
{
    chartWidget_->fitView();
}

void ChartPanel::onSeriesComboChanged( int index )
{
    const bool valid = ( index >= 0 && index < series_.size() );
    editAction_->setEnabled( valid );
    removeAction_->setEnabled( valid );
}

void ChartPanel::rebuildSeriesCombo()
{
    seriesCombo_->blockSignals( true );
    seriesCombo_->clear();
    for ( const auto& s : series_ ) {
        seriesCombo_->addItem( s.name );
    }
    seriesCombo_->blockSignals( false );

    const bool hasSeries = !series_.isEmpty();
    editAction_->setEnabled( hasSeries );
    removeAction_->setEnabled( hasSeries );
    if ( hasSeries ) {
        seriesCombo_->setCurrentIndex( 0 );
    }
}

// ---------------------------------------------------------------------------
// Presets
// ---------------------------------------------------------------------------

// Serialize current series definitions to a JSON string.
static QString seriesToJsonString( const QVector<ChartSeriesDefinition>& defs )
{
    QJsonArray arr;
    for ( const auto& d : defs ) {
        arr.append( d.toJson() );
    }
    return QString::fromUtf8( QJsonDocument( arr ).toJson( QJsonDocument::Indented ) );
}

// Deserialize series definitions from a JSON string.
static QVector<ChartSeriesDefinition> seriesFromJsonString( const QString& json )
{
    QVector<ChartSeriesDefinition> result;
    const auto doc = QJsonDocument::fromJson( json.toUtf8() );
    if ( !doc.isArray() ) {
        return result;
    }
    for ( const auto& val : doc.array() ) {
        auto def = ChartSeriesDefinition::fromJson( val.toObject() );
        def.compilePattern();
        result.append( def );
    }
    return result;
}

void ChartPanel::savePreset()
{
    if ( series_.isEmpty() ) {
        QMessageBox::information( this, tr( "Save Preset" ), tr( "No series defined to save." ) );
        return;
    }

    bool ok = false;
    const auto name = QInputDialog::getText( this, tr( "Save Chart Preset" ), tr( "Preset name:" ),
                                             QLineEdit::Normal, {}, &ok );
    if ( !ok || name.trimmed().isEmpty() ) {
        return;
    }

    auto& config = Configuration::get();
    config.setChartPreset( name.trimmed(), seriesToJsonString( series_ ) );
    config.save();
}

void ChartPanel::loadPreset()
{
    const auto& config = Configuration::get();
    const auto presets = config.chartPresets();
    if ( presets.isEmpty() ) {
        QMessageBox::information( this, tr( "Load Preset" ), tr( "No presets saved yet." ) );
        return;
    }

    bool ok = false;
    const auto name = QInputDialog::getItem(
        this, tr( "Load Chart Preset" ), tr( "Select preset:" ), presets.keys(), 0, false, &ok );
    if ( !ok || name.isEmpty() ) {
        return;
    }

    auto defs = seriesFromJsonString( presets.value( name ) );
    if ( defs.isEmpty() ) {
        return;
    }
    colorUncolored( defs, 0 );
    series_ = defs;
    rebuildSeriesCombo();
    seriesChanged();
}

void ChartPanel::deletePreset()
{
    auto& config = Configuration::get();
    const auto presets = config.chartPresets();
    if ( presets.isEmpty() ) {
        QMessageBox::information( this, tr( "Delete Preset" ), tr( "No presets saved yet." ) );
        return;
    }

    bool ok = false;
    const auto name
        = QInputDialog::getItem( this, tr( "Delete Chart Preset" ),
                                 tr( "Select preset to delete:" ), presets.keys(), 0, false, &ok );
    if ( !ok || name.isEmpty() ) {
        return;
    }

    config.removeChartPreset( name );
    config.save();
}

void ChartPanel::exportPreset()
{
    if ( series_.isEmpty() ) {
        QMessageBox::information( this, tr( "Export" ), tr( "No series defined to export." ) );
        return;
    }

    const auto path = QFileDialog::getSaveFileName( this, tr( "Export Chart Preset" ), {},
                                                    tr( "JSON files (*.json)" ) );
    if ( path.isEmpty() ) {
        return;
    }

    QFile file( path );
    if ( !file.open( QIODevice::WriteOnly | QIODevice::Text ) ) {
        logsquirl::plaintext::warning( this, tr( "Export" ),
                                       tr( "Cannot write to %1" ).arg( path ) );
        return;
    }
    // Surface I/O failures (disk full, permission errors) to the user so a corrupt or
    // truncated preset file is not silently produced.
    const auto jsonData = seriesToJsonString( series_ ).toUtf8();
    if ( file.write( jsonData ) != jsonData.size() ) {
        logsquirl::plaintext::warning( this, tr( "Export" ),
                                       tr( "Failed to write all data to %1" ).arg( path ) );
    }
}

void ChartPanel::importPreset()
{
    const auto path = QFileDialog::getOpenFileName( this, tr( "Import Chart Preset" ), {},
                                                    tr( "JSON files (*.json)" ) );
    if ( path.isEmpty() ) {
        return;
    }

    QFile file( path );
    if ( !file.open( QIODevice::ReadOnly | QIODevice::Text ) ) {
        logsquirl::plaintext::warning( this, tr( "Import" ), tr( "Cannot read %1" ).arg( path ) );
        return;
    }

    const auto json = QString::fromUtf8( file.readAll() );
    auto defs = seriesFromJsonString( json );
    if ( defs.isEmpty() ) {
        logsquirl::plaintext::warning( this, tr( "Import" ),
                                       tr( "No valid series found in %1" ).arg( path ) );
        return;
    }

    colorUncolored( defs, series_.size() );
    series_.append( defs );
    rebuildSeriesCombo();
    seriesChanged();
}

// ---------------------------------------------------------------------------
// Format-aware templates
// ---------------------------------------------------------------------------

void ChartPanel::loadIcons()
{
    IconLoader iconLoader;
    addAction_->setIcon( iconLoader.load( QStringLiteral( "icons8-plus-16" ) ) );
    editAction_->setIcon( iconLoader.load( QStringLiteral( "icons8-create-16" ) ) );
    removeAction_->setIcon( iconLoader.load( QStringLiteral( "icons8-minus-16" ) ) );
    moreButton_->setIcon( iconLoader.load( QStringLiteral( "more-16" ) ) );
}

void ChartPanel::rebuildTemplatesMenu()
{
    templatesMenu_->clear();

    if ( !format_ ) {
        templatesButton_->setVisible( false );
        return;
    }

    templatesButton_->setVisible( true );
    templatesButton_->setText( tr( "Templates (%1)" ).arg( format_->title() ) );

    // --- Log Level Distribution ---
    const auto& levelMappings = format_->levelMappings();
    if ( !levelMappings.isEmpty() ) {
        auto* levelMenu = templatesMenu_->addMenu( tr( "Log Level Distribution" ) );

        levelMenu->addAction( tr( "All Levels (1 s buckets)" ), this, [ this ]() {
            addTemplateSeries( ChartTemplateGenerator::levelFrequencyTemplates( *format_, 1000 ) );
        } );
        levelMenu->addAction( tr( "All Levels (5 s buckets)" ), this, [ this ]() {
            addTemplateSeries( ChartTemplateGenerator::levelFrequencyTemplates( *format_, 5000 ) );
        } );
        levelMenu->addAction( tr( "All Levels (1 min buckets)" ), this, [ this ]() {
            addTemplateSeries( ChartTemplateGenerator::levelFrequencyTemplates( *format_, 60000 ) );
        } );

        levelMenu->addSeparator();

        // Individual levels
        static const QStringList kLevelOrder
            = { "fatal", "critical", "error", "warning", "notice", "info", "debug", "trace" };

        for ( const auto& level : kLevelOrder ) {
            if ( !levelMappings.contains( level ) ) {
                continue;
            }
            levelMenu->addAction( tr( "%1 only" ).arg( level ), this, [ this, level ]() {
                auto all = ChartTemplateGenerator::levelFrequencyTemplates( *format_, 1000 );
                QVector<ChartSeriesDefinition> filtered;
                const auto target = QObject::tr( "Level: %1" ).arg( level );
                for ( const auto& s : all ) {
                    if ( s.name == target ) {
                        filtered.append( s );
                    }
                }
                addTemplateSeries( filtered );
            } );
        }
    }

    // --- Message Rate ---
    {
        auto* rateMenu = templatesMenu_->addMenu( tr( "Message Rate" ) );
        rateMenu->addAction( tr( "per Second" ), this, [ this ]() {
            addTemplateSeries( ChartTemplateGenerator::messageRateTemplates( *format_, 1000 ) );
        } );
        rateMenu->addAction( tr( "per 5 Seconds" ), this, [ this ]() {
            addTemplateSeries( ChartTemplateGenerator::messageRateTemplates( *format_, 5000 ) );
        } );
        rateMenu->addAction( tr( "per 10 Seconds" ), this, [ this ]() {
            addTemplateSeries( ChartTemplateGenerator::messageRateTemplates( *format_, 10000 ) );
        } );
        rateMenu->addAction( tr( "per Minute" ), this, [ this ]() {
            addTemplateSeries( ChartTemplateGenerator::messageRateTemplates( *format_, 60000 ) );
        } );
    }

    // --- Numeric Fields ---
    {
        const auto numericDefs = ChartTemplateGenerator::numericFieldTemplates( *format_ );
        if ( !numericDefs.isEmpty() ) {
            auto* numMenu = templatesMenu_->addMenu( tr( "Numeric Fields" ) );
            for ( const auto& def : numericDefs ) {
                numMenu->addAction( def.name, this,
                                    [ this, def ]() { addTemplateSeries( { def } ); } );
            }
        }
    }

    // --- Field Occurrence ---
    {
        const auto fieldDefs = ChartTemplateGenerator::fieldOccurrenceTemplates( *format_, 1000 );
        if ( !fieldDefs.isEmpty() ) {
            auto* fieldMenu = templatesMenu_->addMenu( tr( "Field Occurrence" ) );
            for ( const auto& def : fieldDefs ) {
                fieldMenu->addAction( def.name, this,
                                      [ this, def ]() { addTemplateSeries( { def } ); } );
            }
        }
    }
}

void ChartPanel::addTemplateSeries( const QVector<ChartSeriesDefinition>& defs )
{
    // On an empty chart the series keep the colors of the template, a level
    // its own; on a chart with series each takes the next color of the
    // palette, as a series added any other way (#1045).
    const bool nextColors = !series_.isEmpty();
    for ( auto def : defs ) {
        if ( def.compiledRegex.isValid() ) {
            if ( nextColors ) {
                def.color = seriesColor( series_.size() );
            }
            series_.append( def );
        }
    }
    rebuildSeriesCombo();
    seriesChanged();
}
