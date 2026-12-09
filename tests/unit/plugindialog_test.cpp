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

#include <catch2/catch_test_macros.hpp>

#include "applicationplugins.h"
#include "configuration.h"
#include "logformatcatalog.h"
#include "modal_answers.h"
#include "plugincatalog.h"
#include "plugindialog.h"
#include "shown_widget.h"
#include "theme.h"

#include <QApplication>
#include <QCheckBox>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QFrame>
#include <QHostAddress>
#include <QImage>
#include <QLabel>
#include <QLibrary>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QPushButton>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVersionNumber>
#include <QtGlobal>

#include <memory>
#include <utility>

using logsquirl::plugins::ApplicationPlugins;
using logsquirl::plugins::PluginCatalog;

namespace {

const auto ProbeId = QStringLiteral( "io.github.logsquirl.test.ui-port-probe" );
const auto ExampleId = QStringLiteral( "com.example.my-plugin" );

/// Writes a plugin.json for a library into its own subdirectory of root.
void installPlugin( const QString& root, const QString& id, const QString& library,
                    const QString& qtVersion = {} )
{
    const auto pluginDir = QDir( root ).filePath( id );
    REQUIRE( QDir().mkpath( pluginDir ) );

    QFile manifest( QDir( pluginDir ).filePath( "plugin.json" ) );
    REQUIRE( manifest.open( QIODevice::WriteOnly ) );
    manifest.write( QStringLiteral( R"({
        "id": "%1",
        "name": "Plugin %1",
        "version": "1.0.0",
        "type": "ui",
        "library": "%2",
        "api_version": 1%3
    })" )
                        .arg( id, library,
                              qtVersion.isEmpty()
                                  ? QString()
                                  : QStringLiteral( R"(, "qt_version": "%1")" ).arg( qtVersion ) )
                        .toUtf8() );
}

/// How often the probe plugin was asked for its configuration so far.
int probeConfigureCalls()
{
    QLibrary probe( QStringLiteral( LOGSQUIRL_UI_PORT_PROBE_PATH ) );
    REQUIRE( probe.load() );
    using Fn = int ( * )();
    const auto calls = reinterpret_cast<Fn>( probe.resolve( "logsquirl_probe_configure_calls" ) );
    REQUIRE( calls != nullptr );
    return calls();
}

/// The Configure... button of the dialog's only plugin card.
QPushButton* configureButton( const PluginDialog& dialog )
{
    const auto buttons = dialog.findChildren<QPushButton*>( "configureButton" );
    REQUIRE( buttons.size() == 1 );
    return buttons.front();
}

/// The Install or Update button of the dialog's only plugin card, once the
/// cards a catalog replaced are gone.
QPushButton* actionButton( const PluginDialog& dialog )
{
    QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
    const auto buttons = dialog.findChildren<QPushButton*>( "actionButton" );
    REQUIRE( buttons.size() == 1 );
    return buttons.front();
}

/// A network that serves the path of any URL it is asked for from a folder,
/// so a catalog's https download can fail without a server (#839).
class LocalNetwork : public QNetworkAccessManager {
public:
    explicit LocalNetwork( QString root )
        : root_( std::move( root ) )
    {
    }

protected:
    QNetworkReply* createRequest( Operation op, const QNetworkRequest& request,
                                  QIODevice* outgoingData ) override
    {
        QNetworkRequest local( request );
        local.setUrl(
            QUrl::fromLocalFile( QDir( root_ ).filePath( request.url().path().mid( 1 ) ) ) );
        return QNetworkAccessManager::createRequest( op, local, outgoingData );
    }

private:
    QString root_;
};

/// A network that sends every request to a local server instead, by http,
/// so a request can stay open in Qt's HTTP thread (#1067).
class LocalServerNetwork : public QNetworkAccessManager {
public:
    explicit LocalServerNetwork( quint16 port )
        : port_( port )
    {
    }

protected:
    QNetworkReply* createRequest( Operation op, const QNetworkRequest& request,
                                  QIODevice* outgoingData ) override
    {
        QNetworkRequest local( request );
        QUrl url( request.url() );
        url.setScheme( QStringLiteral( "http" ) );
        url.setHost( QStringLiteral( "127.0.0.1" ) );
        url.setPort( port_ );
        local.setUrl( url );
        return QNetworkAccessManager::createRequest( op, local, outgoingData );
    }

private:
    quint16 port_;
};

