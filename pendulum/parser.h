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

#ifndef PENDULUM_PARSER_H_
#define PENDULUM_PARSER_H_

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <string>

#include <cctz/time_zone.h>

#include "pendulum/datetime.h"
#include "pendulum/exceptions.h"
#include "pendulum/helpers.h"

namespace pendulum {

namespace internal {

inline bool is_digit(const std::string& input) {
    return std::all_of(input.begin(), input.end(), [](unsigned char c) { return std::isdigit(c); });
}

// Expands %F, %R and %T, because cctz does not parse them by itself and std::get_time(), which it
// uses on Windows, rejects %F and misreads %R.
inline std::string expand_format(const std::string& fmt) {
    std::string expanded;

    for (size_t i = 0; i < fmt.size(); ++i) {
        if (fmt[i] != '%' || i + 1 == fmt.size()) {
            expanded += fmt[i];
            continue;
        }

        const char spec = fmt[++i];

        if (spec == 'F') {
            expanded += "%Y-%m-%d";
        } else if (spec == 'R') {
            expanded += "%H:%M";
        } else if (spec == 'T') {
            expanded += "%H:%M:%S";
        } else {
            expanded += '%';
            expanded += spec;
        }
    }

    return expanded;
}

inline DateTime from_ymd(const std::string& input, const std::string& tz = "UTC") {
    if (input.size() < 5) {
        throw UnsupportedFormat("input: " + input + " - format: %Y%m%d");
    }

    if (!is_digit(input)) {
        throw UnsupportedFormat("input: " + input + " - format: %Y%m%d");
    }

    int year = 0, month = 0, day = 0;

    try {
        year = std::stoi(input.substr(0, input.size() - 4));
        month = std::stoi(input.substr(input.size() - 4, 2));
        day = std::stoi(input.substr(input.size() - 2, 2));
    } catch (const std::invalid_argument& e) {
        throw UnsupportedFormat("input: " + input + " - format: %Y%m%d - " + e.what());
    } catch (const std::out_of_range& e) {
        throw UnsupportedFormat("input: " + input + " - format: %Y%m%d - " + e.what());
    }

    DateTime dt(year, month, day, tz);

    // input must be normalized before creating a DateTime instance
    if (dt.year() != year || dt.month() != month || dt.day() != day) {
        throw UnsupportedFormat("input: " + input + " - format: %Y%m%d");
    }

    return dt;
}

// cctz rejects hours past 23, so replace them with an hour that it accepts and add them afterward.
// The two digits to replace are the hour if replacing them with 00 and 01 gives times an hour
// apart.
inline optional<DateTime> parse_overflowed_hour(const std::string& input, const std::string& fmt,
                                                const TimeZone& tz) {
    const auto& utc = cctz::utc_time_zone();
    const auto utc_plus_1 = cctz::fixed_time_zone(std::chrono::hours(1));
    const bool has_offset_format = fmt.find('z') != std::string::npos;

    for (size_t i = 0; i + 2 <= input.size(); ++i) {
        const auto hour = input.substr(i, 2);
        // Changing the hour of a negative offset also gives times an hour apart
        const bool is_offset = has_offset_format && i > 0 && input[i - 1] == '-';

        if (!is_digit(hour) || hour < "24" || is_offset) {
            continue;
        }

        const auto at_0 = input.substr(0, i) + "00" + input.substr(i + 2);
        const auto at_1 = input.substr(0, i) + "01" + input.substr(i + 2);
        cctz::time_point<std::chrono::seconds> tp, tp_1, shifted;

        if (!cctz::parse(fmt, at_0, utc, &tp) || !cctz::parse(fmt, at_1, utc, &tp_1) ||
            tp_1 - tp != std::chrono::hours(1)) {
            continue;
        }

        // The time zone passed to cctz matters only if the input has no offset
        const bool has_offset = cctz::parse(fmt, at_0, utc_plus_1, &shifted) && shifted == tp;

        tp += std::chrono::hours(std::stoi(hour));
        return has_offset ? DateTime(tp, tz) : DateTime(cctz::convert(tp, utc), tz);
    }

    return nullopt;
}

}  // namespace internal

inline DateTime from_format(const std::string& input, const std::string& fmt,
                            const std::string& tz = "UTC", Overflow overflow = Overflow(false)) {
    const auto& tz_ = internal::timezone(tz);
    cctz::time_point<std::chrono::seconds> tp;

    if (fmt == "%Y%m%d") {
        // cctz cannot parse '%Y%m%d'
        return internal::from_ymd(input, tz);
    }

    const auto& expanded = internal::expand_format(fmt);
    const auto ok = cctz::parse(expanded, input, tz_.instance(), &tp);

    if (!ok && overflow == Overflow(true)) {
        const auto& dt = internal::parse_overflowed_hour(input, expanded, tz_);

        if (dt) {
            return *dt;
        }
    }

    if (!ok) {
        throw UnsupportedFormat("input: " + input + " - format: " + fmt);
    }

    return DateTime(tp, tz_);
}

inline DateTime from_format(const std::string& input, const std::string& fmt, Overflow overflow) {
    return from_format(input, fmt, "UTC", overflow);
}

inline DateTime parse(const std::string& input, const std::string& tz = "UTC",
                      Overflow overflow = Overflow(false)) {
    static const std::string formats[] = {
            // ISO 8601 extended format
            "%E4Y-%m-%dT%H:%M:%S%Ez",
            "%E4Y-%m-%dT%H:%M:%SZ",
            // ISO 8601 datetime format
            "%E4Y%m%dT%H%M%S%z",
            "%E4Y-%m-%d %H:%M:%S",
            // ISO 8601 date format
            "%E4Y-%m-%d",
            "%E4Y-%m",
            "%E4Y%m%d",
            "%E4Y",
    };

    if (input == "now") {
        return now(tz);
    }

    for (const auto& fmt : formats) {
        try {
            return from_format(input, fmt, tz, overflow);
        } catch (const UnsupportedFormat&) {
            continue;
        }
    }

    throw UnsupportedFormat("input: " + input);
}

inline DateTime parse(const std::string& input, Overflow overflow) {
    return parse(input, "UTC", overflow);
}

}  // namespace pendulum

#endif  // PENDULUM_PARSER_H_
