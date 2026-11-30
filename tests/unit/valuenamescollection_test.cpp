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

// ValueNamesCollection stores the Naming Groups and, apart from them,
// their checks, and keeps the checks of groups it does not hold now (#647).
// A Naming Group is checked as a whole: there is no check per Naming Rule
// (#993).

#include <catch2/catch_test_macros.hpp>

#include <QSettings>
#include <QTemporaryDir>

#include "valuenames_fixture.h"
#include "valuenamescollection.h"

using valuenamesfixture::exampleGroup;
using valuenamesfixture::NamingGroup;

namespace {

QStringList storedKeys( QSettings& settings )
{
    QStringList keys;
    const int size = settings.beginReadArray( "ValueNamesChecks/unchecked" );
    for ( int i = 0; i < size; ++i ) {
        settings.setArrayIndex( i );
        keys.append( settings.value( "key" ).toString() );
    }
    settings.endArray();
    return keys;
}

// Writes the checks as a version before #993 stored them: the keys of the
// unchecked groups and of the unchecked rules, "<group id>/<rule name>".
void storeOldChecks( QSettings& settings, const QStringList& keys )
{
    settings.beginGroup( "ValueNamesChecks" );
    settings.setValue( "version", 1 );
    settings.beginWriteArray( "unchecked" );
    for ( int i = 0; i < keys.size(); ++i ) {
        settings.setArrayIndex( i );
        settings.setValue( "key", keys[ i ] );
    }
    settings.endArray();
    settings.endGroup();
}

} // namespace

SCENARIO( "ValueNamesCollection stores its groups and their checks apart",
          "[valuenames][valuenamescollection]" )
{
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto file = dir.filePath( QStringLiteral( "settings.conf" ) );

    GIVEN( "a collection with a checked group and an unchecked one" )
    {
        auto unchecked = exampleGroup();
        unchecked.setName( QStringLiteral( "Off" ) );
        unchecked = unchecked.withId( NamingGroup::createNewGroup( {} ).id() );
        unchecked.setEnabled( false );
        const auto group = exampleGroup();

        ValueNamesCollection collection;
        const auto generation = collection.generation();
        REQUIRE( collection.setGroups( { group, unchecked } ) );
        REQUIRE( collection.generation() > generation );

        WHEN( "it is saved and read into another collection" )
        {
            {
                QSettings settings( file, QSettings::IniFormat );
                collection.saveToStorage( settings );
            }
            QSettings settings( file, QSettings::IniFormat );
            ValueNamesCollection read;
            read.retrieveFromStorage( settings );

            THEN( "it holds the same groups with the same checks" )
            {
                REQUIRE( read.groups() == collection.groups() );
                REQUIRE( read.groups()[ 0 ].isEnabled() );
                REQUIRE_FALSE( read.groups()[ 1 ].isEnabled() );
            }

            THEN( "the checks are stored by group, apart from the groups" )
            {
                REQUIRE( storedKeys( settings )
                         == QStringList{ ValueNamesCollection::groupCheckKey( unchecked.id() ) } );
                REQUIRE(
                    read.uncheckedKeys()
                    == QSet<QString>{ ValueNamesCollection::groupCheckKey( unchecked.id() ) } );
            }
        }

        WHEN( "the same groups are set again" )
        {
            const auto before = collection.generation();

            THEN( "nothing changes" )
            {
                REQUIRE_FALSE( collection.setGroups( { group, unchecked } ) );
                REQUIRE( collection.generation() == before );
            }
        }
    }
}

SCENARIO( "A checked Naming Group names with all its rules, an unchecked one with none",
          "[valuenames][valuenamescollection]" )
{
    GIVEN( "a collection with the example group, checked" )
    {
        ValueNamesCollection collection;
        const auto group = exampleGroup();
        collection.setGroups( { group } );

        THEN( "every rule of the group names" )
        {
            REQUIRE( collection.namer().namedValues( QStringLiteral( "id=7" ) ).size() == 1 );
            REQUIRE(
                collection.namer().namedValues( QStringLiteral( "BAP << ECU 0x15 0x14" ) ).size()
                == 2 );
        }

        WHEN( "the group is unchecked by its key" )
        {
            const auto before = collection.generation();
            REQUIRE( collection.setUncheckedKeys(
                { ValueNamesCollection::groupCheckKey( group.id() ) } ) );

            THEN( "none of its rules names, under a new generation" )
            {
                REQUIRE_FALSE( collection.groups()[ 0 ].isEnabled() );
                REQUIRE( collection.generation() > before );
                REQUIRE( collection.namer().namedValues( QStringLiteral( "id=7" ) ).isEmpty() );
                REQUIRE( collection.namer()
                             .namedValues( QStringLiteral( "BAP << ECU 0x15 0x14" ) )
                             .isEmpty() );
            }

            AND_WHEN( "it is checked again" )
            {
                REQUIRE( collection.setUncheckedKeys( {} ) );

                THEN( "all its rules name again" )
                {
                    REQUIRE( collection.groups()[ 0 ].isEnabled() );
                    REQUIRE( collection.namer().namedValues( QStringLiteral( "id=7" ) ).size()
                             == 1 );
                    REQUIRE( collection.namer()
                                 .namedValues( QStringLiteral( "BAP << ECU 0x15 0x14" ) )
                                 .size()
                             == 2 );
                }
            }
        }

        WHEN( "the dialog hands the group back unchecked" )
        {
            auto off = group;
            off.setEnabled( false );
            REQUIRE( collection.setGroups( { off } ) );

            THEN( "it is unchecked, rules and all" )
            {
                REQUIRE( collection.uncheckedKeys()
                         == QSet<QString>{ ValueNamesCollection::groupCheckKey( group.id() ) } );
                REQUIRE( collection.namer().namedValues( QStringLiteral( "id=7" ) ).isEmpty() );
            }
        }
    }
}

