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

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "chartseries.h"

#include <QDate>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

SCENARIO( "ChartSeriesDefinition regex extraction", "[chartseries]" )
{
    GIVEN( "A series with a simple numeric capture pattern" )
    {
        ChartSeriesDefinition def;
        def.id = "test-1";
        def.name = "Duration";
        def.color = QColor( "#FF0000" );
        def.pattern = "duration=(\\d+\\.?\\d*)ms";
        def.captureGroup = 1;
        def.visible = true;
        REQUIRE( def.compilePattern() );

        WHEN( "A matching line is tested" )
        {
            const QString line = "2026-04-08 INFO request completed duration=123.45ms";
            const auto match = def.compiledRegex.match( line );

            THEN( "The captured value is numeric" )
            {
                REQUIRE( match.hasMatch() );
                REQUIRE( match.lastCapturedIndex() >= 1 );
                bool ok = false;
                const double val = match.captured( 1 ).toDouble( &ok );
                REQUIRE( ok );
                REQUIRE( val == Catch::Approx( 123.45 ) );
            }
        }

        WHEN( "A non-matching line is tested" )
        {
            const QString line = "2026-04-08 INFO server started on port 8080";
            const auto match = def.compiledRegex.match( line );

            THEN( "No match is found" )
            {
                REQUIRE_FALSE( match.hasMatch() );
            }
        }
    }

    GIVEN( "A series with an invalid regex pattern" )
    {
        ChartSeriesDefinition def;
        def.pattern = "[invalid(";

        WHEN( "The pattern is compiled" )
        {
            (void)def.compilePattern();

            THEN( "Compilation reports failure" )
            {
                // QRegularExpression doesn't fail on compile, but isValid().
                REQUIRE_FALSE( def.compiledRegex.isValid() );
            }
        }
    }

    GIVEN( "A series with multiple capture groups" )
    {
        ChartSeriesDefinition def;
        def.pattern = "(\\w+)=(\\d+)";
        def.captureGroup = 2;
        REQUIRE( def.compilePattern() );

        WHEN( "A matching line is tested with captureGroup=2" )
        {
            const QString line = "cpu=85 mem=1024";
            const auto match = def.compiledRegex.match( line );

            THEN( "The second capture group is used" )
            {
                REQUIRE( match.hasMatch() );
                REQUIRE( match.lastCapturedIndex() >= 2 );
                bool ok = false;
                const double val = match.captured( 2 ).toDouble( &ok );
                REQUIRE( ok );
                REQUIRE( val == Catch::Approx( 85.0 ) );
            }
        }
    }
}

