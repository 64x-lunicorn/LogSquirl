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

#include <optional>
#include <utility>
#include <vector>

#include <QDialog>
#include <QString>
#include <QStringList>

class QCheckBox;
class QLabel;
class QListWidget;
class QAction;
class QPushButton;
class QRadioButton;
class QWidget;

// A Log File the Merge dialog offers: the path it is merged from, the name it
// is shown by (its tab's name), the tooltip that holds its full name and path,
// and what its row shows besides the name (#1021).
struct MergeCandidate {
    MergeCandidate() = default;
    MergeCandidate( QString filePath, QString shownName, QString fullToolTip )
        : path( std::move( filePath ) )
        , name( std::move( shownName ) )
        , toolTip( std::move( fullToolTip ) )
    {
    }

    QString path;
    QString name;
    QString toolTip;
    // The folder the Log File is in, or for a Transient Log File the kind of
    // its source ("Command Output"); empty for none.
    QString location;
    // How many Log Lines it has, and how many bytes; none when not known.
    std::optional<qint64> lineCount;
    std::optional<qint64> size;
    // Whether it came with the drop the dialog was opened for: it is listed
    // first, checked and marked "New".
    bool dropped = false;
};

// The dialog of Merge... in a tab's context menu and of File > Merge Log
// Files... (#571), and of a drop of several Log Files (#1021): the user checks
// which Log Files take part, puts them in the order they are concatenated in,
// and chooses whether duplicate lines are dropped. Each row shows the file's
// position among the checked ones, its name, its folder or kind of source,
// its line count and size; the footer the totals of the checked files.
//
// Opened from the menu, it lists the candidates in the order given, all
// checked. Opened for a drop, it offers at the top to merge the dropped files
// or to open them separately: the dropped ones come first, checked and marked
// "New", in the order given, the others follow unchecked.
//
// It remembers nothing and knows nothing of the tabs, so it can be tested on
// its own.
class MergeDialog : public QDialog {
    Q_OBJECT

public:
    enum class Mode { FromMenu, FromDrop };
    enum class Choice { Merge, OpenSeparately };

    // What a row of the list holds besides its name (the item's text) and
    // its tooltip: the path, the folder or kind of source, the line count
    // and size when known, whether it came with the drop, and its position
    // among the checked rows, from 1, or 0 for an unchecked row.
    static constexpr int PathRole = Qt::UserRole;
    static constexpr int LocationRole = Qt::UserRole + 1;
    static constexpr int LineCountRole = Qt::UserRole + 2;
    static constexpr int SizeRole = Qt::UserRole + 3;
    static constexpr int DroppedRole = Qt::UserRole + 4;
    static constexpr int PositionRole = Qt::UserRole + 5;

    explicit MergeDialog( const std::vector<MergeCandidate>& candidates,
                          QWidget* parent = nullptr );
    MergeDialog( const std::vector<MergeCandidate>& candidates, Mode mode,
                 QWidget* parent = nullptr );

    Mode mode() const
    {
        return mode_;
    }

    // Whether the user chose to merge or, after a drop, to open the dropped
    // files separately. Always Merge from the menu.
    Choice choice() const;

    // The paths of the checked Log Files, in the order the list shows them.
    QStringList checkedPaths() const;

    // Whether a line identical to one already written is left out.
    bool dropsDuplicates() const;

    // Whether, after a drop, the dropped files are opened in tabs of their
    // own next to the merged tab. Always false from the menu.
    bool alsoOpensSeparately() const;

protected:
    bool eventFilter( QObject* watched, QEvent* event ) override;

private:
    void moveCurrentRow( int by );
    void updateButtons();
    int droppedCount() const;

    Mode mode_ = Mode::FromMenu;
    QRadioButton* mergeChoice_ = nullptr;
    QRadioButton* openSeparatelyChoice_ = nullptr;
    QWidget* mergeOptions_ = nullptr;
    QListWidget* list_ = nullptr;
    QCheckBox* dropDuplicates_ = nullptr;
    QCheckBox* alsoOpenSeparately_ = nullptr;
    QLabel* totals_ = nullptr;
    QPushButton* mergeButton_ = nullptr;
    QAction* moveUpAction_ = nullptr;
    QAction* moveDownAction_ = nullptr;
};
