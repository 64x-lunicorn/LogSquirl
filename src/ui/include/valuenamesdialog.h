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

#include <functional>
#include <optional>

#include <QAbstractItemView>
#include <QDialog>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include "groupexchange.h"
#include "grouplist.h"
#include "nametablecsv.h"
#include "naminggroup.h"
#include "teamfolder.h"
#include "teamgroupedits.h"
#include "valuenamer.h"

class QAbstractButton;
class QAction;
class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTableWidgetItem;
class QToolButton;
class QVBoxLayout;

// The text of a CSV file: UTF-8 or UTF-16 with its byte order mark, UTF-8
// without one if it reads as UTF-8, else the ANSI code page a spreadsheet
// writes -- the system's on Windows, windows-1252 elsewhere.
QString decodeCsvFile( const QByteArray& bytes );

// Where a CSV import puts the rows it reads.
enum class CsvImportTarget {
    // A new Name Table, named after the file.
    NewTable,
    // The selected table, its rows replaced.
    ReplaceRows,
    // The selected table, after its rows.
    AppendRows,
};

// Asks how a CSV text is read into a Name Table: which column holds the key
// and which the name (1 and 2 unless chosen otherwise), whether the first
// record is a header, and where the rows go. Shows the separator detected and
// the first records.
class NameTableCsvImportDialog : public QDialog {
    Q_OBJECT

public:
    // selectedTable is the Name Table selected in the Value Names dialog,
    // empty when none is: only then can the rows go into it.
    NameTableCsvImportDialog( const QString& text, bool caseSensitive,
                              const QString& selectedTable = {}, QWidget* parent = nullptr );

    // What was chosen, columns 0-based.
    logsquirl::valuenames::CsvImportOptions options() const;

    CsvImportTarget target() const;

    // The separator detected, as shown: "comma", "semicolon" or "tab".
    QString separatorShown() const;

private:
    void updateAcceptable();

    QChar separator_;
    bool caseSensitive_ = false;
    QLabel* separatorLabel_ = nullptr;
    QSpinBox* keyColumn_ = nullptr;
    QSpinBox* nameColumn_ = nullptr;
    QLabel* sameColumns_ = nullptr;
    QCheckBox* hasHeader_ = nullptr;
    QComboBox* target_ = nullptr;
    QDialogButtonBox* buttons_ = nullptr;
};

// The Value Names dialog (#647), built like the Predefined Filters Dialog:
// the user's own Naming Groups on the left; on the right, in the order they
// are filled in (#884), the selected group's Name Tables with the name and
// rows of the selected one, then its Naming Rules with the fields of the
// selected one and which Name Table each of its capture groups uses; below,
// a preview line showing a sample Log Line with the group's Value Names and
// what is wrong with the group.
//
// It edits a copy of the groups, their checks included. OK and Apply hand them to
// ValueNamesCollection, save it and, if anything changed, say valueNamesChanged().
//
// The selected group is exported to a file and groups are imported from
// files through the Group Exchange. The Team groups, when the Team Folder
// shows them, are a section of the same Group List as the user's own, as in
// the Predefined Filters Dialog.
class ValueNamesDialog : public QDialog {
    Q_OBJECT

public:
    explicit ValueNamesDialog( QWidget* parent = nullptr );
    ~ValueNamesDialog() override;

    // The groups as edited here.
    const QList<logsquirl::valuenames::NamingGroup>& groups() const
    {
        return groups_;
    }

    // Reads the CSV text into a new Name Table of that name, or into the
    // selected one, replacing or after its rows; into a new table when none is
    // selected. Import CSV... after its file and options were chosen.
    void importCsvText( const QString& text, const logsquirl::valuenames::CsvImportOptions& options,
                        CsvImportTarget target, const QString& newTableName = {} );

    // The rows of the selected Name Table as CSV: what Export CSV... writes.
    QString exportCsvText() const;

    // Adds the rows of the text -- copied from a spreadsheet, tab-separated --
    // to the selected Name Table: what Paste does with the clipboard.
    void pasteRows( const QString& text );