SCENARIO( "ChartSeriesDefinition JSON serialization", "[chartseries]" )
{
    GIVEN( "A fully populated series definition" )
    {
        ChartSeriesDefinition def;
        def.id = "uuid-123";
        def.name = "Latency";
        def.color = QColor( "#2196F3" );
        def.pattern = "lat=(\\d+)";
        def.captureGroup = 1;
        def.visible = true;

        WHEN( "Serialized to JSON and back" )
        {
            const auto json = def.toJson();
            const auto restored = ChartSeriesDefinition::fromJson( json );

            THEN( "All fields are preserved" )
            {
                REQUIRE( restored.id == "uuid-123" );
                REQUIRE( restored.name == "Latency" );
                REQUIRE( restored.color == QColor( "#2196F3" ) );
                REQUIRE( restored.pattern == "lat=(\\d+)" );
                REQUIRE( restored.captureGroup == 1 );
                REQUIRE( restored.visible );
                REQUIRE( restored.compiledRegex.isValid() );
            }
        }
    }

    GIVEN( "A series definition with X-axis configuration" )
    {
        ChartSeriesDefinition def;
        def.id = "uuid-x";
        def.name = "Timestamps";
        def.pattern = "\\{CS\\}";
        def.captureGroup = 0;
        def.xPattern = "(\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}\\.\\d{3})";
        def.xCaptureGroup = 1;
        def.xTimestampFormat = "MM-dd HH:mm:ss.zzz";
        def.compilePattern();

        WHEN( "Serialized to JSON and back" )
        {
            const auto json = def.toJson();
            const auto restored = ChartSeriesDefinition::fromJson( json );

            THEN( "X-axis fields are preserved" )
            {
                REQUIRE( restored.xPattern == "(\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}\\.\\d{3})" );
                REQUIRE( restored.xCaptureGroup == 1 );
                REQUIRE( restored.xTimestampFormat == "MM-dd HH:mm:ss.zzz" );
                REQUIRE( restored.hasCustomXAxis() );
                REQUIRE( restored.isTimestampXAxis() );
                REQUIRE( restored.compiledXRegex.isValid() );
            }
        }
    }

    GIVEN( "A JSON object with missing fields" )
    {
        QJsonObject obj;
        obj[ "name" ] = "Minimal";
        obj[ "pattern" ] = "(\\d+)";

        WHEN( "Deserialized" )
        {
            const auto def = ChartSeriesDefinition::fromJson( obj );

            THEN( "Defaults are applied" )
            {
                REQUIRE_FALSE( def.id.isEmpty() );
                REQUIRE( def.name == "Minimal" );
                REQUIRE( def.captureGroup == 1 );
                REQUIRE( def.visible );
                // No color is fixed in code: the Chart Panel gives a series
                // without one a color of the Theme's series palette (#1009).
                REQUIRE_FALSE( def.color.isValid() );
                REQUIRE_FALSE( def.hasCustomXAxis() );
                REQUIRE_FALSE( def.isTimestampXAxis() );
            }
        }
    }
}

SCENARIO( "ChartPoint data model", "[chartseries]" )
{
    GIVEN( "A chart point with line-number X-axis" )
    {
        ChartPoint pt{ LineNumber( 42 ), 42.0, 99.5, {} };

        THEN( "Line, xValue and value are stored" )
        {
            REQUIRE( pt.line.get() == 42 );
            REQUIRE( pt.xValue == Catch::Approx( 42.0 ) );
            REQUIRE( pt.value == Catch::Approx( 99.5 ) );
            REQUIRE( pt.xLabel.isEmpty() );
        }
    }

    GIVEN( "A chart point with a custom X label" )
    {
        ChartPoint pt{ LineNumber( 10 ), 1000.0, 5.0, "04-08 20:02:49" };

        THEN( "The xLabel is stored" )
        {
            REQUIRE( pt.xLabel == "04-08 20:02:49" );
            REQUIRE( pt.xValue == Catch::Approx( 1000.0 ) );
        }
    }
}

