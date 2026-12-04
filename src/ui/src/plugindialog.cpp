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

#include "plugindialog.h"

#include "configuration.h"
#include "log.h"
#include "openfilehelper.h"
#include "plaintext.h"
#include "spacing.h"
#include "theme.h"

#include <QButtonGroup>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QStyle>

#include <algorithm>
#include <utility>

using logsquirl::plugins::ApplicationPlugins;
using logsquirl::plugins::PluginCatalog;
using logsquirl::plugins::PluginHost;
using logsquirl::plugins::PluginRepository;
using logsquirl::plugins::ReleaseEntry;

namespace {

// The least width of a card's action buttons, the same on every card.
constexpr int ActionButtonMinimumWidth = 90;

// Makes label secondary text, its look the Theme's (#1006, #1012).
void markAsSecondary( QLabel* label )
{
    Theme::setTextRole( *label, TextRole::Secondary );
}

// A hidden label of card for one of its warnings, small secondary text in the
// Theme's warning color.
QLabel* addWarningLabel( QWidget* card, QVBoxLayout* layout, const char* objectName )
{
    auto* label = new QLabel( card );
    label->setTextFormat( Qt::PlainText );
    label->setObjectName( objectName );
    label->setWordWrap( true );
    Theme::setTextRole( *label, TextRole::Secondary );
    label->setProperty( "tone", QStringLiteral( "warning" ) );
    label->setVisible( false );
    layout->addWidget( label );
    return label;
}

} // namespace

// ── PluginCard ────────────────────────────────────────────────────────

PluginDialog::PluginCard::PluginCard( const MergedPlugin& plugin, PluginDialog* parent )
    : QFrame( parent )
    , pluginId_( plugin.id )
{
    // Frame, fill and corners are the Theme's (QFrame#PluginCard), and the
    // card is as tall as its content, whatever the font (#1006).
    setFrameShape( QFrame::StyledPanel );
    setLineWidth( 1 );
    setObjectName( "PluginCard" );

    // Margins and spacings on the spacing scale (ADR 0030, #1005).
    auto* mainLayout = new QHBoxLayout( this );
    Spacing::applyMargins( mainLayout, Spacing::Medium );
    mainLayout->setSpacing( Spacing::GroupSpacing );

    // Every label reads what the catalog says of the plugin literally (#830).
    // Icon
    iconLabel = new QLabel( this );
    iconLabel->setTextFormat( Qt::PlainText );
    iconLabel->setFixedSize( 48, 48 );
    iconLabel->setAlignment( Qt::AlignCenter );
    iconLabel->setPixmap( QPixmap( ":/images/logsquirl.png" )
                              .scaled( 48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation ) );
    mainLayout->addWidget( iconLabel, 0, Qt::AlignTop );

    // Center column: name, author, description
    auto* centerLayout = new QVBoxLayout();
    centerLayout->setSpacing( Spacing::XSmall );

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing( Spacing::ControlSpacing );
    nameLabel = new QLabel( plugin.name, this );
    nameLabel->setTextFormat( Qt::PlainText );
    nameLabel->setObjectName( "pluginName" );
    topRow->addWidget( nameLabel );

    versionLabel = new QLabel( this );
    versionLabel->setTextFormat( Qt::PlainText );
    markAsSecondary( versionLabel );
    topRow->addWidget( versionLabel );

    statusBadge = new QLabel( this );
    statusBadge->setObjectName( "statusBadge" );
    statusBadge->setTextFormat( Qt::PlainText );
    statusBadge->setAlignment( Qt::AlignCenter );
    topRow->addWidget( statusBadge );

    topRow->addStretch();
    centerLayout->addLayout( topRow );

    authorLabel = new QLabel( this );
    authorLabel->setTextFormat( Qt::PlainText );
    markAsSecondary( authorLabel );
    centerLayout->addWidget( authorLabel );

    licenseLabel = new QLabel( this );
    licenseLabel->setTextFormat( Qt::PlainText );
    markAsSecondary( licenseLabel );
    centerLayout->addWidget( licenseLabel );

    descriptionLabel = new QLabel( plugin.description, this );
    descriptionLabel->setObjectName( "descriptionLabel" );
    descriptionLabel->setTextFormat( Qt::PlainText );
    descriptionLabel->setWordWrap( true );
    centerLayout->addWidget( descriptionLabel );

    // What the Log Format Catalog could not read of the plugin's Log Format
    // files (#793), why the catalog's release cannot be installed (#818) and
    // why this LogSquirl's Qt cannot serve the plugin (#862); each hidden
    // while there is nothing to say.
    formatWarningLabel = addWarningLabel( this, centerLayout, "formatWarningLabel" );
    installRefusalLabel = addWarningLabel( this, centerLayout, "installRefusalLabel" );
    qtRefusalLabel = addWarningLabel( this, centerLayout, "qtRefusalLabel" );

    // Top-aligned rather than stretched: a stretch would make the card
    // vertically expandable, and a lone card would take the room the list
    // leaves below it (#1006).
    mainLayout->addLayout( centerLayout, 1 );
    mainLayout->setAlignment( centerLayout, Qt::AlignTop );

    // Right column: action buttons, plain push buttons of the standard height
    // (ADR 0030). The column is at least as wide on every card, so the cards'
    // buttons line up, and grows with a longer translation. None of them is
    // a default button: Close is the dialog's one (#1005).
    auto* rightLayout = new QVBoxLayout();
    rightLayout->setSpacing( Spacing::ControlSpacing );
    const auto addActionButton
        = [ this, rightLayout ]( const QString& text, const char* objectName ) {
              auto* button = new QPushButton( text, this );
              button->setObjectName( objectName );
              button->setAutoDefault( false );
              button->setMinimumWidth( ActionButtonMinimumWidth );
              rightLayout->addWidget( button );
              return button;
          };
    actionButton = addActionButton( QString(), "actionButton" );
    toggleButton = addActionButton( QString(), "toggleButton" );
    configureButton = addActionButton( tr( "Configure..." ), "configureButton" );

    mainLayout->addLayout( rightLayout );
    mainLayout->setAlignment( rightLayout, Qt::AlignTop );

    updateState( plugin );
}

