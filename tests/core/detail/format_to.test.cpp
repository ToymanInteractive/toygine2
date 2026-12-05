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
  \file   format_to.test.cpp
  \brief  Unit tests for toy::detail::formatTo() and the per-type formatters it dispatches to.
*/

#include "core.hpp"
#include "toy_test.hpp"

namespace toy {

namespace {

// Constexpr probes cannot recover the sink from the context, so they use a null-context callback and check the returned
// byte count.
constexpr void sinkWrite(void *, span<const char>) noexcept {}

// Records walk output for runtime string comparisons.
struct RecordSink {
  char   data[64];
  size_t length = 0;
};

constexpr void recordWrite(void * context, span<const char> data) noexcept {
  auto & sink = *static_cast<RecordSink *>(context);
  for (const char byte : data)
    sink.data[sink.length++] = byte;
}

// Returns the byte count reported by detail::formatTo() with a null-context sink.
constexpr size_t written(StringView pattern, span<const detail::FormatArg> args = {}) {
  detail::FormatContext output{nullptr, &sinkWrite};
  return detail::formatTo(output, pattern, args);
}

template <typename... Args>
  requires((std::same_as<Args, detail::FormatArg> && ...))
constexpr size_t written(StringView pattern, const Args &... args) {
  if constexpr (sizeof...(Args) == 0)
    return written(pattern, span<const detail::FormatArg>{});
  else {
    const detail::FormatArg pack[] = {args...};
    return written(pattern, span<const detail::FormatArg>{pack});
  }
}

// Renders walk output through a fixed sink, so a constant expression can compare the text itself.
constexpr FixedString<64> rendered(StringView pattern, span<const detail::FormatArg> args = {}) {
  char                    buffer[64];
  detail::FormatFixedSink sink{buffer, sizeof(buffer), 0, false};
  static_cast<void>(detail::walk(sink, pattern, args));
  assert_message(!sink.overflow, "the rendered text exceeds the buffer capacity");
  return FixedString<64>(buffer, sink.size);
}

template <typename... Args>
  requires((std::same_as<Args, detail::FormatArg> && ...))
constexpr FixedString<64> rendered(StringView pattern, const Args &... args) {
  if constexpr (sizeof...(Args) == 0)
    return rendered(pattern, span<const detail::FormatArg>{});
  else {
    const detail::FormatArg pack[] = {args...};
    return rendered(pattern, span<const detail::FormatArg>{pack});
  }
}

// Returns runtime walk output from a fresh recording sink as a fixed string.
FixedString<64> recorded(StringView pattern, span<const detail::FormatArg> args = {}) {
  RecordSink            sink;
  detail::FormatContext output{&sink, &recordWrite};
  detail::formatTo(output, pattern, args);
  return FixedString<64>(sink.data, sink.length);
}

template <typename... Args>
  requires((std::same_as<Args, detail::FormatArg> && ...))
FixedString<64> recorded(StringView pattern, const Args &... args) {
  if constexpr (sizeof...(Args) == 0)
    return recorded(pattern, span<const detail::FormatArg>{});
  else {
    const detail::FormatArg pack[] = {args...};
    return recorded(pattern, span<const detail::FormatArg>{pack});
  }
}

// Builds expected pointer text independently of the formatter.
FixedString<64> pointerText(uintptr_t address) noexcept {
  constexpr char   hexDigits[] = "0123456789ABCDEF";
  constexpr size_t digitCount  = sizeof(void *) * 2;
  FixedString<64>  text{"0x"};

  for (size_t index = 0; index < digitCount; ++index) {
    const size_t shift = (digitCount - index - 1) * 4;
    text.push_back(hexDigits[(address >> shift) & 0x0FU]);
  }

  return text;
}

// Builds the argument a Timestamp packs to, so a case can name a nonzero count the public type keeps private.
constexpr detail::FormatArg stampArg(int64_t milliseconds) noexcept {
  return detail::FormatArg{.int64 = milliseconds, .type = detail::FormatArgType::timestampValue};
}

// A custom-formattable test type; ADL finds its formatter in this unnamed namespace.
struct Label {
  const char * text;
};

constexpr size_t formatCustom(detail::FormatContext sink, const Label & value) noexcept {
  size_t       count  = 0;
  const char * cursor = value.text;
  while (*cursor != '\0') {
    sink.put(*cursor);
    ++cursor;
    ++count;
  }
  return count;
}

} // namespace

// Literal text passes through unchanged, and an empty pattern writes nothing.
TEST_CASE("format_to/walk/literals") {
  CHECK(recorded("hi") == "hi");
  CHECK(recorded("") == "");
  CHECK(written("hi") == 2);
  CHECK(written("") == 0);

  static_assert(written("hi") == 2, "literals pass through");
  static_assert(written("") == 0, "an empty pattern writes nothing");
}

// A doubled brace collapses to one brace in the output.
TEST_CASE("format_to/walk/escapes") {
  CHECK(recorded("a{{b}}c") == "a{b}c");
  CHECK(written("a{{b}}c") == 5);

  static_assert(written("a{{b}}c") == 5, "doubled braces collapse to single braces");
}

// Auto placeholders consume arguments in order.
TEST_CASE("format_to/walk/auto_placeholders") {
  CHECK(recorded("{}-{}", detail::packArg('a'), detail::packArg(true)) == "a-true");
  CHECK(written("{}-{}", detail::packArg('a'), detail::packArg(true)) == 6);

  static_assert(written("{}-{}", detail::packArg('a'), detail::packArg(true)) == 6,
                "auto placeholders consume in order");
}

// Positional placeholders index the pack, may repeat an index, and leave unused arguments alone.
TEST_CASE("format_to/walk/positional_placeholders") {
  CHECK(recorded("{1}-{0}", detail::packArg('a'), detail::packArg(true)) == "true-a");
  CHECK(written("{1}-{0}", detail::packArg('a'), detail::packArg(true)) == 6);
  CHECK(recorded("{0}{0}", detail::packArg('x')) == "xx");
  CHECK(written("{0}{0}", detail::packArg('x')) == 2);
  CHECK(recorded("{0}", detail::packArg('a'), detail::packArg(true)) == "a");
  CHECK(written("{0}", detail::packArg('a'), detail::packArg(true)) == 1);

  static_assert(written("{1}-{0}", detail::packArg('a'), detail::packArg(true)) == 6,
                "positional placeholders index the pack");
  static_assert(written("{0}{0}", detail::packArg('x')) == 2, "a positional placeholder may repeat");
  static_assert(written("{0}", detail::packArg('a'), detail::packArg(true)) == 1,
                "an argument without a placeholder is ignored");
}

// Boolean arguments render as true or false.
TEST_CASE("format_to/dispatch/bool") {
  CHECK(recorded("{}", detail::packArg(true)) == "true");
  CHECK(recorded("{}", detail::packArg(false)) == "false");
  CHECK(written("{}", detail::packArg(true)) == 4);
  CHECK(written("{}", detail::packArg(false)) == 5);

  static_assert(written("{}", detail::packArg(true)) == 4, "true renders as a word");
  static_assert(written("{}", detail::packArg(false)) == 5, "false renders as a word");
}

// Character arguments render as a single character.
TEST_CASE("format_to/dispatch/char") {
  CHECK(recorded("{}", detail::packArg('x')) == "x");
  CHECK(written("{}", detail::packArg('x')) == 1);

  static_assert(written("{}", detail::packArg('x')) == 1, "a character renders itself");
}

// Floating-point arguments render in the ftoa form at the default precision of their own type.
TEST_CASE("format_to/dispatch/floating_point") {
  CHECK(recorded("{}", detail::packArg(1.5F)) == "1.5");
  CHECK(recorded("{}", detail::packArg(-2.5F)) == "-2.5");
  CHECK(recorded("{}", detail::packArg(0.25)) == "0.25");
  CHECK(recorded("{}", detail::packArg(-7.5)) == "-7.5");
  CHECK(written("{}", detail::packArg(1.5F)) == 3);
  CHECK(written("{}", detail::packArg(0.25)) == 4);

  static_assert(written("{}", detail::packArg(1.5F)) == 3, "a float renders through the walk");
  static_assert(written("{}", detail::packArg(0.25)) == 4, "a double renders through the walk");
}

// Integer formatters render the minimum signed and maximum unsigned values at every width.
TEST_CASE("format_to/dispatch/integer_boundaries") {
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<int8_t>::min())) == "-128");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<int16_t>::min())) == "-32768");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<int32_t>::min())) == "-2147483648");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<int64_t>::min())) == "-9223372036854775808");

  CHECK(recorded("{}", detail::packArg(std::numeric_limits<uint8_t>::max())) == "255");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<uint16_t>::max())) == "65535");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<uint32_t>::max())) == "4294967295");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<uint64_t>::max())) == "18446744073709551615");

  CHECK(written("{}", detail::packArg(std::numeric_limits<int8_t>::min())) == StringView{"-128"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<int16_t>::min())) == StringView{"-32768"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<int32_t>::min())) == StringView{"-2147483648"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<int64_t>::min()))
        == StringView{"-9223372036854775808"}.size());

  CHECK(written("{}", detail::packArg(std::numeric_limits<uint8_t>::max())) == StringView{"255"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<uint16_t>::max())) == StringView{"65535"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<uint32_t>::max())) == StringView{"4294967295"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<uint64_t>::max()))
        == StringView{"18446744073709551615"}.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<int8_t>::min())) == StringView{"-128"}.size(),
                "int8_t renders its minimum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<int16_t>::min())) == StringView{"-32768"}.size(),
                "int16_t renders its minimum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<int32_t>::min())) == StringView{"-2147483648"}.size(),
                "int32_t renders its minimum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<int64_t>::min()))
                  == StringView{"-9223372036854775808"}.size(),
                "int64_t renders its minimum value");

  static_assert(written("{}", detail::packArg(std::numeric_limits<uint8_t>::max())) == StringView{"255"}.size(),
                "uint8_t renders its maximum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<uint16_t>::max())) == StringView{"65535"}.size(),
                "uint16_t renders its maximum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<uint32_t>::max())) == StringView{"4294967295"}.size(),
                "uint32_t renders its maximum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<uint64_t>::max()))
                  == StringView{"18446744073709551615"}.size(),
                "uint64_t renders its maximum value");

  CHECK(recorded("{}", detail::packArg(std::numeric_limits<short>::min())) == "-32768");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<long long>::min())) == "-9223372036854775808");

  CHECK(recorded("{}", detail::packArg(std::numeric_limits<unsigned short>::max())) == "65535");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<unsigned long long>::max())) == "18446744073709551615");

  CHECK(written("{}", detail::packArg(std::numeric_limits<short>::min())) == StringView{"-32768"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<long long>::min()))
        == StringView{"-9223372036854775808"}.size());

  CHECK(written("{}", detail::packArg(std::numeric_limits<unsigned short>::max())) == StringView{"65535"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<unsigned long long>::max()))
        == StringView{"18446744073709551615"}.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<short>::min())) == StringView{"-32768"}.size(),
                "short renders its minimum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<long long>::min()))
                  == StringView{"-9223372036854775808"}.size(),
                "long long renders its minimum value");

  static_assert(written("{}", detail::packArg(std::numeric_limits<unsigned short>::max()))
                  == StringView{"65535"}.size(),
                "unsigned short renders its maximum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<unsigned long long>::max()))
                  == StringView{"18446744073709551615"}.size(),
                "unsigned long long int renders its maximum value");
}