    // The sample Log Line of the preview as shown, without its markup.
    QString shownPreview() const
    {
        return shownPreview_;
    }

    // Shows the Team groups in a section of their own below the user's own
    // groups, in the order given (alphabetical, as the Team Folder hands them
    // over). Read-only when editable is false; otherwise they are edited like
    // the user's own groups, a new one can be added, and OK or Apply publishes
    // what changed through publishRequested. Without a call there is no
    // section.
    void showTeamGroups( const QList<logsquirl::valuenames::NamingGroup>& groups,
                         bool editable = false, const QHash<QString, QString>& revisions = {} );

    // The revisions of the files of the groups with these ids are now those
    // given: what a publish of them made. The next publish of them is based
    // on these.
    void updateTeamRevisions( const QStringList& ids, const QHash<QString, QString>& revisions );

    // The Team groups as edited here.
    const QList<logsquirl::valuenames::NamingGroup>& teamGroups() const
    {
        return teamEdits_.groups();
    }

    // Writes the group shown, one of the user's own or a Team group, to the
    // file: what Export... does once the file is chosen. Whether it was
    // written.
    bool exportShownGroup( const QString& file );

    // Imports the Naming Groups of the files into the user's own groups,
    // asking the resolver about each conflict: what Import... does once the
    // files are chosen. OK or Apply keep them, Cancel drops them.
    void importGroupFiles( const QStringList& files,
                           const logsquirl::groupexchange::ConflictResolver& resolver );

    // The list of the user's own and the Team groups.
    GroupList* groupList() const
    {
        return groupList_;
    }

Q_SIGNALS:
    // OK or Apply changed the Naming Groups or their checks.
    void valueNamesChanged();
    // Team groups were added, renamed, changed or deleted, and OK or Apply
    // asks for them to be published.
    void publishRequested( const QList<logsquirl::teamfolder::PublishRequest>& requests );

private Q_SLOTS:
    // What the user did in the Group List.
    void groupSelected( GroupList::Section section, int row );
    void addGroup( GroupList::Section section );
    void deleteGroup( GroupList::Section section, int row );
    void moveGroup( int row, int offset );
    void shareGroup( int row );
    void copyGroup( GroupList::Section section, int row );
    void exportGroup();
    void importGroups();
    void groupRenamed( const QString& name );

    void addRule();
    void removeRule();
    void moveRuleUp();
    void moveRuleDown();
    void ruleSelected();
    void ruleEdited( QTableWidgetItem* item );
    // The field of the selected rule's name, regex or template was edited.
    void ruleFieldEdited( int column, const QString& text );
    void ruleFieldFinished();

    void addTable();
    void removeTable();
    void tableSelected();
    void tableRenamed( QListWidgetItem* item );
    void tableNameEdited( const QString& text );
    void tableNameFinished();
    void caseSensitivityChanged( bool caseSensitive );
    void addRow();
    void removeRows();
    void rowEdited( QTableWidgetItem* item );
    void importCsv();
    void exportCsv();
    void paste();

    // The group was edited: its namer and warnings are made again.
    void updatePreview();
    // The sample Log Line changed: only it is named again.
    void showPreviewLine();
    void groupNameFinished();
    void resolveDialog( QAbstractButton* button );

private:
    logsquirl::valuenames::NamingGroup* currentGroup();
    const logsquirl::valuenames::NamingGroup* currentGroup() const;
    const logsquirl::valuenames::NameTable* currentTable() const;
    // Changes the rules or the tables of the selected group: the group
    // hands them out as values only.
    void
    changeRules( const std::function<void( QList<logsquirl::valuenames::NamingRule>& )>& change );
    void
    changeTables( const std::function<void( QList<logsquirl::valuenames::NameTable>& )>& change );
    // Moves the selected rule by offset rows, if it stays in the list.
    void moveRule( int offset );
    // Sets the name, regex or template of the rule in that row to the text,
    // as far as the rule takes it; what it holds now.
    QString editRule( int row, int column, QString text );
    // Shows the selected rule in the fields below the rules.
    void populateRuleFields();
    // Renames the Name Table in that row, uniquely in the group, and the rules
    // that use it follow; the name it has now.
    QString renameTable( int row, const QString& text );

