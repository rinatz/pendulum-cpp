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

#ifndef PENDULUM_DATE_H_
#define PENDULUM_DATE_H_

#include <algorithm>
#include <chrono>
#include <functional>
#include <locale>
#include <sstream>
#include <string>

#include "pendulum/date_config.h"

#include <date/date.h>

#include "pendulum/constants.h"
#include "pendulum/exceptions.h"

namespace pendulum {

namespace internal {

inline bool is_valid_date(int y, int m, int d) {
    // Check the ranges first because date::year, month and day silently truncate the values
    return static_cast<int>(date::year::min()) <= y && y <= static_cast<int>(date::year::max()) &&
           1 <= m && m <= 12 && 1 <= d && d <= 31 &&
           (date::year(y) / date::month(m) / date::day(d)).ok();
}

inline date::year_month_day to_ymd(date::sys_days days) {
    static const date::sys_days min = date::year::min() / date::month(1) / date::day(1);
    static const date::sys_days max = date::year::max() / date::month(12) / date::day(31);

    if (days < min || max < days) {
        throw InvalidDateTime("Date is out of range");
    }

    return days;
}

inline std::string format(const std::string& fmt, date::local_seconds local,
                          const std::string& abbrev, std::chrono::seconds offset) {
    const auto days = date::floor<date::days>(local);
    const date::fields<std::chrono::seconds> fields(
            date::year_month_day(days), date::hh_mm_ss<std::chrono::seconds>(local - days));

    std::ostringstream out;
    out.imbue(std::locale::classic());
    date::to_stream(out, fmt.c_str(), fields, &abbrev, &offset);

    if (!out) {
        throw UnsupportedFormat("format: " + fmt);
    }

    return out.str();
}

}  // namespace internal

class Date {
   public:
    //
    // Instantiation
    //

    Date() : Date(1970, 1, 1) {}

    Date(int y, int m, int d) {
        if (!internal::is_valid_date(y, m, d)) {
            throw InvalidDateTime("Invalid date: " + std::to_string(y) + "-" + std::to_string(m) +
                                  "-" + std::to_string(d));
        }

        ymd_ = date::year(y) / date::month(m) / date::day(d);
    }

    explicit Date(const date::year_month_day& ymd)
            : Date(static_cast<int>(ymd.year()), static_cast<unsigned>(ymd.month()),
                   static_cast<unsigned>(ymd.day())) {}
    Date(const Date&) = default;
    Date(Date&&) = default;

    virtual ~Date() = default;

    Date& operator=(const Date&) = default;
    Date& operator=(Date&&) = default;

    //
    // Attributes
    //

    int year() const { return static_cast<int>(ymd_.year()); }
    int month() const { return static_cast<unsigned>(ymd_.month()); }
    int day() const { return static_cast<unsigned>(ymd_.day()); }

    Weekday day_of_week() const { return static_cast<Weekday>(date::weekday(ymd_).c_encoding()); }

    int day_of_year() const {
        const date::sys_days new_year = ymd_.year() / date::month(1) / date::day(1);
        return (date::sys_days(ymd_) - new_year).count() + 1;
    }
    int week_of_month() const { return week_of_year() - day(1).week_of_year() + 1; }
    int week_of_year() const { return std::stoi(format("%V")); }

    bool is_leap_year() const {
        return (year() % 4 == 0 && year() % 100 != 0) || year() % 400 == 0;
    }

    int days_in_month() const {
        if (month() == 2) {
            return is_leap_year() ? 29 : 28;
        }
        if (month() == 4 || month() == 6 || month() == 9 || month() == 11) {
            return 30;
        }
        return 31;
    }

    //
    // Fluent helpers
    //

    Date year(int y) const { return on(y, month(), day()); }
    Date month(int m) const { return on(year(), m, day()); }
    Date day(int d) const { return on(year(), month(), d); }
    Date on(int y, int m, int d) const { return Date(y, m, d); }

    //
    // String formatting
    //

    std::string to_date_string() const { return format("%Y-%m-%d"); }

    std::string format(const std::string& fmt) const {
        return internal::format(fmt, date::local_days(ymd_), "UTC", std::chrono::seconds(0));
    }

    //
    // Additions and Subtractions
    //

    Date add_years(int y) const { return add(y, 0, 0); }
    Date add_months(int m) const { return add(0, m, 0); }
    Date add_days(int d) const { return add(0, 0, d); }

