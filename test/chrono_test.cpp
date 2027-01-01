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

#include <gmock/gmock.h>

#include "pendulum/pendulum.h"

namespace pendulum {

using std::chrono::hours;
using std::chrono::milliseconds;
using std::chrono::seconds;
using std::chrono::system_clock;

TEST(Chrono, DateTimeFromTimePoint) {
    const auto& tp = system_clock::from_time_t(1585918453);

    EXPECT_THAT(DateTime(tp), DateTime(2020, 4, 3, 12, 54, 13));
    EXPECT_THAT(DateTime(tp, "Asia/Tokyo").to_iso8601_string(), "2020-04-03T21:54:13+09:00");
    EXPECT_THROW(DateTime(tp, "invalid"), InvalidTimezone);
}

TEST(Chrono, DateTimeFromTimePointRoundsDown) {
    const auto& epoch = system_clock::from_time_t(0);

    EXPECT_THAT(DateTime(epoch + milliseconds(1999)), DateTime(1970, 1, 1, 0, 0, 1));
    EXPECT_THAT(DateTime(epoch - milliseconds(1)), DateTime(1969, 12, 31, 23, 59, 59));
    EXPECT_THAT(DateTime(epoch - milliseconds(1000)), DateTime(1969, 12, 31, 23, 59, 59));
}

TEST(Chrono, DateTimeToTimePoint) {
    const DateTime dt(2020, 4, 3, 21, 54, 13, "Asia/Tokyo");
    const system_clock::time_point tp = dt.time_point();

    EXPECT_THAT(system_clock::to_time_t(tp), 1585918453);
    EXPECT_THAT(DateTime(tp, "Asia/Tokyo"), dt);
    EXPECT_THAT(DateTime(2300, 1, 1).time_point().time_since_epoch().count(), 10413792000);
}

TEST(Chrono, DateFromTimePoint) {
    // 2020-04-03T23:30:00Z
    const auto& tp = system_clock::from_time_t(1585956600);

    EXPECT_THAT(Date(tp), Date(2020, 4, 3));
    EXPECT_THAT(Date(tp, "Asia/Tokyo"), Date(2020, 4, 4));
    EXPECT_THAT(Date(system_clock::from_time_t(0) - milliseconds(1)), Date(1969, 12, 31));
    EXPECT_THROW(Date(tp, "invalid"), InvalidTimezone);
}

TEST(Chrono, DateToTimePoint) {
    const Date date(2020, 4, 3);
    const system_clock::time_point tp = date.time_point("Asia/Tokyo");

    EXPECT_THAT(DateTime(tp, "Asia/Tokyo"), DateTime(2020, 4, 3, "Asia/Tokyo"));
    EXPECT_THAT(Date(tp, "Asia/Tokyo"), date);
    EXPECT_THAT(DateTime(date.time_point()), DateTime(2020, 4, 3));

    // The day starts at 01:00 because of a clock change
    EXPECT_THAT(DateTime(Date(2018, 11, 4).time_point("America/Sao_Paulo"), "America/Sao_Paulo"),
                DateTime(2018, 11, 4, 1, 0, 0, "America/Sao_Paulo"));
}

TEST(Chrono, PeriodDuration) {
    const DateTime dt(1970, 1, 1);

    EXPECT_THAT(period(dt, dt.add_hours(2)).duration(), hours(2));
    EXPECT_THAT(period(dt.add_hours(2), dt).duration(), hours(-2));
    EXPECT_THAT(period(dt, DateTime(2300, 1, 1)).duration(), seconds(10413792000));
}

}  // namespace pendulum