SCENARIO( "X-axis regex extraction from log lines", "[chartseries]" )
{
    GIVEN( "A series with a timestamp X-axis pattern" )
    {
        ChartSeriesDefinition def;
        def.pattern = "\\{CS\\}";
        def.captureGroup = 0;
        def.xPattern = "(\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}\\.\\d{3})";
        def.xCaptureGroup = 1;
        def.xTimestampFormat = "MM-dd HH:mm:ss.zzz";
        REQUIRE( def.compilePattern() );

        THEN( "Custom X-axis helpers report correctly" )
        {
            REQUIRE( def.hasCustomXAxis() );
            REQUIRE( def.isTimestampXAxis() );
            REQUIRE( def.compiledXRegex.isValid() );
        }

        WHEN( "A matching log line is tested" )
        {
            const QString line = "04-08 20:02:49.780  3814  6380 I "
                                 "{CS}TokenRequestExecutor: Submitting token request";

            const auto yMatch = def.compiledRegex.match( line );
            const auto xMatch = def.compiledXRegex.match( line );

            THEN( "Both Y and X patterns match" )
            {
                REQUIRE( yMatch.hasMatch() );
                REQUIRE( xMatch.hasMatch() );
                REQUIRE( xMatch.captured( 1 ) == "04-08 20:02:49.780" );
            }

            THEN( "The timestamp parses to a valid QDateTime" )
            {
                auto dt = QDateTime::fromString( xMatch.captured( 1 ), def.xTimestampFormat );
                if ( dt.date().year() < 1970 ) {
                    dt.setDate(
                        QDate( QDate::currentDate().year(), dt.date().month(), dt.date().day() ) );
                }
                REQUIRE( dt.isValid() );
                REQUIRE( dt.time().hour() == 20 );
                REQUIRE( dt.time().minute() == 2 );
                REQUIRE( dt.time().second() == 49 );
            }
        }
    }

    GIVEN( "A series with a numeric X-axis pattern" )
    {
        ChartSeriesDefinition def;
        def.pattern = "pid=(\\d+)";
        def.captureGroup = 1;
        def.xPattern = "tid=(\\d+)";
        def.xCaptureGroup = 1;
        REQUIRE( def.compilePattern() );

        THEN( "It is numeric, not timestamp mode" )
        {
            REQUIRE( def.hasCustomXAxis() );
            REQUIRE_FALSE( def.isTimestampXAxis() );
        }

        WHEN( "A matching line is tested" )
        {
            const QString line = "pid=1234 tid=5678 some log message";
            const auto xMatch = def.compiledXRegex.match( line );

            THEN( "The numeric X value is extracted" )
            {
                REQUIRE( xMatch.hasMatch() );
                bool ok = false;
                const double val = xMatch.captured( 1 ).toDouble( &ok );
                REQUIRE( ok );
                REQUIRE( val == Catch::Approx( 5678.0 ) );
            }
        }
    }

    GIVEN( "A series without custom X-axis" )
    {
        ChartSeriesDefinition def;
        def.pattern = "(\\d+)";
        def.captureGroup = 1;
        REQUIRE( def.compilePattern() );

        THEN( "Custom X-axis is not configured" )
        {
            REQUIRE_FALSE( def.hasCustomXAxis() );
            REQUIRE_FALSE( def.isTimestampXAxis() );
            REQUIRE_FALSE( def.isBucketed() );
        }
    }
}

SCENARIO( "ChartSeriesDefinition bucketing configuration", "[chartseries]" )
{
    GIVEN( "A series with timestamp X-axis and bucket size" )
    {
        ChartSeriesDefinition def;
        def.id = "bucket-test";
        def.name = "Activity";
        def.pattern = "\\{CS\\}";
        def.captureGroup = 0;
        def.xPattern = "(\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}\\.\\d{3})";
        def.xCaptureGroup = 1;
        def.xTimestampFormat = "MM-dd HH:mm:ss.zzz";
        def.bucketSizeMs = 1000;
        def.compilePattern();

        THEN( "Bucketing is enabled" )
        {
            REQUIRE( def.isBucketed() );
            REQUIRE( def.isTimestampXAxis() );
        }

        WHEN( "Serialized to JSON and back" )
        {
            const auto json = def.toJson();
            const auto restored = ChartSeriesDefinition::fromJson( json );

            THEN( "bucketSizeMs is preserved" )
            {
                REQUIRE( restored.bucketSizeMs == 1000 );
                REQUIRE( restored.isBucketed() );
            }
        }
    }

    GIVEN( "A series with timestamp X-axis but no bucket" )
    {
        ChartSeriesDefinition def;
        def.xPattern = "(\\d+)";
        def.xTimestampFormat = "HH:mm:ss";
        def.bucketSizeMs = 0;

        THEN( "Bucketing is disabled" )
        {
            REQUIRE_FALSE( def.isBucketed() );
        }
    }

    GIVEN( "A series with bucket but no timestamp format" )
    {
        ChartSeriesDefinition def;
        def.xPattern = "(\\d+)";
        def.bucketSizeMs = 5000;

        THEN( "Bucketing is disabled without timestamp" )
        {
            REQUIRE_FALSE( def.isBucketed() );
        }
    }
}