/// Writes content to name in root and returns its SHA-256 as the catalog spells it.
QString serveFile( const QString& root, const QString& name, const QByteArray& content )
{
    QFile f( QDir( root ).filePath( name ) );
    REQUIRE( f.open( QIODevice::WriteOnly ) );
    f.write( content );
    f.close();
    return QString::fromLatin1(
        QCryptographicHash::hash( content, QCryptographicHash::Sha256 ).toHex() );
}

/// A v1 catalog with one installable entry whose download is remote.zip.
QByteArray remoteCatalog( const QString& sha256 )
{
    return QStringLiteral( R"({
        "schema_version": 1,
        "plugins": [
            { "id": "io.test.remote", "name": "Remote", "version": "1.0.0",
              "download_url": "https://files.test/remote.zip", "sha256": "%1",
              "platforms": ["all"] }
        ]
    })" )
        .arg( sha256 )
        .toUtf8();
}

/// The enabled plugins stand in the configuration, where the dialog reads
/// them; put back afterwards.
struct EnabledPluginsInConfiguration {
    explicit EnabledPluginsInConfiguration( const QStringList& enabled )
        : before( Configuration::get().enabledPlugins() )
    {
        Configuration::get().setEnabledPlugins( enabled );
    }
    ~EnabledPluginsInConfiguration()
    {
        Configuration::get().setEnabledPlugins( before );
    }
    EnabledPluginsInConfiguration( const EnabledPluginsInConfiguration& ) = delete;
    EnabledPluginsInConfiguration& operator=( const EnabledPluginsInConfiguration& ) = delete;

    QStringList before;
};

const auto EnabledId = QStringLiteral( "io.test.enabled" );
const auto DisabledId = QStringLiteral( "io.test.disabled" );
const auto UpdatedId = QStringLiteral( "io.test.updated" );

/// A plugin of each state on a card of its own, and a warning: installed
/// and enabled, installed and disabled, installed with a newer release in
/// the catalog, and only in the catalog, without a checksum, so its card
/// says why it cannot be installed.
struct PluginsOfEveryState {
    PluginsOfEveryState()
        : enabled( { EnabledId, UpdatedId } )
    {
        REQUIRE( root.isValid() );
        for ( const auto& id : { EnabledId, DisabledId, UpdatedId } ) {
            installPlugin( root.path(), id, QStringLiteral( LOGSQUIRL_SDK_EXAMPLE_PATH ) );
        }
        plugins.catalog().discoverPluginsIn( root.path() );
    }

    static QByteArray catalog()
    {
        return QStringLiteral( R"({
            "schema_version": 1,
            "plugins": [
                { "id": "%1", "name": "Plugin %1", "version": "2.0.0",
                  "download_url": "https://files.test/updated.zip", "sha256": "%2",
                  "platforms": ["all"] },
                { "id": "io.test.remote", "name": "Remote", "version": "1.0.0",
                  "author": "The Remote Authors", "license": "MIT",
                  "description": "Reads the logs of a remote service, with a description long enough to wrap onto a second line of its card.",
                  "download_url": "https://files.test/remote.zip", "sha256": "",
                  "platforms": ["all"] }
            ]
        })" )
            .arg( UpdatedId, QString( 64, 'a' ) )
            .toUtf8();
    }

    QTemporaryDir root;
    ApplicationPlugins plugins;
    EnabledPluginsInConfiguration enabled;
};

/// The dialog's cards, once those a rebuild replaced are gone.
QList<QFrame*> pluginCards( const PluginDialog& dialog )
{
    QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
    return dialog.findChildren<QFrame*>( QStringLiteral( "PluginCard" ) );
}

/// The color the widget is drawn in at a point.
QColor drawnColor( QWidget* widget, QPoint at )
{
    const auto image = widget->grab().toImage();
    return image.pixelColor( at * image.devicePixelRatio() );
}

/// The color a badge state is drawn on.
ColorToken badgeToken( const QString& state )
{
    if ( state == "ok" ) {
        return ColorToken::StatusOk;
    }
    if ( state == "warning" ) {
        return ColorToken::StatusWarning;
    }
    if ( state == "inactive" ) {
        return ColorToken::StatusInactive;
    }
    REQUIRE( state == "info" );
    return ColorToken::StatusInfo;
}

