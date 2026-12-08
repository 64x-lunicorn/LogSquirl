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

// What the Regex Lab shows of a pattern on sample lines (#659): the lines the
// Search's matcher matches, where they match, their capture groups, a pattern
// error with its position, and the bounds an evaluation keeps to.

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <string>

#include "regexlab.h"
#include "regularexpression.h"

namespace {

const std::atomic<bool> NotCancelled{ false };

RegularExpressionPattern pattern( const QString& text, bool matchCase, bool inverse, bool logical,
                                  bool plainText )
{
    return RegularExpressionPattern( text, matchCase, inverse, logical, plainText );
}

RegularExpressionPattern regexp( const QString& text )
{
    return pattern( text, true, false, false, false );
}

regexlab::Result evaluate( const RegularExpressionPattern& searched,
                           const logsquirl::vector<QString>& sample,
                           RegexpEngine engine = RegexpEngine::Vectorscan,
                           const regexlab::Bounds& bounds = {} )
{
    return regexlab::evaluate( searched, engine, sample, bounds, NotCancelled );
}

const logsquirl::vector<QString> Sample{
    QStringLiteral( "2026-09-30 10:00:01 INFO  service started" ),
    QStringLiteral( "2026-09-30 10:00:02 ERROR connection refused: db-1" ),
    QStringLiteral( "2026-09-30 10:00:03 WARN  retrying in 5 s" ),
    QStringLiteral( "2026-09-30 10:00:08 error connection refused: db-2" ),
    QStringLiteral( "2026-09-30 10:00:09 INFO  connected to db-1 after \"retry\"" ),
    QString(),
    QStringLiteral( "Grüße aus München: ERROR" ),
};

} // namespace

SCENARIO( "The Regex Lab counts exactly the lines the Search's matcher matches", "[regexlab]" )
{
    const auto engine = GENERATE( RegexpEngine::Vectorscan, RegexpEngine::QRegularExpression );
    const auto searched
        = GENERATE( pattern( "error", true, false, false, false ),
                    pattern( "error", false, false, false, false ),
                    pattern( "db-[0-9]", true, false, false, false ),
                    pattern( "db-[0-9]", true, false, false, true ),
                    pattern( "INFO", true, true, false, false ),
                    pattern( "\"ERROR\" or \"WARN\"", true, false, true, false ),
                    pattern( "\"connection\" and not(\"db-2\")", false, false, true, true ),
                    pattern( "\"retry\" and \"db\"", false, true, true, false ),
                    pattern( "M.nchen", true, false, false, false ),
                    pattern( "^$", true, false, false, false ) );

    GIVEN( "the pattern '" + searched.pattern.toStdString() + "'" )
    {
        const auto result = evaluate( searched, Sample, engine );

        THEN( "each line's verdict is the Search matcher's" )
        {
            REQUIRE_FALSE( result.error.has_value() );
            REQUIRE( result.lines.size() == Sample.size() );

            const RegularExpression expression( searched, engine );
            REQUIRE( expression.isValid() );
            const auto matcher = expression.createMatcher();

            std::size_t matching = 0;
            for ( std::size_t i = 0; i < Sample.size(); ++i ) {
                const auto utf8 = Sample[ i ].toUtf8();
                const auto expected = matcher->hasMatch(
                    std::string_view( utf8.constData(), static_cast<std::size_t>( utf8.size() ) ) );
                INFO( "line " << i );
                REQUIRE( result.lines[ i ].isMatch == expected );
                matching += expected ? 1 : 0;
            }
            REQUIRE( result.matchingLines == matching );
            REQUIRE( result.stop == regexlab::Stop::None );
        }
    }
}

