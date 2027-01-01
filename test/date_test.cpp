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

#include "pendulum/date.h"

namespace pendulum {

TEST(Date, Instantiation1) {
    Date date;

    EXPECT_THAT(date.year(), 1970);
    EXPECT_THAT(date.month(), 1);
    EXPECT_THAT(date.day(), 1);
}

TEST(Date, Instantiation2) {
    Date date(2020, 4, 17);

    EXPECT_THAT(date.year(), 2020);
    EXPECT_THAT(date.month(), 4);
    EXPECT_THAT(date.day(), 17);
}

TEST(Date, InvalidDate) {
    EXPECT_THROW(Date(2020, 2, 30), InvalidDateTime);
    EXPECT_THROW(Date(2020, 13, 1), InvalidDateTime);
    EXPECT_THROW(Date(2020, 0, 1), InvalidDateTime);
    EXPECT_THROW(Date(2020, 1, 0), InvalidDateTime);
}

TEST(Date, InvalidDateFluentHelpers) {
    const Date date(2020, 5, 31);

    EXPECT_THROW(date.month(6), InvalidDateTime);
    EXPECT_THROW(date.day(32), InvalidDateTime);
    EXPECT_THROW(date.on(2021, 6, 31), InvalidDateTime);
    EXPECT_THROW(Date(2020, 2, 29).year(2021), InvalidDateTime);
}

TEST(Date, EndOfMonthForEveryMonth) {
    const int days[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    for (int m = 1; m <= 12; ++m) {
        EXPECT_THAT(Date(2020, m, 5).end_of("month"), Date(2020, m, days[m - 1]));
    }
}

TEST(Date, Attributes) {
    Date date(2020, 4, 17);

    EXPECT_THAT(date.day_of_week(), kFriday);
    EXPECT_THAT(date.day_of_week(), 5);
    EXPECT_THAT(date.day_of_year(), 108);
    EXPECT_THAT(date.week_of_month(), 3);

    EXPECT_THAT(date.is_leap_year(), true);
    EXPECT_THAT(date.year(2021).is_leap_year(), false);
    EXPECT_THAT(date.year(2024).is_leap_year(), true);

    EXPECT_THAT(Date(2020, 1, 1).week_of_month(), 1);
    EXPECT_THAT(Date(2020, 1, 7).week_of_month(), 2);
    EXPECT_TRUE(Date(2016, 1, 1).is_leap_year());
    EXPECT_FALSE(Date(2017, 1, 1).is_leap_year());
    EXPECT_FALSE(Date(2100, 1, 1).is_leap_year());
    EXPECT_TRUE(Date(2000, 1, 1).is_leap_year());
}

TEST(Date, FluentHelpers) {
    Date date(2020, 4, 17);

    EXPECT_THAT(date.year(2021), Date(2021, 4, 17));
    EXPECT_THAT(date.month(5), Date(2020, 5, 17));
    EXPECT_THAT(date.day(20), Date(2020, 4, 20));
    EXPECT_THAT(date.on(2021, 5, 10), Date(2021, 5, 10));
}

TEST(Date, StringFormatting) {
    Date date(2020, 4, 17);

    EXPECT_THAT(date.to_date_string(), "2020-04-17");
    EXPECT_THAT(date.format("I was born on %d/%m %Y"), "I was born on 17/04 2020");
}

TEST(Date, Addition) {
    Date date(2020, 12, 31);

    EXPECT_THAT(date.add_years(1), Date(2021, 12, 31));
    EXPECT_THAT(date.add_months(1), Date(2021, 1, 31));
    EXPECT_THAT(date.add_days(1), Date(2021, 1, 1));
}

TEST(Date, Subtraction) {
    Date date(2020, 1, 1);

    EXPECT_THAT(date.subtract_years(1), Date(2019, 1, 1));
    EXPECT_THAT(date.subtract_months(1), Date(2019, 12, 1));
    EXPECT_THAT(date.subtract_days(1), Date(2019, 12, 31));
}

TEST(Date, LeapYear) {
    Date date(2016, 2, 29);

    EXPECT_EQ(Date(2017, 2, 28), date.add_years(1));
    EXPECT_EQ(Date(2015, 2, 28), date.subtract_years(1));
}

TEST(Date, NextMonth) {
    Date date(2017, 3, 31);

    EXPECT_EQ(Date(2017, 4, 30), date.add_months(1));
}

TEST(Date, NextMonthLeapYear) {
    Date date(2016, 1, 31);

    EXPECT_EQ(Date(2016, 2, 29), date.add_months(1));
}

TEST(Date, Modifiers) {
    Date date(2020, 4, 17);

    EXPECT_THAT(date.next(), Date(2020, 4, 24));
    EXPECT_THAT(date.next(kMonday), Date(2020, 4, 20));

    EXPECT_THAT(date.previous(), Date(2020, 4, 10));
    EXPECT_THAT(date.previous(kWednesday), Date(2020, 4, 15));

    EXPECT_THAT(date.start_of("year"), Date(2020, 1, 1));
    EXPECT_THAT(date.start_of("month"), Date(2020, 4, 1));
    EXPECT_THAT(date.start_of("day"), Date(2020, 4, 17));
    EXPECT_THAT(date.start_of("week"), Date(2020, 4, 13));

    EXPECT_THAT(date.end_of("year"), Date(2020, 12, 31));
    EXPECT_THAT(date.end_of("month"), Date(2020, 4, 30));
    EXPECT_THAT(date.month(2).end_of("month"), Date(2020, 2, 29));
    EXPECT_THAT(date.end_of("day"), Date(2020, 4, 17));
    EXPECT_THAT(date.end_of("week"), Date(2020, 4, 19));
    EXPECT_THAT(date.day(13).end_of("week"), Date(2020, 4, 19));
}

TEST(Date, Map) {
    std::map<Date, int> map{
            {Date(), 1},
    };

    EXPECT_THAT(map[Date()], 1);
}

TEST(Date, UnorderedMap) {
    std::unordered_map<Date, int> map{
            {Date(), 1},
    };

    EXPECT_THAT(map[Date()], 1);
}

TEST(Date, Quarter) {
    const int quarters[] = {1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4};

    for (int month = 1; month <= 12; ++month) {
        EXPECT_THAT(Date(2020, month, 1).quarter(), quarters[month - 1]);
    }
}

TEST(Date, FirstOf) {
    const Date date(2020, 5, 20);

    EXPECT_THAT(date.first_of("month"), Date(2020, 5, 1));
    EXPECT_THAT(date.first_of("quarter"), Date(2020, 4, 1));
    EXPECT_THAT(date.first_of("year"), Date(2020, 1, 1));

    // 2020-05-01 is Friday
    EXPECT_THAT(date.first_of("month", kFriday), Date(2020, 5, 1));
    EXPECT_THAT(date.first_of("month", kThursday), Date(2020, 5, 7));
    EXPECT_THAT(date.first_of("quarter", kMonday), Date(2020, 4, 6));
    EXPECT_THAT(date.first_of("year", kMonday), Date(2020, 1, 6));

    EXPECT_THROW(date.first_of("day"), InvalidUnit);
}

TEST(Date, LastOf) {
    const Date date(2020, 5, 20);

    EXPECT_THAT(date.last_of("month"), Date(2020, 5, 31));
    EXPECT_THAT(date.last_of("quarter"), Date(2020, 6, 30));
    EXPECT_THAT(date.last_of("year"), Date(2020, 12, 31));

    // 2020-05-31 is Sunday
    EXPECT_THAT(date.last_of("month", kSunday), Date(2020, 5, 31));
    EXPECT_THAT(date.last_of("month", kMonday), Date(2020, 5, 25));
    EXPECT_THAT(date.last_of("quarter", kMonday), Date(2020, 6, 29));
    EXPECT_THAT(date.last_of("year", kFriday), Date(2020, 12, 25));

    EXPECT_THROW(date.last_of("day"), InvalidUnit);
}

TEST(Date, NthOf) {
    const Date date(2020, 5, 20);

    EXPECT_THAT(date.nth_of("month", 1, kFriday), Date(2020, 5, 1));
    EXPECT_THAT(date.nth_of("month", 2, kMonday), Date(2020, 5, 11));
    EXPECT_THAT(date.nth_of("month", 5, kFriday), Date(2020, 5, 29));
    EXPECT_THAT(date.nth_of("quarter", 13, kMonday), Date(2020, 6, 29));
    EXPECT_THAT(date.nth_of("year", 53, kWednesday), Date(2020, 12, 30));

    EXPECT_THROW(date.nth_of("month", 5, kMonday), InvalidDateTime);
    EXPECT_THROW(date.nth_of("month", 0, kMonday), InvalidDateTime);
    EXPECT_THROW(date.nth_of("month", -1, kMonday), InvalidDateTime);
    EXPECT_THROW(date.nth_of("day", 1, kMonday), InvalidUnit);
}

}  // namespace pendulum
