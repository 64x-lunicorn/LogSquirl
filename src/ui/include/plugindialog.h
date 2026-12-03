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

#include "applicationplugins.h"
#include "logformatcatalog.h"
#include "plugincatalog.h"
#include "pluginhost.h"
#include "pluginrepository.h"

#include <QCheckBox>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QToolButton>
#include <QVBoxLayout>

#include <map>
#include <memory>
#include <optional>
#include <vector>

/**
 * Unified plugin management dialog.
 *
 * Combines installed plugin management and repository browsing into a
 * single card-based grid.  Each plugin is represented as a card showing
 * its icon, name, version, author, description, status badge, and
 * action buttons.
 */
class PluginDialog : public QDialog {
    Q_OBJECT

public:
    /**
     * Create the dialog for the plugins the Application Plugins' catalog
     * lists; enabling and disabling one loads and unloads it in their host
     * and tells them of the change (#793).
     */
    explicit PluginDialog( logsquirl::plugins::ApplicationPlugins& plugins,
                           QWidget* parent = nullptr );

    /**
     * The same dialog, with its catalog and downloads fetched through the
     * given manager, which must outlive it; the tests serve them (#839).
     */
    PluginDialog( logsquirl::plugins::ApplicationPlugins& plugins, QNetworkAccessManager& network,
                  QWidget* parent = nullptr );

    /**
     * Show in each plugin's details what the Log Format Catalog could not
     * read of the plugin's Log Format files (#793). Read again whenever a
     * plugin is enabled or disabled, so the Catalog must outlive the dialog.
     * Without it, no such warning shows.
     */
    void showLogFormatWarnings( std::shared_ptr<const LogFormatCatalog> logFormatCatalog );

    /**
     * Show the plugins of a catalog document in place of the fetched one,
     * as the tests do; nothing is fetched for a schema v1 document (#818).
     */
    void showCatalog( const QByteArray& catalogJson );

protected:
    /**
     * Fetches the remote catalog the first time the dialog is shown. A dialog
     * built and never shown, as the tests do, makes no network request, so
     * none is in flight when it is destroyed.
     */
    void showEvent( QShowEvent* event ) override;

private Q_SLOTS:
    void onCatalogReady();
    void onIconReady( const QString& pluginId, const QPixmap& icon );
    void onFetchError( const QString& message );
    void onFilterChanged( const QString& text );
    void onTabChanged( int index );
    void onDownloadFinished( const QString& archivePath );
    void onDownloadError( const QString& message );

private:
    /** Distinct state for each plugin card. */
    enum class PluginState {
        NotInstalled, ///< Available in repo but not on disk
        Installed,    ///< On disk and enabled
        Disabled,     ///< On disk but not enabled
        UpdateReady   ///< Installed but newer version available
    };

    /** Merged data for a single plugin (local + remote). */
    struct MergedPlugin {
        QString id;
        QString name;
        QString author;
        QString description;
        QString license;
        QString installedVersion;
        QString latestVersion;
        QString installRefusal; ///< Why the latest release cannot be installed; empty when it can
        QString qtRefusal; ///< Why this LogSquirl's Qt cannot serve the plugin; empty when it can
        PluginState state = PluginState::NotInstalled;
        bool loaded = false;       ///< Loaded in the Plugin Host
        bool configurable = false; ///< Loaded and exports logsquirl_plugin_configure
        QStringList
            formatWarnings; ///< What the Log Format Catalog could not read of its Log Formats
    };

    // ── Card widget ──────────────────────────────────────────────────

    /** A single plugin card shown in the grid. */
    class PluginCard : public QFrame {
    public:
        explicit PluginCard( const MergedPlugin& plugin, PluginDialog* parent );

        void setIcon( const QPixmap& icon );
        void updateState( const MergedPlugin& plugin );
        const QString& pluginId() const
        {
            return pluginId_;
        }

        QLabel* iconLabel = nullptr;
        QLabel* nameLabel = nullptr;
        QLabel* versionLabel = nullptr;
        QLabel* authorLabel = nullptr;
        QLabel* licenseLabel = nullptr;
        QLabel* descriptionLabel = nullptr;
        QLabel* formatWarningLabel = nullptr;
        QLabel* installRefusalLabel = nullptr;
        QLabel* qtRefusalLabel = nullptr;
        QLabel* statusBadge = nullptr;
        QPushButton* actionButton = nullptr;
        QPushButton* toggleButton = nullptr;
        QPushButton* configureButton = nullptr;

    private:
        QString pluginId_;
    };

    // ── Internal helpers ─────────────────────────────────────────────

    /** Builds the dialog; the repository fetches through network, or its own when null. */
    PluginDialog( logsquirl::plugins::ApplicationPlugins& plugins, QNetworkAccessManager* network,
                  QWidget* parent );

    /** Why the release cannot be installed, for the card; empty when it can (#818). */
    static QString installRefusal( const logsquirl::plugins::ReleaseEntry& release );

    /** Rebuild merged plugin list from discovered + catalog data. */
    void rebuildMergedList();

    /** Rebuild the card grid from the merged list, applying filters. */
    void rebuildCards();

    /** Apply the current search/tab filter to existing cards. */
    void applyFilter();

    /** Install or update a plugin from the repository. */
    void installPlugin( const QString& pluginId );

    /**
     * Give the card its Install or Update button back as it was before
     * installPlugin() disabled it, after the installation failed (#839).
     */
    void restoreActionButton( const QString& pluginId );

    /** Toggle a plugin between enabled and disabled. */
    void togglePlugin( const QString& pluginId );

    /** Open the configuration of a loaded plugin that has one. */
    void configurePlugin( const QString& pluginId );

    /** Extract archive, discover, and load the plugin. */
    bool extractAndInstall( const QString& archivePath, const QString& pluginId );

    /** Update the tab badge counts. */
    void updateTabBadges();

    /**
     * The statusBadge property of a badge for state, by which the Theme's
     * stylesheet colors it: ok, warning, inactive or info (#1006).
     */
    static QString badgeStyle( PluginState state );

    /** Return the display text for a status badge. */
    static QString badgeText( PluginState state );

    // ── Members ──────────────────────────────────────────────────────

    logsquirl::plugins::ApplicationPlugins& plugins_;
    logsquirl::plugins::PluginCatalog& catalog_;
    logsquirl::plugins::PluginHost& host_;
    QNetworkAccessManager* network_; ///< The repository's; before it, as it must outlive it
    logsquirl::plugins::PluginRepository repository_;
    bool catalogFetched_ = false;
    std::shared_ptr<const LogFormatCatalog> logFormatCatalog_;

    QLineEdit* searchEdit_ = nullptr;
    QToolButton* tabAll_ = nullptr;
    QToolButton* tabInstalled_ = nullptr;
    QToolButton* tabUpdates_ = nullptr;
    QWidget* cardContainer_ = nullptr;
    QVBoxLayout* cardLayout_ = nullptr;
    QScrollArea* scrollArea_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QCheckBox* autoLoadCheck_ = nullptr;

    int activeTab_ = 0; // 0 = All, 1 = Installed, 2 = Updates

    std::vector<MergedPlugin> mergedPlugins_;
    std::map<QString, PluginCard*> cards_;
    QString currentInstallId_;
};