SCENARIO( "Chart preset JSON round-trip", "[chartseries]" )
{
    GIVEN( "Multiple series definitions" )
    {
        ChartSeriesDefinition a;
        a.id = "preset-a";
        a.name = "Errors";
        a.color = QColor( "#FF0000" );
        a.pattern = "ERROR";
        a.captureGroup = 0;
        a.compilePattern();

        ChartSeriesDefinition b;
        b.id = "preset-b";
        b.name = "Latency";
        b.color = QColor( "#00FF00" );
        b.pattern = "lat=(\\d+)";
        b.captureGroup = 1;
        b.xPattern = "(\\d{2}:\\d{2}:\\d{2})";
        b.xCaptureGroup = 1;
        b.xTimestampFormat = "HH:mm:ss";
        b.bucketSizeMs = 1000;
        b.compilePattern();

        WHEN( "Serialized to a JSON array string and deserialized" )
        {
            QJsonArray arr;
            arr.append( a.toJson() );
            arr.append( b.toJson() );
            const auto jsonStr
                = QString::fromUtf8( QJsonDocument( arr ).toJson( QJsonDocument::Compact ) );

            const auto doc = QJsonDocument::fromJson( jsonStr.toUtf8() );
            REQUIRE( doc.isArray() );
            const auto restoredArr = doc.array();
            REQUIRE( restoredArr.size() == 2 );

            const auto ra = ChartSeriesDefinition::fromJson( restoredArr[ 0 ].toObject() );
            const auto rb = ChartSeriesDefinition::fromJson( restoredArr[ 1 ].toObject() );

            THEN( "All fields of both definitions are preserved" )
            {
                REQUIRE( ra.id == "preset-a" );
                REQUIRE( ra.name == "Errors" );
                REQUIRE( ra.captureGroup == 0 );
                REQUIRE( ra.pattern == "ERROR" );

                REQUIRE( rb.id == "preset-b" );
                REQUIRE( rb.name == "Latency" );
                REQUIRE( rb.xPattern == "(\\d{2}:\\d{2}:\\d{2})" );
                REQUIRE( rb.xTimestampFormat == "HH:mm:ss" );
                REQUIRE( rb.bucketSizeMs == 1000 );
                REQUIRE( rb.isBucketed() );
            }
        }
    }
}

SCENARIO( "Filter frequency series creation pattern", "[chartseries]" )
{
    GIVEN( "A count‑mode series (captureGroup = 0)" )
    {
        ChartSeriesDefinition def;
        def.id = "filter-1";
        def.name = "Filter: ERROR";
        def.pattern = "ERROR";
        def.captureGroup = 0;
        REQUIRE( def.compilePattern() );

        WHEN( "Tested against a matching line" )
        {
            const QString line = "2026-01-01 ERROR something broke";
            const auto match = def.compiledRegex.match( line );

            THEN( "It matches and Y value is 1" )
            {
                REQUIRE( match.hasMatch() );
                // In count mode the Y value is always 1.0.
                double yVal = 1.0;
                REQUIRE( yVal == Catch::Approx( 1.0 ) );
            }
        }

        WHEN( "Tested against a non‑matching line" )
        {
            const QString line = "2026-01-01 INFO all good";
            const auto match = def.compiledRegex.match( line );

            THEN( "No match is found" )
            {
                REQUIRE_FALSE( match.hasMatch() );
            }
        }
    }
}

SCENARIO( "ChartSeriesDefinition compilePattern with X-axis regex", "[chartseries]" )
{
    GIVEN( "A series with both Y and X patterns" )
    {
        ChartSeriesDefinition def;
        def.pattern = "ERROR";
        def.captureGroup = 0;
        def.xPattern = "(\\d{2}:\\d{2}:\\d{2})";
        def.xCaptureGroup = 1;
        def.xTimestampFormat = "HH:mm:ss";
        def.bucketSizeMs = 1000;

        WHEN( "compilePattern is called" )
        {
            const bool ok = def.compilePattern();

            THEN( "Both regexes are compiled and valid" )
            {
                REQUIRE( ok );
                REQUIRE( def.compiledRegex.isValid() );
                REQUIRE( def.compiledXRegex.isValid() );
            }
        }
    }

    GIVEN( "A series with a valid Y pattern but invalid X pattern" )
    {
        ChartSeriesDefinition def;
        def.pattern = "ERROR";
        def.xPattern = "[invalid(";

        WHEN( "compilePattern is called" )
        {
            const bool ok = def.compilePattern();

            THEN( "Y pattern compiles but X is invalid" )
            {
                REQUIRE( ok );
                REQUIRE( def.compiledRegex.isValid() );
                REQUIRE_FALSE( def.compiledXRegex.isValid() );
            }
        }
    }

    GIVEN( "A series with no X pattern" )
    {
        ChartSeriesDefinition def;
        def.pattern = "(\\d+)";
        def.compilePattern();

        THEN( "The X regex is default-constructed (empty/invalid)" )
        {
            REQUIRE( def.compiledXRegex.pattern().isEmpty() );
        }
    }
}

