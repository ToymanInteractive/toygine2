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
  \file   tracer_pid_parser.hpp
  \brief  Streaming parser for the TracerPid field of \c /proc/self/status.

  Defines \ref toy::detail::TracerPidParser, the chunked parser the Linux debug backend uses for the status file. It
  reports a \ref toy::detail::TracerPidStatus for each chunk. Internal to that backend.
*/

#ifndef INCLUDE_CORE_DETAIL_TRACER_PID_PARSER_HPP_
#define INCLUDE_CORE_DETAIL_TRACER_PID_PARSER_HPP_

#include "tracer_pid_status.hpp"

namespace toy::detail {

/*!
  \class  TracerPidParser
  \brief  Reads the TracerPid field across chunk boundaries.

  Carries its state between feed() calls, so the key, the whitespace after it, and the digits can each be split across
  chunks. The key matches only at the start of a line.
*/
class TracerPidParser {
public:
  /*!
    \brief  Consumes one chunk of the status text.

    \param  chunk  Bytes of status text; may be empty.

    \return Outcome for \a chunk: \ref toy::detail::TracerPidStatus::pending while the field has not settled,
            otherwise \ref toy::detail::TracerPidStatus::traced or \ref toy::detail::TracerPidStatus::untraced.
  */
  [[nodiscard]] constexpr TracerPidStatus feed(span<const char> chunk) noexcept;

  /*!
    \brief  Reports the outcome after the input ends.

    \return \ref toy::detail::TracerPidStatus::traced when a value was read and contained a nonzero digit,
            \ref toy::detail::TracerPidStatus::untraced otherwise.
  */
  [[nodiscard]] constexpr TracerPidStatus finish() const noexcept;

private:
  size_t _matched     = 0;
  bool   _atLineStart = true;
  bool   _inField     = false;
  bool   _inValue     = false;
  bool   _positive    = false;
};

} // namespace toy::detail

#include "tracer_pid_parser.inl"

#endif // INCLUDE_CORE_DETAIL_TRACER_PID_PARSER_HPP_
