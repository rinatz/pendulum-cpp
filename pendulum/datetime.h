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

#ifndef PENDULUM_DATETIME_H_
#define PENDULUM_DATETIME_H_

#include <cassert>
#include <chrono>
#include <ctime>
#include <functional>
#include <string>

#include "pendulum/constants.h"
#include "pendulum/date.h"
#include "pendulum/timezone.h"

namespace pendulum {

class DateTime {
   public:
    //
    // Instantiation
    //

    static const DateTime& epoch() {
        static DateTime dt(1970, 1, 1, "UTC");
        return dt;
    }

    DateTime() { *this = epoch(); }

    DateTime(const Date& date, const std::string& tz = "UTC")
            : DateTime(date.year(), date.month(), date.day(), tz) {}

    DateTime(int y, int m, int d, const std::string& tz = "UTC") : DateTime(y, m, d, 0, 0, 0, tz) {}

    DateTime(int y, int m, int d, int hh, int mm = 0, int ss = 0, const std::string& tz = "UTC")
            : DateTime(valid_local(y, m, d, hh, mm, ss), internal::timezone(tz)) {}

    DateTime(date::local_seconds local, const internal::TimeZone& tz)
            : DateTime(tz.to_sys(local), tz) {}

    DateTime(date::sys_seconds tp, const internal::TimeZone& tz) { instance(tp, tz); }

    DateTime(const DateTime&) = default;
    DateTime(DateTime&&) = default;

    virtual ~DateTime() = default;

    DateTime& operator=(const DateTime&) = default;
    DateTime& operator=(DateTime&&) = default;

    //
    // Attributes
    //

    int year() const { return date().year(); }
    int month() const { return date().month(); }
    int day() const { return date().day(); }
    int hour() const { return second_of_day() / 3600; }
    int minute() const { return second_of_day() / 60 % 60; }
    int second() const { return second_of_day() % 60; }

    Date date() const {
        const auto days = date::floor<date::days>(local_).time_since_epoch();
        return Date(date::year_month_day(date::sys_days(days)));
    }

    Weekday day_of_week() const { return date().day_of_week(); }
    int day_of_year() const { return date().day_of_year(); }
    int week_of_month() const { return date().week_of_month(); }

    bool is_leap_year() const { return date().is_leap_year(); }
    bool is_dst() const { return tz_.is_dst(tp_); }
    bool is_local() const { return tz_ == internal::timezone("local"); }
    bool is_utc() const { return tz_ == internal::TimeZone(); }

    std::string timezone_name() const { return tz_.name(); }

    int offset() const { return static_cast<int>(tz_.offset(tp_).count()); }

    double offset_hours() const {
        using namespace internal;
        return static_cast<double>(offset()) / kSecondsPerMinute / kMinutesPerHour;
    }

    time_t timestamp() const { return static_cast<time_t>(tp_.time_since_epoch().count()); }

    time_t mktime(std::tm* tm) const {
        assert(tm != nullptr);

        const auto& dt = in_timezone("local");
        tm->tm_sec = dt.second();
        tm->tm_min = dt.minute();
        tm->tm_hour = dt.hour();
        tm->tm_mday = dt.day();
        tm->tm_mon = dt.month() - 1;
        tm->tm_year = dt.year() - 1900;
        tm->tm_wday = dt.day_of_week();
        tm->tm_yday = dt.day_of_year() - 1;
        tm->tm_isdst = dt.is_dst() ? 1 : 0;

        return std::mktime(tm);
    }

    time_t mkgmtime(std::tm* tm) const {
        assert(tm != nullptr);

        const auto& dt = in_timezone("UTC");
        tm->tm_sec = dt.second();
        tm->tm_min = dt.minute();
        tm->tm_hour = dt.hour();
        tm->tm_mday = dt.day();
        tm->tm_mon = dt.month() - 1;
        tm->tm_year = dt.year() - 1900;
        tm->tm_wday = dt.day_of_week();
        tm->tm_yday = dt.day_of_year() - 1;
        tm->tm_isdst = dt.is_dst() ? 1 : 0;

#ifdef _DEFAULT_SOURCE
        tm->tm_gmtoff = 0;
        tm->tm_zone = "GMT";
#endif  // _DEFAULT_SOURCE

        return dt.timestamp();
    }

    //
    // Fluent helpers
    //

    DateTime year(int y) const { return on(y, month(), day()); }
    DateTime month(int m) const { return on(year(), m, day()); }
    DateTime day(int d) const { return on(year(), month(), d); }
    DateTime hour(int hh) const { return at(hh, minute(), second()); }
    DateTime minute(int mm) const { return at(hour(), mm, second()); }
    DateTime second(int ss) const { return at(hour(), minute(), ss); }

