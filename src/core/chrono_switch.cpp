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
  \file   chrono_switch.cpp
  \brief  Definitions for the \ref toy::chrono clocks over the ARM system counter and the time service.

  The steady counter is CNTPCT_EL0, read with armGetSystemTick(): a free-running 64-bit counter ticking at 19.2 MHz
  regardless of the CPU clock. The system clock reads timeGetCurrentTime() and timeToCalendarTimeWithMyRule(), which
  return whole seconds; an unset or unavailable clock falls back to the process uptime.
*/

#include <switch.h>

#include "core.hpp"

namespace toy::chrono {

namespace {

/// Tick count captured by initialize() as the Timestamp origin
SteadyClock::rep timestampOrigin = 0;

/// Set by initialize(); gates the reading-side asserts
bool initialized = false;

} // namespace

void initialize() noexcept {
  // The counter runs free, so a repeated call only moves the Timestamp origin.
  assert_message(::armGetSystemTickFreq() == static_cast<u64>(steadyClockPeriodDenominator),
                 "chrono::initialize: the ARM system counter frequency does not match the platform config");

  timestampOrigin = SteadyClock::nowTicks();
  initialized     = true;
}

SteadyClock::time_point SteadyClock::now() noexcept {
  assert_message(initialized, "SteadyClock::now: initialize() has not run");

  return time_point{duration{nowTicks()}};
}

SteadyClock::rep SteadyClock::nowTicks() noexcept {
  return static_cast<rep>(::armGetSystemTick());
}

SteadyClock::rep SteadyClock::frequency() noexcept {
  return steadyClockPeriodDenominator;
}

CalendarTime SystemClock::now() noexcept {
  u64                        timestamp = 0;
  TimeCalendarTime           calendarTime{};
  TimeCalendarAdditionalInfo calendarInfo{};

  // A zero reading means the clock was never set, so the calendar is synthesized from the process uptime.
  if (R_SUCCEEDED(::timeGetCurrentTime(::TimeType_UserSystemClock, &timestamp)) && timestamp != 0
      && R_SUCCEEDED(::timeToCalendarTimeWithMyRule(timestamp, &calendarTime, &calendarInfo)))
    return CalendarTime{.year            = static_cast<int16_t>(calendarTime.year),
                        .month           = calendarTime.month,
                        .day             = calendarTime.day,
                        .dayOfWeek       = static_cast<uint8_t>(calendarInfo.wday),
                        .hour            = calendarTime.hour,
                        .minute          = calendarTime.minute,
                        .second          = calendarTime.second,
                        .millisecond     = 0,
                        .tzOffsetMinutes = static_cast<int16_t>(calendarInfo.offset / 60)};

  // CNTPCT_EL0 counts from console power-on, so subtracting the initialize() origin yields the process uptime.
  const auto elapsed = SteadyClock::duration{SteadyClock::nowTicks() - timestampOrigin};

  return CalendarTime::fromUptime(duration_cast<Duration<int64_t, std::milli>>(elapsed));
}

Timestamp Timestamp::now() noexcept {
  assert_message(initialized, "Timestamp::now: initialize() has not run");

  const auto delta = SteadyClock::nowTicks() - timestampOrigin;

  const int64_t milliseconds = delta / steadyClockPeriodDenominator * 1000
                               + delta % steadyClockPeriodDenominator * 1000 / steadyClockPeriodDenominator;

  return fromMilliseconds(milliseconds);
}

} // namespace toy::chrono
