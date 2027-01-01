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

    // The same type as std::chrono::days of C++20, whose length depends on the time zone
    EXPECT_FALSE((IsAddable<DateTime, std::chrono::duration<int, std::ratio<86400>>>::value));
}

TEST(Chrono, PeriodDuration) {
    const DateTime dt(1970, 1, 1);

    EXPECT_THAT(period(dt, dt.add_hours(2)).duration(), hours(2));
    EXPECT_THAT(period(dt.add_hours(2), dt).duration(), hours(-2));
    EXPECT_THAT(period(dt, DateTime(2300, 1, 1)).duration(), seconds(10413792000));
}

}  // namespace pendulum
