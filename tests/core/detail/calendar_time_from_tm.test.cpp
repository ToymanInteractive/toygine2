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

// Positional initialization: the trailing extension fields of std::tm differ between platforms.
constexpr std::tm makeTm(int second, int minute, int hour, int day, int month, int year, int dayOfWeek, int yearDay,
                         int isDst) {
  std::tm calendar{};

  calendar.tm_sec   = second;
  calendar.tm_min   = minute;
  calendar.tm_hour  = hour;
  calendar.tm_mday  = day;
  calendar.tm_mon   = month;
  calendar.tm_year  = year;
  calendar.tm_wday  = dayOfWeek;
  calendar.tm_yday  = yearDay;
  calendar.tm_isdst = isDst;

  return calendar;
}

} // namespace

TEST_CASE("detail/calendar_time_from_tm/maps_broken_down_time") {
  // 2026-12-20, a Sunday.
  const std::tm winter = makeTm(56, 34, 12, 20, 11, 126, 0, 353, 0);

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

  // 2026-06-18, a Thursday carrying the daylight-saving flag.
  const std::tm summer = makeTm(7, 8, 9, 18, 5, 126, 4, 168, 1);

  CHECK(calendarTimeFromTm(summer)
        == toy::chrono::CalendarTime{.year            = 2026,
                                     .month           = 6,
                                     .day             = 18,
                                     .dayOfWeek       = 4,
                                     .hour            = 9,
                                     .minute          = 8,
                                     .second          = 7,
                                     .millisecond     = 0,
                                     .tzOffsetMinutes = 0});

  static_assert(calendarTimeFromTm(makeTm(56, 34, 12, 20, 11, 126, 0, 353, 0))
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
}

} // namespace toy::detail

#endif // __has_include(<ctime>)
