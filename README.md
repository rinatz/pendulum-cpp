# `Pendulum C++`

`Pendulum C++` is a simple wrapper around [cctz] inspired by [Pendulum] that is beautiful Python library.

![](https://img.shields.io/static/v1?logo=c%2B%2B&label=Language&message=C%2B%2B11&color=00599C)

**Contents**

- [Requirements](#requirements)
- [Usage](#usage)
- [How to develop](#how-to-develop)

## Requirements

- [cctz] (2.4 or later on Windows, to get the local time zone)

### Time zone database on Windows

Windows has no time zone database that cctz can read. Set the environment variable `TZDIR` to a
directory of compiled time zone files, such as the one in the Python package `tzdata`.

```
> pip install tzdata
> python -c "import os, tzdata; print(os.path.join(os.path.dirname(tzdata.__file__), 'zoneinfo'))"
> set TZDIR=<the directory printed above>
```

Without it, every time zone except UTC and fixed offsets throws `pendulum::InvalidTimezone`. This
includes `"local"`, which `pendulum::now()` and `pendulum::today()` use by default.

## Usage

Pendulum C++ is a header-only library, meaning you can use it by simply copying the `pendulum` directory into your project.

### Include

```cpp
#include <pendulum/pendulum.h>
```

### Build

```
$ g++ -std=c++11 -I<INCLUDE_PATH> -L<LIBRARY_PATH> <SOURCES> -lcctz
```

### Instantiation

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3);

// UTC
dt.timezone_name();
```

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3, "Asia/Tokyo");

// Asia/Tokyo
dt.timezone_name();
```

```cpp
const auto& now = pendulum::now();              // 2020-04-05T13:21:37+09:00
const auto& today = pendulum::today();          // 2020-04-05T00:00:00+09:00
const auto& yesterday = pendulum::yesterday();  // 2020-04-04T00:00:00+09:00
const auto& tomorrow = pendulum::tomorrow();    // 2020-04-06T00:00:00+09:00
```

The time zone `"local"` is the time zone of the OS. The string that `timezone_name()` returns for it
depends on the OS.

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3, "local");
```

### Parsing

```cpp
// 2020-04-03T00:00:00+09:00
const auto& dt = pendulum::from_format("2020-04-03", "%Y-%m-%d", "Asia/Tokyo");

// 2015-06-10T00:00:00+09:00
const auto& dt = pendulum::parse("2015-06-10", "Asia/Tokyo");

// 2000-01-05T00:00:00+09:00
const auto& dt = pendulum::parse("20000105", "Asia/Tokyo");
```

### std::tm struct conversion

```cpp
// 2020-10-24T15:36:02+00:00
time_t timestamp = std::time(nullptr);
const auto& dt = pendulum::from_timestamp(timestamp);

// 2020-10-25T00:36:02+09:00
const std::tm* localtime = std::localtime(&timestamp);
const auto& dt = pendulum::from_localtime(*localtime);

// 2020-10-24T15:36:02+00:00
const std::tm* gmtime = std::gmtime(&timestamp);
const auto& dt = pendulum::from_gmtime(*gmtime);

// Converts to localtime
std::tm localtime;
dt.mktime(&localtime);

// Converts to gmtime
std::tm gmtime;
dt.mkgmtime(&gmtime);
```

### std::chrono conversion

```cpp
using namespace std::chrono;

const auto& now = system_clock::now();

// From std::chrono::time_point
pendulum::DateTime dt(now, "Asia/Tokyo");   // 2020-04-03T21:54:13+09:00

// To std::chrono::time_point
system_clock::time_point tp = dt.time_point();

// From a period to std::chrono::seconds
pendulum::period(dt, dt.add_hours(2)).duration();   // 7200s
```

The time zone is UTC if omitted.

### Attributes

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3, 21, 54, 13, "Asia/Tokyo");

dt.year();          // 2020
dt.month();         // 4
dt.day();           // 3
dt.hour();          // 21
dt.minute();        // 54
dt.second();        // 13
dt.day_of_week();   // 5 [0: Sunday, 1: Monday, ..., 6: Saturday]
dt.day_of_year();   // 94
dt.week_of_month(); // 1
dt.quarter();       // 2
dt.timestamp();     // 1585918453
dt.timezone_name(); // "Asia/Tokyo"
dt.offset();        // 32400
dt.offset_hours();  // 9.0
```

### Comparisons

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3, 21, 54, 13, "Asia/Tokyo");

dt.is_past();       // true if it is before now
dt.is_future();     // true if it is after now

dt.is_same_day(pendulum::datetime(2020, 4, 3, "Asia/Tokyo"));   // true
```

`is_same_day()` compares the local dates, each in its own time zone.

### Nonexistent dates

Specifying a date or time that does not exist throws `pendulum::InvalidDateTime`. This applies to
instantiation and to the [fluent helpers](#fluent-helpers).

```cpp
pendulum::datetime(2020, 6, 31);            // throws InvalidDateTime
pendulum::datetime(2020, 5, 31).month(6);   // throws InvalidDateTime
```

Pass `pendulum::Overflow(true)` to `at()` to accept hours past the end of the day, such as 25:30 in
a train timetable. Minutes and seconds must still be valid.

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3);

dt.at(25, 30, 0);                            // throws InvalidDateTime
dt.at(25, 30, 0, pendulum::Overflow(true));  // 2020-04-04T01:30:00+00:00
```

`parse()` and `from_format()` accept it too.

```cpp
// 2027-01-02T01:30:00+09:00
pendulum::parse("2027-01-01 25:30:00", "Asia/Tokyo", pendulum::Overflow(true));

// 2027-01-02T01:30:00+00:00
pendulum::parse("2027-01-01 25:30:00", pendulum::Overflow(true));
```

Adding or subtracting years and months is clamped to the end of the month instead.

```cpp
pendulum::datetime(2020, 5, 31).add_months(1);  // 2020-06-30T00:00:00+00:00
```

### Daylight saving time

A local time that is skipped when clocks go forward moves forward by the length of the gap. A local
time that is repeated when clocks go back is the earlier one.

```cpp
// 2017-03-26T03:30:00+02:00
auto dt = pendulum::datetime(2017, 3, 26, 2, 30, 0, "Europe/Paris");

// 2017-10-29T02:30:00+02:00
dt = pendulum::datetime(2017, 10, 29, 2, 30, 0, "Europe/Paris");

// 2017-10-29T02:30:00+01:00
dt = dt.add_hours(1);
```

Adding years, months and days keeps the local time, and adding hours, minutes and seconds adds
elapsed time.

### Fluent helpers

```cpp
auto dt = pendulum::datetime(2020, 4, 3, 22, 18, 26, "Asia/Tokyo");

dt = dt.year(2021);                 // 2021-04-03T22:18:26+09:00
dt = dt.minute(14);                 // 2020-04-03T22:14:26+09:00
dt = dt.on(2021, 5, 10);            // 2020-05-10T22:18:26+09:00
dt = dt.at(10, 25, 16);             // 2020-04-03T10:25:16+09:00
dt = dt.timezone("US/Hawaii");      // 2020-04-03T22:18:26-10:00
dt = dt.in_timezone("US/Hawaii");   // 2020-04-03T03:18:26-10:00
dt = dt.offset_hours(4);            // 2020-04-03T22:18:26+04:00
dt = dt.in_offset_hours(4);         // 2020-04-03T17:18:26+04:00
```

### String formatting

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3, 22, 18, 26, "Asia/Tokyo");