/// font, larger by factor, in points or in pixels as it is sized.
QFont scaledFont( QFont font, double factor )
{
    if ( font.pointSizeF() > 0 ) {
        font.setPointSizeF( font.pointSizeF() * factor );
    }
    else {
        font.setPixelSize( qRound( font.pixelSize() * factor ) );
    }
    return font;
}

/// The size of font, in points or in pixels as it is sized.
double fontSize( const QFont& font )
{
    return font.pointSizeF() > 0 ? font.pointSizeF() : font.pixelSize();
}

/// Puts the application font back when it goes, and the Theme with it.
struct ApplicationFontRestorer {
    ~ApplicationFontRestorer()
    {
        QApplication::setFont( font );
        Theme::apply( Theme::defaultTheme() );
    }
    QFont font = QApplication::font();
};

} // namespace

SCENARIO( "PluginDialog footer contains expected buttons", "[plugindialog][plugins]" )
{
    GIVEN( "A freshly constructed PluginDialog" )
    {
        ApplicationPlugins plugins;
        PluginDialog dialog( plugins );

        THEN( "The dialog contains a 'Plugin Folder' button" )
        {
            const auto buttons = dialog.findChildren<QPushButton*>();
            bool found = false;
            for ( const auto* btn : buttons ) {
                if ( btn->text() == QObject::tr( "Plugin Folder" ) ) {
                    found = true;
                    break;
                }
            }
            REQUIRE( found );
        }

        THEN( "The dialog contains a 'Close' button" )
        {
            const auto buttons = dialog.findChildren<QPushButton*>();
            bool found = false;
            for ( const auto* btn : buttons ) {
                if ( btn->text() == QObject::tr( "Close" ) ) {
                    found = true;
                    break;
                }
            }
            REQUIRE( found );
        }

        THEN( "The dialog contains an auto-load checkbox" )
        {
            const auto checkboxes = dialog.findChildren<QCheckBox*>();
            bool found = false;
            for ( const auto* cb : checkboxes ) {
                if ( cb->text().contains( "Auto-load" ) ) {
                    found = true;
                    break;
                }
            }
            REQUIRE( found );
        }
    }
}

SCENARIO( "Plugin Management opens a plugin's configuration", "[plugindialog][plugins]" )
{
    QTemporaryDir pluginRoot;
    REQUIRE( pluginRoot.isValid() );

    GIVEN( "A loaded plugin that exports the configure function" )
    {
        installPlugin( pluginRoot.path(), ProbeId, QStringLiteral( LOGSQUIRL_UI_PORT_PROBE_PATH ) );
        ApplicationPlugins plugins;
        plugins.catalog().discoverPluginsIn( pluginRoot.path() );
        REQUIRE( plugins.host().loadPlugin( ProbeId ).isEmpty() );

        PluginDialog dialog( plugins );
        auto* button = configureButton( dialog );

        THEN( "Its Configure... button is enabled" )
        {
            REQUIRE( button->isEnabled() );
        }

        WHEN( "The user clicks Configure..." )
        {
            const auto callsBefore = probeConfigureCalls();
            button->click();

            THEN( "The plugin's configure function is called once" )
            {
                REQUIRE( probeConfigureCalls() == callsBefore + 1 );
            }
        }
    }

    GIVEN( "A plugin that exports the configure function but is not loaded" )
    {
        installPlugin( pluginRoot.path(), ProbeId, QStringLiteral( LOGSQUIRL_UI_PORT_PROBE_PATH ) );
        ApplicationPlugins plugins;
        plugins.catalog().discoverPluginsIn( pluginRoot.path() );

        PluginDialog dialog( plugins );

        THEN( "Its Configure... button is disabled" )
        {
            REQUIRE_FALSE( configureButton( dialog )->isEnabled() );
        }
    }

    GIVEN( "A loaded plugin without the configure function" )
    {
        installPlugin( pluginRoot.path(), ExampleId, QStringLiteral( LOGSQUIRL_SDK_EXAMPLE_PATH ) );
        ApplicationPlugins plugins;
        plugins.catalog().discoverPluginsIn( pluginRoot.path() );
        REQUIRE( plugins.host().loadPlugin( ExampleId ).isEmpty() );

        PluginDialog dialog( plugins );

        THEN( "Its Configure... button is disabled" )
        {
            REQUIRE_FALSE( configureButton( dialog )->isEnabled() );
        }
    }
}

