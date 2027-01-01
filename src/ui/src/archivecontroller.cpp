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

#include "archivecontroller.h"

#include <utility>

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QProgressDialog>
#include <QTemporaryDir>
#include <QTemporaryFile>

#include "archiveextraction.h"
#include "atomicflag.h"
#include "backgroundprogress.h"
#include "decompressor.h"
#include "log.h"
#include "plaintext.h"

ArchiveController::ArchiveController( const QString& directory, QWidget* parent,
                                      OpenLogFile openLogFile )
    : QObject( parent )
    , directory_( directory )
    , dialogParent_( parent )
    , openLogFile_( std::move( openLogFile ) )
    , restores_( directory, this )
{
    connect( &restores_, &ArchiveMemberDecompression::decompressing, this,
             &ArchiveController::showRestoreProgress );
    connect( &restores_, &ArchiveMemberDecompression::idle, this,
             &ArchiveController::closeRestoreProgress );
}

void ArchiveController::setMemberChooser( MemberChooser chooser )
{
    memberChooser_ = std::move( chooser );
}

bool ArchiveController::open( const QString& fileName, const FileAccessPolicy& policy )
{
    if ( !policy.extractArchives ) {
        return false;
    }

    if ( !policy.extractArchivesAlways ) {
        const auto userChoice = QMessageBox::question( dialogParent_, tr( "logsquirl" ),
                                                       tr( "Extract archive to temp folder?" ) );
        if ( userChoice == QMessageBox::No ) {
            return false;
        }
    }

    const auto decompressAction = Decompressor::action( fileName );

    // The archive this is, or the member of one it was decompressed from: a
    // Log File decompressed from it is saved with that, one level down (#596).
    const auto source = memberOf( fileName );

    // The most the Log File, or the archive as a whole, is decompressed to;
    // the user is told the budget by the MB the Options dialog shows (#816).
    const auto budgetBytes = policy.decompressionBudgetBytes;
    Decompressor decompressor{ budgetBytes };
    AtomicFlag decompressInterrupt;
    auto started = false;

    // What the user is told when it fails: the budget is theirs to raise, so
    // that failure names it and where to change it.
    const auto failureMessage = [ & ]( const QString& otherwise ) {
        const auto name = QDir::toNativeSeparators( fileName );
        if ( started && decompressor.failure() == DecompressionFailure::BudgetExceeded ) {
            return tr( "%1 expands past the %2 MB LogSquirl decompresses at most, so it was not "
                       "opened. Raise the limit on the File page of the Preferences, under "
                       "Archives." )
                .arg( name )
                .arg( budgetBytes / ( 1024 * 1024 ) );
        }
        return otherwise.arg( name );
    };

    QProgressDialog progressDialog;
    progressDialog.setLabelText( tr( "Extracting %1" ).arg( fileName ) );
    progressDialog.setRange( 0, 0 );

    connect( &decompressor, &Decompressor::finished,
             [ &progressDialog ]( bool isOk ) { progressDialog.done( isOk ? 0 : 1 ); } );
    connect( &progressDialog, &QProgressDialog::canceled,
             [ &decompressInterrupt, &decompressor ]() {
                 decompressInterrupt.set();
                 decompressor.waitForResult();
             } );

    if ( decompressAction == DecompressAction::Decompress ) {
        auto* tempFile = new QTemporaryFile(
            QDir( directory_ ).filePath( QFileInfo( fileName ).fileName() ), dialogParent_ );

        started = tempFile->open()
                  && decompressor.decompress( fileName, tempFile, decompressInterrupt );
        if ( started && !progressDialog.exec() ) {
            if ( decompressInterrupt ) {
                delete tempFile;
                return false;
            }

            return openLogFile_( tempFile->fileName(),
                                 LogFileProvenance::fromArchive( source.inside( fileName, {} ) ) );
        }

        // The partial output goes with the failure (#816).
        delete tempFile;
        logsquirl::plaintext::warning( dialogParent_, tr( "logsquirl" ),
                                       failureMessage( tr( "Failed to decompress %1" ) ) );
    }
    else if ( decompressAction == DecompressAction::Extract ) {
        QTemporaryDir archiveDir{ QDir( directory_ ).filePath( QFileInfo( fileName ).fileName() ) };
        archiveDir.setAutoRemove( false );
        started = decompressor.extract( fileName, archiveDir.path(), decompressInterrupt );
        if ( started && !progressDialog.exec() ) {
            if ( decompressInterrupt ) {
                archiveDir.remove();
                return false;
            }

            openMembers( fileName, source, archiveDir.path(), chooseMembers( archiveDir.path() ) );
            return true;
        }

        // The partial extraction goes with the failure (#816).
        archiveDir.remove();
        logsquirl::plaintext::warning( dialogParent_, tr( "logsquirl" ),
                                       failureMessage( tr( "Failed to extract %1" ) ) );
    }

    return false;
}

