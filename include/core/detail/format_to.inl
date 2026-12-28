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
  \brief  Inline implementations for \ref toy::detail::formatTo() and its formatters.

  \note Included by format_to.hpp only; do not include this file directly.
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

/// Fixed ISO frame the calendar formatter fills: slot \c 0 holds the year sign, slot \c 24 the offset sign.
inline constexpr char calendarTimeFrame[] = "-0000-00-00T00:00:00.000+00:00";

/// Fixed elapsed-time frame the timestamp formatter fills: slots \c 0 to \c 12 hold hours.
inline constexpr char timestampFrame[] = "0000000000000:00:00.000";

/*!
  \struct CalendarTimeField
  \brief Frame slots and the value whose decimal digits fill them.

  \note Internal to the calendar formatter; it owns no storage.
*/
struct CalendarTimeField {
  span<char> slots; ///< Frame slots the digits fill, least significant digit at the end.
  uint32_t   value; ///< Value whose low decimal digits are written.
};

/*!
  \brief Writes the low decimal digits of \a value into the right edge of \a slots.

  Leading zeros already in \a slots stay; a value wider than \a slots keeps its low digits.

  \tparam T     Unsigned integer type the value renders on.

  \param slots Frame slots to fill.
  \param value Value whose decimal digits are written.

  \note Writes nothing for a zero \a value, leaving the frame's zeros in place.
*/
template <std::unsigned_integral T>
constexpr void writeFrameDigits(span<char> slots, T value) noexcept {
  size_t index = slots.size();
  while (value != 0 && index != 0) {
    slots[--index]  = static_cast<char>('0' + value % 10);
    value          /= 10;
  }
}

/*!
  \brief Reports whether every field of \a value fits its frame slot.

  \param value Calendar reading to check.

  \return \c true when the year is \c -9999 to \c 9999, month, day, hour, minute, and second are \c 0 to \c 99, the
          millisecond is \c 0 to \c 999, and the offset is within \c -99:59 to \c +99:59.

  \note Works in a constant expression.
*/
[[nodiscard]] constexpr bool calendarTimeFitsFrame(const chrono::CalendarTime & value) noexcept {
  const auto offset    = static_cast<int32_t>(value.tzOffsetMinutes);
  const auto magnitude = static_cast<int32_t>(offset < 0 ? -offset : offset);

  return value.year >= -9999 && value.year <= 9999 && value.month <= 99 && value.day <= 99 && value.hour <= 99
         && value.minute <= 99 && value.second <= 99 && value.millisecond <= 999 && magnitude <= 5999;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatCalendarTimeTo(SinkT & sink, const chrono::CalendarTime & value) noexcept {
  assert_message(calendarTimeFitsFrame(value),
                 "calendar fields must fit the frame: year -9999..9999, month/day/hour/minute/second 0..99, "
                 "millisecond 0..999, offset -99:59..99:59");

  char text[sizeof(calendarTimeFrame)];
  for (size_t index = 0; index < sizeof(calendarTimeFrame); ++index)
    text[index] = calendarTimeFrame[index];

  const auto year      = static_cast<int32_t>(value.year);
  const auto offset    = static_cast<int32_t>(value.tzOffsetMinutes);
  const auto magnitude = static_cast<uint16_t>(offset < 0 ? -offset : offset);

  text[24] = offset < 0 ? '-' : '+';

  const CalendarTimeField fields[] = {
    { span<char>{text + 1, 4}, static_cast<uint16_t>(year < 0 ? -year : year)},
    { span<char>{text + 6, 2},                                    value.month},
    { span<char>{text + 9, 2},                                      value.day},
    {span<char>{text + 12, 2},                                     value.hour},
    {span<char>{text + 15, 2},                                   value.minute},
    {span<char>{text + 18, 2},                                   value.second},
    {span<char>{text + 21, 3},                              value.millisecond},
    {span<char>{text + 25, 2},          static_cast<uint16_t>(magnitude / 60)},
    {span<char>{text + 28, 2},          static_cast<uint16_t>(magnitude % 60)}
  };

  for (const CalendarTimeField & field : fields)
    writeFrameDigits(field.slots, field.value);

  const size_t start = year < 0 ? 0 : 1;
  const size_t count = sizeof(calendarTimeFrame) - 1 - start;
  sink.write(span<const char>{text + start, count});

  return count;
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatTimeStampTo(SinkT & sink, int64_t milliseconds) noexcept {
  assert_message(milliseconds >= 0, "a timestamp must not be negative");

  const auto totalMilliseconds = static_cast<uint64_t>(milliseconds);
  const auto totalSeconds      = totalMilliseconds / 1000;
  const auto hours             = totalSeconds / 3600;
  const auto withinHour        = static_cast<uint32_t>(totalSeconds - hours * 3600);

  char text[sizeof(timestampFrame)];
  for (size_t index = 0; index < sizeof(timestampFrame); ++index)
    text[index] = timestampFrame[index];

  writeFrameDigits(span<char>{text, 13}, hours);
  writeFrameDigits(span<char>{text + 14, 2}, static_cast<uint16_t>(withinHour / 60));
  writeFrameDigits(span<char>{text + 17, 2}, static_cast<uint16_t>(withinHour % 60));
  writeFrameDigits(span<char>{text + 20, 3}, static_cast<uint16_t>(totalMilliseconds - totalSeconds * 1000));

  size_t start = 17;
  if (hours != 0) {
    start = 0;
    while (start < 11 && text[start] == '0')
      ++start;
  } else if (withinHour >= 60) {
    start = 14;
  }

  const size_t count = sizeof(timestampFrame) - 1 - start;
  sink.write(span<const char>{text + start, count});

  return count;
}

template <typename SinkT>
constexpr void sinkWriteThunk(void * context, span<const char> data) noexcept {
  static_cast<SinkT *>(context)->write(data);
}

template <typename SinkT>
[[nodiscard]] constexpr size_t formatCustomArgTo(SinkT & sink, const FormatArg & arg) noexcept {
  assert_message(arg.type == FormatArgType::customValue, "the argument must carry a custom-formattable object");

  if constexpr (std::is_same_v<SinkT, FormatContext>)
    return arg.custom.write(sink, arg.custom.object);
  else
    return arg.custom.write(FormatContext{&sink, &sinkWriteThunk<SinkT>}, arg.custom.object);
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
    case FormatArgType::timeStampValue:
      return formatTimeStampTo(sink, arg.int64);
    case FormatArgType::customValue:
      return formatCustomArgTo(sink, arg);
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
