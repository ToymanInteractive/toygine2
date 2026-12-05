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
  \file   format_to.hpp
  \brief  The pattern walk and the per-type formatters it dispatches to.

  Defines toy::detail::formatTo(), which walks a pattern and writes its arguments through a
  \ref toy::detail::FormatContext. Sink-based variants serve toy::detail::formatChar(), toy::detail::formatBool(),
  toy::detail::formatPointerTo(), other callers, and the format entry points.
*/

#ifndef INCLUDE_CORE_DETAIL_FORMAT_TO_HPP_
#define INCLUDE_CORE_DETAIL_FORMAT_TO_HPP_

#include <limits>
#include <type_traits>

#include "core/detail/format_arg.hpp"
#include "core/detail/format_context.hpp"
#include "core/detail/format_pattern.hpp"
#include "core/detail/string_utils.hpp"

namespace toy::detail {

/*!
  \brief Writes a truth value as the word \c true or \c false through \a sink.

  \tparam SinkT Sink type the helper writes through.

  \param sink  Sink the word goes to.
  \param value Value to write.

  \return Count of bytes handed to \a sink.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatBoolTo(SinkT & sink, bool value) noexcept;

/*!
  \brief Writes one character through \a sink.

  \tparam SinkT Sink type the helper writes through.

  \param sink      Sink the character goes to.
  \param character Byte to write.

  \return Count of bytes handed to \a sink.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatCharTo(SinkT & sink, char character) noexcept;

/*!
  \brief Writes a signed integer as decimal digits through \a sink, negatives with a minus sign.

  \tparam SinkT Sink type the helper writes through.
  \tparam T     Signed integer type the value renders on.

  \param sink  Sink the digits go to.
  \param value Integer to write.

  \return Count of bytes handed to \a sink.
*/
template <typename SinkT, std::signed_integral T>
[[nodiscard]] constexpr size_t formatIntTo(SinkT & sink, T value) noexcept;

/*!
  \brief Writes an unsigned integer as decimal digits through \a sink.

  \tparam SinkT Sink type the helper writes through.
  \tparam T     Unsigned integer type the value renders on.

  \param sink  Sink the digits go to.
  \param value Integer to write.

  \return Count of bytes handed to \a sink.
*/
template <typename SinkT, std::unsigned_integral T>
[[nodiscard]] constexpr size_t formatUIntTo(SinkT & sink, T value) noexcept;

/*!
  \brief Writes the characters of a string view through \a sink.

  \tparam SinkT Sink type the helper writes through.

  \param sink Sink the characters go to.
  \param value Characters to write.

  \return Count of bytes handed to \a sink.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatStringTo(SinkT & sink, StringView value) noexcept;

/*!
  \brief Writes an object pointer address as \c 0x and full-width uppercase hexadecimal digits through \a sink.

  \tparam SinkT Sink type the helper writes through.

  \param sink    Sink the address goes to.
  \param address Object pointer address to write.

  \return Count of bytes handed to \a sink, including the two-byte prefix.

  \note The digit count is \c 2 * sizeof(void *); a zero address keeps every leading zero.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatPointerTo(SinkT & sink, uintptr_t address) noexcept;

/*!
  \brief Writes a \c float through the sink in the ftoa form at the default precision.

  \tparam SinkT Sink type the helper writes through.

  \param sink  Sink the digits go to.
  \param value Value to write.

  \return Count of bytes handed to \a sink.

  \sa toy::detail::formatDoubleTo()
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatFloatTo(SinkT & sink, float value) noexcept;

/*!
  \brief Writes a \c double through the sink in the ftoa form at the default precision.

  \tparam SinkT Sink type the helper writes through.

  \param sink  Sink the digits go to.
  \param value Value to write.

  \return Count of bytes handed to \a sink.

  \sa toy::detail::formatFloatTo()
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatDoubleTo(SinkT & sink, double value) noexcept;

/*!
  \brief Writes a calendar reading as \c YYYY-MM-DDTHH:MM:SS.mmm with a signed offset through \a sink.

  Fields render as stored: four year digits with a minus sign for a negative year, two month, day, hour, minute, and
  second digits, three millisecond digits, and the offset as \c +HH:MM or \c -HH:MM, \c +00:00 for zero. Nothing is
  converted to UTC, and \ref toy::chrono::CalendarTime::dayOfWeek does not render. The frame holds a year from \c -9999
  to \c 9999, month, day, hour, minute, and second from \c 0 to \c 99, a millisecond from \c 0 to \c 999, and an offset
  from \c -99:59 to \c +99:59. A four-digit year gives twenty-nine bytes.

  \tparam SinkT Sink type the helper writes through.

  \param sink  Sink the reading goes to.
  \param value Calendar reading to write.

  \return Count of bytes handed to \a sink.

  \pre Every field fits its frame, checked by assert_message in debug builds; a shipping build keeps the low digits
       that fit the slot.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatCalendarTimeTo(SinkT & sink, const chrono::CalendarTime & value) noexcept;

/*!
  \brief Writes elapsed milliseconds as \c HH:MM:SS.mmm, \c MM:SS.mmm, or \c SS.mmm through \a sink.

  The output starts with the first non-zero part among the hours and the minutes: the leading zero hours and
  minutes drop. The seconds and milliseconds always render, a zero part inside the output stays, a part wider
  than its minimum keeps every digit, and hours do not wrap at a day.

  \tparam SinkT Sink type the helper writes through.

  \param sink         Sink the elapsed time goes to.
  \param milliseconds Milliseconds elapsed, from toy::chrono::Timestamp::milliseconds().

  \return Count of bytes handed to \a sink.

  \pre \a milliseconds is non-negative, checked by assert_message in debug builds; a shipping build renders the
       count converted to \c uint64_t.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatTimestampTo(SinkT & sink, int64_t milliseconds) noexcept;

/*!
  \brief Forwards characters to the sink a \c void pointer names.

  Matches \ref toy::detail::FormatContext::WriteFunction, so a custom formatter renders through a context built over
  any sink the argument dispatch reaches.

  \tparam SinkT Sink type the thunk forwards to.

  \param context Address of the sink, stored as a \c void pointer.
  \param data    Characters to forward.
*/
template <typename SinkT>
constexpr void sinkWriteThunk(void * context, span<const char> data) noexcept;

/*!
  \brief Renders a packed custom-formattable object through the erased entry the argument stores.

  A \ref toy::detail::FormatContext sink receives the call directly; any other sink is bridged through a context built
  over toy::detail::sinkWriteThunk().

  \tparam SinkT Sink type the rendered object goes to.

  \param sink Sink the rendered object goes to.
  \param arg  Packed argument tagged \ref toy::detail::FormatArgType::customValue.

  \return Count of bytes handed to \a sink.

  \pre \a arg is tagged \ref toy::detail::FormatArgType::customValue, checked by assert_message in debug builds.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t formatCustomArgTo(SinkT & sink, const FormatArg & arg) noexcept;

/*!
  \brief Writes one packed argument through the formatter its tag selects.

  \tparam SinkT Sink type the rendered argument goes to.

  \param sink Sink the rendered argument goes to.
  \param arg  Packed argument to render.

  \return Count of bytes handed to \a sink.
*/
template <typename SinkT>
[[nodiscard]] constexpr size_t dispatchArgument(SinkT & sink, const FormatArg & arg) noexcept;

/*!
  \brief Walks a format pattern and writes its literals and arguments through the sink.

  \tparam SinkT Sink type the walk writes through; a FormatContext or any type with write() and put().

  \param sink    Sink the output goes to.
  \param pattern Pattern to walk.
  \param args    Arguments the placeholders name.

  \return Count of bytes handed to \a sink.

  \note Both formatTo() and the fixed-string entry points use the same walk, so they share one grammar.
*/
template <typename SinkT>
constexpr size_t walk(SinkT & sink, StringView pattern, span<const FormatArg> args) noexcept;

/*!
  \brief Writes one character through the sink.

  \param sink      Sink the character goes to.
  \param character Byte to write.

  \post The sink received \a character.
*/
constexpr void formatChar(FormatContext sink, char character) noexcept;

/*!
  \brief Writes a truth value through the sink as the word \c true or \c false.

  \param sink  Sink the word goes to.
  \param value Value to write.

  \post The sink received \c "true" for a \c true \a value and \c "false" otherwise.
*/
constexpr void formatBool(FormatContext sink, bool value) noexcept;

/*!
  \brief Walks a format pattern and writes its literals and arguments through the sink.

  Writes the pattern's literal characters, collapses a doubled brace to a single one in the output, and replaces each
  placeholder with the argument it names: an auto placeholder takes the next argument in order, a positional one indexes
  the pack. Each argument renders through the formatter its tag selects.

  \param sink    Sink the output goes to.
  \param pattern Pattern to walk.
  \param args    Arguments the placeholders name.

  \return Count of bytes handed to \a sink.

  \pre \a pattern is valid for \a args.size() per toy::detail::validateFormatPattern(); an out-of-range or unparsable
       placeholder writes nothing and a stray brace writes as a literal.

  \post The sink received the pattern's literals, each doubled brace collapsed to one brace, and the rendered
        arguments in placeholder order.

  \sa toy::detail::validateFormatPattern(const StringType &, size_t)
*/
constexpr size_t formatTo(FormatContext sink, StringView pattern, span<const FormatArg> args) noexcept;

} // namespace toy::detail

#include "format_to.inl"

#endif // INCLUDE_CORE_DETAIL_FORMAT_TO_HPP_
