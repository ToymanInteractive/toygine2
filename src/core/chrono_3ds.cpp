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
  \file   chrono_3ds.cpp
  \brief  Definitions for the \ref toy::chrono clocks over the 3DS system tick and system clock.

  The steady counter is the system tick of the console: a free-running 64-bit counter read with svcGetSystemTick(),
  ticking at 268111856 Hz whatever the CPU clock runs at. The system clock reads osGetTime(): milliseconds since
  1900-01-01, corrected against the real-time clock. The console has no time zones, so the reading is UTC.
*/

// clang-format off
#include <3ds.h>
// clang-format on

#include "core.hpp"

namespace toy::chrono {

namespace {

/// Tick count the Timestamp origin starts at, set by initialize()
SteadyClock::rep timestampOrigin = 0;

/// Set by initialize(); gates the reading-side asserts
bool initialized = false;

/// Milliseconds from 1900-01-01 to 2000-01-01, the start of the clock domain of the console
constexpr uint64_t millisecondsAtYear2000 = 3'155'673'600'000;

/// Milliseconds from 1900-01-01 to 2100-01-01, the end of the clock domain of the console
constexpr uint64_t millisecondsAtYear2100 = 6'311'433'600'000;

/*!
  \brief Splits milliseconds since 1900-01-01 into calendar fields.

  \param millisecondsSince1900 Milliseconds elapsed since 1900-01-01 00:00.

  \return The calendar fields of \a millisecondsSince1900, in UTC.

  \note Adapted from the Neri-Schneider algorithm:
        https://github.com/cassioneri/eaf/blob/main/algorithms/neri_schneider.hpp
        SPDX-License-Identifier: MIT
        SPDX-FileCopyrightText: 2022 Cassio Neri <cassio.neri@gmail.com>
        SPDX-FileCopyrightText: 2022 Lorenz Schneider <schneider@em-lyon.com>
*/
[[nodiscard]] constexpr CalendarTime calendarTimeFromMsSince1900(uint64_t millisecondsSince1900) noexcept {
  constexpr uint64_t millisecondsPerDay = 24ULL * 60 * 60 * 1000;

  const auto daysSince1900     = static_cast<uint32_t>(millisecondsSince1900 / millisecondsPerDay);
  const auto millisecondsOfDay = static_cast<uint32_t>(millisecondsSince1900 % millisecondsPerDay);

  // Shift and correction constants of the Neri-Schneider algorithm.
  constexpr uint32_t shift       = 82;
  constexpr uint32_t constantK   = 719468 + 146097 * shift;
  constexpr uint32_t correctionL = 400 * shift;

  // Rata die day count, then the century and the year it falls in.
  const uint32_t n = (daysSince1900 - 25567) + constantK;

  const uint32_t n1 = 4 * n + 3;
  const uint32_t c  = n1 / 146097;
  const uint32_t nc = n1 % 146097 / 4;

  const uint32_t n2 = 4 * nc + 3;
  const uint64_t p2 = 2939745ULL * n2;
  const auto     z  = static_cast<uint32_t>(p2 / 4294967296ULL);
  const uint32_t ny = static_cast<uint32_t>(p2 % 4294967296ULL) / 2939745 / 4;
  const uint32_t y  = 100 * c + z;

  // Month and day of the year, and the shift that turns a March-based year into a calendar year.
  const uint32_t n3 = 2141 * ny + 197913;
  const uint32_t m  = n3 / 65536;
  const uint32_t d  = n3 % 65536 / 2141;

  const uint32_t j    = ny >= 306 ? 1 : 0;
  const int64_t  year = static_cast<int64_t>(y) - static_cast<int64_t>(correctionL) + static_cast<int64_t>(j);

  const uint32_t seconds = millisecondsOfDay / 1000;
  const uint32_t minutes = seconds / 60;

  return CalendarTime{.year            = static_cast<int16_t>(year),
                      .month           = static_cast<uint8_t>(j != 0 ? m - 12 : m),
                      .day             = static_cast<uint8_t>(d + 1),
                      .dayOfWeek       = static_cast<uint8_t>((1 + daysSince1900) % 7),
                      .hour            = static_cast<uint8_t>(minutes / 60),
                      .minute          = static_cast<uint8_t>(minutes % 60),
                      .second          = static_cast<uint8_t>(seconds % 60),
                      .millisecond     = static_cast<uint16_t>(millisecondsOfDay % 1000),
                      .tzOffsetMinutes = 0};
}

} // namespace

void initialize() noexcept {
  // The backend owns no timer and no interrupt, so a repeated call only moves the Timestamp origin.
  timestampOrigin = SteadyClock::nowTicks();
  initialized     = true;
}

SteadyClock::time_point SteadyClock::now() noexcept {
  assert_message(initialized, "SteadyClock::now: initialize() has not run");

  return time_point{duration{nowTicks()}};
}

SteadyClock::rep SteadyClock::nowTicks() noexcept {
  return static_cast<rep>(::svcGetSystemTick());
}

SteadyClock::rep SteadyClock::frequency() noexcept {
  return steadyClockPeriodDenominator;
}

CalendarTime SystemClock::now() noexcept {
  const uint64_t millisecondsSince1900 = ::osGetTime();

  // The clock of the console starts at 2000-01-01; a reading outside the domain is not a date.
  if (millisecondsSince1900 >= millisecondsAtYear2000 && millisecondsSince1900 < millisecondsAtYear2100)
    return calendarTimeFromMsSince1900(millisecondsSince1900);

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
