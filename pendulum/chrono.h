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
#ifndef PENDULUM_CHRONO_H_
#define PENDULUM_CHRONO_H_

#include <chrono>
#include <ratio>
#include <string>
#include <type_traits>

#include "pendulum/date.h"
#include "pendulum/datetime.h"
#include "pendulum/timezone.h"

namespace pendulum {

// Fractions of a second are rounded down.
template <typename Duration>
DateTime from_time_point(const std::chrono::time_point<std::chrono::system_clock, Duration>& tp,
                         const std::string& tz = "UTC") {
    auto seconds = std::chrono::time_point_cast<std::chrono::seconds>(tp);

    if (seconds > tp) {
        seconds -= std::chrono::seconds(1);
    }

    return DateTime(seconds, internal::timezone(tz));
}

//
// Hours and shorter units: add elapsed time like add_hours()
//

inline DateTime operator+(const DateTime& dt, std::chrono::seconds duration) {
    return DateTime(dt.time_point() + duration, dt.timezone());
}

inline DateTime operator-(const DateTime& dt, std::chrono::seconds duration) {
    return dt + (-duration);
}

//
// Calendar units: work like add_days(), add_months() and add_years()
//
// Without these, std::chrono::months(1) would be converted to 2629746 seconds.
//

namespace internal {

// The periods of std::chrono::days, weeks, months and years of C++20
using Days = std::ratio<86400>;
using Weeks = std::ratio<604800>;
using Months = std::ratio<2629746>;
using Years = std::ratio<31556952>;

template <typename T, typename Rep>
using EnableIfCalendar = typename std::enable_if<(std::is_same<T, Date>::value ||
                                                  std::is_same<T, DateTime>::value) &&
                                                         std::is_integral<Rep>::value,
                                                 T>::type;

}  // namespace internal

template <typename T, typename Rep>
internal::EnableIfCalendar<T, Rep> operator+(const T& t,
                                             std::chrono::duration<Rep, internal::Days> days) {
    return t.add_days(static_cast<int>(days.count()));
}

template <typename T, typename Rep>
internal::EnableIfCalendar<T, Rep> operator+(const T& t,
                                             std::chrono::duration<Rep, internal::Weeks> weeks) {
    return t.add_days(static_cast<int>(weeks.count() * 7));
}

template <typename T, typename Rep>
internal::EnableIfCalendar<T, Rep> operator+(const T& t,
                                             std::chrono::duration<Rep, internal::Months> months) {
    return t.add_months(static_cast<int>(months.count()));
}

template <typename T, typename Rep>
internal::EnableIfCalendar<T, Rep> operator+(const T& t,
                                             std::chrono::duration<Rep, internal::Years> years) {
    return t.add_years(static_cast<int>(years.count()));
}

template <typename T, typename Rep, typename Period,
          typename = typename std::enable_if<std::is_same<Period, internal::Days>::value ||
                                             std::is_same<Period, internal::Weeks>::value ||
                                             std::is_same<Period, internal::Months>::value ||
                                             std::is_same<Period, internal::Years>::value>::type>
internal::EnableIfCalendar<T, Rep> operator-(const T& t,
                                             std::chrono::duration<Rep, Period> duration) {
    return t + (-duration);
}

}  // namespace pendulum

#endif  // PENDULUM_CHRONO_H_