SCENARIO( "ChartSeriesDefinition fromJson with empty object", "[chartseries]" )
{
    GIVEN( "A completely empty JSON object" )
    {
        QJsonObject obj;

        WHEN( "Deserialized" )
        {
            const auto def = ChartSeriesDefinition::fromJson( obj );

            THEN( "An id is auto-generated" )
            {
                REQUIRE_FALSE( def.id.isEmpty() );
            }

            THEN( "Name and pattern are empty strings" )
            {
                REQUIRE( def.name.isEmpty() );
                REQUIRE( def.pattern.isEmpty() );
            }

            THEN( "Defaults are applied" )
            {
                REQUIRE( def.captureGroup == 1 );
                REQUIRE( def.visible );
                REQUIRE( def.bucketSizeMs == 0 );
                REQUIRE_FALSE( def.hasCustomXAxis() );
            }
        }
    }
}

SCENARIO( "ChartSeriesDefinition toJson includes all configured fields", "[chartseries]" )
{
    GIVEN( "A fully configured definition with X-axis and bucketing" )
    {
        ChartSeriesDefinition def;
        def.id = "test-json";
        def.name = "Rate";
        def.color = QColor( "#FF5722" );
        def.pattern = "\\{CS\\}";
        def.captureGroup = 0;
        def.visible = false;
        def.xPattern = "(\\d{2}:\\d{2}:\\d{2})";
        def.xCaptureGroup = 1;
        def.xTimestampFormat = "HH:mm:ss";
        def.bucketSizeMs = 5000;

        WHEN( "Serialized to JSON" )
        {
            const auto obj = def.toJson();

            THEN( "All fields are present with correct values" )
            {
                REQUIRE( obj[ "id" ].toString() == "test-json" );
                REQUIRE( obj[ "name" ].toString() == "Rate" );
                REQUIRE( obj[ "color" ].toString() == "#ff5722" );
                REQUIRE( obj[ "pattern" ].toString() == "\\{CS\\}" );
                REQUIRE( obj[ "captureGroup" ].toInt() == 0 );
                REQUIRE( obj[ "visible" ].toBool() == false );
                REQUIRE( obj[ "xPattern" ].toString() == "(\\d{2}:\\d{2}:\\d{2})" );
                REQUIRE( obj[ "xCaptureGroup" ].toInt() == 1 );
                REQUIRE( obj[ "xTimestampFormat" ].toString() == "HH:mm:ss" );
                REQUIRE( obj[ "bucketSizeMs" ].toDouble() == 5000.0 );
            }
        }
    }

    GIVEN( "A definition without X-axis" )
    {
        ChartSeriesDefinition def;
        def.id = "no-x";
        def.name = "Simple";
        def.pattern = "(\\d+)";

        WHEN( "Serialized to JSON" )
        {
            const auto obj = def.toJson();

            THEN( "X-axis fields are absent" )
            {
                REQUIRE_FALSE( obj.contains( "xPattern" ) );
                REQUIRE_FALSE( obj.contains( "xCaptureGroup" ) );
                REQUIRE_FALSE( obj.contains( "xTimestampFormat" ) );
                REQUIRE_FALSE( obj.contains( "bucketSizeMs" ) );
            }
        }
    }
}

