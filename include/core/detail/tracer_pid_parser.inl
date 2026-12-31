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
  \file   tracer_pid_parser.inl
  \brief  Inline implementations for \ref toy::detail::TracerPidParser.

  \note Included by tracer_pid_parser.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_DETAIL_TRACER_PID_PARSER_INL_
#define INCLUDE_CORE_DETAIL_TRACER_PID_PARSER_INL_

namespace toy::detail {

constexpr TracerPidStatus TracerPidParser::feed(const span<const char> chunk) noexcept {
  constexpr char key[]     = "TracerPid:";
  constexpr auto keyLength = traits_type::length(key);

  for (const char byte : chunk) {
    if (_inValue) {
      if (byte >= '0' && byte <= '9') {
        if (byte != '0')
          _positive = true;

        continue;
      } else if (byte != '\n')
        return TracerPidStatus::untraced;

      return _positive ? TracerPidStatus::traced : TracerPidStatus::untraced;
    }

    if (_inField) {
      if (byte == ' ' || byte == '\t')
        continue;
      if (byte >= '0' && byte <= '9') {
        _inValue  = true;
        _positive = byte != '0';

        continue;
      }

      return TracerPidStatus::untraced;
    }

    if (_atLineStart) {
      if (byte == key[0]) {
        _matched     = 1;
        _atLineStart = false;

        continue;
      }

      _atLineStart = byte == '\n';

      continue;
    }

    if (_matched > 0) {
      if (byte == key[_matched]) {
        ++_matched;
        if (_matched == keyLength) {
          _inField = true;
          _matched = 0;
        }

        continue;
      }

      _matched = 0;
    }

    _atLineStart = byte == '\n';
  }

  return TracerPidStatus::pending;
}

constexpr TracerPidStatus TracerPidParser::finish() const noexcept {
  return _inValue && _positive ? TracerPidStatus::traced : TracerPidStatus::untraced;
}

} // namespace toy::detail

#endif // INCLUDE_CORE_DETAIL_TRACER_PID_PARSER_INL_