void PluginDialog::PluginCard::setIcon( const QPixmap& icon )
{
    if ( !icon.isNull() ) {
        iconLabel->setPixmap(
            icon.scaled( 48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation ) );
    }
}

void PluginDialog::PluginCard::updateState( const MergedPlugin& plugin )
{
    // Version label
    if ( !plugin.installedVersion.isEmpty() ) {
        versionLabel->setText( QString( "v%1" ).arg( plugin.installedVersion ) );
    }
    else if ( !plugin.latestVersion.isEmpty() ) {
        versionLabel->setText( QString( "v%1" ).arg( plugin.latestVersion ) );
    }
    else {
        versionLabel->clear();
    }

    // Author
    authorLabel->setText( plugin.author.isEmpty() ? QString() : plugin.author );

    // License
    licenseLabel->setText( plugin.license.isEmpty() ? QString()
                                                    : tr( "License: %1" ).arg( plugin.license ) );
    licenseLabel->setVisible( !plugin.license.isEmpty() );

    // Log Format warnings, an install refusal and a Qt refusal: a card with
    // some grows to hold them.
    formatWarningLabel->setText( plugin.formatWarnings.join( QChar( '\n' ) ) );
    formatWarningLabel->setVisible( !plugin.formatWarnings.isEmpty() );
    installRefusalLabel->setText( plugin.installRefusal );
    installRefusalLabel->setVisible( !plugin.installRefusal.isEmpty() );
    qtRefusalLabel->setText( plugin.qtRefusal );
    qtRefusalLabel->setVisible( !plugin.qtRefusal.isEmpty() );

    // Status badge: the Theme colors it by its state (QLabel[statusBadge]).
    statusBadge->setText( badgeText( plugin.state ) );
    const auto badgeState = badgeStyle( plugin.state );
    if ( statusBadge->property( "statusBadge" ).toString() != badgeState ) {
        statusBadge->setProperty( "statusBadge", badgeState );
        statusBadge->style()->unpolish( statusBadge );
        statusBadge->style()->polish( statusBadge );
    }
    statusBadge->setVisible( true );

    // Action button: a release that could not be verified is not offered (#818).
    const auto installable = plugin.installRefusal.isEmpty();
    actionButton->setToolTip( logsquirl::plaintext::toolTip( plugin.installRefusal ) );
    switch ( plugin.state ) {
    case PluginState::NotInstalled:
        actionButton->setText( tr( "Install" ) );
        actionButton->setEnabled( installable );
        actionButton->setVisible( true );
        toggleButton->setVisible( false );
        break;
    case PluginState::Installed:
        actionButton->setVisible( false );
        toggleButton->setText( tr( "Disable" ) );
        toggleButton->setEnabled( true );
        toggleButton->setVisible( true );
        break;
    case PluginState::Disabled:
        actionButton->setVisible( false );
        toggleButton->setText( tr( "Enable" ) );
        toggleButton->setEnabled( true );
        toggleButton->setVisible( true );
        break;
    case PluginState::UpdateReady:
        actionButton->setText( tr( "Update" ) );
        actionButton->setEnabled( installable );
        actionButton->setVisible( true );
        toggleButton->setText( tr( "Disable" ) );
        toggleButton->setEnabled( true );
        toggleButton->setVisible( true );
        break;
    }

    // Only a loaded plugin can be asked for its configuration, and only one
    // that exports logsquirl_plugin_configure has one (#604).
    configureButton->setVisible( plugin.state != PluginState::NotInstalled );
    configureButton->setEnabled( plugin.configurable );
    if ( plugin.configurable ) {
        configureButton->setToolTip( tr( "Open the configuration of this plugin" ) );
    }
    else if ( plugin.loaded ) {
        configureButton->setToolTip( tr( "This plugin has no configuration" ) );
    }
    else {
        configureButton->setToolTip( tr( "Enable the plugin to open its configuration" ) );
    }
}

