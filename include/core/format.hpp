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
  \file   format.hpp
  \brief  Format entry points that render into a fixed-size string.

  Declares toy::format() and toy::vformat(). Both pack arguments into a stack array of \ref toy::detail::FormatArg and
  render through a fixed-capacity sink into a \ref toy::FixedString returned by value. Use them when formatting needs a
  fixed-size result owned by the caller.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_FORMAT_HPP_
#define INCLUDE_CORE_FORMAT_HPP_

#include "detail/format_string.hpp"
#include "string.hpp"

namespace toy {

/*!
  \brief Formats the arguments into a fixed-size string of the given capacity.

  The pattern literal builds a detail::FormatString<Args...> at compile time, so a pattern invalid for the argument
  types fails the build. Each argument packs to its tagged slot and the walk renders it in placeholder order; the output
  clamps byte by byte at the string's capacity.

  An object pointer renders as \c 0x followed by \c 2 * sizeof(void *) uppercase hexadecimal digits. A zero object
  pointer keeps every leading zero. \c nullptr renders as \c nullptr, and a \c const \c char pointer renders its text.
  A \c float renders in decimal rounded to seven significant digits, a \c double to fifteen. E-notation appears when
  the decimal exponent magnitude reaches the precision; infinities render as \c +INF or \c -INF, NaNs as \c +NAN or
  \c -NAN from the sign bit, and either zero as \c 0. The rendering is integer-only and deterministic across runs and
  targets.

  A \ref toy::chrono::CalendarTime renders its fields as stored: \c YYYY-MM-DDTHH:MM:SS.mmm with the signed offset,
  \c +00:00 for zero, four year digits with a minus sign for a negative year, two month, day, hour, minute, and second
  digits, and three millisecond digits. The frame holds a year from \c -9999 to \c 9999, month, day, hour, minute, and
  second from \c 0 to \c 99, a millisecond from \c 0 to \c 999, and an offset from \c -99:59 to \c +99:59. A field
  outside its frame is reported by assert_message in debug builds; shipping builds keep the low digits that fit.
  Nothing is converted to UTC, and \ref toy::chrono::CalendarTime::dayOfWeek does not render. A four-digit year gives
  twenty-nine bytes.

  A \ref toy::chrono::Timestamp renders the elapsed time as \c HH:MM:SS.mmm once an hour has passed, as \c MM:SS.mmm
  under an hour, and as \c SS.mmm under a minute; the seconds and milliseconds always render. A zero part inside the
  output stays, and hours do not wrap at a day.

  A \ref toy::CustomFormattable argument renders through the formatCustom() overload found in the argument's own
  namespace; the type defines the rendering and the bytes it hands to the sink. The packer borrows the object, so it
  has to outlive the call. Packing evaluates in a constant expression; the rendering does not in C++23, because the
  erased entry casts away a void pointer, which constant evaluation rejects before C++26.

  \tparam BufferSize Storage size of the returned FixedString; its capacity() is the output budget.
  \tparam Args       Argument types; each one packs through toy::detail::packArg().

  \param fmt   Pattern to walk; a literal or another source FormatString accepts.
  \param args  Arguments the placeholders name.

  \return The filled string, with size() set to the number of bytes written.

  \pre The pattern is valid for sizeof...(Args), checked when the detail::FormatString builds; an invalid one is a
       compile error.
  \pre The output fits capacity() of the returned string; a longer output clamps byte by byte, and a cut may split a
       UTF-8 sequence.

  \sa toy::vformat()
*/
template <size_t BufferSize, typename... Args>
[[nodiscard]] constexpr FixedString<BufferSize> format(std::type_identity_t<detail::FormatString<Args...>> fmt,
                                                       const Args &... args) noexcept
  requires(BufferSize >= 1);

/*!
  \brief Formats the arguments into a fixed-size string from a pattern read at runtime.

  Walks the same engine as toy::format() with a pattern that did not pass a compile-time check. Argument rendering
  follows the same type rules as toy::format().

  \tparam BufferSize Storage size of the returned FixedString; its capacity() is the output budget.
  \tparam Args       Argument types; each one packs through toy::detail::packArg().

  \param pattern Pattern to walk.
  \param args    Arguments the placeholders name.

  \return The filled string, with size() set to the number of bytes written.

  \pre \a pattern is valid for sizeof...(Args); an out-of-range or unparsable placeholder writes nothing and a stray
       brace writes as a literal.
  \pre The output fits capacity() of the returned string; a longer output clamps byte by byte, and a cut may split a
       UTF-8 sequence.

  \sa toy::format()
*/
template <size_t BufferSize, typename... Args>
[[nodiscard]] constexpr FixedString<BufferSize> vformat(StringView pattern, const Args &... args) noexcept
  requires(BufferSize >= 1);

} // namespace toy

#endif // INCLUDE_CORE_FORMAT_HPP_
