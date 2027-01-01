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
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>

#include "pendulum/date_config.h"

#include <date/date.h>
#include <date/tz.h>

#include "pendulum/exceptions.h"

namespace pendulum {
namespace internal {

// Either a zone of the IANA time zone database or a fixed offset from UTC.
class TimeZone {
   public:
    TimeZone() : TimeZone(std::chrono::seconds(0), "UTC") {}

    TimeZone(const date::time_zone* zone, const std::string& name) : zone_(zone), name_(name) {}

    TimeZone(std::chrono::seconds offset, const std::string& name) : offset_(offset), name_(name) {}

    const std::string& name() const { return name_; }

    std::chrono::seconds offset(date::sys_seconds tp) const {
        return zone_ ? zone_->get_info(tp).offset : offset_;
    }

    bool is_dst(date::sys_seconds tp) const {
        return zone_ && zone_->get_info(tp).save != std::chrono::minutes(0);
    }

    std::string abbrev(date::sys_seconds tp) const {
        if (zone_) {
            return zone_->get_info(tp).abbrev;
        }

        if (offset_ == std::chrono::seconds(0)) {
            return "UTC";
        }

        // Such as "+09" or "+0530"
        const auto minutes = static_cast<int>(std::abs(offset_.count()) / 60);
        char abbrev[16];
        const int size = std::snprintf(abbrev, sizeof(abbrev), "%c%02d%02d",
                                       offset_.count() < 0 ? '-' : '+', minutes / 60, minutes % 60);

        return std::string(abbrev, minutes % 60 == 0 ? size - 2 : size);
    }

    date::local_seconds to_local(date::sys_seconds tp) const {
        return date::local_seconds(tp.time_since_epoch() + offset(tp));
    }

    // When a clock change skips or repeats the local time, the offset before the change applies:
    // a skipped time moves forward by the length of the gap, and a repeated time is the earlier
    // one.
    date::sys_seconds to_sys(date::local_seconds local) const {
        const auto offset = zone_ ? zone_->get_info(local).first.offset : offset_;
        return date::sys_seconds(local.time_since_epoch() - offset);
    }

    friend bool operator==(const TimeZone& a, const TimeZone& b) {
        return a.zone_ == b.zone_ && a.offset_ == b.offset_ && a.name_ == b.name_;
    }

    friend bool operator!=(const TimeZone& a, const TimeZone& b) { return !(a == b); }

   private:
    const date::time_zone* zone_ = nullptr;
    std::chrono::seconds offset_{0};
    std::string name_;
};

inline TimeZone load_timezone(const std::string& name) {
    try {
        return TimeZone(date::locate_zone(name), name);
    } catch (const std::runtime_error& e) {
        throw InvalidTimezone("tz: " + name + " - " + e.what());
    }
}

// The time zone of the system, used when TZ is not set.
inline TimeZone system_timezone() {
    try {
        return TimeZone(date::current_zone(), "local");
    } catch (const std::runtime_error& e) {
        // Like the C library, use UTC if the system has no time zone settings
        if (!std::ifstream("/etc/localtime")) {
            return TimeZone(std::chrono::seconds(0), "local");
        }
        throw InvalidTimezone(std::string("tz: local - ") + e.what());
    }
}

inline TimeZone local_timezone() {
    const char* env = std::getenv("TZ");

    if (env == nullptr) {
        static const auto system = system_timezone();
        return system;
    }

    const std::string name = env[0] == ':' ? env + 1 : env;
    return name.empty() || name == "UTC" ? TimeZone() : load_timezone(name);
}

inline TimeZone timezone(const std::string& name) {
    if (name == "UTC") {
        return TimeZone();
    }

    if (name == "local") {
        return local_timezone();
    }

    return load_timezone(name);
}

inline TimeZone timezone(std::chrono::seconds offset) {
    if (offset == std::chrono::seconds(0)) {
        return TimeZone();
    }

    const auto total = static_cast<int>(offset.count() < 0 ? -offset.count() : offset.count());
    char name[32];

    std::snprintf(name, sizeof(name), "Fixed/UTC%c%02d:%02d:%02d", offset.count() < 0 ? '-' : '+',
                  total / 3600, total / 60 % 60, total % 60);

    return TimeZone(offset, name);
}

}  // namespace internal
}  // namespace pendulum

#endif  // PENDULUM_TIMEZONE_H_