// A logical combination is understood by which of its sub-patterns match a
// line (#661): the Search's engine says so, and the verdict is the Search's.
SCENARIO( "The Regex Lab says which sub-patterns of a logical combination match a line",
          "[regexlab]" )
{
    const auto engine = GENERATE( RegexpEngine::Vectorscan, RegexpEngine::QRegularExpression );
    const auto inverse = GENERATE( false, true );
    const auto searched
        = pattern( R"("connection" and not("db-2") or "WARN")", true, inverse, true, false );

    GIVEN( "a combination of three sub-patterns, one negated, "
           << ( inverse ? "inverted" : "not inverted" ) )
    {
        const auto result = evaluate( searched, Sample, engine );
        REQUIRE_FALSE( result.error.has_value() );

        THEN( "the sub-patterns are listed in the order written" )
        {
            REQUIRE( result.subPatterns
                     == QStringList{ QStringLiteral( "connection" ), QStringLiteral( "db-2" ),
                                     QStringLiteral( "WARN" ) } );
        }

        THEN( "each line says which of them match it, whatever its verdict" )
        {
            using Matches = logsquirl::vector<bool>;
            REQUIRE( result.lines.size() == Sample.size() );
            REQUIRE( result.lines[ 0 ].subPatternMatches == Matches{ false, false, false } );
            REQUIRE( result.lines[ 1 ].subPatternMatches == Matches{ true, false, false } );
            REQUIRE( result.lines[ 2 ].subPatternMatches == Matches{ false, false, true } );
            REQUIRE( result.lines[ 3 ].subPatternMatches == Matches{ true, true, false } );
            REQUIRE( result.lines[ 4 ].subPatternMatches == Matches{ false, false, false } );
        }

        THEN( "each line's verdict is the Search matcher's" )
        {
            const RegularExpression expression( searched, engine );
            const auto matcher = expression.createMatcher();
            for ( std::size_t i = 0; i < Sample.size(); ++i ) {
                const auto utf8 = Sample[ i ].toUtf8();
                INFO( "line " << i );
                REQUIRE( result.lines[ i ].isMatch
                         == matcher->hasMatch( std::string_view(
                             utf8.constData(), static_cast<std::size_t>( utf8.size() ) ) ) );
            }
            REQUIRE( result.lines[ 1 ].isMatch != inverse );
            REQUIRE( result.lines[ 3 ].isMatch == inverse );
        }
    }

    GIVEN( "a pattern that is no logical combination" )
    {
        const auto result = evaluate( regexp( "ERROR" ), Sample, engine );

        THEN( "no line lists sub-patterns" )
        {
            REQUIRE( result.subPatterns.isEmpty() );
            REQUIRE( std::ranges::all_of( result.lines, []( const regexlab::LineResult& line ) {
                return line.subPatternMatches.empty();
            } ) );
        }
    }
}

SCENARIO( "The Regex Lab shows where a pattern matches a line", "[regexlab]" )
{
    GIVEN( "a pattern that matches twice in a line" )
    {
        const auto result = evaluate( regexp( "err(or)?" ), { "an error, an err and ERROR" } );

        THEN( "both places are marked, the case-sensitive way" )
        {
            REQUIRE( result.lines.size() == 1 );
            const auto& matches = result.lines[ 0 ].matches;
            REQUIRE( matches.size() == 2 );
            CHECK( matches[ 0 ].start == 3 );
            CHECK( matches[ 0 ].length == 5 );
            CHECK( matches[ 1 ].start == 13 );
            CHECK( matches[ 1 ].length == 3 );
        }
    }

    GIVEN( "plain text with characters a regular expression would read otherwise" )
    {
        const auto result = evaluate( pattern( "a.b", false, false, false, true ), { "axb A.B" } );

        THEN( "only the literal text is marked" )
        {
            REQUIRE( result.lines[ 0 ].isMatch );
            REQUIRE( result.lines[ 0 ].matches.size() == 1 );
            CHECK( result.lines[ 0 ].matches[ 0 ].start == 4 );
        }
    }

    GIVEN( "a logical combination" )
    {
        const auto result = evaluate(
            pattern( "\"refused\" and \"db-[12]\"", true, false, true, false ), { Sample[ 1 ] } );

        THEN( "each sub-pattern's matches are marked with the sub-pattern" )
        {
            REQUIRE( result.lines[ 0 ].isMatch );
            const auto& matches = result.lines[ 0 ].matches;
            REQUIRE( matches.size() == 2 );
            CHECK( matches[ 0 ].subPattern == 0 );
            CHECK( Sample[ 1 ].mid( matches[ 0 ].start, matches[ 0 ].length ) == "refused" );
            CHECK( matches[ 1 ].subPattern == 1 );
            CHECK( Sample[ 1 ].mid( matches[ 1 ].start, matches[ 1 ].length ) == "db-1" );
        }
    }
}

