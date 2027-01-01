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

#ifndef LOGSQUIRL_ARCHIVECONTROLLER_H
#define LOGSQUIRL_ARCHIVECONTROLLER_H

#include <functional>

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include "archivemember.h"
#include "logfileprovenance.h"
#include "settingspolicies.h"

class QProgressDialog;
class QWidget;

// The Log Files a window opens from archives (#1088): asking whether to
// extract, extracting with its progress, choosing the members, saying why it
// failed, and decompressing the archives of a restored Session again. It
// keeps which archive member each decompressed Log File came from.
//
// It knows no window and no tab. The window hands it the call that opens a
// Log File, and adds the tab of a restored one itself.
class ArchiveController : public QObject {
    Q_OBJECT

public:
    // Opens a decompressed Log File, and returns whether it did or will. It
    // has the member the provenance names remembered with remember(), and
    // forgotten when the open fails. A call and not a signal: open() answers
    // with it.
    using OpenLogFile
        = std::function<bool( const QString& fileName, LogFileProvenance provenance )>;

    // Asks which of the files an archive was extracted into `directory` to
    // open; empty when the user cancels. A QFileDialog unless a test hands its
    // own: Qt's file dialog starts a thread that ThreadSanitizer sees race
    // with the dialog itself (#634).
    using MemberChooser = std::function<QStringList( QWidget* parent, const QString& directory )>;

    // Answers a restore() with the file its member was decompressed into, or
    // with an empty path when it could not be, or was cancelled.
    using Restored = ArchiveMemberDecompression::Answer;

    // Decompresses into `directory`, which has to outlive it. Its dialogs and
    // the temporary files it opens belong to `parent`, and so does it.
    ArchiveController( const QString& directory, QWidget* parent, OpenLogFile openLogFile );

    void setMemberChooser( MemberChooser chooser );

    // Opens the compressed Log File, or the members the user chooses of the
    // archive, at `fileName`. Asks first unless the Policy says always, and
    // blocks until it is decompressed or the user cancels it. A failure is
    // reported. Returns whether the compressed Log File opened, or the archive
    // was extracted, whatever the user chose of it then.
    bool open( const QString& fileName, const FileAccessPolicy& policy );

    // Decompresses the archive member of a restored Session again, up to
    // `budgetBytes`, in the background and after those asked for before
    // (#610). Shows its progress beside the window once it takes a while;
    // nothing is said of one that fails (#596).
    void restore( const ArchiveMember& member, qint64 budgetBytes, Restored restored );
    // Leaves out every member not restored yet; none of them is answered.
    void cancelRestores();

    // Where the decompressed Log File at `fileName` came from, empty for any
    // other: the Session saves that instead of the temporary file (#596), and
    // the recent files, tab names and tab groups know it by that (#609).
    // restore() remembers it by itself.
    ArchiveMember memberOf( const QString& fileName ) const;
    void remember( const QString& fileName, const ArchiveMember& member );
    void forget( const QString& fileName );

private:
    // Asks which of the files extracted into `directory` to open.
    QStringList chooseMembers( const QString& directory );
    // Opens the files chosen of the archive at `fileName`, extracted into
    // `directory`; `source` is where the archive itself came from.
    void openMembers( const QString& fileName, const ArchiveMember& source,
                      const QString& directory, const QStringList& chosen );
    // Shows the progress of the archive decompressing for a restore, or
    // closes it once none is.
    void showRestoreProgress( const QString& archive );
    void closeRestoreProgress();

    QString directory_;
    QWidget* dialogParent_;
    OpenLogFile openLogFile_;
    MemberChooser memberChooser_;

    // By the path a decompressed Log File is read from.
    QHash<QString, ArchiveMember> members_;

    ArchiveMemberDecompression restores_;
    QPointer<QProgressDialog> restoreProgress_;
};

#endif // LOGSQUIRL_ARCHIVECONTROLLER_H