    Date add(int y, int m, int d) const {
        const long long months = (static_cast<long long>(year()) + y) * 12 + (month() - 1) + m;
        const auto new_month = static_cast<int>((months % 12 + 12) % 12);
        const auto new_year = (months - new_month) / 12;

        if (new_year < static_cast<int>(date::year::min()) ||
            new_year > static_cast<int>(date::year::max())) {
            throw InvalidDateTime("Date is out of range");
        }

        // Clamp day for month addition/subtraction
        const Date first(static_cast<int>(new_year), new_month + 1, 1);
        const auto clamped = first.day(std::min(day(), first.days_in_month()));

        return Date(internal::to_ymd(date::sys_days(clamped.ymd_) + date::days(d)));
    }

    Date subtract_years(int y) const { return add_years(-y); }
    Date subtract_months(int m) const { return add_months(-m); }
    Date subtract_days(int d) const { return add_days(-d); }
    Date subtract(int y, int m, int d) const { return add(-y, -m, -d); }

    //
    // Modifiers
    //

    Date next() const { return next(day_of_week()); }

    Date next(Weekday weekday) const {
        const int days = (weekday - day_of_week() + 7) % 7;
        return add_days(days == 0 ? 7 : days);
    }

    Date previous() const { return previous(day_of_week()); }

    Date previous(Weekday weekday) const {
        const int days = (day_of_week() - weekday + 7) % 7;
        return subtract_days(days == 0 ? 7 : days);
    }

    Date start_of(const std::string& unit) const {
        if (unit == "year") {
            return start_of_year();
        }
        if (unit == "month") {
            return start_of_month();
        }
        if (unit == "day") {
            return start_of_day();
        }
        if (unit == "week") {
            return start_of_week();
        }
        throw InvalidUnit("unit for start_of(): " + unit);
    }

    Date end_of(const std::string& unit) const {
        if (unit == "year") {
            return end_of_year();
        }
        if (unit == "month") {
            return end_of_month();
        }
        if (unit == "day") {
            return end_of_day();
        }
        if (unit == "week") {
            return end_of_week();
        }
        throw InvalidUnit("unit for end_of(): " + unit);
    }

    //
    // Internals
    //

    void instance(const date::year_month_day& ymd) { *this = Date(ymd); }

    const date::year_month_day& instance() const { return ymd_; }

   private:
    Date start_of_year() const { return on(year(), 1, 1); }
    Date start_of_month() const { return on(year(), month(), 1); }
    Date start_of_day() const { return *this; }

    Date start_of_week() const {
        const auto wday = internal::week_starts_at();

        if (day_of_week() == wday) {
            return *this;
        }

        return previous(wday);
    }

    Date end_of_year() const { return on(year(), 12, 31); }
    Date end_of_month() const { return day(days_in_month()); }
    Date end_of_day() const { return *this; }

    Date end_of_week() const {
        const auto weekday = internal::week_starts_at();
        return next(weekday).add_days(-1);
    }

    date::year_month_day ymd_;
};

inline std::ostream& operator<<(std::ostream& out, const Date& date) {
    out << date.to_date_string();
    return out;
}

inline bool operator==(const Date& a, const Date& b) { return a.instance() == b.instance(); }
inline bool operator!=(const Date& a, const Date& b) { return a.instance() != b.instance(); }
inline bool operator<(const Date& a, const Date& b) { return a.instance() < b.instance(); }
inline bool operator<=(const Date& a, const Date& b) { return a.instance() <= b.instance(); }
inline bool operator>(const Date& a, const Date& b) { return a.instance() > b.instance(); }
inline bool operator>=(const Date& a, const Date& b) { return a.instance() >= b.instance(); }

}  // namespace pendulum

namespace std {

template <>
struct hash<pendulum::Date> {
    using result_type = size_t;
    using argument_type = pendulum::Date;

    hash() = default;
    hash(const hash&) = default;
    hash(hash&&) = default;

    virtual ~hash() = default;

    hash& operator=(const hash&) = default;
    hash& operator=(hash&&) = default;

    size_t operator()(const pendulum::Date& date) const {
        return hash<std::string>()(date.to_date_string());
    }
};

}  // namespace std

#endif  // PENDULUM_DATE_H_