SCENARIO( "The Regex Lab decides and marks a line as whoever opened it says", "[regexlab]" )
{
    const logsquirl::vector<QString> sample{ QStringLiteral( "user=alice id=7" ),
                                             QStringLiteral( "user=bob" ),
                                             QStringLiteral( "nobody" ) };
    // Decides differently from the Search: only a line with an id matches,
    // and it is marked from its third character on, far beyond its end.
    const regexlab::LineDecision decision
        = []( const QString& line ) -> std::optional<logsquirl::vector<regexlab::MatchSpan>> {
        if ( !line.contains( QStringLiteral( "id=" ) ) ) {
            return std::nullopt;
        }
        return logsquirl::vector<regexlab::MatchSpan>{ { 2, 1000, 0 } };
    };

    const auto result
        = regexlab::evaluate( regexp( "user=(\\w+)" ), RegexpEngine::QRegularExpression, sample, {},
                              NotCancelled, decision );

    THEN( "the decision says which lines match, and what of them is marked, as far as shown" )
    {
        REQUIRE( result.lines.size() == 3 );
        CHECK( result.lines[ 0 ].isMatch );
        CHECK_FALSE( result.lines[ 1 ].isMatch );
        CHECK( result.matchingLines == 1 );
        REQUIRE( result.lines[ 0 ].matches.size() == 1 );
        CHECK( result.lines[ 0 ].matches[ 0 ].start == 2 );
        CHECK( result.lines[ 0 ].matches[ 0 ].length == sample[ 0 ].size() - 2 );
        CHECK( result.lines[ 1 ].matches.empty() );
    }

    THEN( "the capture groups of the pattern's first match are still listed" )
    {
        REQUIRE( result.lines[ 1 ].groups.size() == 2 );
        CHECK( result.lines[ 1 ].groups[ 1 ].text == "bob" );
    }
}

SCENARIO( "The Regex Lab lists the capture groups of a line, numbered and named", "[regexlab]" )
{
    const auto engine = GENERATE( RegexpEngine::Vectorscan, RegexpEngine::QRegularExpression );
    const auto result
        = evaluate( regexp( R"((?<level>ERROR|WARN)\s+(\w+)( x)?)" ), { Sample[ 1 ] }, engine );

    REQUIRE( result.lines.size() == 1 );
    const auto& groups = result.lines[ 0 ].groups;
    REQUIRE( groups.size() == 4 );

    CHECK( groups[ 0 ].number == 0 );
    CHECK( groups[ 0 ].text == "ERROR connection" );
    CHECK( groups[ 0 ].start == 20 );

    CHECK( groups[ 1 ].number == 1 );
    CHECK( groups[ 1 ].name == "level" );
    CHECK( groups[ 1 ].text == "ERROR" );

    CHECK( groups[ 2 ].number == 2 );
    CHECK( groups[ 2 ].name.isEmpty() );
    CHECK( groups[ 2 ].text == "connection" );

    // A group that took no part in the match is listed as such.
    CHECK( groups[ 3 ].number == 3 );
    CHECK( groups[ 3 ].start == -1 );
}

SCENARIO( "The Regex Lab says what is wrong with a pattern and where", "[regexlab]" )
{
    const auto engine = GENERATE( RegexpEngine::Vectorscan, RegexpEngine::QRegularExpression );

    GIVEN( "a regular expression with a group left open" )
    {
        const auto searched = regexp( "ab(cd" );
        const auto result = evaluate( searched, Sample, engine );

        THEN( "the Search's message is shown with a position in the pattern" )
        {
            REQUIRE( result.error.has_value() );
            CHECK( result.error->message == RegularExpression( searched, engine ).errorString() );
            CHECK( result.error->position >= 2 );
            CHECK( result.error->position <= searched.pattern.size() );
            CHECK( result.lines.empty() );
            CHECK( result.matchingLines == 0 );
        }
    }

    GIVEN( "a quantifier with its bounds out of order" )
    {
        const auto result = evaluate( regexp( "abc{3,1}" ), Sample, engine );

        THEN( "the position is the quantifier's" )
        {
            REQUIRE( result.error.has_value() );
            CHECK( result.error->position >= 3 );
            CHECK( result.error->position <= 8 );
        }
    }

    GIVEN( "a logical combination whose second sub-pattern is invalid" )
    {
        const QString text = "\"db\" and \"re[fused\"";
        const auto result = evaluate( pattern( text, true, false, true, false ), Sample, engine );

        THEN( "the position is in the second sub-pattern" )
        {
            REQUIRE( result.error.has_value() );
            CHECK( result.error->position > text.indexOf( "re[" ) );
            CHECK( result.error->position <= text.size() );
        }
    }

    GIVEN( "a logical combination with a quote left open" )
    {
        const QString text = "\"db\" and \"refused";
        const auto result = evaluate( pattern( text, true, false, true, false ), Sample, engine );

        THEN( "the position is that quote's" )
        {
            REQUIRE( result.error.has_value() );
            CHECK( result.error->position == text.lastIndexOf( '"' ) );
        }
    }

    GIVEN( "a logical combination with a word not in quotes" )
    {
        const QString text = "\"db\" and refused";
        const auto result = evaluate( pattern( text, true, false, true, false ), Sample, engine );

        THEN( "the position is that word's" )
        {
            REQUIRE( result.error.has_value() );
            CHECK( result.error->position == text.indexOf( "refused" ) );
        }
    }

    GIVEN( "a logical combination with a parenthesis left open" )
    {
        const QString text = "(\"db\" and \"refused\"";
        const auto result = evaluate( pattern( text, true, false, true, false ), Sample, engine );

        THEN( "the position is that parenthesis'" )
        {
            REQUIRE( result.error.has_value() );
            CHECK( result.error->position == 0 );
        }
    }
}

