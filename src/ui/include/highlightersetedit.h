/*
 * Copyright (C) 2009, 2010 Nicolas Bonnefon and other contributors
 *
 * This file is part of glogg.
 *
 * glogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * glogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with glogg.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Copyright (C) 2019 Anton Filimonov and other contributors
 *
 * This file is part of logsquirl.
 *
 * logsquirl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * logsquirl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with logsquirl.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef HIGHLIGHTERSETEDIT_H
#define HIGHLIGHTERSETEDIT_H

#include <memory>

#include <QDialog>

#include "highlighteredit.h"
#include "highlighterset.h"
#include "ui_highlightersetedit.h"

class QAction;
class QToolButton;

class HighlighterSetEdit : public QWidget, public Ui::HighlighterSetEdit {
    Q_OBJECT

public:
    explicit HighlighterSetEdit( QWidget* parent = nullptr );

    HighlighterSet highlighters() const;
    void setHighlighters( HighlighterSet set );

    void reset();

    // What the Highlighter editor's Test... opens the Regex Lab with (#660).
    void setRegexLabAccess( RegexLabAccess access );

    // The bar buttons under the Highlighters (#1004): Add, Remove, Move Up
    // and Move Down, each following its action.
    QToolButton* addHighlighterButton = nullptr;
    QToolButton* removeHighlighterButton = nullptr;
    QToolButton* upHighlighterButton = nullptr;
    QToolButton* downHighlighterButton = nullptr;

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void setName( const QString& name );

    void addHighlighter();
    void removeHighlighter();

    void moveHighlighterUp();
    void moveHighlighterDown();

    // Update the property (pattern, color...) fields from the
    // selected Highlighter.
    void updatePropertyFields();

    // Update the selected Highlighter from the values in the property fields.
    void updateHighlighterProperties();

private:
    void populateHighlighterList();
    void setCurrentRow( int row );
    void loadIcons();

private:
    HighlighterEdit* highlighterEdit_;

    // What the bar buttons trigger.
    QAction* addHighlighterAction_ = nullptr;
    QAction* removeHighlighterAction_ = nullptr;
    QAction* upHighlighterAction_ = nullptr;
    QAction* downHighlighterAction_ = nullptr;

    // Temporary HighlighterSet modified by the dialog
    // it is copied from the one in Config()
    HighlighterSet highlighterSet_;

    // Index of the row currently selected or -1 if none.
    int selectedRow_;
};

#endif
