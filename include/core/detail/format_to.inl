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
  \file   format_to.inl
  \brief  Inline implementations for toy::detail::formatTo() and its formatters.
*/

#ifndef INCLUDE_CORE_DETAIL_FORMAT_TO_INL_
#define INCLUDE_CORE_DETAIL_FORMAT_TO_INL_

namespace toy::detail {

template <typename SinkT>
[[nodiscard]] constexpr size_t formatBoolTo(SinkT & sink, bool value) noexcept {
  const auto text = value ? span<const char>{"true", 4} : span<const char>{"false", 5};

  sink.write(text);

  return text.size();
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatCharTo(SinkT & sink, char character) noexcept {
  sink.put(character);

  return 1;
}

template <typename SinkT, std::signed_integral T>
[[nodiscard]] constexpr size_t formatIntTo(SinkT & sink, T value) noexcept {
  char         buffer[std::numeric_limits<T>::digits10 + 2];
  char * const first = itoa(span<char>{buffer}, value);
  const auto   count = static_cast<size_t>(buffer + sizeof(buffer) - first);

  sink.write(span<const char>{first, count});

  return count;
}

template <typename SinkT, std::unsigned_integral T>
[[nodiscard]] constexpr size_t formatUIntTo(SinkT & sink, T value) noexcept {
  char         buffer[std::numeric_limits<T>::digits10 + 1];
  char * const first = utoa(span<char>{buffer}, value);
  const auto   count = static_cast<size_t>(buffer + sizeof(buffer) - first);

  sink.write(span<const char>{first, count});

  return count;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatStringTo(SinkT & sink, StringView value) noexcept {
  sink.write(span<const char>{value.data(), value.size()});

  return value.size();
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatPointerTo(SinkT & sink, uintptr_t address) noexcept {
  char         buffer[sizeof(uintptr_t) * 2];
  char * const first = utoaHex(span{buffer}, address);
  const auto   count = static_cast<size_t>(buffer + sizeof(buffer) - first);

  sink.write(span<const char>{"0x", 2});
  sink.write(span<const char>{first, count});

  return count + 2;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatFloatTo(SinkT & sink, float value) noexcept {
  // The widest form is 2k+1 bytes at k digits: a sign, a zero, a point, k-2 leading zeros, and k digits.
  // The extra buffer byte is headroom.
  char         buffer[2 * maxSignificantDigits + 2];
  char * const first = ftoa(span<char>{buffer}, value);
  const auto   count = static_cast<size_t>(buffer + sizeof(buffer) - first);

  sink.write(span<const char>{first, count});

  return count;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatDoubleTo(SinkT & sink, double value) noexcept {
  // The widest form is 2k+1 bytes at k digits: a sign, a zero, a point, k-2 leading zeros, and k digits.
  // The extra buffer byte is headroom.
  char         buffer[2 * maxSignificantDigits + 2];
  char * const first = ftoa(span<char>{buffer}, value);
  const auto   count = static_cast<size_t>(buffer + sizeof(buffer) - first);

  sink.write(span<const char>{first, count});

  return count;
}

/*!
  \brief Writes \a value in decimal through \a sink, padded with leading zeros to at least \a width digits.

  \tparam SinkT Sink type the helper writes through.
  \tparam T     Unsigned integer type the value renders on.

  \param sink  Sink the digits go to.
  \param value Value to write.
  \param width Minimum digit count.

  \return Count of bytes handed to \a sink.

  \note A value wider than \a width keeps every digit.
*/
template <typename SinkT, std::unsigned_integral T>
[[nodiscard]] constexpr size_t formatPaddedUIntTo(SinkT & sink, T value, size_t width) noexcept {
  char buffer[std::numeric_limits<T>::digits10 + 1];

  char * const first  = utoa(span<char>{buffer}, value);
  const auto   digits = static_cast<size_t>(buffer + sizeof(buffer) - first);
  const size_t zeros  = width > digits ? width - digits : 0;

  for (size_t index = 0; index < zeros; ++index)
    sink.put('0');

  sink.write(span<const char>{first, digits});

  return zeros + digits;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatCalendarTimeTo(SinkT & sink, const chrono::CalendarTime & value) noexcept {
  size_t written = 0;

  const auto year = static_cast<int32_t>(value.year);
  if (year < 0) {
    sink.put('-');
    ++written;
  }
  written += formatPaddedUIntTo(sink, static_cast<uint16_t>(year < 0 ? -year : year), 4);
  sink.put('-');
  ++written;
  written += formatPaddedUIntTo(sink, value.month, 2);
  sink.put('-');
  ++written;
  written += formatPaddedUIntTo(sink, value.day, 2);
  sink.put('T');
  ++written;
  written += formatPaddedUIntTo(sink, value.hour, 2);
  sink.put(':');
  ++written;
  written += formatPaddedUIntTo(sink, value.minute, 2);
  sink.put(':');
  ++written;
  written += formatPaddedUIntTo(sink, value.second, 2);
  sink.put('.');
  ++written;
  written += formatPaddedUIntTo(sink, value.millisecond, 3);

  const auto offset    = static_cast<int32_t>(value.tzOffsetMinutes);
  const auto magnitude = static_cast<uint16_t>(offset < 0 ? -offset : offset);
  sink.put(offset < 0 ? '-' : '+');
  ++written;
  written += formatPaddedUIntTo(sink, static_cast<uint16_t>(magnitude / 60), 2);
  sink.put(':');
  ++written;
  written += formatPaddedUIntTo(sink, static_cast<uint16_t>(magnitude % 60), 2);

  return written;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatTimestampTo(SinkT & sink, int64_t milliseconds) noexcept {
  assert_message(milliseconds >= 0, "a timestamp must not be negative");

  const auto count        = static_cast<uint64_t>(milliseconds);
  const auto totalSeconds = count / 1000;
  const auto hours        = totalSeconds / 3600;
  const auto withinHour   = static_cast<uint32_t>(totalSeconds - hours * 3600);

  size_t written = 0;
  if (hours > 0) {
    written += formatPaddedUIntTo(sink, hours, 2);
    sink.put(':');
    ++written;
  }
  if (hours > 0 || withinHour >= 60) {
    written += formatPaddedUIntTo(sink, static_cast<uint16_t>(withinHour / 60), 2);
    sink.put(':');
    ++written;
  }
  written += formatPaddedUIntTo(sink, static_cast<uint16_t>(withinHour % 60), 2);
  sink.put('.');
  ++written;
  written += formatPaddedUIntTo(sink, static_cast<uint16_t>(count - totalSeconds * 1000), 3);

  return written;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t dispatchArgument(SinkT & sink, const FormatArg & arg) noexcept {
  switch (arg.type) {
    case FormatArgType::charValue:
      return formatCharTo(sink, arg.character);
    case FormatArgType::boolValue:
      return formatBoolTo(sink, arg.boolean);
    case FormatArgType::int8Value:
      return formatIntTo(sink, arg.int8);
    case FormatArgType::int16Value:
      return formatIntTo(sink, arg.int16);
    case FormatArgType::int32Value:
      return formatIntTo(sink, arg.int32);
    case FormatArgType::int64Value:
      return formatIntTo(sink, arg.int64);
    case FormatArgType::uint8Value:
      return formatUIntTo(sink, arg.uint8);
    case FormatArgType::uint16Value:
      return formatUIntTo(sink, arg.uint16);
    case FormatArgType::uint32Value:
      return formatUIntTo(sink, arg.uint32);
    case FormatArgType::uint64Value:
      return formatUIntTo(sink, arg.uint64);
    case FormatArgType::stringValue:
      return formatStringTo(sink, arg.string);
    case FormatArgType::pointerValue:
      return formatPointerTo(sink, arg.address);
    case FormatArgType::floatValue:
      return formatFloatTo(sink, arg.floatValue);
    case FormatArgType::doubleValue:
      return formatDoubleTo(sink, arg.doubleValue);
    case FormatArgType::calendarTimeValue:
      return formatCalendarTimeTo(sink, arg.calendarTime);
    case FormatArgType::timestampValue:
      return formatTimestampTo(sink, arg.int64);
    case FormatArgType::nullptrValue:
      return formatStringTo(sink, StringView{"nullptr"});
    case FormatArgType::none:
      break;
  }

  return 0;
}

template <typename SinkT>
constexpr size_t walk(SinkT & sink, StringView pattern, span<const FormatArg> args) noexcept {
  assert_message(validateFormatPattern(pattern, args.size()) == FormatPatternValidationError::none,
                 "formatTo requires a pattern that is valid for the argument count");

  size_t       writtenBytes = 0;
  size_t       position     = 0;
  size_t       nextAuto     = 0;
  const size_t length       = pattern.size();

  while (position < length) {
    const char c = pattern.at(position);

    if (c != '{' && c != '}') {
      const auto start = position;
      do {
        ++position;
      } while (position < length && pattern.at(position) != '{' && pattern.at(position) != '}');

      sink.write(span<const char>{pattern.data() + start, position - start});
      writtenBytes += position - start;

      continue;
    }

    if (c == '}') {
      if (!consumeEscapedBrace(pattern, length, position, '}'))
        ++position;

      sink.put('}');
      ++writtenBytes;

      continue;
    }

    if (consumeEscapedBrace(pattern, length, position, '{')) {
      sink.put('{');
      ++writtenBytes;

      continue;
    }

    PlaceholderMode mode      = PlaceholderMode::none;
    size_t          autoCount = 0;
    size_t          index     = 0;
    const size_t    brace     = position;
    if (parseOpeningBrace(pattern, length, position, autoCount, mode, args.size(), &index)
        != FormatPatternValidationError::none) {
      position = brace + 1;
      if (position == length) {
        sink.put('{');
        ++writtenBytes;
        continue;
      }

      while (position < length && pattern.at(position) != '}')
        ++position;
      if (position < length)
        ++position;

      continue;
    }

    const size_t argIndex = mode == PlaceholderMode::autoIndex ? nextAuto++ : index;
    if (argIndex < args.size())
      writtenBytes += dispatchArgument(sink, args[argIndex]);
  }

  return writtenBytes;
}

constexpr void formatChar(FormatContext sink, char character) noexcept {
  static_cast<void>(formatCharTo(sink, character));
}

constexpr void formatBool(FormatContext sink, bool value) noexcept {
  static_cast<void>(formatBoolTo(sink, value));
}

constexpr size_t formatTo(FormatContext sink, StringView pattern, span<const FormatArg> args) noexcept {
  return walk(sink, pattern, args);
}

} // namespace toy::detail

#endif // INCLUDE_CORE_DETAIL_FORMAT_TO_INL_
