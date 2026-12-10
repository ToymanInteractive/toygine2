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
  \file   chrono_nds.cpp
  \brief  Implementations of \ref toy::chrono::SteadyClock, \ref toy::chrono::SystemClock, and
          \ref toy::chrono::Timestamp over the calico tick counter and the ARM7 real-time clock.

  The steady counter is calico's Timer 2 cascade: 64-bit ticks at BUS_CLOCK/64, about 1.9 microseconds each. The
  backend takes ownership of Timer 2, so application code must not start that timer itself.
  The system clock reads the ARM9 time() call, which mirrors the RTC the ARM7 keeps in shared memory; a reading is
  second-resolution, and where the ARM7 does not maintain the RTC the clock synthesizes the calendar from uptime.
*/

#include <time.h>

#include <calico/system/tick.h>

#include "core.hpp"

namespace toy::chrono {

namespace {

/// Raw tick count the Timestamp origin counts from, taken by initialize()
SteadyClock::rep timestampOrigin = 0;

/// Set by initialize(); gates the reading-side asserts
bool initialized = false;

} // namespace

void initialize() noexcept {
  ::tickInit();

  timestampOrigin = SteadyClock::nowTicks();
  initialized     = true;
}

SteadyClock::time_point SteadyClock::now() noexcept {
  assert_message(initialized, "SteadyClock::now: initialize() has not run");

  return time_point{duration{nowTicks()}};
}

SteadyClock::rep SteadyClock::nowTicks() noexcept {
  return static_cast<rep>(::tickGetCount());
}

SteadyClock::rep SteadyClock::frequency() noexcept {
  return steadyClockPeriodDenominator;
}

CalendarTime SystemClock::now() noexcept {
  const time_t seconds = ::time(nullptr);

  tm utc{};
  if (seconds > 0 && ::gmtime_r(&seconds, &utc) != nullptr) {
    return CalendarTime{.year            = static_cast<int16_t>(utc.tm_year + 1900),
                        .month           = static_cast<uint8_t>(utc.tm_mon + 1),
                        .day             = static_cast<uint8_t>(utc.tm_mday),
                        .dayOfWeek       = static_cast<uint8_t>(utc.tm_wday),
                        .hour            = static_cast<uint8_t>(utc.tm_hour),
                        .minute          = static_cast<uint8_t>(utc.tm_min),
                        .second          = static_cast<uint8_t>(utc.tm_sec),
                        .millisecond     = 0,
                        .tzOffsetMinutes = 0};
  }

  const auto uptime = duration_cast<Duration<int64_t, std::milli>>(SteadyClock::now().time_since_epoch());

  return CalendarTime::fromUptime(uptime);
}

Timestamp Timestamp::now() noexcept {
  assert_message(initialized, "Timestamp::now: initialize() has not run");

  const auto delta = SteadyClock::nowTicks() - timestampOrigin;

  const int64_t milliseconds = delta / steadyClockPeriodDenominator * 1000
                               + delta % steadyClockPeriodDenominator * 1000 / steadyClockPeriodDenominator;

  return fromMilliseconds(milliseconds);
}

} // namespace toy::chrono