// What the Log Format Catalog could not read of a plugin's Log Format files
// shows in the plugin's details (#793).
SCENARIO( "Plugin Management shows what the Catalog could not read of a plugin's Log Formats",
          "[plugindialog][plugins][logformat]" )
{
    QTemporaryDir pluginRoot;
    REQUIRE( pluginRoot.isValid() );
    installPlugin( pluginRoot.path(), ExampleId, QStringLiteral( LOGSQUIRL_SDK_EXAMPLE_PATH ) );
    ApplicationPlugins plugins;
    plugins.catalog().discoverPluginsIn( pluginRoot.path() );

    // The card's Log Format warning, hidden while there is none.
    const auto formatWarning = []( const PluginDialog& dialog ) {
        // The cards replaced by the last rebuild are gone once their deferred
        // deletion ran.
        QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
        const auto labels = dialog.findChildren<QLabel*>( "formatWarningLabel" );
        REQUIRE( labels.size() == 1 );
        return labels.front();
    };

    GIVEN( "a Catalog that warns about the plugin's Log Format file, and one that does not" )
    {
        const auto missing = QDir( pluginRoot.path() ).filePath( ExampleId + "/missing.json" );
        auto warning = std::make_shared<LogFormatCatalog>();
        warning->setPluginFormats( { { ExampleId, "Plugin " + ExampleId, { missing } } } );
        warning->rebuild();
        REQUIRE( warning->pluginFormatWarnings( ExampleId ).size() == 1 );
        auto silent = std::make_shared<LogFormatCatalog>();
        silent->rebuild();

        WHEN( "the dialog shows no Catalog's warnings" )
        {
            PluginDialog dialog( plugins );

            THEN( "the plugin's card shows no Log Format warning" )
            {
                CHECK_FALSE( formatWarning( dialog )->isVisibleTo( &dialog ) );
            }
        }

        WHEN( "the dialog shows the warning Catalog's" )
        {
            PluginDialog dialog( plugins );
            dialog.showLogFormatWarnings( warning );

            THEN( "the plugin's card names the file that was skipped" )
            {
                const auto* label = formatWarning( dialog );
                CHECK( label->isVisibleTo( &dialog ) );
                CHECK( label->text().contains( "missing.json" ) );
                CHECK( label->text() == warning->pluginFormatWarnings( ExampleId ).join( '\n' ) );
            }
        }

        WHEN( "the dialog shows the silent Catalog's" )
        {
            PluginDialog dialog( plugins );
            dialog.showLogFormatWarnings( silent );

            THEN( "the plugin's card shows no Log Format warning" )
            {
                CHECK_FALSE( formatWarning( dialog )->isVisibleTo( &dialog ) );
            }
        }
    }
}

// A plugin built against a Qt this LogSquirl cannot serve is not loaded, and
// its card says why, also when it was refused at start-up (#862).
SCENARIO( "Plugin Management shows why a plugin's Qt cannot be served", "[plugindialog][plugins]" )
{
    QTemporaryDir pluginRoot;
    REQUIRE( pluginRoot.isValid() );
    const auto hostQt = QVersionNumber::fromString( QString::fromLatin1( qVersion() ) );

    // The card's Qt refusal, hidden while there is none.
    const auto qtRefusal = []( const PluginDialog& dialog ) {
        const auto labels = dialog.findChildren<QLabel*>( "qtRefusalLabel" );
        REQUIRE( labels.size() == 1 );
        return labels.front();
    };

    GIVEN( "a plugin built against a newer Qt minor than the host's" )
    {
        const auto newer = QStringLiteral( "%1.%2" )
                               .arg( hostQt.majorVersion() )
                               .arg( hostQt.minorVersion() + 1 );
        installPlugin( pluginRoot.path(), ExampleId, QStringLiteral( LOGSQUIRL_SDK_EXAMPLE_PATH ),
                       newer );
        ApplicationPlugins plugins;
        plugins.catalog().discoverPluginsIn( pluginRoot.path() );
        REQUIRE_FALSE( plugins.host().loadPlugin( ExampleId ).isEmpty() );

        THEN( "its card names both Qt versions" )
        {
            PluginDialog dialog( plugins );
            const auto* label = qtRefusal( dialog );
            CHECK( label->isVisibleTo( &dialog ) );
            CHECK( label->text().contains( "Qt " + newer ) );
            CHECK( label->text().contains( QString::fromLatin1( qVersion() ) ) );
        }
    }

    GIVEN( "a plugin built against the host's Qt" )
    {
        installPlugin(
            pluginRoot.path(), ExampleId, QStringLiteral( LOGSQUIRL_SDK_EXAMPLE_PATH ),
            QStringLiteral( "%1.%2" ).arg( hostQt.majorVersion() ).arg( hostQt.minorVersion() ) );
        ApplicationPlugins plugins;
        plugins.catalog().discoverPluginsIn( pluginRoot.path() );

        THEN( "its card shows no Qt refusal" )
        {
            PluginDialog dialog( plugins );
            CHECK_FALSE( qtRefusal( dialog )->isVisibleTo( &dialog ) );
        }
    }
}

