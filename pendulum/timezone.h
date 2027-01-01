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

#ifndef PENDULUM_TIMEZONE_H_
#define PENDULUM_TIMEZONE_H_

#include <chrono>
#include <ctime>
#include <string>

#include <cctz/time_zone.h>

#include "pendulum/exceptions.h"

namespace pendulum {
namespace internal {

#ifdef _WIN32
// Whether the time zone of the OS is UTC, without the time zone database
inline bool is_os_utc() {
    // Midnight in UTC in winter and summer, because some time zones are the same as UTC in winter
    for (const std::time_t midnight : {1735689600, 1751328000}) {
        std::tm tm{};

        if (localtime_s(&tm, &midnight) != 0 || tm.tm_hour != 0 || tm.tm_min != 0) {
            return false;
        }
    }

    return true;
}
#endif  // _WIN32

inline cctz::time_zone timezone(const std::string& name) {
    if (name == "UTC") {
        return cctz::utc_time_zone();
    }

    if (name == "local") {
        const auto local = cctz::local_time_zone();

#ifdef _WIN32
        // cctz falls back to UTC if it cannot find the time zone database, which Windows lacks
        if (local == cctz::utc_time_zone() && !is_os_utc()) {
            throw InvalidTimezone("tz: local - set TZDIR to the time zone database");
        }
#endif  // _WIN32

        return local;
    }

    cctz::time_zone tz;
    auto ok = cctz::load_time_zone(name, &tz);

    if (!ok) {
        throw InvalidTimezone("tz: " + name);
    }

    return tz;
}

template <typename Duration>
std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds> floor_seconds(
        const std::chrono::time_point<std::chrono::system_clock, Duration>& tp) {
    const auto seconds = std::chrono::time_point_cast<std::chrono::seconds>(tp);
    return seconds > tp ? seconds - std::chrono::seconds(1) : seconds;
}

inline cctz::time_zone timezone(std::chrono::seconds offset) {
    return cctz::fixed_time_zone(offset);
}

}  // namespace internal
}  // namespace pendulum

#endif  // PENDULUM_TIMEZONE_H_
