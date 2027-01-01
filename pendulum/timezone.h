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
#include <string>

#include <cctz/time_zone.h>

#include "pendulum/exceptions.h"

namespace pendulum {
namespace internal {

// Remembers that the time zone is "local", because the name that cctz gives to the time zone of the
// OS depends on the OS: "/etc/localtime" on Linux, and a name such as "Asia/Tokyo" on macOS and
// Windows.
class TimeZone {
   public:
    TimeZone() = default;

    // Implicit, so that the types of cctz can be passed as they are
    TimeZone(const cctz::time_zone& tz) : TimeZone(tz, tz.name() == "/etc/localtime") {}
    TimeZone(const cctz::time_zone& tz, bool is_local) : tz_(tz), is_local_(is_local) {}

    const cctz::time_zone& instance() const { return tz_; }
    bool is_local() const { return is_local_; }
    std::string name() const { return is_local_ ? "local" : tz_.name(); }

   private:
    cctz::time_zone tz_;
    bool is_local_ = false;
};

inline TimeZone timezone(const std::string& name) {
    if (name == "UTC") {
        return cctz::utc_time_zone();
    }

    if (name == "local") {
        return TimeZone(cctz::local_time_zone(), true);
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

inline TimeZone timezone(std::chrono::seconds offset) { return cctz::fixed_time_zone(offset); }

}  // namespace internal
}  // namespace pendulum

#endif  // PENDULUM_TIMEZONE_H_