// A catalog entry whose download could not be verified is listed, but
// cannot be installed, and the card says why (#818).
SCENARIO( "Plugin Management shows a catalog entry without a checksum as not installable",
          "[plugindialog][plugins]" )
{
    ApplicationPlugins plugins;

    const auto catalog = []( const QString& sha256 ) {
        return QStringLiteral( R"({
            "schema_version": 1,
            "plugins": [
                { "id": "io.test.remote", "name": "Remote", "version": "1.0.0",
                  "download_url": "https://files.test/remote.zip", "sha256": "%1",
                  "platforms": ["all"] }
            ]
        })" )
            .arg( sha256 )
            .toUtf8();
    };

    // The one card's Install button and refusal label, once the cards the
    // catalog replaced are gone.
    const auto installButton = []( const PluginDialog& dialog ) {
        QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
        const auto buttons = dialog.findChildren<QPushButton*>( "actionButton" );
        REQUIRE( buttons.size() == 1 );
        return buttons.front();
    };
    const auto refusalLabel = []( const PluginDialog& dialog ) {
        QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );
        const auto labels = dialog.findChildren<QLabel*>( "installRefusalLabel" );
        REQUIRE( labels.size() == 1 );
        return labels.front();
    };

    GIVEN( "a catalog whose entry carries a checksum" )
    {
        PluginDialog dialog( plugins );
        dialog.showCatalog( catalog( QString( 64, 'a' ) ) );

        THEN( "the card offers Install and shows no refusal" )
        {
            CHECK( installButton( dialog )->isEnabled() );
            CHECK_FALSE( refusalLabel( dialog )->isVisibleTo( &dialog ) );
        }
    }

    GIVEN( "a catalog whose entry carries no checksum" )
    {
        PluginDialog dialog( plugins );
        dialog.showCatalog( catalog( "" ) );

        THEN( "the card's Install is disabled and the card says the entry carries no checksum" )
        {
            CHECK_FALSE( installButton( dialog )->isEnabled() );
            const auto* label = refusalLabel( dialog );
            CHECK( label->isVisibleTo( &dialog ) );
            CHECK( label->text().contains( "checksum" ) );
            CHECK( installButton( dialog )->toolTip() == label->text() );
        }
    }

    GIVEN( "a catalog whose entry carries a malformed checksum" )
    {
        PluginDialog dialog( plugins );
        dialog.showCatalog( catalog( "abc" ) );

        THEN( "the card's Install is disabled and the card says why" )
        {
            CHECK_FALSE( installButton( dialog )->isEnabled() );
            CHECK( refusalLabel( dialog )->text().contains( "checksum" ) );
        }
    }
}