    DateTime on(int y, int m, int d) const {
        return with_local(valid_local(y, m, d, hour(), minute(), second()));
    }

    DateTime at(int hh, int mm, int ss, Overflow overflow = Overflow::kReject) const {
        const int days = (overflow == Overflow::kAllow && hh >= 24) ? hh / 24 : 0;
        const auto& ymd = date().add_days(days);
        return with_local(valid_local(ymd.year(), ymd.month(), ymd.day(), hh - days * 24, mm, ss));
    }

    DateTime timezone(const std::string& name) const {
        return DateTime(local_, internal::timezone(name));
    }

    DateTime offset(int seconds) const {
        return DateTime(local_, internal::timezone(std::chrono::seconds(seconds)));
    }

    DateTime offset_hours(int hours, int minutes = 0) const {
        const auto s = std::chrono::hours(hours) + std::chrono::minutes(minutes);
        return DateTime(local_, internal::timezone(s));
    }

    //
    // String formatting
    //

    std::string to_date_string() const { return date().to_date_string(); }
    std::string to_time_string() const { return format("%H:%M:%S"); }
    std::string to_datetime_string() const { return format("%Y-%m-%d %H:%M:%S"); }
    std::string to_iso8601_string() const { return format("%Y-%m-%dT%H:%M:%S%Ez"); }

    std::string format(const std::string& fmt) const {
        return internal::format(fmt, local_, tz_.abbrev(tp_), tz_.offset(tp_));
    }

    //
    // Additions and Subtractions
    //

    DateTime add_years(int y) const { return add_date(y, 0, 0); }
    DateTime add_months(int m) const { return add_date(0, m, 0); }
    DateTime add_days(int d) const { return add_date(0, 0, d); }

    DateTime add_hours(int hh) const { return add_time(hh, 0, 0); }
    DateTime add_minutes(int mm) const { return add_time(0, mm, 0); }
    DateTime add_seconds(int ss) const { return add_time(0, 0, ss); }

    DateTime add_date(int y, int m, int d) const {
        return DateTime(to_local(date().add(y, m, d), second_of_day()), tz_);
    }

    DateTime add_time(int hh, int mm, int ss) const {
        const auto elapsed =
                std::chrono::hours(hh) + std::chrono::minutes(mm) + std::chrono::seconds(ss);
        return DateTime(tp_ + elapsed, tz_);
    }

    DateTime subtract_years(int y) const { return add_date(-y, 0, 0); }
    DateTime subtract_months(int m) const { return add_date(0, -m, 0); }
    DateTime subtract_days(int d) const { return add_date(0, 0, -d); }

    DateTime subtract_hours(int hh) const { return add_time(-hh, 0, 0); }
    DateTime subtract_minutes(int mm) const { return add_time(0, -mm, 0); }
    DateTime subtract_seconds(int ss) const { return add_time(0, 0, -ss); }

    DateTime subtract_date(int y, int m, int d) const { return add_date(-y, -m, -d); }
    DateTime subtract_time(int hh, int mm, int ss) const { return add_time(-hh, -mm, -ss); }

    //
    // Modifiers
    //

    DateTime next(bool keep_time = false) const { return next(day_of_week(), keep_time); }

    DateTime next(Weekday weekday, bool keep_time = false) const {
        return DateTime(to_local(date().next(weekday), keep_time ? second_of_day() : 0), tz_);
    }

    DateTime previous(bool keep_time = false) const { return previous(day_of_week(), keep_time); }

    DateTime previous(Weekday weekday, bool keep_time = false) const {
        return DateTime(to_local(date().previous(weekday), keep_time ? second_of_day() : 0), tz_);
    }

    DateTime start_of(const std::string& unit) const {
        if (unit == "year") {
            return start_of_year();
        }
        if (unit == "month") {
            return start_of_month();
        }
        if (unit == "day") {
            return start_of_day();
        }
        if (unit == "hour") {
            return start_of_hour();
        }
        if (unit == "minute") {
            return start_of_minute();
        }
        if (unit == "week") {
            return start_of_week();
        }
        throw InvalidUnit("unit for start_of(): " + unit);
    }

    DateTime end_of(const std::string& unit) const {
        if (unit == "year") {
            return end_of_year();
        }
        if (unit == "month") {
            return end_of_month();
        }
        if (unit == "day") {
            return end_of_day();
        }
        if (unit == "hour") {
            return end_of_hour();
        }
        if (unit == "minute") {
            return end_of_minute();
        }
        if (unit == "week") {
            return end_of_week();
        }
        throw InvalidUnit("unit for end_of(): " + unit);
    }

    DateTime in_timezone(const std::string& name) const {
        return DateTime(tp_, internal::timezone(name));
    }

    DateTime in_offset(int seconds) const {
        return DateTime(tp_, internal::timezone(std::chrono::seconds(seconds)));
    }

