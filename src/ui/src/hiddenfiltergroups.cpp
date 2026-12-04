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

#include "hiddenfiltergroups.h"

#include <QSettings>

namespace {

// A group no other setting writes to, so the settings migration of an update
// leaves it alone.
const QString Group = QStringLiteral( "HiddenFilterGroups" );
const QString IdsKey = QStringLiteral( "ids" );

} // namespace

void HiddenFilterGroups::hide( const QString& groupId )
{
    auto& hidden = getSynced();
    if ( !hidden.ids_.contains( groupId ) ) {
        hidden.ids_.append( groupId );
        hidden.save();
    }
}

void HiddenFilterGroups::show( const QString& groupId )
{
    auto& hidden = getSynced();
    if ( hidden.ids_.removeAll( groupId ) > 0 ) {
        hidden.save();
    }
}

void HiddenFilterGroups::keepOnly( const QSet<QString>& existingIds )
{
    auto& hidden = getSynced();
    const auto dropped = hidden.ids_.removeIf(
        [ &existingIds ]( const QString& id ) { return !existingIds.contains( id ); } );
    if ( dropped > 0 ) {
        hidden.save();
    }
}

void HiddenFilterGroups::saveToStorage( QSettings& settings ) const
{
    settings.beginGroup( Group );
    settings.setValue( IdsKey, ids_ );
    settings.endGroup();
}

void HiddenFilterGroups::retrieveFromStorage( QSettings& settings )
{
    settings.beginGroup( Group );
    ids_ = settings.value( IdsKey ).toStringList();
    settings.endGroup();
}