// When installing from the catalog fails, the card's button is usable again
// with its previous text, so the user can retry without reopening the
// dialog (#839).
SCENARIO( "Plugin Management gives a card its button back after a failed installation",
          "[plugindialog][plugins]" )
{
    QTemporaryDir served;
    REQUIRE( served.isValid() );
    LocalNetwork network( served.path() );
    ApplicationPlugins plugins;
    ModalAnswers modals;

    // Clicks the card's button and waits until the failure was reported, in
    // a message box that says what failed.
    const auto installAndFail = [ & ]( PluginDialog& dialog, const QString& failure ) {
        auto* button = actionButton( dialog );
        REQUIRE( button->isEnabled() );
        REQUIRE( button->text() == "Install" );
        modals.click( QMessageBox::Ok );
        button->click();
        REQUIRE( QTest::qWaitFor( [ & ] { return modals.unanswered() == 0; }, 5000 ) );
        REQUIRE( modals.messages().size() == 1 );
        CHECK( modals.messages().front().contains( failure ) );
        CHECK( modals.unexpectedMessageBoxes() == 0 );
    };

    GIVEN( "a catalog entry whose download is not an archive" )
    {
        const auto sha256 = serveFile( served.path(), "remote.zip", "not a zip archive" );
        PluginDialog dialog( plugins, network );
        showUntilExposed( dialog );
        dialog.showCatalog( remoteCatalog( sha256 ) );

        WHEN( "the user clicks Install and the extraction fails" )
        {
            installAndFail( dialog, "Failed to extract plugin archive" );

            THEN( "the card's button is enabled and reads Install again" )
            {
                const auto* button = actionButton( dialog );
                CHECK( button->isEnabled() );
                CHECK( button->text() == "Install" );
            }

            THEN( "the plugin folder holds no archive of the download (#842)" )
            {
                CHECK_FALSE( QFile::exists(
                    QDir( PluginCatalog::userPluginDirectory() ).filePath( "remote.zip" ) ) );
            }
        }
    }

    GIVEN( "a catalog entry whose checksum is not its download's" )
    {
        serveFile( served.path(), "remote.zip", "not what the catalog promised" );
        PluginDialog dialog( plugins, network );
        showUntilExposed( dialog );
        dialog.showCatalog( remoteCatalog( QString( 64, 'a' ) ) );

        WHEN( "the user clicks Install and the download is discarded" )
        {
            installAndFail( dialog, "Checksum mismatch" );

            THEN( "the card's button is enabled and reads Install again" )
            {
                const auto* button = actionButton( dialog );
                CHECK( button->isEnabled() );
                CHECK( button->text() == "Install" );
            }
        }
    }
}

// Closing Plugin Management while the catalog is still loading aborts the
// request before the network goes, and says nothing of it (#1067).
SCENARIO( "Plugin Management closed while its catalog is loading aborts the request quietly",
          "[plugindialog][plugins]" )
{
    // Takes the connection and never answers, so the request stays open.
    QTcpServer server;
    REQUIRE( server.listen( QHostAddress::LocalHost ) );
    auto network = std::make_unique<LocalServerNetwork>( server.serverPort() );
    ApplicationPlugins plugins;
    ModalAnswers modals;

    GIVEN( "a shown dialog whose catalog request has reached the server" )
    {
        auto dialog = std::make_unique<PluginDialog>( plugins, *network );
        showUntilExposed( *dialog );
        // With the event loop running: the request may need a turn of it to
        // start, and TSan makes everything slower.
        REQUIRE( QTest::qWaitFor( [ & ] { return server.hasPendingConnections(); }, 10000 ) );
        const auto replies = network->findChildren<QNetworkReply*>();
        REQUIRE( replies.size() == 1 );
        const QPointer<QNetworkReply> reply( replies.front() );
        REQUIRE_FALSE( reply->isFinished() );

        WHEN( "the dialog is destroyed, and then the network" )
        {
            dialog.reset();
            REQUIRE( reply );
            const auto error = reply->error();
            network.reset();
            QCoreApplication::sendPostedEvents( nullptr, QEvent::DeferredDelete );

            THEN( "the request was aborted, its reply is gone and no message box showed" )
            {
                CHECK( error == QNetworkReply::OperationCanceledError );
                CHECK( reply.isNull() );
                CHECK( modals.unexpectedMessageBoxes() == 0 );
            }
        }
    }
}