// ── PluginDialog ──────────────────────────────────────────────────────

PluginDialog::PluginDialog( ApplicationPlugins& plugins, QWidget* parent )
    : PluginDialog( plugins, nullptr, parent )
{
}

PluginDialog::PluginDialog( ApplicationPlugins& plugins, QNetworkAccessManager& network,
                            QWidget* parent )
    : PluginDialog( plugins, &network, parent )
{
}

PluginDialog::PluginDialog( ApplicationPlugins& plugins, QNetworkAccessManager* network,
                            QWidget* parent )
    : QDialog( parent )
    , plugins_( plugins )
    , catalog_( plugins.catalog() )
    , host_( plugins.host() )
    , network_( network ? network : new QNetworkAccessManager( this ) )
    , repository_( *network_, this )
{
    setWindowTitle( tr( "Plugin Management" ) );
    resize( 750, 550 );

    // Margins and spacings on the spacing scale (ADR 0030, #1005).
    auto* mainLayout = new QVBoxLayout( this );
    Spacing::applyDialog( mainLayout );

    // ── Search bar ───────────────────────────────────────────────────
    searchEdit_ = new QLineEdit( this );
    searchEdit_->setPlaceholderText( tr( "Search plugins..." ) );
    searchEdit_->setClearButtonEnabled( true );
    mainLayout->addWidget( searchEdit_ );

    // ── Tab bar ──────────────────────────────────────────────────────
    // All, Installed and Updates choose which cards are shown: the tabs of a
    // tab bar the Theme draws, not checkable buttons of a kind of their own
    // (ADR 0030, #1005).
    tabs_ = new QTabBar( this );
    tabs_->setObjectName( QStringLiteral( "pluginTabs" ) );
    tabs_->setDocumentMode( true );
    tabs_->setExpanding( false );
    tabs_->setDrawBase( false );
    tabs_->addTab( tr( "All" ) );
    tabs_->addTab( tr( "Installed" ) );
    tabs_->addTab( tr( "Updates" ) );
    mainLayout->addWidget( tabs_ );

    // ── Scrollable card area ─────────────────────────────────────────
    scrollArea_ = new QScrollArea( this );
    scrollArea_->setWidgetResizable( true );
    scrollArea_->setFrameShape( QFrame::NoFrame );

    cardContainer_ = new QWidget();
    cardLayout_ = new QVBoxLayout( cardContainer_ );
    cardLayout_->setContentsMargins( 0, 0, 0, 0 );
    cardLayout_->setSpacing( Spacing::ControlSpacing );
    cardLayout_->addStretch();

    scrollArea_->setWidget( cardContainer_ );
    mainLayout->addWidget( scrollArea_, 1 );

    // ── Progress bar (hidden by default) ─────────────────────────────
    progressBar_ = new QProgressBar( this );
    progressBar_->setVisible( false );
    mainLayout->addWidget( progressBar_ );

    // ── Status label ─────────────────────────────────────────────────
    statusLabel_ = new QLabel( tr( "Fetching plugin catalog..." ), this );
    statusLabel_->setObjectName( "statusLabel" );
    statusLabel_->setTextFormat( Qt::PlainText );
    markAsSecondary( statusLabel_ );
    mainLayout->addWidget( statusLabel_ );

    // ── Footer: auto-load + close ────────────────────────────────────
    auto* footerLayout = new QHBoxLayout();
    footerLayout->setSpacing( Spacing::ControlSpacing );

    auto& config = Configuration::get();
    autoLoadCheck_ = new QCheckBox( tr( "Auto-load enabled plugins on startup" ), this );
    autoLoadCheck_->setChecked( config.pluginsAutoLoad() );
    connect( autoLoadCheck_, &QCheckBox::toggled, this, [ &config ]( bool checked ) {
        config.setPluginsAutoLoad( checked );
        config.save();
    } );
    footerLayout->addWidget( autoLoadCheck_ );

    footerLayout->addStretch();

    // Close, the one default button, and Plugin Folder beside it, in the
    // dialog's button box (ADR 0030, #1005).
    auto* buttons = new QDialogButtonBox( QDialogButtonBox::Close, this );
    auto* pluginFolderButton
        = buttons->addButton( tr( "Plugin Folder" ), QDialogButtonBox::ActionRole );
    pluginFolderButton->setObjectName( QStringLiteral( "pluginFolderButton" ) );
    pluginFolderButton->setAutoDefault( false );
    pluginFolderButton->setToolTip( tr( "Open the user plugin directory in the file manager" ) );
    connect( pluginFolderButton, &QPushButton::clicked, this, []() {
        const auto dir = PluginCatalog::userPluginDirectory();
        QDir().mkpath( dir );
        showPathInFileExplorer( dir );
    } );
    auto* closeButton = buttons->button( QDialogButtonBox::Close );
    closeButton->setDefault( true );
    // Close accepts the dialog, as its button did before it moved into the box.
    connect( closeButton, &QPushButton::clicked, this, &QDialog::accept );
    footerLayout->addWidget( buttons );

    mainLayout->addLayout( footerLayout );

    // ── Connect signals ──────────────────────────────────────────────
    connect( searchEdit_, &QLineEdit::textChanged, this, &PluginDialog::onFilterChanged );

    connect( tabs_, &QTabBar::currentChanged, this, &PluginDialog::onTabChanged );

    connect( &repository_, &PluginRepository::catalogReady, this, &PluginDialog::onCatalogReady );
    connect( &repository_, &PluginRepository::fetchError, this, &PluginDialog::onFetchError );
    connect( &repository_, &PluginRepository::iconReady, this, &PluginDialog::onIconReady );
    connect( &repository_, &PluginRepository::downloadProgress, this,
             [ this ]( qint64 recv, qint64 total ) {
                 progressBar_->setVisible( true );
                 if ( total > 0 ) {
                     progressBar_->setRange( 0, static_cast<int>( total / 1024 ) );
                     progressBar_->setValue( static_cast<int>( recv / 1024 ) );
                 }
             } );
    connect( &repository_, &PluginRepository::downloadFinished, this,
             &PluginDialog::onDownloadFinished );
    connect( &repository_, &PluginRepository::downloadError, this, &PluginDialog::onDownloadError );

    // Build initial cards from locally discovered plugins
    rebuildMergedList();
    rebuildCards();

    // Cards, badges and texts take their look from the Theme's stylesheet,
    // which Qt applies again on a Theme switch: nothing to refresh (#1006).
}

