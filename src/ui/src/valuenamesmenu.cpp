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

#include "valuenamesmenu.h"

#include <QAction>

#include "valuenamescollection.h"

ValueNamesMenu::ValueNamesMenu( const QString& title, QAction* showValueNames, QWidget* parent )
    : QMenu( title, parent )
    , showValueNames_( showValueNames )
{
    connect( this, &QMenu::aboutToShow, this, &ValueNamesMenu::populate );
    populate();
}

void ValueNamesMenu::populate()
{
    // The entries go once the menu is built again, not while one of them may
    // still be triggering; the tab's switch is the caller's and stays.
    for ( auto* action : actions() ) {
        removeAction( action );
        if ( action->parent() == this ) {
            action->deleteLater();
        }
    }

    addAction( showValueNames_ );
    addSeparator();

    const auto& collection = ValueNamesCollection::get();
    const auto& groups = collection.groups();
    // The Team groups come last, after the user's own and a separator.
    const auto firstTeamGroup = groups.size() - collection.teamGroupCount();
    for ( qsizetype index = 0; index < groups.size(); ++index ) {
        if ( index == firstTeamGroup && index > 0 ) {
            addSeparator();
        }
        const auto& group = groups[ index ];
        // Shown as text: an & is no mnemonic.
        auto name = group.name();
        name.replace( u'&', QStringLiteral( "&&" ) );
        auto* entry = addAction( index >= firstTeamGroup ? tr( "%1 (Team)" ).arg( name ) : name );
        entry->setCheckable( true );
        entry->setChecked( group.isEnabled() );
        // Named from the group, in no language, as a Highlighter Set's entry.
        entry->setData( group.id() );
        connect( entry, &QAction::triggered, this,
                 [ this, checkKey = ValueNamesCollection::groupCheckKey( group.id() ) ](
                     bool checked ) { setGroupChecked( checkKey, checked ); } );
    }
    if ( !groups.isEmpty() ) {
        addSeparator();
    }

    auto* edit = addAction( tr( "Edit Value Names..." ) );
    edit->setStatusTip( tr( "Edit the Naming Groups and their Name Tables" ) );
    connect( edit, &QAction::triggered, this, &ValueNamesMenu::editRequested );
}

void ValueNamesMenu::setGroupChecked( const QString& checkKey, bool checked )
{
    auto& collection = ValueNamesCollection::get();
    auto unchecked = collection.uncheckedKeys();
    if ( checked ) {
        unchecked.remove( checkKey );
    }
    else {
        unchecked.insert( checkKey );
    }
    if ( !collection.setUncheckedKeys( unchecked ) ) {
        return;
    }
    collection.saveChecks();
    Q_EMIT valueNamesChanged();
}
