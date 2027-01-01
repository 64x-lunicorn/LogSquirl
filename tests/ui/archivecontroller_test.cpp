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

// The Log Files a window opens from archives without the window (#1088): the
// controller hands what it decompressed to a call of the test's own.

#include <catch2/catch_test_macros.hpp>

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QSemaphore>
#include <QStringList>
#include <QTemporaryDir>
#include <QThreadPool>
#include <QWidget>

#include <vector>

#include <kcompressiondevice.h>
#include <kzip.h>

#include "archivecontroller.h"
#include "modal_answers.h"
#include "test_policies.h"
#include "test_utils.h"

namespace {

const QByteArray LogLines = "first Log Line\nsecond Log Line\n";
const QByteArray OtherLogLines = "another Log File\n";

void writeFile( const QString& path, const QByteArray& data )
{
    QFile file( path );
    REQUIRE( file.open( QIODevice::WriteOnly ) );
    REQUIRE( file.write( data ) == data.size() );
}

QByteArray readFile( const QString& path )
{
    QFile file( path );
    return file.open( QIODevice::ReadOnly ) ? file.readAll() : QByteArray{};
}

void writeGzip( const QString& path, const QByteArray& data )
{
    KCompressionDevice device( path, KCompressionDevice::GZip );
    REQUIRE( device.open( QIODevice::WriteOnly ) );
    REQUIRE( device.write( data ) == data.size() );
}

/// Keeps every decompression that was asked for from starting until it is
/// released, so that it is not done before it is cancelled, however fast the
/// machine is.
class HeldDecompressions {
public:
    HeldDecompressions()
        : pool_( *QThreadPool::globalInstance() )
        , threads_( pool_.maxThreadCount() )
    {
        pool_.waitForDone();
        pool_.setMaxThreadCount( 1 );
        pool_.start( [ this ] { released_.acquire(); } );
    }
    ~HeldDecompressions()
    {
        release();
        pool_.waitForDone();
        pool_.setMaxThreadCount( threads_ );
    }
    HeldDecompressions( const HeldDecompressions& ) = delete;
    HeldDecompressions& operator=( const HeldDecompressions& ) = delete;

    void release()
    {
        released_.release();
    }

private:
    QThreadPool& pool_;
    int threads_;
    QSemaphore released_;
};

/// What the controller asked to be opened.
struct Opened {
    QString path;
    ArchiveMember member;
    QByteArray content;
};

/// The controller with a folder to decompress into, and archives to open.
struct Fixture {
    Fixture()
    {
        REQUIRE( archives.isValid() );
        REQUIRE( decompressed.isValid() );
        writeGzip( gzPath, LogLines );
        {
            KZip zip( zipPath );
            REQUIRE( zip.open( QIODevice::WriteOnly ) );
            REQUIRE( zip.writeFile( "a/app.log", LogLines ) );
            REQUIRE( zip.writeFile( "other.log", OtherLogLines ) );
            REQUIRE( zip.close() );
        }
        policy.extractArchivesAlways = true;
    }

    /// Has the user choose these, by their paths inside the archive.
    void choose( const QStringList& members )
    {
        controller.setMemberChooser( [ this, members ]( QWidget* over, const QString& directory ) {
            CHECK( over == &parent );
            QStringList paths;
            for ( const auto& member : members ) {
                paths.append( QDir( directory ).filePath( member ) );
            }
            return paths;
        } );
    }

    /// Whether nothing decompressed is left.
    bool nothingIsLeft() const
    {
        return QDir( decompressed.path() )
            .isEmpty( QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot );
    }

    QProgressDialog* restoreProgress() const
    {
        return parent.findChild<QProgressDialog*>();
    }

    QTemporaryDir archives;
    QTemporaryDir decompressed;
    QString gzPath = archives.filePath( "app.log.gz" );
    QString zipPath = archives.filePath( "logs.zip" );
    FileAccessPolicy policy = testSettingsPolicies().fileAccess;

    std::vector<Opened> opened;
    /// What opening a Log File returns.
    bool opens = true;