void PluginDialog::showCatalog( const QByteArray& catalogJson )
{
    catalogFetched_ = true;
    repository_.parseCatalog( catalogJson );
}

void PluginDialog::showEvent( QShowEvent* event )
{
    QDialog::showEvent( event );
    if ( !catalogFetched_ ) {
        catalogFetched_ = true;
        repository_.fetchCatalog();
    }
}

// ── Slots ─────────────────────────────────────────────────────────────

void PluginDialog::onCatalogReady()
{
    statusLabel_->setText( tr( "%1 plugins available" ).arg( repository_.catalog().size() ) );
    rebuildMergedList();
    rebuildCards();
}

void PluginDialog::onIconReady( const QString& pluginId, const QPixmap& icon )
{
    auto it = cards_.find( pluginId );
    if ( it != cards_.end() ) {
        it->second->setIcon( icon );
    }
}

void PluginDialog::onFetchError( const QString& message )
{
    statusLabel_->setText( tr( "Error: %1" ).arg( message ) );
}

void PluginDialog::onFilterChanged( const QString& /* text */ )
{
    applyFilter();
}

void PluginDialog::onTabChanged( int index )
{
    activeTab_ = index;
    applyFilter();
}

void PluginDialog::onDownloadFinished( const QString& archivePath )
{
    progressBar_->setVisible( false );

    const auto pluginId = currentInstallId_;
    currentInstallId_.clear();

    if ( pluginId.isEmpty() ) {
        statusLabel_->setText( tr( "Downloaded to %1" ).arg( archivePath ) );
        return;
    }

    // Whichever way the install went, the archive has served: a failed or
    // refused install leaves none behind in the plugin folder (#842).
    const auto installed = extractAndInstall( archivePath, pluginId );
    QFile::remove( archivePath );
    if ( !installed ) {
        restoreActionButton( pluginId );
        return;
    }

    // Find name for status message
    QString pluginName = pluginId;
    for ( const auto& mp : mergedPlugins_ ) {
        if ( mp.id == pluginId ) {
            pluginName = mp.name;
            break;
        }
    }

    statusLabel_->setText( tr( "%1 installed and activated." ).arg( pluginName ) );
    logsquirl::plaintext::information( this, tr( "Plugin Installed" ),
                                       tr( "%1 has been installed and activated.\n\n"
                                           "You can now use it from the Plugins menu." )
                                           .arg( pluginName ) );

    rebuildMergedList();
    rebuildCards();
}