std::cout << dt;                                        // 2020-04-03T22:18:26+09:00
std::cout << dt.to_date_string();                       // 2020-04-03
std::cout << dt.to_time_string();                       // 22:18:26
std::cout << dt.to_datetime_string();                   // 2020-04-03 22:18:26
std::cout << dt.to_iso8601_string();                    // 2020-04-03T22:18:26+09:00
std::cout << dt.format("at %H:%M:%S on %d/%m, %Y");     // at 22:18:26 on 03/04, 2020
```

### Additions and Subtractions

```cpp
auto dt = pendulum::datetime(2020, 4, 3, 22, 18, 26, "Asia/Tokyo");

dt = dt.add_years(3);           // 2023-04-03 22:18:26
dt = dt.add_months(1);          // 2020-05-03 22:18:26
dt = dt.add_days(30);           // 2020-05-03 22:18:26
dt = dt.add_hours(2);           // 2020-04-04 00:18:26
dt = dt.add_minutes(73);        // 2020-04-03 23:31:26
dt = dt.add_seconds(92);        // 2020-04-03 22:19:58

dt = dt.subtract_years(3);      // 2017-04-03 22:18:26
dt = dt.subtract_months(1);     // 2020-03-03 22:18:26
dt = dt.subtract_days(30);      // 2020-03-03 22:18:26
dt = dt.subtract_hours(2);      // 2020-04-03 20:18:26
dt = dt.subtract_minutes(73);   // 2020-04-03 21:05:26
dt = dt.subtract_seconds(92);   // 2020-04-03 22:16:54
```

### Modifiers

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3, 15, 0, 0);

dt.start_of("year");    // 2020-01-01 00:00:00
dt.start_of("month");   // 2020-04-01 00:00:00
dt.start_of("day");     // 2020-04-03 00:00:00
dt.start_of("week");    // 2020-03-30 00:00:00 (Monday)

dt.next(pendulum::kWednesday);      // 2020-04-08 00:00:00
dt.next();                          // 2020-04-10 00:00:00
dt.next(pendulum::KeepTime(true));  // 2020-04-10 15:00:00

dt.previous(pendulum::kSunday);         // 2020-03-29 00:00:00
dt.previous();                          // 2020-03-27 00:00:00
dt.previous(pendulum::KeepTime(true));  // 2020-03-27 15:00:00
```

