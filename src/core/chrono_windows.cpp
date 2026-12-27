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
  \file   chrono_windows.cpp
  \brief  Definitions for the \ref toy::chrono clocks over QueryPerformanceCounter and the Windows local-time APIs.
*/

#include "core.hpp"
#include "core/detail/mul_div.hpp"

namespace toy::chrono {

namespace {

/// QueryPerformanceCounter ticks per second, cached by initialize()
int64_t cachedFrequency = 0;

/// Counter reading taken by initialize(), the origin TimeStamp counts from
int64_t startTicks = 0;

} // namespace

void initialize() noexcept {
  static_assert(__cplusplus == 199711L, "Zc:__cplusplus NOT set");

  LARGE_INTEGER frequency{};
  LARGE_INTEGER counter{};

  QueryPerformanceFrequency(&frequency);
  QueryPerformanceCounter(&counter);

  cachedFrequency = frequency.QuadPart;
  startTicks      = counter.QuadPart;
}

SteadyClock::time_point SteadyClock::now() noexcept {
  assert_message(cachedFrequency > 0, "SteadyClock::now: initialize() has not run");

  return time_point{duration{toy::detail::mulDiv(nowTicks(), steadyClockPeriodDenominator, cachedFrequency)}};
}

SteadyClock::rep SteadyClock::nowTicks() noexcept {
  LARGE_INTEGER counter{};

  QueryPerformanceCounter(&counter);

  return counter.QuadPart;
}

SteadyClock::rep SteadyClock::frequency() noexcept {
  return cachedFrequency;
}

CalendarTime SystemClock::now() noexcept {
  SYSTEMTIME utc{};
  GetSystemTime(&utc);

  TIME_ZONE_INFORMATION timeZone{};
  const DWORD           zoneId = GetTimeZoneInformation(&timeZone);
  if (zoneId == TIME_ZONE_ID_INVALID)
    return CalendarTime{};

  SYSTEMTIME local{};
  if (!SystemTimeToTzSpecificLocalTime(&timeZone, &utc, &local))
    return CalendarTime{};

  int32_t offsetMinutes = -timeZone.Bias;
  if (zoneId == TIME_ZONE_ID_DAYLIGHT)
    offsetMinutes -= timeZone.DaylightBias;
  else if (zoneId == TIME_ZONE_ID_STANDARD)
    offsetMinutes -= timeZone.StandardBias;

  return CalendarTime{.year            = static_cast<int16_t>(local.wYear),
                      .month           = static_cast<uint8_t>(local.wMonth),
                      .day             = static_cast<uint8_t>(local.wDay),
                      .dayOfWeek       = static_cast<uint8_t>(local.wDayOfWeek),
                      .hour            = static_cast<uint8_t>(local.wHour),
                      .minute          = static_cast<uint8_t>(local.wMinute),
                      .second          = static_cast<uint8_t>(local.wSecond),
                      .millisecond     = static_cast<uint16_t>(local.wMilliseconds),
                      .tzOffsetMinutes = static_cast<int16_t>(offsetMinutes)};
}

bool SystemClock::hasRTC() noexcept {
  return true;
}

TimeStamp TimeStamp::now() noexcept {
  assert_message(cachedFrequency > 0, "TimeStamp::now: initialize() has not run");

  return fromMilliseconds(toy::detail::mulDiv(SteadyClock::nowTicks() - startTicks, 1000, cachedFrequency));
}

} // namespace toy::chrono
