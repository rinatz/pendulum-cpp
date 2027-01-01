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

#include <cctz/civil_time.h>
#include <cctz/time_zone.h>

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
            : DateTime(valid_civil_second(y, m, d, hh, mm, ss), internal::timezone(tz)) {}

    // When a clock change skips or repeats the local time, the offset before the change applies:
    // a skipped time moves forward by the length of the gap, and a repeated time is the earlier
    // one.
    DateTime(const cctz::civil_second& cs, const cctz::time_zone& tz)
            : DateTime(tz.lookup(cs).pre, tz) {}

    // Fractions of a second are rounded down
    template <typename Duration>
    explicit DateTime(const std::chrono::time_point<std::chrono::system_clock, Duration>& tp,
                      const std::string& tz = "UTC")
            : DateTime(internal::floor_seconds(tp), internal::timezone(tz)) {}

    DateTime(const cctz::time_point<cctz::seconds>& tp, const cctz::time_zone& tz)
            : tp_(tp), cs_(cctz::convert(tp, tz)), tz_(tz) {}

    DateTime(const DateTime&) = default;
    DateTime(DateTime&&) = default;

    virtual ~DateTime() = default;

    DateTime& operator=(const DateTime&) = default;
    DateTime& operator=(DateTime&&) = default;

    //
    // Attributes
    //

    int year() const { return cs_.year(); }
    int month() const { return cs_.month(); }
    int day() const { return cs_.day(); }
    int hour() const { return cs_.hour(); }
    int minute() const { return cs_.minute(); }
    int second() const { return cs_.second(); }

    Date date() const { return Date(year(), month(), day()); }
    Weekday day_of_week() const { return date().day_of_week(); }
    int day_of_year() const { return date().day_of_year(); }
    int week_of_month() const { return date().week_of_month(); }
    int quarter() const { return date().quarter(); }

    bool is_leap_year() const { return date().is_leap_year(); }
    bool is_dst() const { return tz_.lookup(tp_).is_dst; }
    bool is_local() const { return tz_ == cctz::local_time_zone(); }
    bool is_utc() const { return tz_ == cctz::utc_time_zone(); }

    // Defined in helpers.h because they depend on now()
    bool is_past() const;
    bool is_future() const;

    // Compares the local dates, each in its own time zone
    bool is_same_day(const DateTime& dt) const { return date() == dt.date(); }

    std::string timezone_name() const {
        const auto& name = tz_.name();

        if (name == "/etc/localtime") {
            return "local";
        }

        return name;
    }

    int offset() const { return tz_.lookup(tp_).offset; }

    double offset_hours() const {
        using namespace internal;
        return static_cast<double>(offset()) / kSecondsPerMinute / kMinutesPerHour;
    }

    // Converts implicitly to std::chrono::system_clock::time_point.
    std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds> time_point() const {
        return tp_;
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

        const auto& dt = in_timezone("GMT");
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
        return with_local(valid_civil_second(y, m, d, hour(), minute(), second()));
    }

    DateTime at(int hh, int mm, int ss, Overflow overflow = Overflow(false)) const {
        const int days = (overflow == Overflow(true) && hh >= 24) ? hh / 24 : 0;
        const auto& ymd = date().add_days(days);
        return with_local(
                valid_civil_second(ymd.year(), ymd.month(), ymd.day(), hh - days * 24, mm, ss));
    }

    DateTime timezone(const std::string& name) const {
        const auto& tz = internal::timezone(name);
        return DateTime(cs_, tz);
    }

    DateTime offset(int seconds) const {
        return DateTime(cs_, internal::timezone(std::chrono::seconds(seconds)));
    }

    DateTime offset_hours(int hours, int minutes = 0) const {
        const auto s = std::chrono::hours(hours) + std::chrono::minutes(minutes);
        return DateTime(cs_, internal::timezone(s));
    }

    //
    // String formatting
    //

    std::string to_date_string() const { return date().to_date_string(); }
    std::string to_time_string() const { return format("%H:%M:%S"); }
    std::string to_datetime_string() const { return format("%Y-%m-%d %H:%M:%S"); }
    std::string to_iso8601_string() const { return format("%Y-%m-%dT%H:%M:%S%Ez"); }

    std::string format(const std::string& fmt) const { return cctz::format(fmt, tp_, tz_); }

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
        Date new_date = date().add(y, m, d);
        const auto cs = cctz::civil_second(new_date.year(), new_date.month(), new_date.day(),
                                           hour(), minute(), second());
        return DateTime(cs, tz_);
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

    DateTime next(KeepTime keep_time = KeepTime(false)) const {
        return next(day_of_week(), keep_time);
    }

    DateTime next(Weekday weekday, KeepTime keep_time = KeepTime(false)) const {
        return at_date(date().next(weekday), keep_time);
    }

    DateTime previous(KeepTime keep_time = KeepTime(false)) const {
        return previous(day_of_week(), keep_time);
    }

    DateTime previous(Weekday weekday, KeepTime keep_time = KeepTime(false)) const {
        return at_date(date().previous(weekday), keep_time);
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

    // The unit is "month", "quarter" or "year". The time is 00:00:00.

    DateTime first_of(const std::string& unit) const {
        return at_date(date().first_of(unit), KeepTime(false));
    }

    DateTime first_of(const std::string& unit, Weekday weekday) const {
        return at_date(date().first_of(unit, weekday), KeepTime(false));
    }

    DateTime last_of(const std::string& unit) const {
        return at_date(date().last_of(unit), KeepTime(false));
    }

    DateTime last_of(const std::string& unit, Weekday weekday) const {
        return at_date(date().last_of(unit, weekday), KeepTime(false));
    }

    // Throws InvalidDateTime if there is no such day, e.g. the fifth Monday of a month with four
    DateTime nth_of(const std::string& unit, int n, Weekday weekday) const {
        return at_date(date().nth_of(unit, n, weekday), KeepTime(false));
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
    // Low-level API
    //
    // Exposes the types of cctz. It may change incompatibly if the underlying library changes.
    //

    const cctz::time_zone& timezone() const { return tz_; }
    const cctz::civil_second& instance() const { return cs_; }

    void instance(const cctz::civil_second& cs, const cctz::time_zone& tz) {
        *this = DateTime(cs, tz);
    }

   private:
    // cctz normalizes out-of-range fields (e.g. 6/31 -> 7/1), so reject them here.
    static cctz::civil_second valid_civil_second(int y, int m, int d, int hh, int mm, int ss) {
        const cctz::civil_second cs(y, m, d, hh, mm, ss);

        if (cs.year() != y || cs.month() != m || cs.day() != d || cs.hour() != hh ||
            cs.minute() != mm || cs.second() != ss) {
            throw InvalidDateTime("Invalid datetime: " + std::to_string(y) + "-" +
                                  std::to_string(m) + "-" + std::to_string(d) + " " +
                                  std::to_string(hh) + ":" + std::to_string(mm) + ":" +
                                  std::to_string(ss));
        }

        return cs;
    }

    DateTime at_date(const Date& date, KeepTime keep_time) const {
        const cctz::civil_day& ymd = date.instance();
        const auto seconds =
                keep_time == KeepTime(true) ? cs_ - cctz::civil_second(cctz::civil_day(cs_)) : 0;
        return DateTime(cctz::civil_second(ymd) + seconds, tz_);
    }

    // Keep the current offset if the new local time has it, so that changing a field of the later
    // one of repeated times does not move to the earlier one.
    DateTime with_local(const cctz::civil_second& cs) const {
        const DateTime same_offset(tp_ + std::chrono::seconds(cs - cs_), tz_);
        return same_offset.cs_ == cs ? same_offset : DateTime(cs, tz_);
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

    cctz::time_point<cctz::seconds> tp_;
    cctz::civil_second cs_;
    cctz::time_zone tz_;
};

inline std::ostream& operator<<(std::ostream& out, const DateTime& dt) {
    out << dt.to_iso8601_string();
    return out;
}

inline bool operator==(const DateTime& a, const DateTime& b) {
    return a.timestamp() == b.timestamp();
}

inline bool operator!=(const DateTime& a, const DateTime& b) {
    return a.timestamp() != b.timestamp();
}

inline bool operator<(const DateTime& a, const DateTime& b) {
    return a.timestamp() < b.timestamp();
}

inline bool operator<=(const DateTime& a, const DateTime& b) {
    return a.timestamp() <= b.timestamp();
}

inline bool operator>(const DateTime& a, const DateTime& b) {
    return a.timestamp() > b.timestamp();
}

inline bool operator>=(const DateTime& a, const DateTime& b) {
    return a.timestamp() >= b.timestamp();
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