// The cards, badges and texts of the dialog take their look from the Theme's
// stylesheet, and a Theme switch recolors them in the open dialog (#1006).
SCENARIO( "Plugin Management takes the look of its cards and texts from the Theme",
          "[plugindialog][plugins][theme]" )
{
    GIVEN( "the dialog open with a plugin of every state and a warning" )
    {
        PluginsOfEveryState state;
        Theme::apply( Theme::LightKey );
        PluginDialog dialog( state.plugins );
        dialog.showCatalog( PluginsOfEveryState::catalog() );
        showUntilExposed( dialog );
        QCoreApplication::processEvents();

        const auto cards = pluginCards( dialog );
        REQUIRE( cards.size() == 4 );
        const auto badges = dialog.findChildren<QLabel*>( QStringLiteral( "statusBadge" ) );
        REQUIRE( badges.size() == 4 );

        THEN( "the dialog and its widgets set no stylesheet of their own" )
        {
            CHECK( dialog.styleSheet().isEmpty() );
            for ( const auto* widget : dialog.findChildren<QWidget*>() ) {
                INFO( widget->metaObject()->className()
                      << " " << widget->objectName().toStdString() );
                CHECK( widget->styleSheet().isEmpty() );
            }
        }

        THEN( "there is a badge of every state" )
        {
            QStringList states;
            for ( const auto* badge : badges ) {
                states.append( badge->property( "statusBadge" ).toString() );
            }
            states.sort();
            CHECK( states == QStringList{ "inactive", "info", "ok", "warning" } );
        }

        THEN( "the name is the dialog font in bold and the description the dialog font" )
        {
            for ( auto* card : cards ) {
                const auto* name = card->findChild<QLabel*>( QStringLiteral( "pluginName" ) );
                REQUIRE( name != nullptr );
                CHECK( name->font().bold() );
                CHECK( fontSize( name->font() ) == fontSize( dialog.font() ) );
                const auto* description
                    = card->findChild<QLabel*>( QStringLiteral( "descriptionLabel" ) );
                REQUIRE( description != nullptr );
                CHECK_FALSE( description->font().bold() );
                CHECK( fontSize( description->font() ) == fontSize( dialog.font() ) );
            }
        }

        for ( const auto& name : Theme::builtInThemes() ) {
            WHEN( "the Theme is switched to " + name.toStdString() + " with the dialog open" )
            {
                Theme::apply( name );
                QCoreApplication::processEvents();
                const auto& theme = Theme::active();

                THEN( "the open dialog shows the Theme's colors" )
                {
                    REQUIRE( pluginCards( dialog ) == cards );
                    for ( auto* card : cards ) {
                        CHECK( drawnColor( card, QPoint( card->width() / 2, 4 ) )
                               == theme.color( ColorToken::Panel ) );
                    }
                    for ( auto* badge : badges ) {
                        const auto badgeState = badge->property( "statusBadge" ).toString();
                        INFO( badgeState.toStdString() );
                        CHECK( drawnColor( badge, QPoint( 3, badge->height() / 2 ) )
                               == theme.color( badgeToken( badgeState ) ) );
                        CHECK( badge->palette().color( QPalette::WindowText )
                               == theme.color( ColorToken::StatusText ) );
                    }

                    auto secondary = 0;
                    for ( const auto* label : dialog.findChildren<QLabel*>() ) {
                        if ( label->property( "textRole" ).toString() == "secondary"
                             && !label->property( "tone" ).isValid() ) {
                            ++secondary;
                            INFO( label->text().toStdString() );
                            CHECK( label->palette().color( QPalette::WindowText )
                                   == theme.color( ColorToken::SecondaryText ) );
                            CHECK( fontSize( label->font() ) < fontSize( dialog.font() ) );
                        }
                    }
                    // Version and author of every card, the license of the
                    // remote one and the status line.
                    CHECK( secondary >= 2 * 4 + 1 + 1 );

                    const auto refusals
                        = dialog.findChildren<QLabel*>( QStringLiteral( "installRefusalLabel" ) );
                    auto shownWarnings = 0;
                    for ( const auto* label : refusals ) {
                        if ( label->isVisibleTo( &dialog ) ) {
                            ++shownWarnings;
                            CHECK( label->palette().color( QPalette::WindowText )
                                   == theme.color( ColorToken::StatusWarning ) );
                            CHECK( fontSize( label->font() ) < fontSize( dialog.font() ) );
                        }
                    }
                    CHECK( shownWarnings == 1 );
                }
            }
        }

        Theme::apply( Theme::defaultTheme() );
    }
}

