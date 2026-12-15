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
  \file   chrono_n64.cpp
  \brief  Definitions for the \ref toy::chrono clocks over the COP0 tick counter and an optional hardware RTC.

  The steady counter is get_ticks(), libdragon's 64-bit extension of the 32-bit COP0 count register, ticking at half
  the CPU clock. The system clock reads the hardware RTC when initialize() detects one and synthesizes the calendar
  from the uptime where no RTC exists.

  \note now() and Timestamp::now() assert until initialize() runs; nowTicks() and frequency() do not.
*/

#include <ctime>

#include <n64sys.h>
#include <rtc.h>

#include "core.hpp"

namespace toy::chrono {

namespace {

/// Tick rate of the counter, fixed by initialize(); now() scales readings through it
SteadyClock::rep counterFrequency = 0;

/// Raw tick count the Timestamp origin counts from, taken by initialize()
SteadyClock::rep timestampOrigin = 0;

/// Set by initialize(); gates the reading-side asserts
bool initialized = false;

/// Lifecycle of the one-shot RTC probe
enum class RtcProbe : uint8_t {
  NotProbed,   ///< initialize() has not probed the hardware RTC yet.
  Available,   ///< The probe found a usable hardware RTC.
  Unavailable, ///< The probe found no hardware RTC; the system clock synthesizes.
};

/// State of the one-shot RTC probe; initialize() advances it once
RtcProbe rtcProbeState = RtcProbe::NotProbed;

} // namespace

void initialize() noexcept {
  if (rtcProbeState == RtcProbe::NotProbed)
    rtcProbeState = ::rtc_init() ? RtcProbe::Available : RtcProbe::Unavailable;

  counterFrequency = TICKS_PER_SECOND;

  // The counter runs free, so a repeated call only re-fixes the timestamp origin.
  timestampOrigin = SteadyClock::nowTicks();
  initialized     = true;
}

SteadyClock::time_point SteadyClock::now() noexcept {
  assert_message(initialized, "SteadyClock::now: initialize() has not run");

  const auto ticks = nowTicks();

  if (counterFrequency == steadyClockPeriodDenominator)
    return time_point{duration{ticks}};

  // Scale into period units in two terms so neither product exceeds 64 bits
  const auto periodTicks = ticks / counterFrequency * steadyClockPeriodDenominator
                           + ticks % counterFrequency * steadyClockPeriodDenominator / counterFrequency;

  return time_point{duration{periodTicks}};
}

SteadyClock::rep SteadyClock::nowTicks() noexcept {
  return static_cast<rep>(::get_ticks());
}

SteadyClock::rep SteadyClock::frequency() noexcept {
  return TICKS_PER_SECOND;
}

CalendarTime SystemClock::now() noexcept {
  if (rtcProbeState == RtcProbe::Available) {
    const std::time_t seconds = std::time(nullptr);
    const std::tm *   utc     = std::gmtime(&seconds);

    if (utc != nullptr)
      return CalendarTime{.year            = static_cast<int16_t>(utc->tm_year + 1900),
                          .month           = static_cast<uint8_t>(utc->tm_mon + 1),
                          .day             = static_cast<uint8_t>(utc->tm_mday),
                          .dayOfWeek       = static_cast<uint8_t>(utc->tm_wday),
                          .hour            = static_cast<uint8_t>(utc->tm_hour),
                          .minute          = static_cast<uint8_t>(utc->tm_min),
                          .second          = static_cast<uint8_t>(utc->tm_sec),
                          .millisecond     = 0,
                          .tzOffsetMinutes = 0};
  }

  return CalendarTime::fromUptime(Duration<int64_t, std::milli>{Timestamp::now().milliseconds()});
}

Timestamp Timestamp::now() noexcept {
  assert_message(initialized, "Timestamp::now: initialize() has not run");

  const auto delta          = SteadyClock::nowTicks() - timestampOrigin;
  const auto ticksPerSecond = counterFrequency;

  const int64_t milliseconds = delta / ticksPerSecond * 1000 + delta % ticksPerSecond * 1000 / ticksPerSecond;

  return fromMilliseconds(milliseconds);
}

} // namespace toy::chrono