`first_of()`, `last_of()` and `nth_of()` find a day in the month, quarter or year.

```cpp
dt.first_of("month");                           // 2020-04-01 00:00:00
dt.first_of("month", pendulum::kMonday);        // 2020-04-06 00:00:00
dt.last_of("quarter");                          // 2020-06-30 00:00:00
dt.last_of("month", pendulum::kFriday);         // 2020-04-24 00:00:00
dt.nth_of("month", 2, pendulum::kMonday);       // 2020-04-13 00:00:00
dt.nth_of("month", 5, pendulum::kMonday);       // throws InvalidDateTime
```

It can change the start of week from Monday to Sunday (and other weekdays).

```cpp
pendulum::week_starts_at(pendulum::kSunday);
dt.start_of("week");    // 2020-03-29 00:00:00 (Sunday)
```

### Period

```cpp
const auto& start = pendulum::datetime(2020, 1, 1);
const auto& stop = pendulum::datetime(2025, 12, 31);
const auto& period = pendulum::period(start, stop);

for (const auto& dt : period.range("years")) {
    std::cout << dt.to_date_string();   // 2020-01-01, 2021-01-01, ...
}

for (const auto& dt : period.range("months")) {
    std::cout << dt.to_date_string();   // 2020-01-01, 2020-02-01, ...
}

for (const auto& dt : period.range("days")) {
    std::cout << dt.to_date_string();   // 2020-01-01, 2020-01-02, ...
}
```

```cpp
const auto& period =
        pendulum::period(pendulum::datetime(2020, 1, 31), pendulum::datetime(2021, 3, 1));

period.in_years();          // 1
period.in_months();         // 13
period.in_weeks();          // 56
period.remaining_days();    // 3
period.in_days();           // 395
period.in_hours();          // 9480
```

Years, months, weeks and days are counted in the time zone of the start, and a part of a unit is not
counted. They are negative if the stop is before the start.

### Low-level API

The underlying [cctz] objects are available when you need to use cctz directly.

