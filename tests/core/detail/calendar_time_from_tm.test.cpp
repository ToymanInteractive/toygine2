//
// Copyright (c) 2026 Toyman Interactive
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this
// software and associated documentation files (the "Software"), to deal in the Software
// without restriction, including without limitation the rights to use, copy, modify, merge,
// publish, distribute, sublicense, and / or sell copies of the Software, and to permit
// persons to whom the Software is furnished to do so, subject to the following conditions :
//
// The above copyright notice and this permission notice shall be included in all copies or
// substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
// PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
// FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.
//
/*!
  \file   calendar_time_from_tm.test.cpp
  \brief  Unit tests for the toy::detail::calendarTimeFromTm() broken-down time mapping.
*/

#include "core.hpp"
#include "toy_test.hpp"

#if __has_include(<ctime>)

#include "core/detail/calendar_time_from_tm.hpp"

namespace toy::detail {

namespace {

// 2026-12-20 (Sunday) 12:34:56 UTC maps field by field, and the tail fields stay zero.
static_assert(calendarTimeFromTm(std::tm{.tm_sec   = 56,
                                         .tm_min   = 34,
                                         .tm_hour  = 12,
                                         .tm_mday  = 20,
                                         .tm_mon   = 11,
                                         .tm_year  = 126,
                                         .tm_wday  = 0,
                                         .tm_yday  = 353,
                                         .tm_isdst = 0})
                == toy::chrono::CalendarTime{.year            = 2026,
                                             .month           = 12,
                                             .day             = 20,
                                             .dayOfWeek       = 0,
                                             .hour            = 12,
                                             .minute          = 34,
                                             .second          = 56,
                                             .millisecond     = 0,
                                             .tzOffsetMinutes = 0},
              "calendarTimeFromTm must map every tm field and zero the tail fields");

} // namespace

TEST_CASE("detail/calendar_time_from_tm/maps_broken_down_time") {
  const std::tm winter = {.tm_sec   = 56,
                          .tm_min   = 34,
                          .tm_hour  = 12,
                          .tm_mday  = 20,
                          .tm_mon   = 11,
                          .tm_year  = 126,
                          .tm_wday  = 0,
                          .tm_yday  = 353,
                          .tm_isdst = 0};

  CHECK(calendarTimeFromTm(winter)
        == toy::chrono::CalendarTime{.year            = 2026,
                                     .month           = 12,
                                     .day             = 20,
                                     .dayOfWeek       = 0,
                                     .hour            = 12,
                                     .minute          = 34,
                                     .second          = 56,
                                     .millisecond     = 0,
                                     .tzOffsetMinutes = 0});

  const std::tm summer = {.tm_sec   = 7,
                          .tm_min   = 8,
                          .tm_hour  = 9,
                          .tm_mday  = 21,
                          .tm_mon   = 5,
                          .tm_year  = 126,
                          .tm_wday  = 0,
                          .tm_yday  = 171,
                          .tm_isdst = 1};

  CHECK(calendarTimeFromTm(summer)
        == toy::chrono::CalendarTime{.year            = 2026,
                                     .month           = 6,
                                     .day             = 21,
                                     .dayOfWeek       = 0,
                                     .hour            = 9,
                                     .minute          = 8,
                                     .second          = 7,
                                     .millisecond     = 0,
                                     .tzOffsetMinutes = 0});
}

} // namespace toy::detail

#endif // __has_include(<ctime>)