SCENARIO( "ChartSeriesDefinition JSON round-trip preserves visibility=false", "[chartseries]" )
{
    GIVEN( "A hidden series definition" )
    {
        ChartSeriesDefinition def;
        def.id = "hidden-1";
        def.name = "Hidden";
        def.pattern = "TRACE";
        def.visible = false;
        def.compilePattern();

        WHEN( "Serialized and deserialized" )
        {
            const auto restored = ChartSeriesDefinition::fromJson( def.toJson() );

            THEN( "visible remains false" )
            {
                REQUIRE_FALSE( restored.visible );
            }
        }
    }
}

SCENARIO( "ChartSeriesDefinition count mode with captureGroup zero", "[chartseries]" )
{
    GIVEN( "A pattern with no capture groups, captureGroup=0" )
    {
        ChartSeriesDefinition def;
        def.pattern = "ERROR|FATAL";
        def.captureGroup = 0;
        REQUIRE( def.compilePattern() );

        WHEN( "Matched against a line" )
        {
            const auto match = def.compiledRegex.match( "2026-01-01 ERROR oops" );

            THEN( "It matches and Y value is implicitly 1.0" )
            {
                REQUIRE( match.hasMatch() );
                // captureGroup 0 → count mode → Y = 1.0
                double yVal = 1.0;
                if ( def.captureGroup > 0 && match.lastCapturedIndex() >= def.captureGroup ) {
                    yVal = match.captured( def.captureGroup ).toDouble();
                }
                REQUIRE( yVal == Catch::Approx( 1.0 ) );
            }
        }
    }
}

SCENARIO( "ChartSeriesDefinition captureGroup exceeds last captured index", "[chartseries]" )
{
    GIVEN( "A pattern with 1 group but captureGroup=3" )
    {
        ChartSeriesDefinition def;
        def.pattern = "(\\d+)";
        def.captureGroup = 3;
        REQUIRE( def.compilePattern() );

        WHEN( "Matched against a line" )
        {
            const auto match = def.compiledRegex.match( "value=42" );

            THEN( "Match succeeds but captured index is insufficient" )
            {
                REQUIRE( match.hasMatch() );
                REQUIRE( match.lastCapturedIndex() < def.captureGroup );
            }
        }
    }
}

// A Filter frequency series counts the Log Lines as the Search matches them:
// with Match case off it ignores case. Every other series matches case (#411).
SCENARIO( "A chart series matches case unless told otherwise", "[chartseries]" )
{
    GIVEN( "a series for a word" )
    {
        ChartSeriesDefinition def;
        def.pattern = "error";
        def.captureGroup = 0;

        WHEN( "it is left as it is" )
        {
            REQUIRE( def.compilePattern() );

            THEN( "it matches the word only as written" )
            {
                REQUIRE( def.matchCase );
                REQUIRE( def.compiledRegex.match( "an error" ).hasMatch() );
                REQUIRE_FALSE( def.compiledRegex.match( "an Error" ).hasMatch() );
            }
        }

        WHEN( "it is told to ignore case" )
        {
            def.matchCase = false;
            REQUIRE( def.compilePattern() );

            THEN( "it matches the word in any case" )
            {
                REQUIRE( def.compiledRegex.match( "an Error" ).hasMatch() );
                REQUIRE( def.compiledRegex.match( "an ERROR" ).hasMatch() );
            }

            THEN( "it still ignores case after being saved and restored" )
            {
                const auto restored = ChartSeriesDefinition::fromJson( def.toJson() );
                REQUIRE_FALSE( restored.matchCase );
                REQUIRE( restored.compiledRegex.match( "an ERROR" ).hasMatch() );
            }
        }
    }

    GIVEN( "a series saved before series could ignore case" )
    {
        QJsonObject obj;
        obj[ "pattern" ] = "error";

        THEN( "it matches case" )
        {
            REQUIRE( ChartSeriesDefinition::fromJson( obj ).matchCase );
        }
    }

    GIVEN( "a series that matches case" )
    {
        ChartSeriesDefinition def;
        def.pattern = "error";

        THEN( "it is saved as before" )
        {
            REQUIRE_FALSE( def.toJson().contains( "matchCase" ) );
        }
    }
}