    QWidget parent;
    ArchiveController controller{ decompressed.path(), &parent,
                                  [ this ]( const QString& path, LogFileProvenance provenance ) {
                                      opened.push_back( { path, provenance.origin.archiveMember,
                                                          readFile( path ) } );
                                      return opens;
                                  } };
};

/// Lets the progress run until the decompression is done. It may be gone
/// before it is seen: a message box that opens instead is dismissed.
void letProgressFinish( ModalAnswers& modals )
{
    modals.answerWith( [ &modals ]( QDialog& modal ) {
        if ( auto* box = qobject_cast<QMessageBox*>( &modal ) ) {
            box->done( QMessageBox::Ok );
            return;
        }
        waitUiState( [ &modal ] { return !modal.isVisible(); }, 30'000 );
        modals.click( QMessageBox::Ok );
    } );
}

/// Presses Cancel of a progress dialog.
void pressCancel( QDialog& progress )
{
    REQUIRE( qobject_cast<QProgressDialog*>( &progress ) != nullptr );
    auto* cancel = progress.findChild<QPushButton*>();
    REQUIRE( cancel != nullptr );
    cancel->click();
}

} // namespace

SCENARIO( "A compressed Log File is opened decompressed", "[ui][archive][archivecontroller]" )
{
    GIVEN( "a compressed Log File, and the user asked before each" )
    {
        Fixture fixture;
        fixture.policy.extractArchivesAlways = false;
        ModalAnswers modals;

        WHEN( "the user says Yes" )
        {
            modals.click( QMessageBox::Yes );
            letProgressFinish( modals );
            const auto isOpen = fixture.controller.open( fixture.gzPath, fixture.policy );

            THEN( "its Log Lines are opened, known by the archive" )
            {
                CHECK( isOpen );
                REQUIRE( fixture.opened.size() == 1 );
                const auto& opened = fixture.opened.front();
                CHECK( opened.path.startsWith( fixture.decompressed.path() ) );
                CHECK( opened.content == LogLines );
                CHECK( opened.member == ArchiveMember{ fixture.gzPath, { QString{} } } );
                CHECK( modals.messages() == QStringList{ "Extract archive to temp folder?" } );
            }
        }

        WHEN( "the user says No" )
        {
            modals.click( QMessageBox::No );
            const auto isOpen = fixture.controller.open( fixture.gzPath, fixture.policy );

            THEN( "nothing is decompressed" )
            {
                CHECK_FALSE( isOpen );
                CHECK( fixture.opened.empty() );
                CHECK( fixture.nothingIsLeft() );
            }
        }

        WHEN( "archives are not extracted at all" )
        {
            fixture.policy.extractArchives = false;
            const auto isOpen = fixture.controller.open( fixture.gzPath, fixture.policy );

            THEN( "the user is not even asked" )
            {
                CHECK_FALSE( isOpen );
                CHECK( fixture.opened.empty() );
                CHECK_FALSE( modals.seen() );
            }
        }
    }

    GIVEN( "archives always extracted" )
    {
        Fixture fixture;
        ModalAnswers modals;
        letProgressFinish( modals );

        WHEN( "the decompressed Log File does not open" )
        {
            fixture.opens = false;
            const auto isOpen = fixture.controller.open( fixture.gzPath, fixture.policy );

            THEN( "the archive did not either, and no question was asked" )
            {
                CHECK_FALSE( isOpen );
                CHECK( fixture.opened.size() == 1 );
                CHECK( modals.messages().isEmpty() );
            }
        }

        WHEN( "it was itself taken from an archive" )
        {
            fixture.controller.remember( fixture.gzPath,
                                         ArchiveMember{ "/logs/outer.zip", { "app.log.gz" } } );
            fixture.controller.open( fixture.gzPath, fixture.policy );

            THEN( "the Log File is known one level down in that archive" )
            {
                REQUIRE( fixture.opened.size() == 1 );
                CHECK( fixture.opened.front().member
                       == ArchiveMember{ "/logs/outer.zip", { "app.log.gz", QString{} } } );
            }
        }
    }
}

SCENARIO( "The members chosen of an archive are opened", "[ui][archive][archivecontroller]" )
{
    GIVEN( "an archive of two Log Files" )
    {
        Fixture fixture;
        ModalAnswers modals;
        letProgressFinish( modals );

        WHEN( "the user chooses both" )
        {
            fixture.choose( { "other.log", "a/app.log" } );
            const auto isOpen = fixture.controller.open( fixture.zipPath, fixture.policy );

            THEN( "each is opened, known by its path in the archive" )
            {
                CHECK( isOpen );
                REQUIRE( fixture.opened.size() == 2 );
                CHECK( fixture.opened[ 0 ].content == OtherLogLines );
                CHECK( fixture.opened[ 0 ].member
                       == ArchiveMember{ fixture.zipPath, { "other.log" } } );
                CHECK( fixture.opened[ 1 ].content == LogLines );
                CHECK( fixture.opened[ 1 ].member
                       == ArchiveMember{ fixture.zipPath, { "a/app.log" } } );
            }
        }

        WHEN( "the user chooses none" )
        {
            fixture.choose( {} );
            const auto isOpen = fixture.controller.open( fixture.zipPath, fixture.policy );

            THEN( "the archive was dealt with, and nothing is opened" )
            {
                CHECK( isOpen );
                CHECK( fixture.opened.empty() );
                CHECK( modals.messages().isEmpty() );
            }
        }

        WHEN( "the user chooses a file beside the archive's, and one that is not there" )
        {
            const auto beside = fixture.archives.filePath( "beside.log" );
            writeFile( beside, OtherLogLines );
            fixture.controller.setMemberChooser( [ & ]( QWidget*, const QString& directory ) {
                return QStringList{ beside, QDir( directory ).filePath( "gone.log" ) };
            } );
            fixture.controller.open( fixture.zipPath, fixture.policy );

            THEN( "the one beside is opened as a Log File of its own, the other is not" )
            {
                REQUIRE( fixture.opened.size() == 1 );
                CHECK( fixture.opened.front().path == beside );
                CHECK( fixture.opened.front().member.isEmpty() );
            }
        }
    }
}

SCENARIO( "A damaged archive is reported and leaves nothing behind",
          "[ui][archive][archivecontroller]" )
{
    Fixture fixture;
    ModalAnswers modals;
    letProgressFinish( modals );

    const auto isRefused = [ & ]( const QString& path, const QString& message ) {
        const auto isOpen = fixture.controller.open( path, fixture.policy );

        CHECK_FALSE( isOpen );
        CHECK( fixture.opened.empty() );
        CHECK( fixture.nothingIsLeft() );
        CHECK( modals.messages()
               == QStringList{ message.arg( QDir::toNativeSeparators( path ) ) } );
    };

    GIVEN( "a compressed Log File cut off in the middle" )
    {
        // Random enough not to be compressed into a few bytes.
        QByteArray lines;
        for ( int line = 0; line < 20'000; ++line ) {
            lines += "Log Line " + QByteArray::number( line * 7919 ) + '\n';
        }
        const auto path = fixture.archives.filePath( "damaged.log.gz" );
        writeGzip( path, lines );
        const auto whole = readFile( path );
        writeFile( path, whole.first( whole.size() / 2 ) );

        THEN( "the user is told it cannot be decompressed" )
        {
            isRefused( path, "Failed to decompress %1" );
        }
    }

    GIVEN( "an archive that is none" )
    {
        const auto path = fixture.archives.filePath( "damaged.zip" );
        writeFile( path, "not an archive at all\n" );
        fixture.choose( { "app.log" } );

        THEN( "the user is told it cannot be extracted" )
        {
            isRefused( path, "Failed to extract %1" );
        }
    }

    GIVEN( "a compressed Log File that expands past the budget" )
    {
        const auto path = fixture.archives.filePath( "huge.log.gz" );
        writeGzip( path, QByteArray( 4 * 1024 * 1024, 'x' ) );
        fixture.policy.decompressionBudgetBytes = 2 * 1024 * 1024;

        THEN( "the user is told the budget and where to raise it" )
        {
            isRefused( path, "%1 expands past the 2 MB LogSquirl decompresses at most, so it was "
                             "not opened. Raise the limit on the File page of the Preferences, "
                             "under Archives." );
        }
    }
}

SCENARIO( "Cancelling an extraction opens nothing and leaves nothing behind",
          "[ui][archive][archivecontroller]" )
{
    Fixture fixture;
    ModalAnswers modals;
    modals.answerWith( pressCancel );
    const HeldDecompressions held;

    const auto isCancelled = [ & ]( const QString& path ) {
        const auto isOpen = fixture.controller.open( path, fixture.policy );

        CHECK( modals.unanswered() == 0 );
        CHECK_FALSE( isOpen );
        CHECK( fixture.opened.empty() );
        CHECK( fixture.nothingIsLeft() );
        // The user cancelled it: nothing failed.
        CHECK( modals.messages().isEmpty() );
    };

    GIVEN( "a compressed Log File" )
    {
        THEN( "it is not opened" )
        {
            isCancelled( fixture.gzPath );
        }
    }

    GIVEN( "an archive of several" )
    {
        bool asked = false;
        fixture.controller.setMemberChooser( [ &asked ]( QWidget*, const QString& ) {
            asked = true;
            return QStringList{};
        } );

        THEN( "the user is not asked for its members" )
        {
            isCancelled( fixture.zipPath );
            CHECK_FALSE( asked );
        }
    }
}

SCENARIO( "The archives of a restored Session are decompressed again",
          "[ui][session][archive][archivecontroller]" )
{
    Fixture fixture;
    ModalAnswers modals;
    const ArchiveMember single{ fixture.gzPath, { QString{} } };
    const ArchiveMember picked{ fixture.zipPath, { "a/app.log" } };

    // The path each member is restored to, in the order they are answered.
    QStringList answers;
    const auto restore = [ & ]( const ArchiveMember& member ) {
        fixture.controller.restore(
            member, fixture.policy.decompressionBudgetBytes,
            [ &answers ]( const QString& path ) { answers.append( path ); } );
    };
    const auto waitForAnswers = [ &answers ]( qsizetype count ) {
        return waitUiState( [ &answers, count ] { return answers.size() == count; }, 30'000 );
    };

    GIVEN( "an archive that is missing, one that is damaged and two that are neither" )
    {
        const auto damagedPath = fixture.archives.filePath( "damaged.zip" );
        writeFile( damagedPath, "not an archive at all\n" );

        restore( ArchiveMember{ fixture.archives.filePath( "gone.zip" ), { "app.log" } } );
        restore( ArchiveMember{ damagedPath, { "app.log" } } );
        restore( single );
        restore( picked );
        REQUIRE( waitForAnswers( 4 ) );

        THEN( "the missing and the damaged one are left out, and nothing is said about them" )
        {
            CHECK( answers[ 0 ].isEmpty() );
            CHECK( answers[ 1 ].isEmpty() );
            CHECK_FALSE( modals.seen() );
        }

        THEN( "the others are back, known by their archives" )
        {
            CHECK( readFile( answers[ 2 ] ) == LogLines );
            CHECK( fixture.controller.memberOf( answers[ 2 ] ) == single );
            CHECK( readFile( answers[ 3 ] ) == LogLines );
            CHECK( fixture.controller.memberOf( answers[ 3 ] ) == picked );
            // The window opens them.
            CHECK( fixture.opened.empty() );
        }

        THEN( "the progress is gone" )
        {
            CHECK( waitUiState( [ & ] { return fixture.restoreProgress() == nullptr; }, 30'000 ) );
        }

        AND_WHEN( "one is forgotten" )
        {
            fixture.controller.forget( answers[ 2 ] );

            THEN( "it is a Log File like any other, and the other one is not" )
            {
                CHECK( fixture.controller.memberOf( answers[ 2 ] ).isEmpty() );
                CHECK( fixture.controller.memberOf( answers[ 3 ] ) == picked );
            }
        }
    }

    GIVEN( "two archives still decompressing" )
    {
        HeldDecompressions held;
        restore( single );
        restore( picked );

        THEN( "the progress names the first, beside the window" )
        {
            const auto* progress = fixture.restoreProgress();
            REQUIRE( progress != nullptr );
            CHECK_FALSE( progress->isModal() );
            CHECK( progress->labelText()
                   == "Extracting " + QDir::toNativeSeparators( fixture.gzPath ) );
        }

        WHEN( "the user cancels the first" )
        {
            REQUIRE( fixture.restoreProgress() != nullptr );
            pressCancel( *fixture.restoreProgress() );
            held.release();
            REQUIRE( waitForAnswers( 2 ) );

            THEN( "only that one is left out" )
            {
                CHECK( answers[ 0 ].isEmpty() );
                CHECK( readFile( answers[ 1 ] ) == LogLines );
                CHECK_FALSE( modals.seen() );
            }
        }

        WHEN( "the window closes" )
        {
            fixture.controller.cancelRestores();
            held.release();
            CHECK( waitUiState( [ & ] { return fixture.restoreProgress() == nullptr; }, 30'000 ) );
            QThreadPool::globalInstance()->waitForDone();
            QCoreApplication::processEvents();

            THEN( "none is answered" )
            {
                CHECK( answers.isEmpty() );
            }
        }
    }

    GIVEN( "a controller that goes while it still decompresses" )
    {
        {
            HeldDecompressions held;
            ArchiveController going{ fixture.decompressed.path(), &fixture.parent,
                                     []( const QString&, const LogFileProvenance& ) {
                                         return true;
                                     } };
            for ( const auto& member : { single, picked } ) {
                going.restore( member, fixture.policy.decompressionBudgetBytes,
                               [ &answers ]( const QString& path ) { answers.append( path ); } );
            }
            held.release();
        }
        QCoreApplication::processEvents();

        THEN( "none is answered" )
        {
            CHECK( answers.isEmpty() );
        }
    }
}
