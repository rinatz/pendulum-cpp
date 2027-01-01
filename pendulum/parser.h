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
#include <cstdio>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

#include "pendulum/datetime.h"
#include "pendulum/exceptions.h"
#include "pendulum/helpers.h"

namespace pendulum {

namespace internal {

inline bool is_digit(const std::string& input) {
    return std::all_of(input.begin(), input.end(), [](unsigned char c) { return std::isdigit(c); });
}

inline std::string trim(const std::string& input) {
    const char* spaces = " \t\n\v\f\r";
    const auto begin = input.find_first_not_of(spaces);

    return begin == std::string::npos
                   ? ""
                   : input.substr(begin, input.find_last_not_of(spaces) - begin + 1);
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

struct Parsed {
    date::fields<std::chrono::seconds> fields;
    std::chrono::minutes offset = std::chrono::minutes::min();

    bool has_offset() const { return offset != std::chrono::minutes::min(); }
};

// Returns true if the format has any of the conversion specifiers.
inline bool has_specifier(const std::string& fmt, const std::string& specifiers) {
    for (size_t i = fmt.find('%'); i != std::string::npos; i = fmt.find('%', i)) {
        i = fmt.find_first_not_of("EO0123456789", i + 1);

        if (i == std::string::npos) {
            return false;
        }
        if (specifiers.find(fmt[i++]) != std::string::npos) {
            return true;
        }
    }

    return false;
}

// date reads "+hhmm" with "%z" and "+hh:mm" with "%Ez", and does not read "Z". Accept all of them
// with either specifier by rewriting an offset at the end as "+hhmm". Returns false if the offset
// is out of range.
inline bool normalize_offset(std::string* input, std::string* fmt) {
    const auto ends_with = [](const std::string& s, const std::string& suffix) {
        return s.size() >= suffix.size() &&
               s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
    };

    if (ends_with(*fmt, "%Ez")) {
        fmt->replace(fmt->size() - 3, 3, "%z");
    } else if (!ends_with(*fmt, "%z")) {
        return true;
    }

    if (ends_with(*input, "Z") || ends_with(*input, "z")) {
        input->replace(input->size() - 1, 1, "+0000");
        return true;
    }

    const auto sign = input->find_last_of("+-");

    if (sign == std::string::npos) {
        return false;
    }

    auto digits = input->substr(sign + 1);

    if (digits.size() == 5 && digits[2] == ':') {
        digits.erase(2, 1);
    } else if (digits.size() == 2) {
        digits += "00";
    }

    if (digits.size() != 4 || !is_digit(digits) || digits > "2359" || digits.substr(2) > "59") {
        return false;
    }

    input->replace(sign + 1, std::string::npos, digits);
    return true;
}

// Returns false unless the whole input matches the format.
inline bool parse_fields(const std::string& input, const std::string& fmt, Parsed* out) {
    std::istringstream in(input);
    std::string abbrev;

    *out = Parsed();
    in.imbue(std::locale::classic());
    date::from_stream(in, fmt.c_str(), out->fields, &abbrev, &out->offset);

    return !in.fail() && (in.eof() || in.peek() == std::char_traits<char>::eof());
}

inline optional<DateTime> try_parse(std::string input, std::string fmt, const TimeZone& tz,
                                    Overflow overflow) {
    Parsed parsed;

    input = trim(input);

    if (!normalize_offset(&input, &fmt) || !parse_fields(input, fmt, &parsed)) {
        return nullopt;
    }

    const auto ymd = parsed.fields.ymd;
    const auto seconds = parsed.fields.tod.to_duration().count();

    // A field that the format leaves out is the one of 1970-01-01. date returns 0 both for such a
    // month or day and for one that was read as 0.
    if (!ymd.year().ok()) {
        input += " 1970";
        fmt += " %Y";
    }
    if (static_cast<unsigned>(ymd.month()) == 0) {
        if (has_specifier(fmt, "mbBhcDFx")) {
            return nullopt;
        }
        input += " 01";
        fmt += " %m";
    }
    if (static_cast<unsigned>(ymd.day()) == 0) {
        if (has_specifier(fmt, "decDFx")) {
            return nullopt;
        }
        input += " 01";
        fmt += " %d";
    }

    // date does not check the ranges of the time and carries 61 minutes over to the hour. Parse
    // again with the resulting time added, which fails if it differs from what the input says.
    if (parsed.fields.has_tod) {
        char time[64];
        std::snprintf(time, sizeof(time), " %02d %02d %02d", static_cast<int>(seconds / 3600),
                      static_cast<int>(seconds / 60 % 60), static_cast<int>(seconds % 60));
        input += time;
        fmt += " %H %M %S";
    }

    if (!parse_fields(input, fmt, &parsed) || !parsed.fields.ymd.ok()) {
        return nullopt;
    }

    if (overflow == Overflow::kReject && seconds >= 24 * 3600) {
        return nullopt;
    }

    const date::local_seconds local =
            date::local_days(parsed.fields.ymd) + std::chrono::seconds(seconds);

    if (parsed.has_offset()) {
        return DateTime(date::sys_seconds(local.time_since_epoch() - parsed.offset), tz);
    }

    return DateTime(local, tz);
}

}  // namespace internal

inline DateTime from_format(const std::string& input, const std::string& fmt,
                            const std::string& tz = "UTC", Overflow overflow = Overflow::kReject) {
    if (fmt == "%Y%m%d") {
        // date cannot parse years over 4 digits
        return internal::from_ymd(input, tz);
    }

    const auto dt = internal::try_parse(input, fmt, internal::timezone(tz), overflow);

    if (!dt) {
        throw UnsupportedFormat("input: " + input + " - format: " + fmt);
    }

    return *dt;
}

inline DateTime from_format(const std::string& input, const std::string& fmt, Overflow overflow) {
    return from_format(input, fmt, "UTC", overflow);
}

inline DateTime parse(const std::string& text, const std::string& tz = "UTC",
                      Overflow overflow = Overflow::kReject) {
    static const std::string formats[] = {
            // ISO 8601 extended format
            "%Y-%m-%dT%H:%M:%S%Ez",
            // ISO 8601 datetime format
            "%Y%m%dT%H%M%S%z",
            "%Y-%m-%d %H:%M:%S",
            // ISO 8601 date format
            "%Y-%m-%d",
            "%Y-%m",
            "%Y%m%d",
            "%Y",
    };

    const auto input = internal::trim(text);

    if (input == "now") {
        return now(tz);
    }

    const auto timezone = internal::timezone(tz);

    // All the formats start with a 4-digit year
    if (input.size() >= 4 && internal::is_digit(input.substr(0, 4))) {
        for (const auto& fmt : formats) {
            const auto dt = internal::try_parse(input, fmt, timezone, overflow);

            if (dt) {
                return *dt;
            }
        }
    }

    throw UnsupportedFormat("input: " + input);
}

inline DateTime parse(const std::string& input, Overflow overflow) {
    return parse(input, "UTC", overflow);
}

}  // namespace pendulum

#endif  // PENDULUM_PARSER_H_
