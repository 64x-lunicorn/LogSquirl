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

#pragma once

#include <chrono>
#include <memory>

#include <QMenu>
#include <QProgressBar>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include "chartextraction.h"
#include "chartseries.h"
#include "chartwidget.h"
#include "valuecounttab.h"

class LogData;
class LogFormatDefinition;
class QAction;
class QComboBox;
class QPushButton;

// Container panel housing the ChartWidget and a row of controls for
// managing chart series.  The panel scans log lines with the user-defined regex
// patterns and feeds extracted numeric values into the chart.
//
// Intended to be embedded as a third pane in the CrawlerWidget QSplitter
// (below the filtered view).  Hidden by default; toggled via View menu.
class ChartPanel : public QWidget {
    Q_OBJECT

public:
    explicit ChartPanel( QWidget* parent = nullptr );
    ~ChartPanel() override;

    // Assign the log data source.  Must be called before extractData().
    void setLogData( const std::shared_ptr<LogData>& logData );

    // Provide the detected log format definition so the panel can offer
    // format-aware quick-add templates.  Pass nullptr to clear.
    void setLogFormat( const LogFormatDefinition* format );

    // Brings the chart up to date with the Log File: only the Log Lines
    // appended since the last extraction are extracted, unless the series
    // changed or the Log File was truncated. Appended Log Lines are picked up
    // after the update delay.
    void extractData();

    // The Log File was truncated or loaded again from its start: the next
    // extraction starts from the first Log Line. A running one is cancelled
    // without waiting for it.
    void logFileTruncated();

    // How long extractData() waits before extracting appended Log Lines.
    void setUpdateDelay( std::chrono::milliseconds delay );

    // Return a copy of the current series definitions (for persistence).
    QVector<ChartSeriesDefinition> seriesDefinitions() const;

    // Restore series definitions (e.g. from saved config).
    void setSeriesDefinitions( const QVector<ChartSeriesDefinition>& defs );

    // Create count-mode chart series from the given filter patterns.
    // Used by the "Show Filter Frequency" feature to visualise how
    // often each search filter matches across the log file. The series
    // match case as the Search does: matchCase is its Match case.
    void addFilterFrequencySeries( const QStringList& patterns, bool matchCase );

    // Opens the Chart Series dialog with the series name and the pattern
    // proposed, its capture group 1 the value, the X axis as for Add Series;
    // OK adds the series (#898). Whether it was added.
    bool addProposedSeries( const QString& name, const QString& pattern );

    // Shows a Value Count of a Log Format field, in a tab of its own, and
    // starts counting. Nothing without a Log Format.
    void countFieldValues( const QString& fieldName );

    // The same for a capture group of a regexp, over the Log Lines it matches.
    // description says which group of which Search.
    void countCaptureGroupValues( const QRegularExpression& regexp, int group,
                                  const QString& description );

Q_SIGNALS:
    // A value of a Value Count was clicked.
    void searchRequested( const QString& value );

    // Propagated from the chart widget when the user clicks a data point.
    void lineSelected( LineNumber line );

private Q_SLOTS:
    void addSeries();
    void addSeriesWizard();
    void editSeries();
    void removeSeries();
    void fitView();
    void onSeriesComboChanged( int index );

    // Preset management
    void savePreset();
    void loadPreset();
    void deletePreset();
    void exportPreset();
    void importPreset();

private:
    void addValueCountTab( const QString& description,
                           ValueCountTab::ValueOfLineFactory valueOfLine );
    void closeValueCountTab( int index );
    void rebuildSeriesCombo();
    void rebuildTemplatesMenu();
    // The icons of the bar buttons, from the Theme.
    void loadIcons();
    void addTemplateSeries( const QVector<ChartSeriesDefinition>& defs );

    // Opens the Chart Series dialog filled with the series proposed, in the
    // next color of the palette, the X axis from the Log Format; OK adds the
    // series. Whether it was added.
    bool addSeriesFromDialog( ChartSeriesDefinition proposed );

    // The series changed: extract them from the first Log Line.
    void seriesChanged();
    void onExtractionStarted();
    void onExtracted( bool fromStart );
    void showProgress();

    QTabWidget* tabs_;
    ChartWidget* chartWidget_;
    QProgressBar* progressBar_;
    QComboBox* seriesCombo_;

    // The actions on the series of the series list, bar buttons beside it;
    // the presets in their More menu. Wizard, Templates and Fit are push
    // buttons (ADR 0030, #1005).
    QAction* addAction_;
    QAction* editAction_;
    QAction* removeAction_;
    QToolButton* addButton_ = nullptr;
    QToolButton* editButton_ = nullptr;
    QToolButton* removeButton_ = nullptr;
    QToolButton* moreButton_ = nullptr;
    QPushButton* wizardButton_ = nullptr;

    QAction* savePresetAction_;
    QAction* loadPresetAction_;
    QAction* deletePresetAction_;
    QAction* exportPresetAction_;
    QAction* importPresetAction_;

    // Format-aware templates
    QPushButton* templatesButton_ = nullptr;
    QMenu* templatesMenu_ = nullptr;

    QVector<ChartSeriesDefinition> series_;
    std::shared_ptr<LogData> logData_;
    const LogFormatDefinition* format_ = nullptr;

    // Extracts the points on a worker thread, following the Log File.
    ChartExtraction extraction_;
    QTimer progressTimer_;
};