// Long integers render through the slot matching their target width.
TEST_CASE("format_to/dispatch/long_widths") {
  constexpr StringView longMinimum = sizeof(long) == sizeof(int32_t) ? StringView{"-2147483648"}
                                                                     : StringView{"-9223372036854775808"};
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<long>::min())) == longMinimum);
  CHECK(written("{}", detail::packArg(std::numeric_limits<long>::min())) == longMinimum.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<long>::min())) == longMinimum.size(),
                "long renders its minimum value");

  constexpr StringView unsignedLongMaximum = sizeof(unsigned long) == sizeof(uint32_t)
                                               ? StringView{"4294967295"}
                                               : StringView{"18446744073709551615"};
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<unsigned long>::max())) == unsignedLongMaximum);
  CHECK(written("{}", detail::packArg(std::numeric_limits<unsigned long>::max())) == unsignedLongMaximum.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<unsigned long>::max())) == unsignedLongMaximum.size(),
                "unsigned long renders its maximum value");
}

// Standard integer aliases render through the slot matching their signedness and width.
TEST_CASE("format_to/dispatch/standard_integer_aliases") {
  constexpr StringView sizeMaximum = sizeof(std::size_t) == sizeof(uint32_t) ? StringView{"4294967295"}
                                                                             : StringView{"18446744073709551615"};
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<std::size_t>::max())) == sizeMaximum);
  CHECK(written("{}", detail::packArg(std::numeric_limits<std::size_t>::max())) == sizeMaximum.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<std::size_t>::max())) == sizeMaximum.size(),
                "size_t renders its maximum value");

  constexpr StringView ptrdiffMinimum = sizeof(std::ptrdiff_t) == sizeof(int32_t) ? StringView{"-2147483648"}
                                                                                  : StringView{"-9223372036854775808"};
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<std::ptrdiff_t>::min())) == ptrdiffMinimum);
  CHECK(written("{}", detail::packArg(std::numeric_limits<std::ptrdiff_t>::min())) == ptrdiffMinimum.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<std::ptrdiff_t>::min())) == ptrdiffMinimum.size(),
                "ptrdiff_t renders its minimum value");

  constexpr StringView intmaxMinimum = StringView{"-9223372036854775808"};
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<std::intmax_t>::min())) == intmaxMinimum);
  CHECK(written("{}", detail::packArg(std::numeric_limits<std::intmax_t>::min())) == intmaxMinimum.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<std::intmax_t>::min())) == intmaxMinimum.size(),
                "intmax_t renders its minimum value");

  constexpr StringView uintmaxMaximum = StringView{"18446744073709551615"};
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<std::uintmax_t>::max())) == uintmaxMaximum);
  CHECK(written("{}", detail::packArg(std::numeric_limits<std::uintmax_t>::max())) == uintmaxMaximum.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<std::uintmax_t>::max())) == uintmaxMaximum.size(),
                "uintmax_t renders its maximum value");
}