// The secondary text of a card is sized from the application font, and a
// card is as tall as its content, so a larger font cuts nothing off (#1006).
SCENARIO( "A Plugin Management card grows with a larger application font",
          "[plugindialog][plugins][theme]" )
{
    ApplicationFontRestorer restorer;
    PluginsOfEveryState state;

    // The size of the secondary text of the dialog's cards.
    const auto secondarySize = []( const PluginDialog& dialog ) {
        for ( const auto* label : dialog.findChildren<QLabel*>() ) {
            if ( label->property( "textRole" ).toString() == "secondary"
                 && !label->property( "tone" ).isValid() ) {
                return fontSize( label->font() );
            }
        }
        FAIL( "no secondary text" );
        return 0.0;
    };

    GIVEN( "the size of secondary text under the application font" )
    {
        Theme::apply( Theme::LightKey );
        double normalSize = 0;
        {
            PluginDialog dialog( state.plugins );
            dialog.showCatalog( PluginsOfEveryState::catalog() );
            showUntilExposed( dialog );
            normalSize = secondarySize( dialog );
        }

        WHEN( "the dialog opens under an application font half as large again" )
        {
            QApplication::setFont( scaledFont( restorer.font, 1.5 ) );
            Theme::apply( Theme::LightKey );
            PluginDialog dialog( state.plugins );
            dialog.showCatalog( PluginsOfEveryState::catalog() );
            dialog.resize( 750, 550 );
            showUntilExposed( dialog );
            QCoreApplication::processEvents();

            THEN( "the secondary text is larger, and still smaller than the dialog font" )
            {
                CHECK( secondarySize( dialog ) > normalSize );
                CHECK( secondarySize( dialog ) < fontSize( dialog.font() ) );
            }

            THEN( "every card is tall enough for all of its text" )
            {
                const auto cards = pluginCards( dialog );
                REQUIRE( cards.size() == 4 );
                for ( auto* card : cards ) {
                    for ( auto* label : card->findChildren<QLabel*>() ) {
                        if ( !label->isVisibleTo( card ) || label->text().isEmpty() ) {
                            continue;
                        }
                        INFO( label->text().toStdString() );
                        const auto needed = label->wordWrap()
                                                ? label->heightForWidth( label->width() )
                                                : label->sizeHint().height();
                        CHECK( label->height() >= needed );
                        CHECK( card->rect().contains( label->geometry() ) );
                    }
                }
            }
        }
    }
}

// A lone card does not stretch into the room the list has left: it is as
// tall as its content, with no empty lower half (#1006).
SCENARIO( "A lone Plugin Management card is as tall as its content",
          "[plugindialog][plugins][theme]" )
{
    ApplicationPlugins plugins;
    Theme::apply( Theme::LightKey );

    GIVEN( "a catalog of one plugin" )
    {
        PluginDialog dialog( plugins );
        dialog.showCatalog( QByteArrayLiteral( R"({
            "schema_version": 1,
            "plugins": [
                { "id": "io.test.remote", "name": "Remote", "version": "1.0.0",
                  "download_url": "https://files.test/remote.zip", "sha256": "",
                  "platforms": ["all"] }
            ]
        })" ) );
        dialog.resize( 750, 550 );
        showUntilExposed( dialog );
        QCoreApplication::processEvents();

        THEN( "its one card is as tall as its content needs at its width" )
        {
            const auto cards = pluginCards( dialog );
            REQUIRE( cards.size() == 1 );
            const auto* card = cards.front();
            // The card's wrapped labels make its height depend on its width.
            const auto needed = card->hasHeightForWidth() ? card->heightForWidth( card->width() )
                                                          : card->sizeHint().height();
            INFO( "height " << card->height() << ", needed " << needed );
            CHECK( std::abs( card->height() - needed ) <= 2 );
        }
    }

    Theme::apply( Theme::defaultTheme() );
}

// Light and Dark images of the dialog with a plugin of every state, for the
// pull request (#1006). Hidden; run it by its tag [plugin-dialog-screenshots]
// with LOGSQUIRL_SCREENSHOT_DIR set.
SCENARIO( "Plugin Management is rendered to screenshots",
          "[.screenshots][plugin-dialog-screenshots]" )
{
    const auto directory = qEnvironmentVariable( "LOGSQUIRL_SCREENSHOT_DIR" );
    if ( directory.isEmpty() ) {
        FAIL( "Set LOGSQUIRL_SCREENSHOT_DIR to the directory the images are written to" );
    }
    REQUIRE( QDir().mkpath( directory ) );

    PluginsOfEveryState state;
    for ( const auto& name : Theme::builtInThemes() ) {
        Theme::apply( name );
        PluginDialog dialog( state.plugins );
        dialog.showCatalog( PluginsOfEveryState::catalog() );
        showUntilExposed( dialog );
        QTest::qWait( 100 );
        const auto file = QDir( directory )
                              .filePath( QStringLiteral( "dialog-plugins-%1.png" )
                                             .arg( name.toLower().replace( ' ', '-' ) ) );
        CHECK( dialog.grab().save( file ) );
    }
    Theme::apply( Theme::defaultTheme() );
}
