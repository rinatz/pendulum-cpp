// MIT License

// Copyright (c) 2026 IDA Kenichiro

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include <gmock/gmock.h>

#include "pendulum/exceptions.h"
#include "pendulum/parser.h"

namespace pendulum {

TEST(Parser, Now) {
    const auto& now = datetime(2006, 1, 2, 15, 4, 5).offset_hours(-7);

    pendulum::test(now, [&]() { EXPECT_THAT(parse("now"), now); });
}

TEST(Parser, Iso8601ExtendedFormat1) {
    const auto& dt = parse("2006-01-02T15:04:05-07:00", "MST");

    EXPECT_THAT(dt.to_iso8601_string(), "2006-01-02T15:04:05-07:00");
    EXPECT_THAT(dt, DateTime(2006, 1, 2, 15, 4, 5, "MST"));
}

TEST(Parser, Iso8601ExtendedFormat2) {
    const auto& dt = parse("2006-01-02T15:04:05-0700", "MST");

    EXPECT_THAT(dt.to_iso8601_string(), "2006-01-02T15:04:05-07:00");
    EXPECT_THAT(dt, DateTime(2006, 1, 2, 15, 4, 5, "MST"));
}

TEST(Parser, Iso8601ExtendedFormat3) {
    const auto& dt = parse("2006-01-02T15:04:05Z");

    EXPECT_THAT(dt.to_iso8601_string(), "2006-01-02T15:04:05+00:00");
    EXPECT_THAT(dt, DateTime(2006, 1, 2, 15, 4, 5));
}

TEST(Parser, Iso8601DateTimeFormat1) {
    const auto& dt = parse("20060102T150405-0700", "MST");

    EXPECT_THAT(dt.to_iso8601_string(), "2006-01-02T15:04:05-07:00");
    EXPECT_THAT(dt, DateTime(2006, 1, 2, 15, 4, 5, "MST"));
}

TEST(Parser, Iso8601DateTimeFormat2) {
    const auto& dt = parse("2006-01-02 15:04:05");

    EXPECT_THAT(dt.to_iso8601_string(), "2006-01-02T15:04:05+00:00");
    EXPECT_THAT(dt, DateTime(2006, 1, 2, 15, 4, 5));
}

TEST(Parser, Iso8601DateFormat1) {
    const auto& dt = parse("2006-01-02");

    EXPECT_THAT(dt, DateTime(2006, 1, 2));
}

TEST(Parser, Iso8601DateFormat2) {
    const auto& dt = parse("2006-01");

    EXPECT_THAT(dt, DateTime(2006, 1, 1));
}

TEST(Parser, Iso8601DateFormat3) {
    const auto& dt = parse("20060102");

    EXPECT_THAT(dt, DateTime(2006, 1, 2));
}

TEST(Parser, Iso8601DateFormat4) {
    const auto& dt = parse("2006");

    EXPECT_THAT(dt, DateTime(2006, 1, 1));
}

TEST(Parser, Iso8601DateFormatWithFormat) {
    const auto& dt = from_format("100001231", "%Y%m%d");

    EXPECT_THAT(dt, DateTime(10000, 12, 31));
}

TEST(Parser, UnsupportedFormat1) {
    DateTime dt;

    EXPECT_THROW(dt = parse("10000"), PendulumException);
    EXPECT_THAT(dt, DateTime::epoch());
}

TEST(Parser, UnsupportedFormat2) {
    DateTime dt;

    EXPECT_THROW(dt = parse("2006/01/02", "Asia/Tokyo"), PendulumException);
    EXPECT_THAT(dt, DateTime::epoch());
}

TEST(Parser, UnsupportedFormat3) {
    DateTime dt;

    EXPECT_THROW(dt = from_format("2006-01-02", "%Y%m%d", "Asia/Tokyo"), PendulumException);
    EXPECT_THAT(dt, DateTime::epoch());
}

TEST(Parser, UnsupportedFormat4) {
    DateTime dt;

    EXPECT_THROW(dt = from_format("yyyymmdd", "%Y%m%d", "Asia/Tokyo"), PendulumException);
    EXPECT_THAT(dt, DateTime::epoch());
}

TEST(Parser, InvalidDateTime) {
    EXPECT_THROW(parse("2023-02-30"), PendulumException);
    EXPECT_THROW(parse("2023-13-01"), PendulumException);
    EXPECT_THROW(parse("2023-01-01T25:00:00"), PendulumException);
    EXPECT_THROW(parse("2023-01-01T00:61:00"), PendulumException);
    EXPECT_THROW(parse("2023-01-01T00:00:61"), PendulumException);
}

TEST(Parser, ZeroMonthAndDay) {
    EXPECT_THROW(parse("2023-00"), PendulumException);
    EXPECT_THROW(parse("2023-00-01"), PendulumException);
    EXPECT_THROW(parse("2023-01-00"), PendulumException);
}

TEST(Parser, Offsets) {
    const DateTime want(2023, 1, 1, 10, 0, 0, "Asia/Tokyo");

    for (const auto& offset : {"Z", "+00:00", "+0000", "+00"}) {
        const auto input = std::string("2023-01-01T01:00:00") + offset;

        EXPECT_THAT(parse(input, "Asia/Tokyo").to_iso8601_string(), "2023-01-01T10:00:00+09:00");
        EXPECT_THAT(from_format(input, "%Y-%m-%dT%H:%M:%S%z"), want);
        EXPECT_THAT(from_format(input, "%Y-%m-%dT%H:%M:%S%Ez"), want);
    }

    EXPECT_THROW(parse("2023-01-01T01:00:00+24:00"), PendulumException);
    EXPECT_THROW(parse("2023-01-01T01:00:00+09:60"), PendulumException);
}

TEST(Parser, TwelveHourClock) {
    EXPECT_THAT(from_format("2023-01-01 01:30 PM", "%Y-%m-%d %I:%M %p"),
                DateTime(2023, 1, 1, 13, 30, 0));
    EXPECT_THAT(from_format("2023-01-01 12:30 AM", "%Y-%m-%d %I:%M %p"),
                DateTime(2023, 1, 1, 0, 30, 0));
}

TEST(Parser, Overflow) {
    const auto allow = Overflow::kAllow;
    const DateTime want(2027, 1, 2, 1, 30, 0, "Asia/Tokyo");

    EXPECT_THROW(parse("2027-01-01 25:30:00", "Asia/Tokyo"), PendulumException);
    EXPECT_THROW(parse("2027-01-01 24:00:00"), PendulumException);

    EXPECT_THAT(parse("2027-01-01 25:30:00", "Asia/Tokyo", allow), want);
    EXPECT_THAT(parse("2027-01-01T25:30:00+09:00", allow), want);
    EXPECT_THAT(parse("2027-01-01 25:30:00", allow), DateTime(2027, 1, 2, 1, 30, 0));
    EXPECT_THAT(parse("2027-01-01 01:30:00", allow), DateTime(2027, 1, 1, 1, 30, 0));

    EXPECT_THAT(from_format("2027-01-01 25:30", "%Y-%m-%d %H:%M", "Asia/Tokyo", allow), want);
    EXPECT_THAT(from_format("2027-01-01 25:30", "%Y-%m-%d %R", "Asia/Tokyo", allow), want);
    EXPECT_THAT(from_format("2027-01-01 48:00:00", "%F %T", allow), DateTime(2027, 1, 3));

    EXPECT_THROW(parse("2027-01-01 25:60:00", allow), PendulumException);
    EXPECT_THROW(parse("2027-02-29 25:30:00", allow), PendulumException);
}

TEST(Parser, InvalidDateTimeWithFormat) {
    EXPECT_THROW(from_format("2023-02-30", "%Y-%m-%d"), PendulumException);
    EXPECT_THROW(from_format("2023-13-01", "%Y-%m-%d"), PendulumException);
    EXPECT_THROW(from_format("2023-01-01 25:00:00", "%Y-%m-%d %H:%M:%S"), PendulumException);
    EXPECT_THROW(from_format("2023-01-01 00:61:00", "%Y-%m-%d %H:%M:%S"), PendulumException);
    EXPECT_THROW(from_format("2023-01-01 00:00:61", "%Y-%m-%d %H:%M:%S"), PendulumException);
    EXPECT_THROW(from_format("not-a-date", "%Y-%m-%d"), PendulumException);
}

}  // namespace pendulum