QStringList ArchiveController::chooseMembers( const QString& directory )
{
    if ( memberChooser_ ) {
        return memberChooser_( dialogParent_, directory );
    }
    return QFileDialog::getOpenFileNames( dialogParent_, tr( "Open file from archive" ), directory,
                                          tr( "All files (*)" ) );
}

void ArchiveController::openMembers( const QString& fileName, const ArchiveMember& source,
                                     const QString& directory, const QStringList& chosen )
{
    const QDir extracted{ directory };
    for ( const auto& extractedFile : chosen ) {
        // A file picked beside the archive's is a Log File of its own.
        const auto member = extracted.relativeFilePath( extractedFile );
        if ( member.startsWith( "../" ) || QDir::isAbsolutePath( member ) ) {
            openLogFile_( extractedFile, LogFileProvenance::ordinary() );
            continue;
        }
        // Checked as a member chosen by name is (#815): a regular file
        // inside the folder, not a link planted there, whose target
        // would open otherwise (#847).
        const auto memberPath = extractedMemberPath( directory, member );
        if ( memberPath.isEmpty() ) {
            LOG_WARNING << "No member " << member << " in " << fileName;
            continue;
        }
        openLogFile_( memberPath,
                      LogFileProvenance::fromArchive( source.inside( fileName, member ) ) );
    }
}

void ArchiveController::restore( const ArchiveMember& member, qint64 budgetBytes,
                                 Restored restored )
{
    restores_.decompress(
        member, budgetBytes,
        [ this, member, restored = std::move( restored ) ]( const QString& fileName ) {
            // Gone, broken or cancelled: left out as quietly
            // as a gone Log File (#596).
            if ( fileName.isEmpty() ) {
                LOG_INFO << "Not restoring " << member.archive
                         << ": it cannot be decompressed again";
            }
            else {
                remember( fileName, member );
            }
            restored( fileName );
        } );
}

void ArchiveController::cancelRestores()
{
    restores_.cancelAll();
}

ArchiveMember ArchiveController::memberOf( const QString& fileName ) const
{
    return members_.value( fileName );
}

void ArchiveController::remember( const QString& fileName, const ArchiveMember& member )
{
    members_.insert( fileName, member );
}

void ArchiveController::forget( const QString& fileName )
{
    members_.remove( fileName );
}

void ArchiveController::showRestoreProgress( const QString& archive )
{
    // The progress opening an archive by hand shows, but beside the window,
    // which stays in use; only an archive that takes a while shows it.
    if ( !restoreProgress_ ) {
        restoreProgress_ = newBackgroundProgressDialog( dialogParent_ );
        // Cancelling it leaves out the tab of the archive it shows.
        connect( restoreProgress_, &QProgressDialog::canceled, this, [ this ] {
            restores_.cancelCurrent();
            closeRestoreProgress();
        } );
    }
    restoreProgress_->setLabelText(
        tr( "Extracting %1" ).arg( QDir::toNativeSeparators( archive ) ) );
}

void ArchiveController::closeRestoreProgress()
{
    if ( restoreProgress_ ) {
        restoreProgress_->deleteLater();
        restoreProgress_ = nullptr;
    }
}
