// MIT License
//
// Copyright (c) 2026 IDA Kenichiro
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
#include <chrono>
#include <ratio>
#include <type_traits>
#include <utility>

#include <gmock/gmock.h>

#include "pendulum/pendulum.h"

namespace pendulum {

using std::chrono::hours;
using std::chrono::milliseconds;
using std::chrono::minutes;
using std::chrono::seconds;
using std::chrono::system_clock;

// The same type as std::chrono::days and others of C++20
using Days = std::chrono::duration<int, std::ratio<86400>>;
using Weeks = std::chrono::duration<int, std::ratio<604800>>;
using Months = std::chrono::duration<int, std::ratio<2629746>>;
using Years = std::chrono::duration<int, std::ratio<31556952>>;

template <typename T, typename Duration, typename = void>
struct IsAddable : std::false_type {};

template <typename T, typename Duration>
struct IsAddable<T, Duration, decltype(void(std::declval<const T&>() + std::declval<Duration>()))>
        : std::true_type {};

TEST(Chrono, FromTimePoint) {
    const auto& tp = system_clock::from_time_t(1585918453);

    EXPECT_THAT(from_time_point(tp), DateTime(2020, 4, 3, 12, 54, 13));
    EXPECT_THAT(from_time_point(tp, "Asia/Tokyo").to_iso8601_string(), "2020-04-03T21:54:13+09:00");
    EXPECT_THROW(from_time_point(tp, "invalid"), InvalidTimezone);
}

TEST(Chrono, FromTimePointRoundsDown) {
    const auto& epoch = system_clock::from_time_t(0);

    EXPECT_THAT(from_time_point(epoch + milliseconds(1999)), DateTime(1970, 1, 1, 0, 0, 1));
    EXPECT_THAT(from_time_point(epoch - milliseconds(1)), DateTime(1969, 12, 31, 23, 59, 59));
    EXPECT_THAT(from_time_point(epoch - milliseconds(1000)), DateTime(1969, 12, 31, 23, 59, 59));
}

TEST(Chrono, ToTimePoint) {
    const DateTime dt(2020, 4, 3, 21, 54, 13, "Asia/Tokyo");
    const system_clock::time_point tp = dt.time_point();

    EXPECT_THAT(system_clock::to_time_t(tp), 1585918453);
    EXPECT_THAT(from_time_point(tp, "Asia/Tokyo"), dt);
    EXPECT_THAT(DateTime(2300, 1, 1).time_point().time_since_epoch().count(), 10413792000);
}

TEST(Chrono, AddElapsedTime) {
    const DateTime dt(2017, 3, 26, 1, 30, 0, "Europe/Paris");

    EXPECT_THAT((dt + hours(1)).to_iso8601_string(), "2017-03-26T03:30:00+02:00");
    EXPECT_THAT(dt + minutes(30) + seconds(10), dt.add_time(0, 30, 10));
    EXPECT_THAT((dt + hours(1)) - hours(1), dt);

    // Fractions of a second would be lost
    EXPECT_FALSE((IsAddable<DateTime, milliseconds>::value));
}

TEST(Chrono, AddCalendarUnits) {
    const Date date(2020, 1, 31);

    EXPECT_THAT(date + Days(1), Date(2020, 2, 1));
    EXPECT_THAT(date - Weeks(1), Date(2020, 1, 24));
    EXPECT_THAT(date + Months(1), Date(2020, 2, 29));
    EXPECT_THAT(date - Years(1), Date(2019, 1, 31));

    const DateTime dt(2017, 3, 25, 12, 0, 0, "Europe/Paris");

    EXPECT_THAT((dt + Days(1)).to_iso8601_string(), "2017-03-26T12:00:00+02:00");
    EXPECT_THAT((dt + hours(24)).to_iso8601_string(), "2017-03-26T13:00:00+02:00");
    EXPECT_THAT((dt + Weeks(1)).to_iso8601_string(), "2017-04-01T12:00:00+02:00");
    EXPECT_THAT((dt + Months(1)).to_iso8601_string(), "2017-04-25T12:00:00+02:00");
    EXPECT_THAT((dt - Years(1)).to_iso8601_string(), "2016-03-25T12:00:00+01:00");
}

TEST(Chrono, PeriodDuration) {
    const DateTime dt(1970, 1, 1);

    EXPECT_THAT(period(dt, dt.add_hours(2)).duration(), hours(2));
    EXPECT_THAT(period(dt.add_hours(2), dt).duration(), hours(-2));
    EXPECT_THAT(period(dt, DateTime(2300, 1, 1)).duration(), seconds(10413792000));
}

#ifdef PENDULUM_HAS_CHRONO_CALENDAR
TEST(Chrono, YearMonthDay) {
    using namespace std::literals;

    EXPECT_THAT(Date(2020y / 5 / 31), Date(2020, 5, 31));
    EXPECT_THAT(Date(std::chrono::sys_days(2020y / 5 / 31)), Date(2020, 5, 31));
    EXPECT_THAT(Date(2020y / 2 / std::chrono::last), Date(2020, 2, 29));
    EXPECT_THROW(Date(2020y / 6 / 31), InvalidDateTime);

    EXPECT_TRUE(Date(2020, 5, 31).year_month_day() == 2020y / 5 / 31);
}

TEST(Chrono, StandardCalendarDurations) {
    using namespace std::literals;

    EXPECT_THAT(Date(2020, 1, 31) + std::chrono::months(1), Date(2020, 2, 29));
    EXPECT_THAT(DateTime(2020, 1, 31) + std::chrono::days(1), DateTime(2020, 2, 1));
    EXPECT_THAT(DateTime(2020, 1, 31) - std::chrono::weeks(1), DateTime(2020, 1, 24));
    EXPECT_THAT(DateTime(2020, 1, 31) + std::chrono::years(1), DateTime(2021, 1, 31));

    EXPECT_THAT(from_time_point(std::chrono::sys_days(2020y / 1 / 31)), DateTime(2020, 1, 31));
}
#endif  // PENDULUM_HAS_CHRONO_CALENDAR

}  // namespace pendulum