SCENARIO( "The rule checks stored before #993 are removed once, the group checks kept",
          "[valuenames][valuenamescollection]" )
{
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto file = dir.filePath( QStringLiteral( "settings.conf" ) );

    GIVEN( "stored groups, one of them unchecked, and an unchecked rule of the other" )
    {
        const auto group = exampleGroup();
        auto off = NamingGroup::createNewGroup( QStringLiteral( "Off" ) );
        off.setEnabled( false );
        const auto offKey = ValueNamesCollection::groupCheckKey( off.id() );
        // A group not held now, a Team group not synced yet, keeps its check.
        const auto awayKey = QStringLiteral( "{a-team-group}" );
        {
            ValueNamesCollection stored;
            stored.setGroups( { group, off } );
            QSettings settings( file, QSettings::IniFormat );
            stored.saveToStorage( settings );
            storeOldChecks( settings, { group.id() + QStringLiteral( "/Id" ), offKey, awayKey,
                                        awayKey + QStringLiteral( "/Rule" ) } );
        }

        WHEN( "they are read" )
        {
            ValueNamesCollection read;
            {
                QSettings settings( file, QSettings::IniFormat );
                read.retrieveFromStorage( settings );
            }

            THEN( "the rule that was unchecked names again while its group is checked" )
            {
                REQUIRE( read.groups()[ 0 ].isEnabled() );
                REQUIRE( read.namer().namedValues( QStringLiteral( "id=7" ) ).size() == 1 );
            }

            THEN( "the group checks are kept" )
            {
                REQUIRE_FALSE( read.groups()[ 1 ].isEnabled() );
                REQUIRE( read.uncheckedKeys() == QSet<QString>{ offKey, awayKey } );
            }

            THEN( "the rule checks are gone from the settings" )
            {
                QSettings settings( file, QSettings::IniFormat );
                auto keys = storedKeys( settings );
                keys.sort();
                auto expected = QStringList{ offKey, awayKey };
                expected.sort();
                REQUIRE( keys == expected );
                // A release before #993 still reads the group checks.
                REQUIRE( settings.value( "ValueNamesChecks/version" ).toInt() == 1 );
            }
        }
    }
}

SCENARIO( "The checks of a Team group outlive the time it is not held",
          "[valuenames][valuenamescollection]" )
{
    GIVEN( "a collection holding an unchecked Team group" )
    {
        ValueNamesCollection collection;
        const auto team = exampleGroup();
        collection.setTeamGroups( { team } );
        REQUIRE( collection.teamGroupCount() == 1 );
        const auto key = ValueNamesCollection::groupCheckKey( team.id() );
        REQUIRE( collection.setUncheckedKeys( { key } ) );
        REQUIRE( collection.namer().namedValues( QStringLiteral( "id=7" ) ).isEmpty() );

        WHEN( "the Team group goes, its checks are set for the others, and it comes back" )
        {
            collection.setTeamGroups( {} );
            collection.setUncheckedKeys( {} );
            collection.setGroups( { NamingGroup::createNewGroup( QStringLiteral( "Own" ) ) } );
            collection.setTeamGroups( { team } );

            THEN( "it is unchecked again, and listed after the user's own group" )
            {
                REQUIRE( collection.groups().size() == 2 );
                REQUIRE( collection.groups()[ 1 ].id() == team.id() );
                REQUIRE_FALSE( collection.groups()[ 1 ].isEnabled() );
                REQUIRE( collection.uncheckedKeys().contains( key ) );
            }
        }

        WHEN( "it is checked again" )
        {
            collection.setUncheckedKeys( {} );

            THEN( "all its rules name" )
            {
                REQUIRE( collection.namer().namedValues( QStringLiteral( "id=7" ) ).size() == 1 );
                REQUIRE( collection.namer()
                             .namedValues( QStringLiteral( "BAP << ECU 0x15 0x14" ) )
                             .size()
                         == 2 );
            }
        }
    }
}

SCENARIO( "The user's groups do not replace the checks of a Team group",
          "[valuenames][valuenamescollection]" )
{
    GIVEN( "an unchecked Team group, and an own group of the same id" )
    {
        ValueNamesCollection collection;
        const auto team = exampleGroup();
        collection.setTeamGroups( { team } );
        const auto key = ValueNamesCollection::groupCheckKey( team.id() );
        collection.setUncheckedKeys( { key } );

        WHEN( "the own groups are set, all checked" )
        {
            collection.setGroups( { team } );

            THEN( "the Team group's check is kept" )
            {
                REQUIRE( collection.uncheckedKeys().contains( key ) );
            }
        }
    }
}

SCENARIO( "The checks are stored in a fixed order", "[valuenames][valuenamescollection]" )
{
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const auto file = dir.filePath( QStringLiteral( "settings.conf" ) );

    GIVEN( "a collection with three unchecked groups" )
    {
        QList<NamingGroup> groups;
        for ( const auto* name : { "C", "A", "B" } ) {
            auto group = NamingGroup::createNewGroup( QString::fromLatin1( name ) );
            group.setEnabled( false );
            groups.append( group );
        }
        ValueNamesCollection collection;
        collection.setGroups( groups );

        WHEN( "it is saved" )
        {
            {
                QSettings settings( file, QSettings::IniFormat );
                collection.saveToStorage( settings );
            }
            QSettings settings( file, QSettings::IniFormat );

            THEN( "the keys are sorted" )
            {
                const auto keys = storedKeys( settings );
                REQUIRE( keys.size() == 3 );
                auto sorted = keys;
                sorted.sort();
                REQUIRE( keys == sorted );
            }
        }
    }
}
