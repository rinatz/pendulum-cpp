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

#ifndef PENDULUM_INTERNAL_H_
#define PENDULUM_INTERNAL_H_

#include <chrono>

#include <tl/optional.hpp>

// Defined if <chrono> has the calendar types of C++20, such as std::chrono::year_month_day.
// __cpp_lib_chrono does not tell this because it also requires the other features of C++20, such as
// time zones.
#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
#if (defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE >= 11) ||      \
        (defined(_LIBCPP_VERSION) && _LIBCPP_VERSION >= 14000) || \
        (defined(_MSC_VER) && _MSC_VER >= 1929)
#define PENDULUM_HAS_CHRONO_CALENDAR
#endif
#endif

namespace pendulum {
namespace internal {

using tl::nullopt;
using tl::optional;

}  // namespace internal
}  // namespace pendulum

#endif  // PENDULUM_INTERNAL_H_
