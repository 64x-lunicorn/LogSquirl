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

#include <QSet>
#include <QString>
#include <QStringList>

#include "persistable.h"

class QSettings;

// The Filter Groups this user hid from the sidebar's Filters tab, by their
// ids (#1000): the user's own, Team and plugin groups alike. A setting of
// this user on this machine, in a group of its own in the application's
// settings ("HiddenFilterGroups"): hiding changes neither the group, nor its
// Team Folder file, nor the plugin, and nobody else sees it. The Edit
// Predefined Filters dialog and the Search Line's filter combo box show every
// group, hidden or not.
class HiddenFilterGroups final : public Persistable<HiddenFilterGroups> {
public:
    // The ids of the hidden groups, in the order they were hidden.
    const QStringList& ids() const
    {
        return ids_;
    }

    bool isHidden( const QString& groupId ) const
    {
        return ids_.contains( groupId );
    }

    // Replaces what is kept; save() stores it.
    void setIds( const QStringList& ids )
    {
        ids_ = ids;
    }

    // Hides the group, in the settings store as it says now.
    static void hide( const QString& groupId );

    // Shows the group again, in the settings store as it says now.
    static void show( const QString& groupId );

    // Drops the ids of groups that are gone, such as a deleted group or one
    // of a Team Folder that is gone, from the settings store as it says now;
    // stores nothing when there is none.
    static void keepOnly( const QSet<QString>& existingIds );

    void saveToStorage( QSettings& settings ) const;
    void retrieveFromStorage( QSettings& settings );

private:
    QStringList ids_;
};