    // Whether the group shown may be changed: not a Team group while the
    // Team groups are read-only.
    bool editable() const;
    // Shows the selected group, of the user's own or of the team.
    void showGroup();
    void populateGroups( int selectRow );
    void populateRules( int selectRow );
    void populateCaptureGroups();
    void populateTables( int selectRow );
    void populateRows();
    void updateButtons();
    // The table of the selected rule's capture group, chosen in its row.
    void captureGroupTableChosen( const QString& group, const QString& numbered,
                                  const QString& table );
    // New Name Table... chosen for the selected rule's capture group: a table
    // named after the group if it is named, used by the group and selected.
    void newTableForCaptureGroup( const QString& group, const QString& numbered );
    // Shows the warnings of a CSV import or a paste with the group's.
    void showCsvWarnings( const QList<logsquirl::valuenames::CsvImportWarning>& warnings );
    void loadIcons();
    // Every group named, and no two alike: an exported group's file is
    // named after it.
    void makeGroupNamesUnique();
    bool eventFilter( QObject* watched, QEvent* event ) override;

    QList<logsquirl::valuenames::NamingGroup> groups_;
    int groupRow_ = -1;
    int ruleRow_ = -1;
    int tableRow_ = -1;
    bool updating_ = false;
    QString shownPreview_;
    // Built from the group as last edited, checked whether it is or not.
    logsquirl::valuenames::ValueNamer previewNamer_;
    QStringList csvWarnings_;
    // The selected rule as it was when its regex field was first edited:
    // what the Name Tables of its capture groups are adapted from while the
    // regex is typed, so that a group gone for a keystroke keeps its table.
    std::optional<logsquirl::valuenames::NamingRule> regexEditStart_;

    // Left: the user's own groups and the Team groups.
    GroupList* groupList_ = nullptr;

    // The Team groups, below the user's own: listed when the dialog is first
    // given them.
    TeamGroupEdits<logsquirl::valuenames::NamingGroup> teamEdits_;
    // The row of the Team group shown, -1 when none is. One group is shown
    // at a time: groupRow_ or teamRow_ is -1.
    int teamRow_ = -1;
    // How the tables of a group that may be changed start editing.
    QAbstractItemView::EditTriggers editTriggers_;

    QWidget* groupEditor_ = nullptr;
    QLineEdit* groupName_ = nullptr;

    QTableWidget* rulesTable_ = nullptr;
    // The Button Bar under the rules (#1004): its buttons trigger these.
    QAction* addRuleAction_ = nullptr;
    QAction* removeRuleAction_ = nullptr;
    QAction* upRuleAction_ = nullptr;
    QAction* downRuleAction_ = nullptr;
    QToolButton* addRuleButton_ = nullptr;
    QToolButton* removeRuleButton_ = nullptr;
    QToolButton* upRuleButton_ = nullptr;
    QToolButton* downRuleButton_ = nullptr;
    QLineEdit* ruleName_ = nullptr;
    QLineEdit* ruleRegex_ = nullptr;
    QLineEdit* ruleTemplate_ = nullptr;
    QTableWidget* captureGroups_ = nullptr;

    QListWidget* tablesList_ = nullptr;
    QLineEdit* tableName_ = nullptr;
    QToolButton* addTableButton_ = nullptr;
    QToolButton* removeTableButton_ = nullptr;
    QCheckBox* caseSensitive_ = nullptr;
    QTableWidget* rowsTable_ = nullptr;
    QToolButton* addRowButton_ = nullptr;
    QToolButton* removeRowButton_ = nullptr;
    QToolButton* importCsvButton_ = nullptr;
    QToolButton* exportCsvButton_ = nullptr;
    QToolButton* pasteButton_ = nullptr;

    QLineEdit* previewInput_ = nullptr;
    QLabel* previewResult_ = nullptr;
    QListWidget* warnings_ = nullptr;

    QDialogButtonBox* buttonBox_ = nullptr;
};
