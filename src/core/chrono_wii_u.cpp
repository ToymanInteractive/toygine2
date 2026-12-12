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
  \file   chrono_wii_u.cpp
  \brief  Definitions for the \ref toy::chrono clocks over the Espresso time base and the console clock.

  The steady counter is OSGetSystemTime(), the Espresso time base: a free-running 64-bit counter reading the time base
  upper and lower registers, ticking at 62156250 Hz, a quarter of the 248.625 MHz bus clock. The system clock reads
  OSGetTime(), the console's wall clock in ticks since 2000-01-01, and OSTicksToCalendarTime(), which splits it into
  fields; with no UTC offset source, it reports a zero offset.
*/

#include <coreinit/systeminfo.h>
#include <coreinit/time.h>

#include "core.hpp"

namespace toy::chrono {

namespace {

/// Timestamp origin in ticks, fixed by initialize()
SteadyClock::rep timestampOrigin = 0;

/// Whether initialize() has run; gates the reading-side asserts
bool initialized = false;

} // namespace

void initialize() noexcept {
  // The time base runs free, so a repeated call only moves the Timestamp origin.
  assert_message(::OSGetSystemInfo()->busClockSpeed / 4 == static_cast<uint32_t>(steadyClockPeriodDenominator),
                 "chrono::initialize: the Espresso time base frequency does not match the platform config");

  timestampOrigin = SteadyClock::nowTicks();
  initialized     = true;
}

SteadyClock::time_point SteadyClock::now() noexcept {
  assert_message(initialized, "SteadyClock::now: initialize() has not run");

  return time_point{duration{nowTicks()}};
}

SteadyClock::rep SteadyClock::nowTicks() noexcept {
  return static_cast<rep>(::OSGetSystemTime());
}

SteadyClock::rep SteadyClock::frequency() noexcept {
  return steadyClockPeriodDenominator;
}

CalendarTime SystemClock::now() noexcept {
  OSCalendarTime calendar{};
  ::OSTicksToCalendarTime(::OSGetTime(), &calendar);

  // The console clock starts at 2000-01-01, so a reading inside that year is the epoch plus the uptime, not a date.
  if (calendar.tm_year > 2000) {
    return CalendarTime{.year            = static_cast<int16_t>(calendar.tm_year),
                        .month           = static_cast<uint8_t>(calendar.tm_mon + 1),
                        .day             = static_cast<uint8_t>(calendar.tm_mday),
                        .dayOfWeek       = static_cast<uint8_t>(calendar.tm_wday),
                        .hour            = static_cast<uint8_t>(calendar.tm_hour),
                        .minute          = static_cast<uint8_t>(calendar.tm_min),
                        .second          = static_cast<uint8_t>(calendar.tm_sec),
                        .millisecond     = static_cast<uint16_t>(calendar.tm_msec),
                        .tzOffsetMinutes = 0};
  }

  return CalendarTime::fromUptime(Duration<int64_t, std::milli>{Timestamp::now().milliseconds()});
}

Timestamp Timestamp::now() noexcept {
  assert_message(initialized, "Timestamp::now: initialize() has not run");

  const auto delta = SteadyClock::nowTicks() - timestampOrigin;

  const int64_t milliseconds = delta / steadyClockPeriodDenominator * 1000
                               + delta % steadyClockPeriodDenominator * 1000 / steadyClockPeriodDenominator;

  return fromMilliseconds(milliseconds);
}

} // namespace toy::chrono