```cpp
const auto& dt = pendulum::datetime(2020, 4, 3, 21, 54, 13, "Asia/Tokyo");

const cctz::civil_second& cs = dt.instance();       // 2020-04-03T21:54:13
const cctz::time_zone& tz = dt.timezone();          // Asia/Tokyo
const cctz::civil_day ymd = dt.date().instance();   // 2020-04-03

// From cctz objects
pendulum::DateTime(cs, tz);
pendulum::Date(ymd);
```

These functions depend on the types of cctz, so they may change incompatibly in a future release.
Use them only if you can accept that.

### Testing

```cpp
const auto& cpp98 = pendulum::datetime(1998, 9, 1);

// Set the mock
pendulum::set_test_now(cpp98);
pendulum::now();        // 1998-09-01T00:00:00+00:00

// Clear the mock
pendulum::set_test_now();
pendulum::now();        // 2020-04-04T23:30:52+09:00

// Scoped mock
pendulum::test(cpp98, [&]() {
    pendulum::now();    // 1998-09-01T00:00:00+00:00
});
pendulum::now();        // 2020-04-04T23:30:52+09:00
```

## Migrating from 1.x to 2.0

### Flags

Flags are now strong types for `bool`, so that the meaning is always written at the call site. They
take a variable too, such as `pendulum::KeepTime(flag)`.

| 1.x | 2.0 |
| --- | --- |
| `dt.at(25, 30, 0, pendulum::Overflow::kAllow)` | `dt.at(25, 30, 0, pendulum::Overflow(true))` |
| `dt.at(25, 30, 0, pendulum::Overflow::kReject)` | `dt.at(25, 30, 0, pendulum::Overflow(false))` |
| `dt.next(true)` | `dt.next(pendulum::KeepTime(true))` |
| `dt.previous(pendulum::kMonday, true)` | `dt.previous(pendulum::kMonday, pendulum::KeepTime(true))` |

The 1.x forms no longer compile. Leaving a flag out still means `false`.

### Daylight saving time

These results change only around clock changes. The examples are in `Europe/Paris`.

| Code | 1.x | 2.0 |
| --- | --- | --- |
| `datetime(2017, 3, 26, 2, 30, 0, tz)`, a skipped time | 03:00+02:00 | 03:30+02:00 |
| `datetime(2017, 3, 26, 1, 0, 0, tz).add_hours(2)` | 03:00+02:00 | 04:00+02:00 |
| `datetime(2017, 3, 25, 12, 0, 0, tz).add_hours(24)` | 12:00 the next day | 13:00 the next day |
| `from_timestamp(1509240600, tz)`, the later of repeated times | 02:30+02:00 | 02:30+01:00 |

`add_hours()`, `add_minutes()` and `add_seconds()` now add elapsed time. Use `add_days(1)` to get the
same local time on the next day.

### Period

- `in_hours()`, `in_minutes()` and `in_seconds()` return `std::int64_t` instead of `int`.
- `range("months")` and `range("years")` count from the start, so a range from January 31 gives
  February 29, March 31 and April 30 in 2020. In 1.x, it gave February 29, March 29 and April 29.
- `DateTimeIterator::Add` takes `(const DateTime&, int)` instead of `(const DateTime*)`.

## How to develop

### Project structure

```
.
├── build                       # Build directory
│   ├── Debug
│   │   └── pendulum_test       # Unit test executable (debug version)
│   └── Release
│       └── pendulum_test       # Unit test executable (release version)
├── pendulum                    # Source directory
├── test                        # Source directory for unit tests
├── CMakeLists.txt
├── CMakeUserPresets.json
├── conanfile.py
├── GEMINI.md
├── LICENSE
├── Makefile
├── README.md
├── VERSION
└── version.h.in
```

### Install dependencies

```bash
$ conan install . [-s build_type=Debug|Release] --build=missing
```

### Build executable of unit tests

```bash
$ conan build . [-s build_type=Debug|Release]
```

### Run unit tests

```bash
$ ./build/<Debug|Release>/pendulum_test
```

[Pendulum]:https://pendulum.eustace.io/
[cctz]:https://github.com/google/cctz
