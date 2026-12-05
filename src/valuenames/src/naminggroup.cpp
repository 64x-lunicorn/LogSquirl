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

#include "naminggroup.h"

#include <QRegularExpression>
#include <QSettings>
#include <QUuid>

#include "log.h"

namespace logsquirl::valuenames {

namespace {

// A group id as generateIdFromUuid() of the utilities makes it, without
// linking them and the Qt modules they bring for one line.
QString newGroupId()
{
    return QUuid::createUuid().toString( QUuid::Id128 );
}

} // namespace

QString NamingRule::tableFor( const QString& group ) const
{
    for ( const auto& groupTable : groupTables ) {
        if ( groupTable.group == group ) {
            return groupTable.table;
        }
    }
    return {};
}

QList<CaptureGroupSpan> captureGroupSpans( const QString& pattern )
{
    const QRegularExpression regex( pattern );
    if ( !regex.isValid() ) {
        return {};
    }

    QList<CaptureGroupSpan> spans;
    // The groups open at a position: the index of a capture group's span, -1
    // for a group that captures nothing.
    QList<qsizetype> open;
    const auto at = [ &pattern ]( qsizetype index ) {
        return index < pattern.size() ? pattern.at( index ) : QChar();
    };
    for ( qsizetype index = 0; index < pattern.size(); ++index ) {
        const auto character = pattern.at( index );
        if ( character == QLatin1Char( '\\' ) ) {
            // \Q...\E is literal; any other escape takes the one character.
            if ( at( index + 1 ) == QLatin1Char( 'Q' ) ) {
                const auto end = pattern.indexOf( QLatin1String( "\\E" ), index + 2 );
                index = end < 0 ? pattern.size() : end + 1;
            }
            else {
                ++index;
            }
        }
        else if ( character == QLatin1Char( '[' ) ) {
            // A character class, where a parenthesis is literal; a ']' first
            // in it, after a '^' or not, is one of its characters.
            auto end = index + 1;
            if ( at( end ) == QLatin1Char( '^' ) ) {
                ++end;
            }
            if ( at( end ) == QLatin1Char( ']' ) ) {
                ++end;
            }
            while ( end < pattern.size() && pattern.at( end ) != QLatin1Char( ']' ) ) {
                if ( pattern.at( end ) == QLatin1Char( '\\' ) ) {
                    // \Q...\E is literal here too, a ']' in it included.
                    if ( at( end + 1 ) == QLatin1Char( 'Q' ) ) {
                        const auto quoteEnd = pattern.indexOf( QLatin1String( "\\E" ), end + 2 );
                        end = quoteEnd < 0 ? pattern.size() : quoteEnd + 1;
                    }
                    else {
                        ++end;
                    }
                }
                else if ( pattern.at( end ) == QLatin1Char( '[' )
                          && at( end + 1 ) == QLatin1Char( ':' ) ) {
                    // A POSIX class such as [:digit:] ends with its own ']'.
                    const auto close = pattern.indexOf( QLatin1String( ":]" ), end + 2 );
                    if ( close > 0 ) {
                        end = close + 1;
                    }
                }
                ++end;
            }
            index = end;
        }
        else if ( character == QLatin1Char( '(' ) ) {
            bool captures = false;
            if ( at( index + 1 ) == QLatin1Char( '?' ) ) {
                const auto kind = at( index + 2 );
                if ( kind == QLatin1Char( '#' ) ) {
                    // A comment, up to the first ')'.
                    const auto end = pattern.indexOf( QLatin1Char( ')' ), index );
                    index = end < 0 ? pattern.size() : end;
                    continue;
                }
                if ( kind == QLatin1Char( '|' ) ) {
                    // A branch reset numbers groups again: not read here.
                    return {};
                }
                const auto next = at( index + 3 );
                captures = ( kind == QLatin1Char( '<' ) && next != QLatin1Char( '=' )
                             && next != QLatin1Char( '!' ) )
                           || ( kind == QLatin1Char( 'P' ) && next == QLatin1Char( '<' ) )
                           || kind == QLatin1Char( '\'' );
            }
            else {
                // (*VERB) captures nothing either.
                captures = at( index + 1 ) != QLatin1Char( '*' );
            }
            if ( captures ) {
                spans.append( CaptureGroupSpan{ index, 0 } );
                open.append( spans.size() - 1 );
            }
            else {
                open.append( -1 );
            }
        }
        else if ( character == QLatin1Char( ')' ) && !open.isEmpty() ) {
            if ( const auto span = open.takeLast(); span >= 0 ) {
                spans[ span ].length = index - spans[ span ].start + 1;
            }
        }
    }

    if ( spans.size() != regex.captureCount() ) {
        return {};
    }
    return spans;
}

NamingGroup NamingGroup::createNewGroup( const QString& name )
{
    NamingGroup group;
    group.id_ = newGroupId();
    group.name_ = name;
    return group;
}

NamingGroup NamingGroup::withId( const QString& id ) const
{
    auto copy = *this;
    copy.id_ = id;
    return copy;
}

NamingGroup NamingGroup::withChecked() const
{
    auto copy = *this;
    copy.enabled_ = true;
    return copy;
}

bool NamingGroup::sameAs( const NamingGroup& other ) const
{
    return name_ == other.name_ && tables_ == other.tables_ && rules_ == other.rules_;
}

const NameTable* NamingGroup::table( const QString& name ) const
{
    for ( const auto& nameTable : tables_ ) {
        if ( nameTable.name == name ) {
            return &nameTable;
        }
    }
    return nullptr;
}

void NamingGroup::saveToStorage( QSettings& settings ) const
{
    settings.beginGroup( "NamingGroup" );
    settings.setValue( "version", NamingGroup_VERSION );
    settings.setValue( "name", name_ );
    settings.setValue( "id", id_ );

    settings.remove( "rules" );
    settings.beginWriteArray( "rules" );
    for ( int i = 0; i < rules_.size(); ++i ) {
        const auto& rule = rules_[ i ];
        settings.setArrayIndex( i );
        settings.setValue( "name", rule.name );
        settings.setValue( "regex", rule.pattern );
        settings.setValue( "template", rule.displayTemplate );
        settings.beginWriteArray( "groups" );
        for ( int j = 0; j < rule.groupTables.size(); ++j ) {
            settings.setArrayIndex( j );
            settings.setValue( "group", rule.groupTables[ j ].group );
            settings.setValue( "table", rule.groupTables[ j ].table );
        }
        settings.endArray();
    }
    settings.endArray();

    settings.remove( "tables" );
    settings.beginWriteArray( "tables" );
    for ( int i = 0; i < tables_.size(); ++i ) {
        const auto& nameTable = tables_[ i ];
        settings.setArrayIndex( i );
        settings.setValue( "name", nameTable.name );
        settings.setValue( "caseSensitive", nameTable.caseSensitive );
        settings.beginWriteArray( "rows" );
        for ( int j = 0; j < nameTable.rows.size(); ++j ) {
            settings.setArrayIndex( j );
            settings.setValue( "key", nameTable.rows[ j ].key );
            settings.setValue( "name", nameTable.rows[ j ].name );
        }
        settings.endArray();
    }
    settings.endArray();
    settings.endGroup();
}

void NamingGroup::retrieveFromStorage( QSettings& settings )
{
    rules_.clear();
    tables_.clear();

    if ( !settings.contains( "NamingGroup/version" ) ) {
        return;
    }

    settings.beginGroup( "NamingGroup" );
    if ( settings.value( "version" ).toInt() <= NamingGroup_VERSION ) {
        name_ = settings.value( "name" ).toString();
        id_ = settings.value( "id", newGroupId() ).toString();

        const int ruleCount = settings.beginReadArray( "rules" );
        rules_.reserve( ruleCount );
        for ( int i = 0; i < ruleCount; ++i ) {
            settings.setArrayIndex( i );
            NamingRule rule;
            rule.name = settings.value( "name" ).toString();
            rule.pattern = settings.value( "regex" ).toString();
            rule.displayTemplate
                = settings.value( "template", NamingRule::defaultTemplate() ).toString();
            const int groupCount = settings.beginReadArray( "groups" );
            for ( int j = 0; j < groupCount; ++j ) {
                settings.setArrayIndex( j );
                rule.groupTables.append( { settings.value( "group" ).toString(),
                                           settings.value( "table" ).toString() } );
            }
            settings.endArray();
            rules_.append( std::move( rule ) );
        }
        settings.endArray();

        const int tableCount = settings.beginReadArray( "tables" );
        tables_.reserve( tableCount );
        for ( int i = 0; i < tableCount; ++i ) {
            settings.setArrayIndex( i );
            NameTable nameTable;
            nameTable.name = settings.value( "name" ).toString();
            nameTable.caseSensitive = settings.value( "caseSensitive", false ).toBool();
            const int rowCount = settings.beginReadArray( "rows" );
            nameTable.rows.reserve( rowCount );
            for ( int j = 0; j < rowCount; ++j ) {
                settings.setArrayIndex( j );
                nameTable.rows.append(
                    { settings.value( "key" ).toString(), settings.value( "name" ).toString() } );
            }
            settings.endArray();
            tables_.append( std::move( nameTable ) );
        }
        settings.endArray();
    }
    else {
        LOG_ERROR << "Unknown NamingGroup version, ignoring";
    }
    settings.endGroup();
}

} // namespace logsquirl::valuenames
