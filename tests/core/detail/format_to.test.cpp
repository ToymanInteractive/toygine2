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
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<short int>::min())) == "-32768");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<long long>::min())) == "-9223372036854775808");

  CHECK(recorded("{}", detail::packArg(std::numeric_limits<unsigned short>::max())) == "65535");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<unsigned short int>::max())) == "65535");
  CHECK(recorded("{}", detail::packArg(std::numeric_limits<unsigned long long>::max())) == "18446744073709551615");

  CHECK(written("{}", detail::packArg(std::numeric_limits<short>::min())) == StringView{"-32768"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<short int>::min())) == StringView{"-32768"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<long long>::min()))
        == StringView{"-9223372036854775808"}.size());

  CHECK(written("{}", detail::packArg(std::numeric_limits<unsigned short>::max())) == StringView{"65535"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<unsigned short int>::max())) == StringView{"65535"}.size());
  CHECK(written("{}", detail::packArg(std::numeric_limits<unsigned long long>::max()))
        == StringView{"18446744073709551615"}.size());

  static_assert(written("{}", detail::packArg(std::numeric_limits<short>::min())) == StringView{"-32768"}.size(),
                "short renders its minimum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<short int>::min())) == StringView{"-32768"}.size(),
                "short int renders its minimum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<long long>::min()))
                  == StringView{"-9223372036854775808"}.size(),
                "long long renders its minimum value");

  static_assert(written("{}", detail::packArg(std::numeric_limits<unsigned short>::max()))
                  == StringView{"65535"}.size(),
                "unsigned short renders its maximum value");
  static_assert(written("{}", detail::packArg(std::numeric_limits<unsigned short int>::max()))
                  == StringView{"65535"}.size(),
                "unsigned short int renders its maximum value");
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

// An argument with no packed value writes nothing and returns a zero byte count.
TEST_CASE("format_to/dispatch/none") {
  CHECK(recorded("{}", detail::FormatArg{}) == "");
  CHECK(written("{}", detail::FormatArg{}) == 0);

  static_assert(written("{}", detail::FormatArg{}) == 0, "an argument without a packed value writes nothing");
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

} // namespace toy
