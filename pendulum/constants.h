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

#ifndef PENDULUM_CONSTANTS_H_
#define PENDULUM_CONSTANTS_H_

#include "pendulum/internal.h"

namespace pendulum {

// Flags are strong types for bool, written as Overflow(true) at the call site. They have no named
// values, and neither a bare bool nor another flag converts to them.

// Whether to carry hours past the end of the day over to the following days, e.g. 25:00 in a train
// timetable.
enum class Overflow : bool {};

// Whether to keep the time of day instead of resetting it to 00:00:00.
enum class KeepTime : bool {};

enum Weekday {
    kSunday,
    kMonday,
    kTuesday,
    kWednesday,
    kThursday,
    kFriday,
    kSaturday,
};

namespace internal {

constexpr int kSecondsPerMinute = 60;
constexpr int kMinutesPerHour = 60;

inline Weekday& week_starts_at() {
    static Weekday weekday = kMonday;
    return weekday;
}

}  // namespace internal

}  // namespace pendulum

#endif  // PENDULUM_CONSTANTS_H_