TEST_CASE("format_to/dispatch/pointer") {
  int        value    = 0;
  int *      pointer  = &value;
  const auto expected = pointerText(reinterpret_cast<uintptr_t>(pointer));

  CHECK(recorded("{}", detail::packArg(pointer)) == expected);
  CHECK(written("{}", detail::packArg(pointer)) == expected.size());

  char         text[]      = "text";
  char *       mutableText = text;
  const char * constText   = text;
  CHECK(recorded("{}", detail::packArg(mutableText)) == pointerText(reinterpret_cast<uintptr_t>(mutableText)));
  CHECK(recorded("{}", detail::packArg(constText)) == "text");

  constexpr int *      nullPointer     = nullptr;
  constexpr StringView nullPointerText = sizeof(void *) == 4 ? StringView{"0x00000000"}
                                                             : StringView{"0x0000000000000000"};
  CHECK(recorded("{}", detail::packArg(nullPointer)) == nullPointerText);
  CHECK(written("{}", detail::packArg(nullPointer)) == nullPointerText.size());

  static_assert(written("{}", detail::packArg(nullPointer)) == nullPointerText.size(),
                "a typed null pointer renders a full-width zero address");
}

TEST_CASE("format_to/dispatch/nullptr") {
  CHECK(recorded("{}", detail::packArg(nullptr)) == "nullptr");
  CHECK(written("{}", detail::packArg(nullptr)) == 7);

  static_assert(written("{}", detail::packArg(nullptr)) == 7, "nullptr renders as a seven-byte word");
}