void PluginDialog::onDownloadError( const QString& message )
{
    progressBar_->setVisible( false );
    restoreActionButton( std::exchange( currentInstallId_, {} ) );
    statusLabel_->setText( tr( "Download failed: %1" ).arg( message ) );
    logsquirl::plaintext::warning( this, tr( "Download Error" ), message );
}

// ── Merge local + remote data ─────────────────────────────────────────

QString PluginDialog::installRefusal( const ReleaseEntry& release )
{
    // installPlugin() downloads the first asset, so that one decides (#818).
    if ( release.assets.empty() ) {
        return tr( "No compatible download available on this platform." );
    }
    return PluginRepository::downloadRefusal( release.assets.front() );
}

void PluginDialog::rebuildMergedList()
{
    const auto& config = Configuration::get();
    const auto enabledIds = config.enabledPlugins();

    // Start with discovered (local) plugins
    std::map<QString, MergedPlugin> byId;

    for ( const auto& meta : catalog_.discoveredPlugins() ) {
        MergedPlugin mp;
        mp.id = meta.id();
        mp.name = meta.name();
        mp.author = meta.author();
        mp.description = meta.description();
        mp.license = meta.license();
        mp.installedVersion = meta.version();

        const auto* handle = host_.pluginHandle( meta.id() );
        mp.loaded = handle != nullptr;
        mp.configurable = handle != nullptr && handle->hasConfigureUi();
        mp.qtRefusal = meta.qtRefusal();
        if ( logFormatCatalog_ ) {
            mp.formatWarnings = logFormatCatalog_->pluginFormatWarnings( meta.id() );
        }

        if ( enabledIds.contains( meta.id() ) ) {
            mp.state = PluginState::Installed;
        }
        else {
            mp.state = PluginState::Disabled;
        }

        byId[ mp.id ] = std::move( mp );
    }

    // Merge catalog entries from the remote repository
    for ( const auto& ce : repository_.catalog() ) {
        auto it = byId.find( ce.id );
        if ( it != byId.end() ) {
            // Plugin exists locally — enrich with remote data
            auto& mp = it->second;
            if ( mp.description.isEmpty() ) {
                mp.description = ce.description;
            }
            if ( mp.author.isEmpty() ) {
                mp.author = ce.author;
            }
            if ( mp.license.isEmpty() ) {
                mp.license = ce.license;
            }

            // Check for updates
            const auto* latest = repository_.latestRelease( ce.id );
            if ( latest ) {
                mp.latestVersion = latest->version;
                mp.installRefusal = installRefusal( *latest );
                if ( !mp.installedVersion.isEmpty() && mp.installedVersion != latest->version ) {
                    mp.state = PluginState::UpdateReady;
                }
            }
        }
        else {
            // Remote-only plugin
            MergedPlugin mp;
            mp.id = ce.id;
            mp.name = ce.name;
            mp.author = ce.author;
            mp.description = ce.description;
            mp.license = ce.license;
            mp.state = PluginState::NotInstalled;

            const auto* latest = repository_.latestRelease( ce.id );
            if ( latest ) {
                mp.latestVersion = latest->version;
                mp.installRefusal = installRefusal( *latest );
            }

            byId[ mp.id ] = std::move( mp );
        }
    }

    mergedPlugins_.clear();
    mergedPlugins_.reserve( byId.size() );
    for ( auto& [ id, mp ] : byId ) {
        mergedPlugins_.push_back( std::move( mp ) );
    }

    // Sort: installed/enabled first, then alphabetically
    std::sort( mergedPlugins_.begin(), mergedPlugins_.end(),
               []( const MergedPlugin& a, const MergedPlugin& b ) {
                   const auto aInstalled = ( a.state != PluginState::NotInstalled );
                   const auto bInstalled = ( b.state != PluginState::NotInstalled );
                   if ( aInstalled != bInstalled ) {
                       return aInstalled > bInstalled;
                   }
                   return a.name.toLower() < b.name.toLower();
               } );
}

