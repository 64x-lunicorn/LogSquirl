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

#include "pluginrepository.h"

#include "log.h"
#include "pluginmetadata.h"

#include <algorithm>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>

#include <kzip.h>

#include "archiveextraction.h"
#include "atomicflag.h"

namespace logsquirl::plugins {

namespace {

constexpr auto DefaultIndexUrl
    = "https://raw.githubusercontent.com/64x-lunicorn/LogSquirl-Plugins/main/plugins.json";

// Empty vector returned when no releases exist for a plugin ID
const std::vector<ReleaseEntry> EmptyReleases;

// The only scheme a catalog or a release feed may hand out: a plain http
// URL would let anyone on the path swap the archive or the feed (#818).
bool isHttps( const QUrl& url )
{
    return url.isValid() && !url.isEmpty() && url.scheme() == QLatin1String( "https" );
}

// An optional URL: left out, or https.
bool isAbsentOrHttps( const QUrl& url )
{
    return url.isEmpty() || isHttps( url );
}

// A SHA-256 as the catalog spells it: 64 hex digits, either case.
bool isSha256Hex( const QString& hash )
{
    return hash.size() == 64 && std::all_of( hash.cbegin(), hash.cend(), []( QChar c ) {
               return ( c >= u'0' && c <= u'9' ) || ( c >= u'a' && c <= u'f' )
                      || ( c >= u'A' && c <= u'F' );
           } );
}

} // namespace

PluginRepository::PluginRepository( QObject* parent )
    : QObject( parent )
    , network_( new QNetworkAccessManager( this ) )
    , indexUrl_( DefaultIndexUrl )
{
}

PluginRepository::PluginRepository( QNetworkAccessManager& network, QObject* parent )
    : QObject( parent )
    , network_( &network )
    , indexUrl_( DefaultIndexUrl )
{
}

PluginRepository::~PluginRepository()
{
    for ( const auto& reply : openReplies_ ) {
        if ( !reply || reply->isFinished() ) {
            continue;
        }
        // Nothing is reported for a request the repository gave up on.
        reply->disconnect( this );
        reply->abort();
        // Deleting the reply hands its teardown to Qt's HTTP thread, which
        // destroys its side at the same time: ThreadSanitizer reports that
        // race on the vptr (#1067). Taken from its network, the reply is not
        // deleted with it: a network that goes with its owner, as ours and
        // the Plugin dialog's do, stops that thread first. A caller's network
        // that lives on leaves the reply to a later turn of the event loop.
        reply->setParent( nullptr );
        reply->deleteLater();
    }
}

QNetworkReply* PluginRepository::sendGet( const QUrl& url )
{
    QNetworkRequest request( url );
    request.setHeader( QNetworkRequest::UserAgentHeader, "LogSquirl-PluginRepo/2.0" );

    std::erase_if( openReplies_, []( const auto& reply ) { return reply.isNull(); } );
    auto* reply = network_->get( request );
    openReplies_.emplace_back( reply );
    return reply;
}

void PluginRepository::setIndexUrl( const QUrl& url )
{
    indexUrl_ = url;
}

// ── Catalog fetch (top-level) ─────────────────────────────────────────

void PluginRepository::fetchCatalog()
{
    auto* reply = sendGet( indexUrl_ );
    connect( reply, &QNetworkReply::finished, this, [ this, reply ]() {
        reply->deleteLater();

        // Aborted by whoever gave up on it: not an error to show (#1067).
        if ( reply->error() == QNetworkReply::OperationCanceledError ) {
            return;
        }
        if ( reply->error() != QNetworkReply::NoError ) {
            const auto msg = tr( "Failed to fetch plugin catalog: %1" ).arg( reply->errorString() );
            LOG_ERROR << msg;
            Q_EMIT fetchError( msg );
            return;
        }

        parseCatalog( reply->readAll() );
    } );
}

void PluginRepository::parseCatalog( const QByteArray& data )
{
    QJsonParseError parseError;
    const auto doc = QJsonDocument::fromJson( data, &parseError );

    if ( parseError.error != QJsonParseError::NoError ) {
        Q_EMIT fetchError(
            tr( "Failed to parse plugin catalog: %1" ).arg( parseError.errorString() ) );
        return;
    }

    if ( !doc.isObject() ) {
        Q_EMIT fetchError( tr( "Plugin catalog is not a JSON object" ) );
        return;
    }

    const auto root = doc.object();
    schemaVersion_ = root.value( "schema_version" ).toInt( 1 );
    const auto pluginsArray = root.value( "plugins" ).toArray();

    catalog_.clear();
    releases_.clear();
    iconCache_.clear();
    legacyEntries_.clear();
    pendingFetches_ = 0;

    if ( schemaVersion_ >= 2 ) {
        parseCatalogV2( pluginsArray );
    }
    else {
        parseCatalogV1( pluginsArray );
    }
}

// ── Schema v1 (legacy): all data inline ───────────────────────────────

void PluginRepository::parseCatalogV1( const QJsonArray& plugins )
{
    const auto platform = currentPlatform();

    legacyEntries_.reserve( static_cast<size_t>( plugins.size() ) );

    for ( const auto& val : plugins ) {
        const auto obj = val.toObject();

        RepositoryEntry entry;
        entry.id = obj.value( "id" ).toString();
        // The id names the install folder: anything but a plain name could
        // point it anywhere (#819).
        if ( !PluginMetadata::isValidId( entry.id ) ) {
            LOG_WARNING << "Skipping catalog entry whose id is not a plain plugin name: '"
                        << entry.id << "'";
            continue;
        }
        entry.name = obj.value( "name" ).toString();
        entry.version = obj.value( "version" ).toString();
        entry.description = obj.value( "description" ).toString();
        entry.author = obj.value( "author" ).toString();
        entry.license = obj.value( "license" ).toString();
        entry.downloadUrl = QUrl( obj.value( "download_url" ).toString() );
        if ( !isHttps( entry.downloadUrl ) ) {
            LOG_WARNING << "Skipping catalog entry '" << entry.id
                        << "': its download URL is not https: '" << entry.downloadUrl.toString()
                        << "'";
            continue;
        }
        entry.sha256 = obj.value( "sha256" ).toString();
        entry.apiVersion = obj.value( "api_version" ).toInt( 1 );

        for ( const auto& p : obj.value( "platforms" ).toArray() ) {
            entry.platforms << p.toString();
        }

        if ( entry.platforms.isEmpty() || entry.platforms.contains( platform )
             || entry.platforms.contains( "all" ) ) {
            legacyEntries_.push_back( std::move( entry ) );
        }
    }

    // Build catalog entries from legacy data for the unified dialog
    std::map<QString, CatalogEntry> seen;
    for ( const auto& le : legacyEntries_ ) {
        if ( seen.find( le.id ) == seen.end() ) {
            CatalogEntry ce;
            ce.id = le.id;
            ce.name = le.name;
            ce.author = le.author;
            ce.description = le.description;
            ce.license = le.license;
            seen[ le.id ] = ce;
        }

        // Build a ReleaseEntry from the legacy data
        ReleaseAsset asset;
        asset.platform = platform;
        asset.downloadUrl = le.downloadUrl;
        asset.sha256 = le.sha256;

        auto& rels = releases_[ le.id ];
        const auto existing = std::find_if( rels.begin(), rels.end(), [ &le ]( const auto& rel ) {
            return rel.version == le.version;
        } );
        if ( existing != rels.end() ) {
            existing->assets.push_back( std::move( asset ) );
        }
        else {
            ReleaseEntry rel;
            rel.version = le.version;
            rel.apiVersion = le.apiVersion;
            rel.assets.push_back( std::move( asset ) );
            rels.push_back( std::move( rel ) );
        }
    }

    for ( auto& [ id, ce ] : seen ) {
        catalog_.push_back( std::move( ce ) );
    }

    LOG_INFO << "Plugin catalog (v1): " << catalog_.size() << " plugins, " << legacyEntries_.size()
             << " entries for " << platform;

    Q_EMIT catalogReady();
    Q_EMIT indexReady();
}

// ── Schema v2: lightweight catalog + per-plugin releases.json ─────────

void PluginRepository::parseCatalogV2( const QJsonArray& plugins )
{
    catalog_.reserve( static_cast<size_t>( plugins.size() ) );

    for ( const auto& val : plugins ) {
        const auto obj = val.toObject();

        CatalogEntry entry;
        entry.id = obj.value( "id" ).toString();
        // The id names the install folder: anything but a plain name could
        // point it anywhere (#819).
        if ( !PluginMetadata::isValidId( entry.id ) ) {
            LOG_WARNING << "Skipping catalog entry whose id is not a plain plugin name: '"
                        << entry.id << "'";
            continue;
        }
        entry.name = obj.value( "name" ).toString();
        entry.author = obj.value( "author" ).toString();
        entry.description = obj.value( "description" ).toString();
        entry.repoUrl = QUrl( obj.value( "repo_url" ).toString() );
        entry.releasesUrl = QUrl( obj.value( "releases_url" ).toString() );
        entry.iconUrl = QUrl( obj.value( "icon_url" ).toString() );
        if ( !isAbsentOrHttps( entry.releasesUrl ) || !isAbsentOrHttps( entry.iconUrl )
             || !isAbsentOrHttps( entry.repoUrl ) ) {
            LOG_WARNING << "Skipping catalog entry '" << entry.id
                        << "': its releases, icon or repository URL is not https";
            continue;
        }
        entry.license = obj.value( "license" ).toString();

        catalog_.push_back( std::move( entry ) );
    }

    LOG_INFO << "Plugin catalog (v2): " << catalog_.size() << " plugins";

    // Fetch releases.json and icons for each plugin
    fetchReleasesForAll();
}

void PluginRepository::fetchReleasesForAll()
{
    pendingFetches_ = 0;

    // Parsing skipped every entry with another scheme; checked again here so
    // that nothing but https is ever requested (#818).
    for ( const auto& entry : catalog_ ) {
        if ( isHttps( entry.releasesUrl ) ) {
            ++pendingFetches_;
            fetchReleases( entry );
        }
        if ( isHttps( entry.iconUrl ) ) {
            ++pendingFetches_;
            fetchIcon( entry );
        }
    }

    // If no fetches needed, signal immediately
    if ( pendingFetches_ == 0 ) {
        Q_EMIT catalogReady();
        Q_EMIT indexReady();
    }
}

void PluginRepository::fetchReleases( const CatalogEntry& entry )
{
    const auto pluginId = entry.id;
    auto* reply = sendGet( entry.releasesUrl );
    connect( reply, &QNetworkReply::finished, this, [ this, reply, pluginId ]() {
        reply->deleteLater();

        if ( reply->error() == QNetworkReply::NoError ) {
            parseReleases( pluginId, reply->readAll() );
        }
        else {
            LOG_WARNING << "Failed to fetch releases for " << pluginId << ": "
                        << reply->errorString();
        }

        checkAllFetched();
    } );
}

void PluginRepository::parseReleases( const QString& pluginId, const QByteArray& data )
{
    QJsonParseError parseError;
    const auto doc = QJsonDocument::fromJson( data, &parseError );
    if ( !doc.isObject() ) {
        LOG_WARNING << "Invalid releases.json for " << pluginId;
        return;
    }

    const auto root = doc.object();
    const auto releasesArray = root.value( "releases" ).toArray();
    const auto platform = currentPlatform();

    auto& rels = releases_[ pluginId ];
    rels.reserve( static_cast<size_t>( releasesArray.size() ) );

    for ( const auto& val : releasesArray ) {
        const auto obj = val.toObject();

        ReleaseEntry release;
        release.version = obj.value( "version" ).toString();
        release.apiVersion = obj.value( "api_version" ).toInt( 1 );
        release.releaseNotes = obj.value( "release_notes" ).toString();

        for ( const auto& a : obj.value( "assets" ).toArray() ) {
            const auto aObj = a.toObject();
            const auto assetPlatform = aObj.value( "platform" ).toString();

            if ( assetPlatform == platform || assetPlatform == "all" ) {
                ReleaseAsset asset;
                asset.platform = assetPlatform;
                asset.downloadUrl = QUrl( aObj.value( "download_url" ).toString() );
                asset.sha256 = aObj.value( "sha256" ).toString();
                // An asset without a checksum stays, shown as not installable;
                // one with another scheme is never offered (#818).
                if ( !isHttps( asset.downloadUrl ) ) {
                    LOG_WARNING << "Skipping release " << release.version << " asset of "
                                << pluginId << ": its download URL is not https: '"
                                << asset.downloadUrl.toString() << "'";
                    continue;
                }
                release.assets.push_back( std::move( asset ) );
            }
        }

        // Only include releases that have assets for the current platform
        if ( !release.assets.empty() ) {
            rels.push_back( std::move( release ) );
        }
    }

    LOG_INFO << "Fetched " << rels.size() << " releases for " << pluginId;
}

void PluginRepository::fetchIcon( const CatalogEntry& entry )
{
    const auto pluginId = entry.id;
    auto* reply = sendGet( entry.iconUrl );
    connect( reply, &QNetworkReply::finished, this, [ this, reply, pluginId ]() {
        reply->deleteLater();

        if ( reply->error() == QNetworkReply::NoError ) {
            QPixmap pixmap;
            if ( pixmap.loadFromData( reply->readAll() ) ) {
                iconCache_[ pluginId ]
                    = pixmap.scaled( 48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation );
                Q_EMIT iconReady( pluginId, iconCache_[ pluginId ] );
            }
        }
        else {
            LOG_WARNING << "Failed to fetch icon for " << pluginId;
        }

        checkAllFetched();
    } );
}

void PluginRepository::checkAllFetched()
{
    --pendingFetches_;
    if ( pendingFetches_ <= 0 ) {
        pendingFetches_ = 0;
        Q_EMIT catalogReady();
        Q_EMIT indexReady();
    }
}

// ── Accessors ─────────────────────────────────────────────────────────

const std::vector<ReleaseEntry>& PluginRepository::releases( const QString& pluginId ) const
{
    auto it = releases_.find( pluginId );
    if ( it != releases_.end() ) {
        return it->second;
    }
    return EmptyReleases;
}

const ReleaseEntry* PluginRepository::latestRelease( const QString& pluginId ) const
{
    const auto& rels = releases( pluginId );
    if ( rels.empty() ) {
        return nullptr;
    }
    // Releases are expected in newest-first order from releases.json
    return &rels.front();
}

QPixmap PluginRepository::pluginIcon( const QString& pluginId ) const
{
    auto it = iconCache_.find( pluginId );
    if ( it != iconCache_.end() ) {
        return it->second;
    }
    return {};
}

// ── Download ──────────────────────────────────────────────────────────

QString PluginRepository::downloadRefusal( const ReleaseAsset& asset )
{
    if ( asset.downloadUrl.isEmpty() ) {
        return tr( "The catalog entry carries no download URL." );
    }
    if ( !isHttps( asset.downloadUrl ) ) {
        return tr( "The catalog entry's download URL is not https: %1" )
            .arg( asset.downloadUrl.toString() );
    }
    if ( asset.sha256.isEmpty() ) {
        return tr( "The catalog entry carries no SHA-256 checksum, so a download could not be "
                   "verified." );
    }
    if ( !isSha256Hex( asset.sha256 ) ) {
        return tr( "The catalog entry carries a malformed SHA-256 checksum (not 64 hex digits), "
                   "so a download could not be verified." );
    }
    return {};
}

void PluginRepository::downloadPlugin( const ReleaseAsset& asset, const QString& pluginId,
                                       const QString& destDir )
{
    // Refused before any request: what cannot be verified is not fetched (#818).
    const auto refusal = downloadRefusal( asset );
    if ( !refusal.isEmpty() ) {
        LOG_WARNING << "Refusing to download plugin " << pluginId << ": " << refusal;
        Q_EMIT downloadError( tr( "Download refused for %1: %2" ).arg( pluginId, refusal ) );
        return;
    }

    auto* reply = sendGet( asset.downloadUrl );
    connect( reply, &QNetworkReply::downloadProgress, this, &PluginRepository::downloadProgress );

    const auto expectedSha256 = asset.sha256.toLower();
    const auto fileName = QFileInfo( asset.downloadUrl.path() ).fileName();

    connect(
        reply, &QNetworkReply::finished, this,
        [ this, reply, destDir, expectedSha256, pluginId, fileName ]() {
            reply->deleteLater();

            if ( reply->error() != QNetworkReply::NoError ) {
                Q_EMIT downloadError(
                    tr( "Download failed for %1: %2" ).arg( pluginId, reply->errorString() ) );
                return;
            }

            const auto data = reply->readAll();

            const auto actualHash
                = QCryptographicHash::hash( data, QCryptographicHash::Sha256 ).toHex().toLower();
            if ( actualHash != expectedSha256 ) {
                LOG_WARNING << "Discarding download of plugin " << pluginId << ": SHA-256 "
                            << actualHash << " is not the catalog's " << expectedSha256;
                Q_EMIT downloadError(
                    tr( "Checksum mismatch for %1: expected %2, got %3" )
                        .arg( pluginId, expectedSha256, QString::fromLatin1( actualHash ) ) );
                return;
            }

            QDir().mkpath( destDir );
            const auto archivePath = QDir( destDir ).filePath( fileName );
            QFile outFile( archivePath );
            if ( !outFile.open( QIODevice::WriteOnly ) ) {
                Q_EMIT downloadError( tr( "Cannot write to %1" ).arg( archivePath ) );
                return;
            }
            outFile.write( data );
            outFile.close();

            LOG_INFO << "Downloaded plugin " << pluginId << " to " << archivePath;
            Q_EMIT downloadFinished( archivePath );
        } );
}

void PluginRepository::downloadPlugin( const RepositoryEntry& entry, const QString& destDir )
{
    ReleaseAsset asset;
    asset.downloadUrl = entry.downloadUrl;
    asset.sha256 = entry.sha256;
    asset.platform = currentPlatform();
    downloadPlugin( asset, entry.id, destDir );
}

// ── Platform detection ────────────────────────────────────────────────

QString PluginRepository::currentPlatform()
{
#if defined( Q_OS_WIN )
    return QStringLiteral( "windows" );
#elif defined( Q_OS_MACOS )
    return QStringLiteral( "macos" );
#else
    return QStringLiteral( "linux" );
#endif
}

// ── Archive extraction ────────────────────────────────────────────────

bool PluginRepository::extractPluginArchive( const QString& archivePath, const QString& destDir,
                                             QString* errorMessage )
{
    KZip zip( archivePath );
    if ( !zip.open( QIODevice::ReadOnly ) ) {
        const auto msg = QString( "Cannot open archive: %1" ).arg( archivePath );
        LOG_ERROR << msg;
        if ( errorMessage ) {
            *errorMessage = msg;
        }
        return false;
    }

    const auto* root = zip.directory();
    if ( !root ) {
        zip.close();
        const auto msg = QString( "Cannot read archive directory: %1" ).arg( archivePath );
        LOG_ERROR << msg;
        if ( errorMessage ) {
            *errorMessage = msg;
        }
        return false;
    }

    // The rules a Log File archive is extracted by: nothing lands outside
    // destDir, no link is created (#815), and a zip that expands past what
    // any plugin is -- a few MB -- stops at 1 GiB (#816).
    constexpr qint64 PluginArchiveBudgetBytes = qint64{ 1 } << 30;
    AtomicFlag never;
    const auto ok = extractArchiveDirectory( *root, destDir, PluginArchiveBudgetBytes, never )
                    == DecompressionFailure::None;
    zip.close();

    if ( !ok ) {
        const auto msg
            = QString( "Failed to extract archive %1 to %2" ).arg( archivePath, destDir );
        LOG_ERROR << msg;
        if ( errorMessage ) {
            *errorMessage = msg;
        }
        return false;
    }

    LOG_INFO << "Extracted plugin archive " << archivePath << " to " << destDir;
    return true;
}

} // namespace logsquirl::plugins