// An argument with no packed value writes nothing and returns a zero byte count.
TEST_CASE("format_to/dispatch/none") {
  CHECK(recorded("{}", detail::FormatArg{}) == "");
  CHECK(written("{}", detail::FormatArg{}) == 0);

  static_assert(written("{}", detail::FormatArg{}) == 0, "an argument without a packed value writes nothing");
}

// A custom argument renders through the erased entry the packer stored: directly over a FormatContext, through the
// bridge over any other sink, with the walk counting its bytes among the other arguments. The erased render is a
// runtime path in C++23: customThunk() casts away the void pointer, which constant evaluation rejects before C++26.
TEST_CASE("format_to/dispatch/custom") {
  CHECK(rendered("{}", detail::packArg(Label{"ok"})) == "ok");
  CHECK(written("{}", detail::packArg(Label{"ok"})) == 2);
  CHECK(written("{}-{}", detail::packArg(Label{"ok"}), detail::packArg(int{7})) == 4);
  CHECK(written("{1}-{0}", detail::packArg(Label{"ok"}), detail::packArg(int{7})) == 4);
  CHECK(recorded("x{}y", detail::packArg(Label{"ok"})) == "xoky");
}

// The returned byte count matches the number of bytes delivered to the sink.
TEST_CASE("format_to/walk/returned_byte_count") {
  RecordSink              recording;
  detail::FormatContext   recordingOutput{&recording, &recordWrite};
  const detail::FormatArg pack[] = {detail::packArg('a'), detail::packArg(true)};
  const size_t writtenBytes      = detail::formatTo(recordingOutput, "{}-{}", span<const detail::FormatArg>{pack});

  CHECK(writtenBytes == recording.length);
  CHECK(recording.length == 6);
}