// ── Card management ───────────────────────────────────────────────────

void PluginDialog::rebuildCards()
{
    // Remove existing cards. Detached at once, so that no card of the last
    // build shows among the dialog's children until its deferred deletion.
    for ( auto& [ id, card ] : cards_ ) {
        cardLayout_->removeWidget( card );
        card->setParent( nullptr );
        card->deleteLater();
    }
    cards_.clear();

    // Insert new cards before the stretch
    for ( const auto& mp : mergedPlugins_ ) {
        auto* card = new PluginCard( mp, this );

        // Wire action button
        connect( card->actionButton, &QPushButton::clicked, this,
                 [ this, id = mp.id ]() { installPlugin( id ); } );

        // Wire toggle button
        connect( card->toggleButton, &QPushButton::clicked, this,
                 [ this, id = mp.id ]() { togglePlugin( id ); } );

        // Wire configure button
        connect( card->configureButton, &QPushButton::clicked, this,
                 [ this, id = mp.id ]() { configurePlugin( id ); } );

        // Set icon from cache
        const auto icon = repository_.pluginIcon( mp.id );
        if ( !icon.isNull() ) {
            card->setIcon( icon );
        }

        // Insert before the trailing stretch
        cardLayout_->insertWidget( cardLayout_->count() - 1, card );
        cards_[ mp.id ] = card;
    }

    updateTabBadges();
    applyFilter();
}

void PluginDialog::applyFilter()
{
    const auto searchText = searchEdit_->text().toLower();

    for ( auto& [ id, card ] : cards_ ) {
        // Find the merged plugin for this card
        const MergedPlugin* mp = nullptr;
        for ( const auto& m : mergedPlugins_ ) {
            if ( m.id == id ) {
                mp = &m;
                break;
            }
        }

        bool visible = true;

        // Tab filter
        if ( mp ) {
            switch ( activeTab_ ) {
            case 1: // Installed
                visible = ( mp->state != PluginState::NotInstalled );
                break;
            case 2: // Updates
                visible = ( mp->state == PluginState::UpdateReady );
                break;
            default: // All
                break;
            }
        }

        // Text search filter
        if ( visible && !searchText.isEmpty() ) {
            const auto name = mp ? mp->name.toLower() : QString();
            const auto desc = mp ? mp->description.toLower() : QString();
            const auto author = mp ? mp->author.toLower() : QString();
            visible = name.contains( searchText ) || desc.contains( searchText )
                      || author.contains( searchText ) || id.toLower().contains( searchText );
        }

        card->setVisible( visible );
    }
}