SCENARIO( "A Regex Lab evaluation keeps to its bounds and says where it stopped", "[regexlab]" )
{
    GIVEN( "lines longer than the length marked, with the match beyond it" )
    {
        const auto engine = GENERATE( RegexpEngine::Vectorscan, RegexpEngine::QRegularExpression );
        const auto searched = GENERATE( regexp( "error" ), regexp( "error$" ),
                                        regexp( "^x+(?=.*error)" ), regexp( "^x+$" ) );
        const logsquirl::vector<QString> sample{
            QString( 10'005, QChar( 'x' ) ) + QStringLiteral( " error" ),
            QString( 10'005, QChar( 'x' ) ),
            QStringLiteral( "short error" ),
        };
        // This checks the length bound, not the time bound ("no time left"
        // below): the long lines backtrack, and under load they may take
        // longer than the default time limit, which would stop the evaluation
        // before the last line (#1064).
        regexlab::Bounds bounds;
        bounds.timeLimit = std::chrono::hours{ 1 };
        const auto result = evaluate( searched, sample, engine, bounds );

        THEN( "the verdict is the Search's on the whole line, and only the marks are cut" )
        {
            const RegularExpression expression( searched, engine );
            const auto matcher = expression.createMatcher();
            REQUIRE( result.lines.size() == sample.size() );
            for ( std::size_t i = 0; i < sample.size(); ++i ) {
                const auto utf8 = sample[ i ].toUtf8();
                INFO( "line " << i << ", pattern " << searched.pattern.toStdString() );
                CHECK( result.lines[ i ].isMatch
                       == matcher->hasMatch( std::string_view(
                           utf8.constData(), static_cast<std::size_t>( utf8.size() ) ) ) );
                for ( const auto& match : result.lines[ i ].matches ) {
                    CHECK( match.start + match.length <= bounds.maxLineLength );
                }
            }
            CHECK( result.lines[ 0 ].isCut );
            CHECK( result.lines[ 1 ].isCut );
            CHECK_FALSE( result.lines[ 2 ].isCut );
        }
    }

    GIVEN( "a line cut right after the first half of a surrogate pair" )
    {
        const auto line = QStringLiteral( "abc" ) + QString::fromUtf8( "\xF0\x9F\x98\x80" ) + "def";

        THEN( "the cut leaves out the whole pair" )
        {
            CHECK( regexlab::cutLine( line, 4 ) == "abc" );
            CHECK( regexlab::cutLine( line, 5 ).size() == 5 );
            CHECK( regexlab::cutLine( line, 100 ) == line );
        }
    }

    GIVEN( "more matches than are marked" )
    {
        regexlab::Bounds bounds;
        bounds.maxMarks = 3;
        const auto result
            = evaluate( regexp( "a" ), { "aa", "aa", "aa" }, RegexpEngine::Vectorscan, bounds );

        THEN( "the first ones are marked, every line is still counted, and the cut is reported" )
        {
            CHECK( result.lines[ 0 ].matches.size() == 2 );
            CHECK( result.lines[ 1 ].matches.size() == 1 );
            CHECK( result.lines[ 2 ].matches.empty() );
            CHECK( result.lines[ 2 ].groups.size() == 1 );
            CHECK( result.matchingLines == 3 );
            CHECK( result.isMarkingCut );
        }
    }

    GIVEN( "more matches in a line than are marked in one" )
    {
        regexlab::Bounds bounds;
        bounds.maxMarksPerLine = 2;
        const auto result
            = evaluate( regexp( "a" ), { "aaaa", "a" }, RegexpEngine::Vectorscan, bounds );

        THEN( "the line's first ones are marked, and the next line's too" )
        {
            CHECK( result.lines[ 0 ].matches.size() == 2 );
            CHECK( result.lines[ 1 ].matches.size() == 1 );
            CHECK( result.isMarkingCut );
        }
    }

    GIVEN( "exactly as many matches as are marked" )
    {
        regexlab::Bounds bounds;
        bounds.maxMarks = 3;
        const auto result = evaluate( regexp( "a" ), { "aaa" }, RegexpEngine::Vectorscan, bounds );

        THEN( "nothing is reported cut" )
        {
            CHECK( result.lines[ 0 ].matches.size() == 3 );
            CHECK_FALSE( result.isMarkingCut );
        }
    }

    GIVEN( "more sample lines than are evaluated" )
    {
        regexlab::Bounds bounds;
        bounds.maxLines = 3;
        const auto result = evaluate( regexp( "a" ), Sample, RegexpEngine::Vectorscan, bounds );

        THEN( "only the first lines are evaluated" )
        {
            CHECK( result.sampleLines == 3 );
            CHECK( result.lines.size() == 3 );
            CHECK( result.stop == regexlab::Stop::None );
        }
    }

    GIVEN( "no time left" )
    {
        regexlab::Bounds bounds;
        bounds.timeLimit = std::chrono::milliseconds{ 0 };
        bounds.slowThreshold = std::chrono::milliseconds{ 0 };
        const auto result = evaluate( regexp( "a" ), Sample, RegexpEngine::Vectorscan, bounds );

        THEN( "the evaluation stops after a line, and says so" )
        {
            CHECK( result.stop == regexlab::Stop::TimeLimit );
            CHECK( result.lines.size() == 1 );
            CHECK( result.sampleLines == Sample.size() );
            CHECK( result.isSlow );
        }
    }

    GIVEN( "an evaluation let go of" )
    {
        const std::atomic<bool> cancelled{ true };
        const auto result
            = regexlab::evaluate( regexp( "a" ), RegexpEngine::Vectorscan, Sample, {}, cancelled );

        THEN( "it evaluates nothing more" )
        {
            CHECK( result.stop == regexlab::Stop::Cancelled );
            CHECK( result.lines.empty() );
        }
    }

    GIVEN( "a pattern that backtracks catastrophically on a long line" )
    {
        const auto line = QString( 5000, QChar( 'a' ) ) + QStringLiteral( "!" );
        const logsquirl::vector<QString> sample( 20, line );
        regexlab::Bounds bounds;
        bounds.timeLimit = std::chrono::milliseconds{ 100 };
        const auto started = std::chrono::steady_clock::now();
        const auto result
            = evaluate( regexp( "(a|aa)+$" ), sample, RegexpEngine::QRegularExpression, bounds );
        const auto took = std::chrono::steady_clock::now() - started;

        THEN( "the evaluation stops soon after its time limit, and says so" )
        {
            CHECK_FALSE( result.error.has_value() );
            CHECK( result.stop == regexlab::Stop::TimeLimit );
            CHECK( result.lines.size() < sample.size() );
            CHECK( result.isSlow );
            // The engine gave up on each line, however fast the machine got
            // there (#689).
            CHECK( result.slowLines == result.lines.size() );
            CHECK( result.lines.front().isSlow );
            CHECK( took < std::chrono::seconds{ 5 } );
        }
    }
}

namespace {

// Reads the sample's Log Lines as fields: the date, the time, the level and
// the rest as the message (#798).
class SampleFields : public FieldReader {
public:
    QString identity() const override
    {
        return QStringLiteral( "sample" );
    }
    QStringList fieldNames() const override
    {
        return { QStringLiteral( "date" ), QStringLiteral( "time" ), QStringLiteral( "level" ),
                 QStringLiteral( "message" ) };
    }
    std::optional<int> fieldIndex( const QString& name ) const override
    {
        const auto index = fieldNames().indexOf( name );
        return index < 0 ? std::nullopt : std::optional<int>( static_cast<int>( index ) );
    }
    bool readFields( const QString& line, QStringList& fields ) const override
    {
        const auto words = line.split( QChar( ' ' ), Qt::SkipEmptyParts );
        if ( words.size() < 4 ) {
            return false;
        }
        fields = { words[ 0 ], words[ 1 ], words[ 2 ],
                   QStringList( words.mid( 3 ) ).join( QChar( ' ' ) ) };
        return true;
    }
    std::optional<std::pair<qsizetype, qsizetype>> fieldSpan( const QString& line,
                                                              int field ) const override
    {
        QStringList fields;
        if ( !readFields( line, fields ) || field < 0 || field >= fields.size() ) {
            return std::nullopt;
        }
        // The level is the third word; the message follows it.
        const auto start = line.indexOf( fields[ field ], field == 3 ? 20 : 0 );
        return std::make_pair( start, start + fields[ field ].size() );
    }
};

} // namespace

SCENARIO( "The Regex Lab shows what a Field Term matched in the field's text", "[regexlab]" )
{
    const auto engine = GENERATE( RegexpEngine::Vectorscan, RegexpEngine::QRegularExpression );

    GIVEN( "a combination of a Field Term on the level and a plain sub-pattern" )
    {
        auto searched = pattern( R"(level:"ERROR" or "db-2")", true, false, true, false );
        searched.fieldReader = std::make_shared<SampleFields>();
        const auto result = evaluate( searched, Sample, engine );
        REQUIRE_FALSE( result.error.has_value() );

        THEN( "the sub-patterns are listed with the field each reads" )
        {
            REQUIRE( result.subPatterns
                     == QStringList{ QStringLiteral( "ERROR" ), QStringLiteral( "db-2" ) } );
            REQUIRE( result.subPatternFields
                     == QStringList{ QStringLiteral( "level" ), QString{} } );
        }

        THEN( "a line matches by its level field, as the Search decides" )
        {
            using Matches = logsquirl::vector<bool>;
            REQUIRE( result.lines[ 0 ].subPatternMatches == Matches{ false, false } );
            REQUIRE( result.lines[ 1 ].subPatternMatches == Matches{ true, false } );
            REQUIRE( result.lines[ 1 ].isMatch );
            REQUIRE_FALSE( result.lines[ 0 ].isMatch );
        }

        THEN( "the Field Term's match is marked where the line shows the field" )
        {
            const auto& marks = result.lines[ 1 ].matches;
            REQUIRE( marks.size() == 1 );
            REQUIRE( marks[ 0 ].subPattern == 0 );
            REQUIRE( Sample[ 1 ].mid( marks[ 0 ].start, marks[ 0 ].length )
                     == QStringLiteral( "ERROR" ) );
            REQUIRE( marks[ 0 ].start == Sample[ 1 ].indexOf( QStringLiteral( "ERROR" ) ) );
        }
    }

    GIVEN( "a Field Term that would match elsewhere in the line but not in its field" )
    {
        auto searched = pattern( R"(level:"db-1")", true, false, true, false );
        searched.fieldReader = std::make_shared<SampleFields>();
        const auto result = evaluate( searched, Sample, engine );
        REQUIRE_FALSE( result.error.has_value() );

        THEN( "no line matches and nothing is marked" )
        {
            REQUIRE( result.matchingLines == 0 );
            for ( const auto& line : result.lines ) {
                REQUIRE( line.matches.empty() );
            }
        }
    }

    GIVEN( "a Field Term naming a field the Log Format lacks" )
    {
        auto searched = pattern( R"("x" and port:"53")", true, false, true, false );
        searched.fieldReader = std::make_shared<SampleFields>();
        const auto result = evaluate( searched, Sample, engine );

        THEN( "the error names the field, at the Field Term" )
        {
            REQUIRE( result.error.has_value() );
            REQUIRE( result.error->message.contains( QStringLiteral( "\"port\"" ) ) );
            REQUIRE( result.error->position
                     == searched.pattern.indexOf( QStringLiteral( "port" ) ) );
        }
    }

    GIVEN( "a Field Term in a pattern without a Log Format" )
    {
        const auto searched = pattern( R"(level:"ERROR")", true, false, true, false );
        const auto result = evaluate( searched, Sample, engine );

        THEN( "the error names the field, at the Field Term" )
        {
            REQUIRE( result.error.has_value() );
            REQUIRE( result.error->message.contains( QStringLiteral( "\"level\"" ) ) );
            REQUIRE( result.error->position == 0 );
        }
    }
}
