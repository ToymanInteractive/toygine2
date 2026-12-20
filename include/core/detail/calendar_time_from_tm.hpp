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
  \file   calendar_time_from_tm.hpp
  \brief  POSIX broken-down time to calendar reading mapping for the chrono system clocks.

  Defines toy::detail::calendarTimeFromTm(), the field mapping the chrono backends whose platform time API reports
  a broken-down time build their \ref toy::chrono::SystemClock readings with.
*/

#ifndef INCLUDE_CORE_DETAIL_CALENDAR_TIME_FROM_TM_HPP_
#define INCLUDE_CORE_DETAIL_CALENDAR_TIME_FROM_TM_HPP_

#include <ctime>

#include "core/chrono_calendar_time.hpp"

namespace toy::detail {

/*!
  \brief  Maps a POSIX broken-down time to a calendar reading.

  Every field of \a calendar maps onto its calendar counterpart; the millisecond and the UTC offset are zero,
  because a broken-down time carries neither.

  \param  calendar  Broken-down time in UTC.
  \return The calendar reading of \a calendar.
*/
[[nodiscard]] constexpr toy::chrono::CalendarTime calendarTimeFromTm(const std::tm & calendar) noexcept;

} // namespace toy::detail

#include "calendar_time_from_tm.inl"

#endif // INCLUDE_CORE_DETAIL_CALENDAR_TIME_FROM_TM_HPP_