void PluginDialog::updateTabBadges()
{
    int installedCount = 0;
    int updateCount = 0;

    for ( const auto& mp : mergedPlugins_ ) {
        if ( mp.state != PluginState::NotInstalled ) {
            ++installedCount;
        }
        if ( mp.state == PluginState::UpdateReady ) {
            ++updateCount;
        }
    }

    tabs_->setTabText( 0, tr( "All (%1)" ).arg( mergedPlugins_.size() ) );
    tabs_->setTabText( 1, tr( "Installed (%1)" ).arg( installedCount ) );
    tabs_->setTabText( 2, updateCount > 0 ? tr( "Updates (%1)" ).arg( updateCount )
                                          : tr( "Updates" ) );
}

// ── Install / toggle ──────────────────────────────────────────────────

void PluginDialog::installPlugin( const QString& pluginId )
{
    const auto* latest = repository_.latestRelease( pluginId );
    if ( !latest || latest->assets.empty() ) {
        logsquirl::plaintext::warning(
            this, tr( "Install Error" ),
            tr( "No compatible download available for %1 on this platform." ).arg( pluginId ) );
        return;
    }

    currentInstallId_ = pluginId;

    // Find the plugin name
    QString pluginName = pluginId;
    for ( const auto& mp : mergedPlugins_ ) {
        if ( mp.id == pluginId ) {
            pluginName = mp.name;
            break;
        }
    }

    statusLabel_->setText( tr( "Downloading %1..." ).arg( pluginName ) );

    // Disable the action button while downloading
    auto it = cards_.find( pluginId );
    if ( it != cards_.end() ) {
        it->second->actionButton->setEnabled( false );
        it->second->actionButton->setText( tr( "Installing..." ) );
    }

    // The archive is downloaded next to where extractAndInstall() unpacks it.
    repository_.downloadPlugin( latest->assets.front(), pluginId,
                                PluginCatalog::userPluginDirectory() );
}

void PluginDialog::restoreActionButton( const QString& pluginId )
{
    // The card keeps the merged state from before the attempt: applying it
    // again undoes what installPlugin() did to the button and nothing else,
    // so the user can retry or pick another plugin without reopening (#839).
    const auto card = cards_.find( pluginId );
    if ( card == cards_.end() ) {
        return;
    }
    const auto plugin = std::ranges::find( mergedPlugins_, pluginId, &MergedPlugin::id );
    if ( plugin != mergedPlugins_.end() ) {
        card->second->updateState( *plugin );
    }
}

void PluginDialog::togglePlugin( const QString& pluginId )
{
    auto& config = Configuration::get();
    auto enabled = config.enabledPlugins();

    if ( enabled.contains( pluginId ) ) {
        // Disable
        enabled.removeAll( pluginId );
        config.setEnabledPlugins( enabled );
        config.save();

        if ( host_.isLoaded( pluginId ) ) {
            host_.unloadPlugin( pluginId );
        }
        statusLabel_->setText( tr( "Plugin disabled." ) );
    }
    else {
        // Enable
        enabled.append( pluginId );
        config.setEnabledPlugins( enabled );
        config.save();

        const auto error = host_.loadPlugin( pluginId );
        if ( !error.isEmpty() ) {
            logsquirl::plaintext::warning( this, tr( "Plugin Error" ),
                                           tr( "Failed to load %1:\n%2" ).arg( pluginId, error ) );
        }
        else {
            statusLabel_->setText( tr( "Plugin enabled." ) );
        }
    }

    // Before the cards are rebuilt: the Log Formats the plugin ships come or
    // go with it, and what the Catalog says of them shows on its card.
    plugins_.notifyEnabledPluginsChanged();

    rebuildMergedList();
    rebuildCards();
}

void PluginDialog::showLogFormatWarnings( std::shared_ptr<const LogFormatCatalog> logFormatCatalog )
{
    logFormatCatalog_ = std::move( logFormatCatalog );
    rebuildMergedList();
    rebuildCards();
}