// A calendar reading renders as a local ISO 8601-like reading with a signed UTC offset.
TEST_CASE("format_to/dispatch/calendar_time") {
  constexpr chrono::CalendarTime calendar{.year            = 2026,
                                          .month           = 12,
                                          .day             = 4,
                                          .dayOfWeek       = 5,
                                          .hour            = 13,
                                          .minute          = 45,
                                          .second          = 7,
                                          .millisecond     = 123,
                                          .tzOffsetMinutes = 180};

  CHECK(recorded("{}", detail::packArg(calendar)) == "2026-12-04T13:45:07.123+03:00");

  static_assert(rendered("{}", detail::packArg(calendar)) == "2026-12-04T13:45:07.123+03:00",
                "a calendar reading renders through the walk");
}

// Every field pads with leading zeros to its minimum width, and a zero offset keeps its sign.
TEST_CASE("format_to/dispatch/calendar_time_zero_padding") {
  constexpr chrono::CalendarTime
    narrow{.year = 7, .month = 1, .day = 2, .hour = 3, .minute = 4, .second = 5, .millisecond = 3};

  CHECK(recorded("{}", detail::packArg(narrow)) == "0007-01-02T03:04:05.003+00:00");
  CHECK(recorded("{}", detail::packArg(chrono::CalendarTime{})) == "0000-00-00T00:00:00.000+00:00");

  static_assert(rendered("{}", detail::packArg(chrono::CalendarTime{})) == "0000-00-00T00:00:00.000+00:00",
                "zero fields render at their minimum widths");
}

// A negative year and a negative offset carry their sign without losing their magnitude, the frame edges included.
TEST_CASE("format_to/dispatch/calendar_time_signs") {
  constexpr chrono::CalendarTime negativeYear{.year = -1, .tzOffsetMinutes = -30};
  constexpr chrono::CalendarTime edge{.year            = -9999,
                                      .month           = 1,
                                      .day             = 2,
                                      .hour            = 3,
                                      .minute          = 4,
                                      .second          = 5,
                                      .millisecond     = 6,
                                      .tzOffsetMinutes = -5999};
  constexpr chrono::CalendarTime negativeQuarter{.tzOffsetMinutes = -90};

  CHECK(recorded("{}", detail::packArg(negativeYear)) == "-0001-00-00T00:00:00.000-00:30");
  CHECK(recorded("{}", detail::packArg(edge)) == "-9999-01-02T03:04:05.006-99:59");
  CHECK(recorded("{}", detail::packArg(negativeQuarter)) == "0000-00-00T00:00:00.000-01:30");

  static_assert(rendered("{}", detail::packArg(negativeYear)) == "-0001-00-00T00:00:00.000-00:30"
                  && rendered("{}", detail::packArg(edge)) == "-9999-01-02T03:04:05.006-99:59"
                  && rendered("{}", detail::packArg(negativeQuarter)) == "0000-00-00T00:00:00.000-01:30",
                "a negative year and offset render in a constant expression");
}