    DateTime in_offset_hours(int hours, int minutes = 0) const {
        const auto s = std::chrono::hours(hours) + std::chrono::minutes(minutes);
        return DateTime(tp_, internal::timezone(s));
    }

    //
    // Internals
    //

    const internal::TimeZone& timezone() const { return tz_; }
    date::sys_seconds instance() const { return tp_; }

    void instance(date::sys_seconds tp, const internal::TimeZone& tz) {
        const auto local = tz.to_local(tp);

        // Throws if the date is out of range
        internal::to_ymd(date::sys_days(date::floor<date::days>(local).time_since_epoch()));

        tp_ = tp;
        local_ = local;
        tz_ = tz;
    }

   private:
    static date::local_seconds to_local(const Date& date, int second_of_day) {
        const auto days = date::sys_days(date.instance()).time_since_epoch();
        return date::local_seconds(days + std::chrono::seconds(second_of_day));
    }

    static date::local_seconds valid_local(int y, int m, int d, int hh, int mm, int ss) {
        if (!internal::is_valid_date(y, m, d) || hh < 0 || hh > 23 || mm < 0 || mm > 59 || ss < 0 ||
            ss > 59) {
            throw InvalidDateTime("Invalid datetime: " + std::to_string(y) + "-" +
                                  std::to_string(m) + "-" + std::to_string(d) + " " +
                                  std::to_string(hh) + ":" + std::to_string(mm) + ":" +
                                  std::to_string(ss));
        }

        return to_local(Date(y, m, d), hh * 3600 + mm * 60 + ss);
    }

    // Keep the current offset if the new local time has it, so that changing a field of the later
    // one of repeated times does not move to the earlier one.
    DateTime with_local(date::local_seconds local) const {
        const DateTime same_offset(date::sys_seconds(local.time_since_epoch() - tz_.offset(tp_)),
                                   tz_);
        return same_offset.local_ == local ? same_offset : DateTime(local, tz_);
    }

    int second_of_day() const {
        return static_cast<int>((local_ - date::floor<date::days>(local_)).count());
    }

    DateTime start_of_year() const { return on(year(), 1, 1).at(0, 0, 0); }
    DateTime start_of_month() const { return on(year(), month(), 1).at(0, 0, 0); }
    DateTime start_of_day() const { return at(0, 0, 0); }
    DateTime start_of_hour() const { return subtract_time(0, minute(), second()); }
    DateTime start_of_minute() const { return subtract_seconds(second()); }

    DateTime start_of_week() const {
        const auto wday = internal::week_starts_at();

        if (day_of_week() == wday) {
            return at(0, 0, 0);
        }

        return previous(wday);
    }

    DateTime end_of_year() const { return on(year(), 12, 31).at(23, 59, 59); }
    DateTime end_of_month() const { return day(date().days_in_month()).at(23, 59, 59); }
    DateTime end_of_day() const { return at(23, 59, 59); }
    DateTime end_of_hour() const { return start_of_hour().add_time(0, 59, 59); }
    DateTime end_of_minute() const { return start_of_minute().add_seconds(59); }

    DateTime end_of_week() const {
        const auto weekday = internal::week_starts_at();
        return next(weekday).add_days(-1).at(23, 59, 59);
    }

    date::sys_seconds tp_;
    date::local_seconds local_;
    internal::TimeZone tz_;
};

inline std::ostream& operator<<(std::ostream& out, const DateTime& dt) {
    out << dt.to_iso8601_string();
    return out;
}

inline bool operator==(const DateTime& a, const DateTime& b) {
    return a.instance() == b.instance();
}

inline bool operator!=(const DateTime& a, const DateTime& b) {
    return a.instance() != b.instance();
}

inline bool operator<(const DateTime& a, const DateTime& b) { return a.instance() < b.instance(); }

inline bool operator<=(const DateTime& a, const DateTime& b) {
    return a.instance() <= b.instance();
}

inline bool operator>(const DateTime& a, const DateTime& b) { return a.instance() > b.instance(); }

inline bool operator>=(const DateTime& a, const DateTime& b) {
    return a.instance() >= b.instance();
}

}  // namespace pendulum

namespace std {

template <>
struct hash<pendulum::DateTime> {
    using result_type = size_t;
    using argument_type = pendulum::DateTime;

    hash() = default;
    hash(const hash&) = default;
    hash(hash&&) = default;

    virtual ~hash() = default;

    hash& operator=(const hash&) = default;
    hash& operator=(hash&&) = default;

    size_t operator()(const pendulum::DateTime& dt) const {
        return hash<std::string>()(dt.to_iso8601_string());
    }
};

}  // namespace std

#endif  // PENDULUM_DATETIME_H_
