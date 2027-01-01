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

#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

#include "pendulum/datetime.h"
#include "pendulum/period.h"

namespace pendulum {

using testing::ElementsAre;

TEST(Period, Attributes) {
    DateTime start(2020, 1, 1);
    DateTime stop(2030, 1, 1);
    Period period(start, stop);

    EXPECT_THAT(period.in_weeks(), 521);
    EXPECT_THAT(period.in_days(), 3653);
    EXPECT_THAT(period.in_hours(), 87672);
    EXPECT_THAT(period.in_minutes(), 5260320);
    EXPECT_THAT(period.in_seconds(), 315619200);
}

TEST(Period, RangeYears) {
    DateTime start(2020, 1, 1);
    DateTime stop(2024, 12, 31);
    Period period(start, stop);

    std::vector<DateTime> years;

    for (const auto& dt : period.range("years")) {
        years.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(years, ElementsAre(
        DateTime(2020, 1, 1),
        DateTime(2021, 1, 1),
        DateTime(2022, 1, 1),
        DateTime(2023, 1, 1),
        DateTime(2024, 1, 1)
    ));
    // clang-format on
}

TEST(Period, RangeMonths) {
    DateTime start(2020, 1, 5);
    DateTime stop(2020, 5, 1);
    Period period(start, stop);

    std::vector<DateTime> months;

    for (const auto& dt : period.range("months")) {
        months.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(months, ElementsAre(
        DateTime(2020, 1, 5),
        DateTime(2020, 2, 5),
        DateTime(2020, 3, 5),
        DateTime(2020, 4, 5)
    ));
    // clang-format on
}

TEST(Period, RangeDays1) {
    DateTime start(2020, 1, 1, 3);
    DateTime stop(2020, 1, 1, 5);
    Period period(start, stop);

    std::vector<DateTime> days;

    for (const auto& dt : period) {
        days.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(days, ElementsAre(
        DateTime(2020, 1, 1, 3)
    ));
    // clang-format on
}

TEST(Period, RangeDays2) {
    DateTime start(2020, 1, 1);
    DateTime stop(2020, 1, 5);
    Period period(start, stop);

    std::vector<DateTime> days;

    for (const auto& dt : period.range("days")) {
        days.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(days, ElementsAre(
        DateTime(2020, 1, 1),
        DateTime(2020, 1, 2),
        DateTime(2020, 1, 3),
        DateTime(2020, 1, 4),
        DateTime(2020, 1, 5)
    ));
    // clang-format on
}

TEST(Period, RangeHours) {
    DateTime start(2020, 1, 1, 0, 5);
    DateTime stop(2020, 1, 1, 5);
    Period period(start, stop);

    std::vector<DateTime> hours;

    for (const auto& dt : period.range("hours")) {
        hours.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(hours, ElementsAre(
        DateTime(2020, 1, 1, 0, 5),
        DateTime(2020, 1, 1, 1, 5),
        DateTime(2020, 1, 1, 2, 5),
        DateTime(2020, 1, 1, 3, 5),
        DateTime(2020, 1, 1, 4, 5)
    ));
    // clang-format on
}

TEST(Period, RangeMinutes) {
    DateTime start(2020, 1, 1, 0, 1, 5);
    DateTime stop(2020, 1, 1, 0, 5);
    Period period(start, stop);

    std::vector<DateTime> minutes;

    for (const auto& dt : period.range("minutes")) {
        minutes.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(minutes, ElementsAre(
        DateTime(2020, 1, 1, 0, 1, 5),
        DateTime(2020, 1, 1, 0, 2, 5),
        DateTime(2020, 1, 1, 0, 3, 5),
        DateTime(2020, 1, 1, 0, 4, 5)
    ));
    // clang-format on
}

TEST(Period, RangeSeconds) {
    DateTime start(2020, 1, 1, 0, 0, 1);
    DateTime stop(2020, 1, 1, 0, 0, 5);
    Period period(start, stop);

    std::vector<DateTime> seconds;

    for (const auto& dt : period.range("seconds")) {
        seconds.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(seconds, ElementsAre(
        DateTime(2020, 1, 1, 0, 0, 1),
        DateTime(2020, 1, 1, 0, 0, 2),
        DateTime(2020, 1, 1, 0, 0, 3),
        DateTime(2020, 1, 1, 0, 0, 4),
        DateTime(2020, 1, 1, 0, 0, 5)
    ));
    // clang-format on
}

TEST(Period, Absolute) {
    DateTime start(2020, 12, 31);
    DateTime stop(2020, 1, 1);
    const auto absolute = true;
    Period period(start, stop, absolute);

    EXPECT_THAT(period.start(), stop);
    EXPECT_THAT(period.stop(), start);
}

TEST(Period, Inverse) {
    DateTime start(2020, 12, 31);
    DateTime stop(2020, 12, 26);
    Period period(start, stop);

    EXPECT_THAT(period.start(), start);
    EXPECT_THAT(period.stop(), stop);

    std::vector<DateTime> days;

    for (const auto& dt : period.range("days", 2)) {
        days.push_back(dt);
    }

    // clang-format off
    EXPECT_THAT(days, ElementsAre(
        DateTime(2020, 12, 31),
        DateTime(2020, 12, 29),
        DateTime(2020, 12, 27)
    ));
    // clang-format on
}

TEST(Period, UnorderedMap) {
    std::unordered_map<Period, int> map{
            {Period(), 1},
    };

    EXPECT_THAT(map[Period()], 1);
}

TEST(Period, Contains) {
    auto start = DateTime(2022, 1, 10);
    auto stop = DateTime(2022, 1, 20);
    auto period = Period(start, stop);

    EXPECT_TRUE(period.contains(DateTime(2022, 1, 15)));
    EXPECT_TRUE(period.contains(start));
    EXPECT_TRUE(period.contains(stop));
    EXPECT_FALSE(period.contains(DateTime(2022, 1, 9)));
    EXPECT_FALSE(period.contains(DateTime(2022, 1, 21)));

    // Test with inverted period
    auto inverted_period = Period(stop, start);
    EXPECT_FALSE(inverted_period.contains(DateTime(2022, 1, 15)));
}

TEST(Period, RangeInvalidUnit) {
    auto period = Period(DateTime(2022, 1, 1), DateTime(2022, 1, 2));
    EXPECT_THROW(period.range("invalid_unit"), InvalidUnit);
}

TEST(Period, InvertedPeriodCalculations) {
    auto start = DateTime(2022, 1, 20);
    auto stop = DateTime(2022, 1, 10);
    auto period = Period(start, stop);

    EXPECT_EQ(-10 * 24 * 60 * 60, period.in_seconds());
    EXPECT_EQ(-10 * 24 * 60, period.in_minutes());
    EXPECT_EQ(-10 * 24, period.in_hours());
    EXPECT_EQ(-10, period.in_days());
    EXPECT_EQ(-1, period.in_weeks());
    EXPECT_EQ(-3, period.remaining_days());
}

TEST(Period, LongPeriod) {
    const Period period(DateTime(1970, 1, 1), DateTime(2300, 1, 1));

    EXPECT_THAT(period.in_seconds(), 10413792000);
    EXPECT_THAT(period.in_minutes(), 173563200);
    EXPECT_THAT(period.in_hours(), 2892720);
    EXPECT_THAT(period.in_days(), 120530);
    EXPECT_THAT(period.in_weeks(), 17218);

    EXPECT_THAT(Period(period.stop(), period.start()).in_seconds(), -10413792000);
}

TEST(Period, RangeFromEndOfMonth) {
    std::vector<std::string> dates;

    for (const auto& dt : Period(DateTime(2020, 1, 31), DateTime(2020, 5, 31)).range("months")) {
        dates.push_back(dt.to_date_string());
    }

    EXPECT_THAT(dates, testing::ElementsAre("2020-01-31", "2020-02-29", "2020-03-31", "2020-04-30",
                                            "2020-05-31"));
}

TEST(Period, RangeAcrossDst) {
    const DateTime start(2017, 3, 25, 2, 30, 0, "Europe/Paris");
    std::vector<std::string> days, hours;

    for (const auto& dt : Period(start, start.add_days(2)).range("days")) {
        days.push_back(dt.to_iso8601_string());
    }

    EXPECT_THAT(days, testing::ElementsAre("2017-03-25T02:30:00+01:00", "2017-03-26T03:30:00+02:00",
                                           "2017-03-27T02:30:00+02:00"));

    for (const auto& dt :
         Period(start.add_days(1), start.add_days(1).add_hours(-2)).range("hours")) {
        hours.push_back(dt.to_iso8601_string());
    }

    EXPECT_THAT(hours,
                testing::ElementsAre("2017-03-26T03:30:00+02:00", "2017-03-26T01:30:00+01:00",
                                     "2017-03-26T00:30:00+01:00"));
}

TEST(Period, InDaysAcrossClockChange) {
    const std::string tz = "Europe/Paris";

    // 23 hours
    EXPECT_THAT(Period(DateTime(2017, 3, 25, 12, 0, 0, tz), DateTime(2017, 3, 26, 12, 0, 0, tz))
                        .in_days(),
                1);
    EXPECT_THAT(Period(DateTime(2017, 3, 25, 12, 0, 0, tz), DateTime(2017, 3, 26, 11, 59, 59, tz))
                        .in_days(),
                0);
    EXPECT_THAT(Period(DateTime(2017, 3, 26, 12, 0, 0, tz), DateTime(2017, 3, 25, 12, 0, 0, tz))
                        .in_days(),
                -1);

    // 24 hours, but not a full day of 25 hours
    EXPECT_THAT(Period(DateTime(2017, 10, 28, 12, 0, 0, tz), DateTime(2017, 10, 29, 11, 0, 0, tz))
                        .in_days(),
                0);
    EXPECT_THAT(Period(DateTime(2017, 10, 28, 12, 0, 0, tz), DateTime(2017, 10, 29, 12, 0, 0, tz))
                        .in_days(),
                1);

    const auto& week = Period(DateTime(2017, 3, 20, tz), DateTime(2017, 3, 27, tz));
    EXPECT_THAT(week.in_days(), 7);
    EXPECT_THAT(week.in_weeks(), 1);
    EXPECT_THAT(week.remaining_days(), 0);
    EXPECT_THAT(week.in_hours(), 167);
}

TEST(Period, InDaysBetweenTimezones) {
    // The stop is 12:00 in Paris
    const auto& p = Period(DateTime(2017, 3, 25, 12, 0, 0, "Europe/Paris"),
                           DateTime(2017, 3, 26, 10, 0, 0, "UTC"));
    EXPECT_THAT(p.in_days(), 1);
}

TEST(Period, InMonths) {
    const auto in_months = [](const DateTime& start, const DateTime& stop) {
        return Period(start, stop).in_months();
    };

    EXPECT_THAT(in_months(DateTime(2020, 1, 15), DateTime(2020, 1, 15)), 0);
    EXPECT_THAT(in_months(DateTime(2020, 1, 15), DateTime(2020, 2, 14, 23, 59, 59)), 0);
    EXPECT_THAT(in_months(DateTime(2020, 1, 15), DateTime(2020, 2, 15)), 1);
    EXPECT_THAT(in_months(DateTime(2020, 11, 15), DateTime(2021, 2, 20)), 3);

    // The end of a shorter month
    EXPECT_THAT(in_months(DateTime(2020, 1, 31), DateTime(2020, 2, 28)), 0);
    EXPECT_THAT(in_months(DateTime(2020, 1, 31), DateTime(2020, 2, 29)), 1);
    EXPECT_THAT(in_months(DateTime(2020, 1, 31), DateTime(2020, 4, 30)), 3);

    EXPECT_THAT(in_months(DateTime(2020, 2, 15), DateTime(2020, 1, 16)), 0);
    EXPECT_THAT(in_months(DateTime(2020, 2, 15), DateTime(2020, 1, 15)), -1);
    EXPECT_THAT(Period(DateTime(2020, 2, 15), DateTime(2020, 1, 15), true).in_months(), 1);
}

TEST(Period, InMonthsBetweenTimezones) {
    // The stop is 2020-02-01T00:00:00+09:00
    EXPECT_THAT(Period(DateTime(2020, 1, 1, "Asia/Tokyo"), DateTime(2020, 1, 31, 15)).in_months(),
                1);
}

TEST(Period, InYears) {
    EXPECT_THAT(Period(DateTime(2020, 4, 3), DateTime(2022, 4, 2)).in_years(), 1);
    EXPECT_THAT(Period(DateTime(2020, 4, 3), DateTime(2022, 4, 3)).in_years(), 2);
    EXPECT_THAT(Period(DateTime(2020, 2, 29), DateTime(2021, 2, 28)).in_years(), 1);
    EXPECT_THAT(Period(DateTime(2022, 4, 3), DateTime(2020, 4, 3)).in_years(), -2);
}

}  // namespace pendulum
