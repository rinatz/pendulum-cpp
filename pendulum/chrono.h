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
// Adding and subtracting std::chrono::hours and shorter units work like add_hours() and others.
//
// Longer units do not compile. Days and months do not have a fixed length in the local time, so use
// add_days() and others for them.
//

namespace internal {

template <typename Rep, typename Period>
using EnableIfTimeUnit =
        typename std::enable_if<std::ratio_less_equal<Period, std::chrono::hours::period>::value &&
                                        std::is_convertible<std::chrono::duration<Rep, Period>,
                                                            std::chrono::seconds>::value,
                                DateTime>::type;

}  // namespace internal

template <typename Rep, typename Period>
internal::EnableIfTimeUnit<Rep, Period> operator+(
        const DateTime& dt, const std::chrono::duration<Rep, Period>& duration) {
    return DateTime(dt.time_point() + std::chrono::seconds(duration), dt.timezone());
}

template <typename Rep, typename Period>
internal::EnableIfTimeUnit<Rep, Period> operator-(
        const DateTime& dt, const std::chrono::duration<Rep, Period>& duration) {
    return DateTime(dt.time_point() - std::chrono::seconds(duration), dt.timezone());
}

}  // namespace pendulum

#endif  // PENDULUM_CHRONO_H_
