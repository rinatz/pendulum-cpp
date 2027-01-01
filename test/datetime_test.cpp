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

#include <map>
#include <unordered_map>

#include "pendulum/datetime.h"
#include "pendulum/exceptions.h"
#include "pendulum/helpers.h"

namespace pendulum {

TEST(DateTime, Instantiation1) {
    DateTime dt;

    EXPECT_THAT(dt.year(), 1970);
    EXPECT_THAT(dt.month(), 1);
    EXPECT_THAT(dt.day(), 1);
    EXPECT_THAT(dt.hour(), 0);
    EXPECT_THAT(dt.minute(), 0);
    EXPECT_THAT(dt.second(), 0);
    EXPECT_THAT(dt.timezone_name(), "UTC");
    EXPECT_THAT(dt, DateTime::epoch());
}

TEST(DateTime, Instantiation2) {
    DateTime dt(2020, 4, 3, "Asia/Tokyo");

    EXPECT_THAT(dt.year(), 2020);
    EXPECT_THAT(dt.month(), 4);
    EXPECT_THAT(dt.day(), 3);
    EXPECT_THAT(dt.hour(), 0);
    EXPECT_THAT(dt.minute(), 0);
    EXPECT_THAT(dt.second(), 0);
    EXPECT_THAT(dt.timezone_name(), "Asia/Tokyo");
}

TEST(DateTime, Instantiation3) {
    DateTime dt(2020, 4, 3, 15, 30, 10, "Asia/Tokyo");

    EXPECT_THAT(dt.year(), 2020);
    EXPECT_THAT(dt.month(), 4);
    EXPECT_THAT(dt.day(), 3);
    EXPECT_THAT(dt.hour(), 15);
    EXPECT_THAT(dt.minute(), 30);
    EXPECT_THAT(dt.second(), 10);
    EXPECT_THAT(dt.timezone_name(), "Asia/Tokyo");
}

TEST(DateTime, Instantiation4) {
    DateTime dt(Date(2020, 4, 3), "Asia/Tokyo");

    EXPECT_THAT(dt.year(), 2020);
    EXPECT_THAT(dt.month(), 4);
    EXPECT_THAT(dt.day(), 3);
    EXPECT_THAT(dt.hour(), 0);
    EXPECT_THAT(dt.minute(), 0);
    EXPECT_THAT(dt.second(), 0);
    EXPECT_THAT(dt.timezone_name(), "Asia/Tokyo");
}

TEST(DateTime, InvalidDateTime) {
    EXPECT_THROW(DateTime(2020, 2, 30, "UTC"), InvalidDateTime);
    EXPECT_THROW(DateTime(2020, 13, 1, "UTC"), InvalidDateTime);
    EXPECT_THROW(DateTime(2020, 0, 1, "UTC"), InvalidDateTime);
    EXPECT_THROW(DateTime(2020, 1, 0, "UTC"), InvalidDateTime);
    EXPECT_THROW(DateTime(2020, 1, 1, 25, 0, 0, "UTC"), InvalidDateTime);
    EXPECT_THROW(DateTime(2020, 1, 1, 0, 60, 0, "UTC"), InvalidDateTime);
    EXPECT_THROW(DateTime(2020, 1, 1, 0, 0, 60, "UTC"), InvalidDateTime);
}

TEST(DateTime, InvalidDateTimeFluentHelpers) {
    const DateTime dt(2020, 5, 31, 15, 30, 10, "Asia/Tokyo");

    EXPECT_THROW(dt.month(6), InvalidDateTime);
    EXPECT_THROW(dt.day(32), InvalidDateTime);
    EXPECT_THROW(dt.on(2021, 6, 31), InvalidDateTime);
    EXPECT_THROW(DateTime(2020, 2, 29).year(2021), InvalidDateTime);
    EXPECT_THROW(dt.hour(24), InvalidDateTime);
    EXPECT_THROW(dt.minute(60), InvalidDateTime);
    EXPECT_THROW(dt.second(-1), InvalidDateTime);
    EXPECT_THROW(dt.at(25, 0, 0), InvalidDateTime);
}

TEST(DateTime, AtWithOverflow) {
    const DateTime dt(2020, 12, 31, 9, 0, 0, "Asia/Tokyo");

    EXPECT_THROW(dt.at(25, 30, 0), InvalidDateTime);
    EXPECT_THROW(dt.at(25, 30, 0, Overflow(false)), InvalidDateTime);

    EXPECT_THAT(dt.at(23, 30, 0, Overflow(true)), dt.at(23, 30, 0));
    EXPECT_THAT(dt.at(24, 0, 0, Overflow(true)), DateTime(2021, 1, 1, "Asia/Tokyo"));
    EXPECT_THAT(dt.at(25, 30, 0, Overflow(true)), DateTime(2021, 1, 1, 1, 30, 0, "Asia/Tokyo"));
    EXPECT_THAT(dt.at(49, 0, 0, Overflow(true)), DateTime(2021, 1, 2, 1, 0, 0, "Asia/Tokyo"));

    // Only hours may overflow
    EXPECT_THROW(dt.at(-1, 0, 0, Overflow(true)), InvalidDateTime);
    EXPECT_THROW(dt.at(25, 60, 0, Overflow(true)), InvalidDateTime);
    EXPECT_THROW(dt.at(25, 0, 60, Overflow(true)), InvalidDateTime);
}

TEST(DateTime, AddMonthsClampsToEndOfMonth) {
    const DateTime dt(2020, 5, 31, 15, 30, 10, "Asia/Tokyo");

    EXPECT_THAT(dt.add_months(1), DateTime(2020, 6, 30, 15, 30, 10, "Asia/Tokyo"));
    EXPECT_THAT(dt.subtract_months(3), DateTime(2020, 2, 29, 15, 30, 10, "Asia/Tokyo"));
    EXPECT_THAT(DateTime(2020, 2, 29).add_years(1), DateTime(2021, 2, 28));
}

TEST(DateTime, AddTimeCarriesOver) {
    const DateTime dt(2020, 12, 31, 23, 59, 59);

    EXPECT_THAT(dt.add_seconds(1), DateTime(2021, 1, 1));
    EXPECT_THAT(dt.add_hours(25), DateTime(2021, 1, 2, 0, 59, 59));
}

TEST(DateTime, EndOfMonthForEveryMonth) {
    const int days[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    for (int m = 1; m <= 12; ++m) {
        EXPECT_THAT(DateTime(2020, m, 5).end_of("month"),
                    DateTime(2020, m, days[m - 1], 23, 59, 59));
    }
}

TEST(DateTime, FractionalOffsetHours) {
    EXPECT_DOUBLE_EQ(DateTime(2020, 1, 1, "Asia/Kolkata").offset_hours(), 5.5);
    EXPECT_DOUBLE_EQ(DateTime(2020, 1, 1, "America/St_Johns").offset_hours(), -3.5);
}

TEST(DateTime, TmFields) {
    std::tm tm{};

    DateTime(2020, 1, 1).mkgmtime(&tm);
    EXPECT_THAT(tm.tm_yday, 0);

    // tm holds UTC, so the DST flag of the original timezone must not leak
    DateTime(2020, 7, 1, 12, 0, 0, "Europe/Paris").mkgmtime(&tm);
    EXPECT_THAT(tm.tm_isdst, 0);

    const DateTime dt(2020, 7, 1, 12, 0, 0, "Europe/Paris");
    EXPECT_THAT(dt.mktime(&tm), dt.timestamp());
}

TEST(DateTime, InvalidTimezone) { EXPECT_THROW(DateTime(2020, 4, 3, "invalid"), InvalidTimezone); }

TEST(DateTime, Attributes) {
    DateTime dt(2020, 4, 3, 15, 30, 10, "America/New_York");

    EXPECT_THAT(dt.date(), Date(2020, 4, 3));
    EXPECT_THAT(dt.day_of_week(), kFriday);
    EXPECT_THAT(dt.day_of_week(), 5);
    EXPECT_THAT(dt.day_of_year(), 94);
    EXPECT_THAT(dt.week_of_month(), 1);

    EXPECT_THAT(dt.is_leap_year(), true);
    EXPECT_THAT(dt.year(2021).is_leap_year(), false);
    EXPECT_THAT(dt.year(2024).is_leap_year(), true);
    EXPECT_TRUE(dt.is_dst());
    EXPECT_FALSE(dt.is_local());
    EXPECT_FALSE(dt.is_utc());

    EXPECT_THAT(dt.offset(), -14400);
    EXPECT_THAT(dt.offset_hours(), -4.0);

    EXPECT_THAT(dt.timestamp(), 1585942210);
    EXPECT_THAT(DateTime::epoch().timestamp(), 0);
}

TEST(DateTime, Dst) {
    // In timezone
    DateTime dt(2017, 3, 26, 1, 30, 0, "Europe/Paris");
    EXPECT_EQ(1, dt.offset_hours());

    dt = dt.add_hours(1);
    EXPECT_EQ(DateTime(2017, 3, 26, 3, 30, 0, "Europe/Paris"), dt);
    EXPECT_EQ(2, dt.offset_hours());

    // In timezone from UTC
    dt = DateTime(2013, 3, 31, 2, 30, 0, "Europe/Paris");
    EXPECT_EQ(DateTime(2013, 3, 31, 3, 30, 0, "Europe/Paris"), dt.in_timezone("Europe/Paris"));
}

TEST(DateTime, DstSkippedTime) {
    // 02:00-03:00 does not exist
    const DateTime dt(2017, 3, 26, 2, 30, 0, "Europe/Paris");

    EXPECT_THAT(dt.to_iso8601_string(), "2017-03-26T03:30:00+02:00");
    EXPECT_THAT(dt.hour(), 3);

    EXPECT_THAT(DateTime(2017, 3, 25, 2, 30, 0, "Europe/Paris").add_days(1), dt);
    EXPECT_THAT(dt.subtract_hours(1).to_iso8601_string(), "2017-03-26T01:30:00+01:00");

    // The day of the skipped time does not affect the next day
    EXPECT_THAT(dt.on(2017, 3, 25).at(26, 30, 0, Overflow(true)), dt);
    EXPECT_THAT(dt.at(26, 30, 0, Overflow(true)).to_iso8601_string(), "2017-03-27T02:30:00+02:00");
}

TEST(DateTime, DstRepeatedTime) {
    // 02:00-03:00 occurs twice
    const DateTime first(2017, 10, 29, 2, 30, 0, "Europe/Paris");
    const auto& second = first.add_hours(1);

    EXPECT_THAT(first.to_iso8601_string(), "2017-10-29T02:30:00+02:00");
    EXPECT_THAT(second.to_iso8601_string(), "2017-10-29T02:30:00+01:00");
    EXPECT_THAT(second.timestamp() - first.timestamp(), 3600);

    EXPECT_THAT(second.in_timezone("UTC").in_timezone("Europe/Paris"), second);
    EXPECT_THAT(second.minute(45).to_iso8601_string(), "2017-10-29T02:45:00+01:00");
    EXPECT_THAT(second.start_of("hour").to_iso8601_string(), "2017-10-29T02:00:00+01:00");
    EXPECT_THAT(second.end_of("hour").to_iso8601_string(), "2017-10-29T02:59:59+01:00");
}

TEST(DateTime, DstAfter2037) {
    EXPECT_THAT(DateTime(2040, 7, 1, "America/New_York").offset(), -14400);
    EXPECT_THAT(DateTime(2040, 1, 1, "America/New_York").offset(), -18000);
}

TEST(DateTime, TimestampOfDistantYears) {
    EXPECT_THAT(DateTime(2300, 1, 1).timestamp(), 10413792000);
    EXPECT_THAT(DateTime(1600, 1, 1).timestamp(), -11676096000);

    EXPECT_THAT(from_timestamp(10413792000), DateTime(2300, 1, 1));
    EXPECT_THAT(from_timestamp(-11676096000), DateTime(1600, 1, 1));
}

TEST(DateTime, Timezone) {
    DateTime dt(2017, 1, 1, 12, 34, 56, "Europe/Paris");
    EXPECT_EQ("Europe/Paris", dt.timezone_name());

    dt = dt.in_timezone("Asia/Tokyo");
    EXPECT_EQ(DateTime(2017, 1, 1, 20, 34, 56, "Asia/Tokyo"), dt);
    EXPECT_EQ("Asia/Tokyo", dt.timezone_name());
}

TEST(DateTime, LocalTimezone) {
    DateTime dt(2020, 4, 3, 15, 0, 0, "local");

    // The name depends on the OS. The Localtime test checks that it is the time zone of the OS.
    EXPECT_TRUE(dt.is_local());
}

#ifdef _WIN32
// Run this alone without TZDIR, because cctz keeps the time zones that it has loaded
TEST(DateTime, NoTimezoneDatabase) {
    size_t size = 0;
    getenv_s(&size, nullptr, 0, "TZDIR");

    if (size > 0) {
        GTEST_SKIP() << "TZDIR is set";
    }

    EXPECT_THROW(now(), InvalidTimezone);
    EXPECT_THROW(today(), InvalidTimezone);
    EXPECT_THROW(local(2020, 4, 3), InvalidTimezone);
    EXPECT_THROW(DateTime(2020, 4, 3, "Asia/Tokyo"), InvalidTimezone);

    EXPECT_TRUE(now("UTC").is_utc());
    EXPECT_TRUE(DateTime(2020, 4, 3).is_past());
}
#endif  // _WIN32

TEST(DateTime, Localtime) {
    time_t timestamp = std::time(nullptr);
    const auto* want = std::localtime(&timestamp);
    const auto& dt = from_localtime(*want);

    // Fails if "local" is not the time zone of the OS
    EXPECT_THAT(dt.timestamp(), timestamp);

    std::tm got{};

    EXPECT_THAT(dt.mktime(&got), timestamp);
    EXPECT_THAT(got.tm_sec, want->tm_sec);
    EXPECT_THAT(got.tm_hour, want->tm_hour);
    EXPECT_THAT(got.tm_min, want->tm_min);
    EXPECT_THAT(got.tm_mday, want->tm_mday);
    EXPECT_THAT(got.tm_mon, want->tm_mon);
    EXPECT_THAT(got.tm_year, want->tm_year);
    EXPECT_THAT(got.tm_isdst, want->tm_isdst);

#ifdef _DEFAULT_SOURCE
    EXPECT_THAT(got.tm_gmtoff, want->tm_gmtoff);
    EXPECT_THAT(got.tm_zone, testing::StrEq(want->tm_zone));
#endif  // _DEFAULT_SOURCE
}

TEST(DateTime, Gmtime) {
    time_t timestamp = std::time(nullptr);
    const auto* want = std::gmtime(&timestamp);
    const auto& dt = from_gmtime(*want);

    std::tm got{};

    EXPECT_THAT(dt.mkgmtime(&got), timestamp);
    EXPECT_THAT(got.tm_sec, want->tm_sec);
    EXPECT_THAT(got.tm_hour, want->tm_hour);
    EXPECT_THAT(got.tm_min, want->tm_min);
    EXPECT_THAT(got.tm_mday, want->tm_mday);
    EXPECT_THAT(got.tm_mon, want->tm_mon);
    EXPECT_THAT(got.tm_year, want->tm_year);
    EXPECT_THAT(got.tm_isdst, want->tm_isdst);

#ifdef _DEFAULT_SOURCE
    EXPECT_THAT(got.tm_gmtoff, want->tm_gmtoff);
    EXPECT_THAT(got.tm_zone, testing::StrEq(want->tm_zone));
#endif  // _DEFAULT_SOURCE
}

TEST(DateTime, FluentHelpers) {
    DateTime dt(2020, 4, 3, "Asia/Tokyo");

    EXPECT_THAT(dt.year(2021), DateTime(2021, 4, 3, "Asia/Tokyo"));
    EXPECT_THAT(dt.month(5), DateTime(2020, 5, 3, "Asia/Tokyo"));
    EXPECT_THAT(dt.day(10), DateTime(2020, 4, 10, "Asia/Tokyo"));
    EXPECT_THAT(dt.hour(15), DateTime(2020, 4, 3, 15, 0, 0, "Asia/Tokyo"));
    EXPECT_THAT(dt.minute(30), DateTime(2020, 4, 3, 0, 30, 0, "Asia/Tokyo"));
    EXPECT_THAT(dt.second(10), DateTime(2020, 4, 3, 0, 0, 10, "Asia/Tokyo"));

    EXPECT_THAT(dt.on(2021, 12, 25), DateTime(2021, 12, 25, "Asia/Tokyo"));
    EXPECT_THAT(dt.at(15, 30, 10), DateTime(2020, 4, 3, 15, 30, 10, "Asia/Tokyo"));
    EXPECT_THAT(dt.timezone("Pacific/Honolulu"), DateTime(2020, 4, 3, "Pacific/Honolulu"));
    EXPECT_THAT(dt.on(2021, 12, 25).at(15, 30, 10).timezone("Pacific/Honolulu"),
                DateTime(2021, 12, 25, 15, 30, 10, "Pacific/Honolulu"));

    EXPECT_THAT(dt.offset(-14400), DateTime(2020, 4, 3, "America/New_York"));
    EXPECT_THAT(dt.offset_hours(-4), DateTime(2020, 4, 3, "America/New_York"));
    EXPECT_THAT(dt.offset_hours(8, 45), DateTime(2020, 4, 3, "Australia/Eucla"));
}

TEST(DateTime, StringFormatting) {
    DateTime dt(2020, 4, 3, 15, 10, 25, "Asia/Tokyo");

    EXPECT_THAT(dt.to_date_string(), "2020-04-03");
    EXPECT_THAT(dt.to_datetime_string(), "2020-04-03 15:10:25");
    EXPECT_THAT(dt.to_iso8601_string(), "2020-04-03T15:10:25+09:00");
    EXPECT_THAT(dt.format("I was born at %H:%M on %d/%m %Y."),
                "I was born at 15:10 on 03/04 2020.");
}

TEST(DateTime, Addition) {
    DateTime dt(2020, 4, 3, 15, 0, 0, "local");

    EXPECT_THAT(dt.add_years(3), DateTime(2023, 4, 3, 15, 0, 0, "local"));
    EXPECT_THAT(dt.add_months(2), DateTime(2020, 6, 3, 15, 0, 0, "local"));
    EXPECT_THAT(dt.add_days(30), DateTime(2020, 5, 3, 15, 0, 0, "local"));

    EXPECT_THAT(dt.add_hours(-24), DateTime(2020, 4, 2, 15, 0, 0, "local"));
    EXPECT_THAT(dt.add_minutes(30), DateTime(2020, 4, 3, 15, 30, 0, "local"));
    EXPECT_THAT(dt.add_seconds(-3600), DateTime(2020, 4, 3, 14, 0, 0, "local"));

    EXPECT_THAT(dt.add_date(1, 2, 3), DateTime(2021, 6, 6, 15, 0, 0, "local"));
    EXPECT_THAT(dt.add_time(-24, 10, 1), DateTime(2020, 4, 2, 15, 10, 1, "local"));
}

TEST(DateTime, Subtraction) {
    DateTime dt(2020, 10, 9, 15, 30, 0, "local");

    EXPECT_THAT(dt.subtract_years(3), DateTime(2017, 10, 9, 15, 30, 0, "local"));
    EXPECT_THAT(dt.subtract_months(2), DateTime(2020, 8, 9, 15, 30, 0, "local"));
    EXPECT_THAT(dt.subtract_days(30), DateTime(2020, 9, 9, 15, 30, 0, "local"));

    EXPECT_THAT(dt.subtract_hours(24), DateTime(2020, 10, 8, 15, 30, 0, "local"));
    EXPECT_THAT(dt.subtract_minutes(30), DateTime(2020, 10, 9, 15, 0, 0, "local"));
    EXPECT_THAT(dt.subtract_seconds(3600), DateTime(2020, 10, 9, 14, 30, 0, "local"));

    EXPECT_THAT(dt.subtract_date(1, 2, 3), DateTime(2019, 8, 6, 15, 30, 0, "local"));
    EXPECT_THAT(dt.subtract_time(24, 10, 1), DateTime(2020, 10, 8, 15, 19, 59, "local"));
}

TEST(DateTime, Modifiers) {
    DateTime dt(2020, 4, 3, 15, 0, 0, "local");
    const auto keep_time = KeepTime(true);

    EXPECT_THAT(dt.next(), DateTime(2020, 4, 10, "local"));
    EXPECT_THAT(dt.next(keep_time), DateTime(2020, 4, 10, 15, 0, 0, "local"));
    EXPECT_THAT(dt.next(KeepTime(false)), dt.next());
    EXPECT_THAT(dt.next(kFriday), DateTime(2020, 4, 10, "local"));
    EXPECT_THAT(dt.next(kMonday, keep_time), DateTime(2020, 4, 6, 15, 0, 0, "local"));

    EXPECT_THAT(dt.previous(), DateTime(2020, 3, 27, "local"));
    EXPECT_THAT(dt.previous(keep_time), DateTime(2020, 3, 27, 15, 0, 0, "local"));
    EXPECT_THAT(dt.previous(kFriday), DateTime(2020, 3, 27, "local"));
    EXPECT_THAT(dt.previous(kMonday, keep_time), DateTime(2020, 3, 30, 15, 0, 0, "local"));

    EXPECT_THAT(dt.start_of("year"), DateTime(2020, 1, 1, "local"));
    EXPECT_THAT(dt.start_of("month"), DateTime(2020, 4, 1, "local"));
    EXPECT_THAT(dt.start_of("day"), DateTime(2020, 4, 3, "local"));
    EXPECT_THAT(dt.minute(20).start_of("hour"), DateTime(2020, 4, 3, 15, 0, 0, "local"));
    EXPECT_THAT(dt.minute(20).second(30).start_of("minute"),
                DateTime(2020, 4, 3, 15, 20, 0, "local"));
    EXPECT_THAT(dt.start_of("week"), DateTime(2020, 3, 30, "local"));

    EXPECT_THAT(dt.end_of("year"), DateTime(2020, 12, 31, 23, 59, 59, "local"));
    EXPECT_THAT(dt.end_of("month"), DateTime(2020, 4, 30, 23, 59, 59, "local"));
    EXPECT_THAT(dt.month(2).end_of("month"), DateTime(2020, 2, 29, 23, 59, 59, "local"));
    EXPECT_THAT(dt.end_of("day"), DateTime(2020, 4, 3, 23, 59, 59, "local"));
    EXPECT_THAT(dt.end_of("week"), DateTime(2020, 4, 5, 23, 59, 59, "local"));
    EXPECT_THAT(dt.day(13).end_of("week"), DateTime(2020, 4, 19, 23, 59, 59, "local"));
    EXPECT_THAT(dt.end_of("hour"), DateTime(2020, 4, 3, 15, 59, 59, "local"));
    EXPECT_THAT(dt.end_of("minute"), DateTime(2020, 4, 3, 15, 0, 59, "local"));

    EXPECT_THAT(dt.timezone("Asia/Tokyo").in_timezone("America/New_York"),
                DateTime(2020, 4, 3, 2, 0, 0, "America/New_York"));
    EXPECT_THAT(dt.timezone("Asia/Tokyo").in_offset(-14400),
                DateTime(2020, 4, 3, 2, 0, 0, "America/New_York"));
    EXPECT_THAT(dt.timezone("Asia/Tokyo").in_offset_hours(-4),
                DateTime(2020, 4, 3, 2, 0, 0, "America/New_York"));
    EXPECT_THAT(dt.timezone("Asia/Tokyo").in_offset_hours(8, 45),
                DateTime(2020, 4, 3, 14, 45, 0, "Australia/Eucla"));
}

TEST(DateTime, Map) {
    std::map<DateTime, int> map{
            {DateTime(), 1},
    };

    EXPECT_THAT(map[DateTime()], 1);
}

TEST(DateTime, UnorderedMap) {
    std::unordered_map<DateTime, int> map{
            {DateTime(), 1},
    };

    EXPECT_THAT(map[DateTime()], 1);
}

TEST(DateTime, Quarter) {
    EXPECT_THAT(DateTime(2020, 3, 31, 23, 59, 59).quarter(), 1);
    EXPECT_THAT(DateTime(2020, 4, 1).quarter(), 2);
}

TEST(DateTime, IsSameDay) {
    const DateTime dt(2020, 4, 3, 21, 54, 13, "Asia/Tokyo");

    EXPECT_TRUE(dt.is_same_day(DateTime(2020, 4, 3, "Asia/Tokyo")));
    EXPECT_FALSE(dt.is_same_day(DateTime(2020, 4, 4, "Asia/Tokyo")));
    EXPECT_FALSE(dt.is_same_day(DateTime(2021, 4, 3, "Asia/Tokyo")));

    // 2020-04-03T23:00:00Z is the next day in Tokyo
    const DateTime utc(2020, 4, 3, 23);
    EXPECT_TRUE(dt.is_same_day(utc));
    EXPECT_FALSE(dt.is_same_day(utc.in_timezone("Asia/Tokyo")));
}

TEST(DateTime, FirstLastAndNthOf) {
    const DateTime dt(2020, 4, 3, 15, 0, 0, "Asia/Tokyo");

    EXPECT_THAT(dt.first_of("month"), DateTime(2020, 4, 1, "Asia/Tokyo"));
    EXPECT_THAT(dt.first_of("month", kMonday), DateTime(2020, 4, 6, "Asia/Tokyo"));
    EXPECT_THAT(dt.last_of("quarter"), DateTime(2020, 6, 30, "Asia/Tokyo"));
    EXPECT_THAT(dt.last_of("month", kFriday), DateTime(2020, 4, 24, "Asia/Tokyo"));
    EXPECT_THAT(dt.nth_of("month", 2, kMonday), DateTime(2020, 4, 13, "Asia/Tokyo"));

    EXPECT_THAT(dt.first_of("month").timezone_name(), "Asia/Tokyo");
    EXPECT_THROW(dt.nth_of("month", 5, kMonday), InvalidDateTime);
}

}  // namespace pendulum