void PluginDialog::configurePlugin( const QString& pluginId )
{
    // The Plugin UI Port picks the parent: a window that outlives this dialog,
    // so a plugin may keep a window of its own open after the dialog closes.
    host_.configurePlugin( pluginId );
}

bool PluginDialog::extractAndInstall( const QString& archivePath, const QString& pluginId )
{
    // Always the user plugin directory, the one "Plugin Folder" opens: the
    // application folder is not writable on Windows and part of the signed
    // bundle on macOS. An update of a shipped plugin lands there too and wins
    // over the shipped copy, which stays untouched (#595, ADR 0014).
    const auto pluginDir = PluginCatalog::installDirectory( pluginId );
    const auto backupDir = pluginDir + ".bak";

    // Both are renamed and removed below: only a folder directly in the user
    // plugin directory may be, whatever the id says (#819).
    if ( !PluginCatalog::isInstallPath( pluginDir )
         || !PluginCatalog::isInstallPath( backupDir ) ) {
        LOG_WARNING << "Refusing to install plugin '" << pluginId
                    << "': its id names no folder in the user plugin directory";
        statusLabel_->setText( tr( "Installation refused." ) );
        logsquirl::plaintext::warning(
            this, tr( "Install Error" ),
            tr( "The plugin id %1 is not a plain name and names no folder in the plugin folder." )
                .arg( pluginId ) );
        return false;
    }

    // Unload existing plugin before overwriting
    if ( host_.isLoaded( pluginId ) ) {
        LOG_INFO << "Unloading existing plugin " << pluginId << " for update";
        host_.unloadPlugin( pluginId );
    }

    // Back up existing directory
    bool hasBackup = false;
    if ( QDir( pluginDir ).exists() ) {
        if ( QDir( backupDir ).exists() ) {
            QDir( backupDir ).removeRecursively();
        }
        hasBackup = QDir().rename( pluginDir, backupDir );
    }

    // Extract
    QString extractError;
    if ( !PluginRepository::extractPluginArchive( archivePath, pluginDir, &extractError ) ) {
        if ( hasBackup ) {
            QDir( pluginDir ).removeRecursively();
            QDir().rename( backupDir, pluginDir );
        }
        statusLabel_->setText( tr( "Installation failed." ) );
        logsquirl::plaintext::warning(
            this, tr( "Install Error" ),
            tr( "Failed to extract plugin archive:\n%1" ).arg( extractError ) );
        return false;
    }

    // Clean up backup
    if ( hasBackup ) {
        QDir( backupDir ).removeRecursively();
    }

    // Re-discover and load
    catalog_.discoverPlugins();
    const auto loadError = host_.loadPlugin( pluginId );
    if ( !loadError.isEmpty() ) {
        LOG_WARNING << "Plugin extracted but failed to load: " << loadError;
        statusLabel_->setText( tr( "Extracted but failed to load." ) );
        logsquirl::plaintext::warning( this, tr( "Load Error" ),
                                       tr( "Plugin was extracted but could not be loaded:\n%1\n\n"
                                           "Restart LogSquirl to try again." )
                                           .arg( loadError ) );
        return false;
    }

    // Add to enabled list
    auto& config = Configuration::get();
    auto enabled = config.enabledPlugins();
    if ( !enabled.contains( pluginId ) ) {
        enabled.append( pluginId );
        config.setEnabledPlugins( enabled );
        config.save();
        plugins_.notifyEnabledPluginsChanged();
    }

    return true;
}

// ── Badge helpers ─────────────────────────────────────────────────────

QString PluginDialog::badgeStyle( PluginState state )
{
    switch ( state ) {
    case PluginState::Installed:
        return QStringLiteral( "ok" );
    case PluginState::UpdateReady:
        return QStringLiteral( "warning" );
    case PluginState::Disabled:
        return QStringLiteral( "inactive" );
    case PluginState::NotInstalled:
        return QStringLiteral( "info" );
    }
    return QStringLiteral( "inactive" );
}

QString PluginDialog::badgeText( PluginState state )
{
    switch ( state ) {
    case PluginState::Installed:
        return tr( "Active" );
    case PluginState::UpdateReady:
        return tr( "Update" );
    case PluginState::Disabled:
        return tr( "Disabled" );
    case PluginState::NotInstalled:
        return tr( "Available" );
    }
    return {};
}
