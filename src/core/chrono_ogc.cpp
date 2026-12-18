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
  \file   chrono_ogc.cpp
  \brief  Definitions for the \ref toy::chrono clocks over the PowerPC time base and the system clock.

  The steady counter is SYS_Time(), the PowerPC time base, set from the real-time clock at boot and free-running
  afterwards: 40500000 Hz on the GameCube, 60750000 Hz on the Wii, a quarter of the bus clock. The system clock reads
  time(), the console's wall clock in Unix seconds; the console has no UTC offset source, so the offset is zero.
*/

#include <gccore.h>
#include <time.h>

#include "core.hpp"

namespace toy::chrono {

namespace {

/// Raw tick count the Timestamp origin counts from, taken by initialize()
SteadyClock::rep timestampOrigin = 0;

/// Set by initialize(); gates the reading-side asserts
bool initialized = false;

/// Lower bound for time(); an unset RTC starts here and passes the check
constexpr time_t unixSecondsAtYear2000 = 946'684'800;

} // namespace

void initialize() noexcept {
  timestampOrigin = SteadyClock::nowTicks();
  initialized     = true;
}

SteadyClock::time_point SteadyClock::now() noexcept {
  assert_message(initialized, "SteadyClock::now: initialize() has not run");

  return time_point{duration{nowTicks()}};
}

SteadyClock::rep SteadyClock::nowTicks() noexcept {
  return static_cast<rep>(::SYS_Time());
}

SteadyClock::rep SteadyClock::frequency() noexcept {
  return steadyClockPeriodDenominator;
}

CalendarTime SystemClock::now() noexcept {
  const auto seconds = ::time(nullptr);

  if (tm calendar{}; seconds >= unixSecondsAtYear2000 && ::gmtime_r(&seconds, &calendar) != nullptr) {
    return CalendarTime{.year            = static_cast<int16_t>(calendar.tm_year + 1900),
                        .month           = static_cast<uint8_t>(calendar.tm_mon + 1),
                        .day             = static_cast<uint8_t>(calendar.tm_mday),
                        .dayOfWeek       = static_cast<uint8_t>(calendar.tm_wday),
                        .hour            = static_cast<uint8_t>(calendar.tm_hour),
                        .minute          = static_cast<uint8_t>(calendar.tm_min),
                        .second          = static_cast<uint8_t>(calendar.tm_sec),
                        .millisecond     = 0,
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