// Every field uses the widest slot of the fixed frame.
TEST_CASE("format_to/dispatch/calendar_time_frame_limits") {
  constexpr chrono::CalendarTime positive{.year            = 9999,
                                          .month           = 99,
                                          .day             = 99,
                                          .hour            = 99,
                                          .minute          = 99,
                                          .second          = 99,
                                          .millisecond     = 999,
                                          .tzOffsetMinutes = 5999};
  constexpr chrono::CalendarTime negative{.year            = -9999,
                                          .month           = 99,
                                          .day             = 99,
                                          .hour            = 99,
                                          .minute          = 99,
                                          .second          = 99,
                                          .millisecond     = 999,
                                          .tzOffsetMinutes = -5999};

  CHECK(recorded("{}", detail::packArg(positive)) == "9999-99-99T99:99:99.999+99:59");
  CHECK(recorded("{}", detail::packArg(negative)) == "-9999-99-99T99:99:99.999-99:59");
  CHECK(written("{}", detail::packArg(positive)) == 29);
  CHECK(written("{}", detail::packArg(negative)) == 30);

  static_assert(rendered("{}", detail::packArg(positive)) == "9999-99-99T99:99:99.999+99:59"
                  && rendered("{}", detail::packArg(negative)) == "-9999-99-99T99:99:99.999-99:59",
                "the widest fields of the frame render in a constant expression");
  static_assert(written("{}", detail::packArg(positive)) == 29 && written("{}", detail::packArg(negative)) == 30,
                "a positive year writes twenty-nine bytes and a negative year thirty");
}

// A stamp renders elapsed time in one of three forms, dropping leading zero hours and minutes.
TEST_CASE("format_to/dispatch/timestamp_forms") {
  CHECK(recorded("{}", stampArg(3'723'004)) == "01:02:03.004");
  CHECK(recorded("{}", stampArg(123'004)) == "02:03.004");
  CHECK(recorded("{}", stampArg(3'004)) == "03.004");
  CHECK(recorded("{}", stampArg(4)) == "00.004");
  CHECK(recorded("{}", stampArg(0)) == "00.000");
  CHECK(recorded("{}", stampArg(90'000'000)) == "25:00:00.000");
  CHECK(recorded("{}", stampArg(360'000'000)) == "100:00:00.000");
  // The same count under the integer tag renders as the integer, so the stamp keeps its own tag.
  CHECK(recorded("{}", detail::packArg(int64_t{3'723'004})) == "3723004");

  static_assert(rendered("{}", stampArg(3'723'004)) == "01:02:03.004"
                  && rendered("{}", stampArg(123'004)) == "02:03.004",
                "the hour and the minute forms render in a constant expression");
}

// The first nonzero part of hours and minutes selects the form; seconds continue past a minute and hours past a day.
TEST_CASE("format_to/dispatch/timestamp_boundaries") {
  CHECK(recorded("{}", stampArg(999)) == "00.999");
  CHECK(recorded("{}", stampArg(1'000)) == "01.000");
  CHECK(recorded("{}", stampArg(59'999)) == "59.999");
  CHECK(recorded("{}", stampArg(60'000)) == "01:00.000");
  CHECK(recorded("{}", stampArg(3'599'999)) == "59:59.999");
  CHECK(recorded("{}", stampArg(3'600'000)) == "01:00:00.000");
  // Zero parts inside the output stay.
  CHECK(recorded("{}", stampArg(3'605'123)) == "01:00:05.123");

  static_assert(rendered("{}", stampArg(59'999)) == "59.999" && rendered("{}", stampArg(60'000)) == "01:00.000"
                  && rendered("{}", stampArg(3'599'999)) == "59:59.999"
                  && rendered("{}", stampArg(3'600'000)) == "01:00:00.000",
                "the minute and the hour boundaries render in a constant expression");
}

// The largest count keeps every hour digit.
TEST_CASE("format_to/dispatch/timestamp_wide_hours") {
  constexpr int64_t maximum = std::numeric_limits<int64_t>::max();

  CHECK(recorded("{}", stampArg(maximum)) == "2562047788015:12:55.807");

  static_assert(rendered("{}", stampArg(maximum)) == "2562047788015:12:55.807",
                "the largest stamp renders every hour digit");
}

} // namespace toy
