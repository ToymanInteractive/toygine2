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
  \file   format.test.cpp
  \brief  Unit tests for toy::format() and toy::vformat().
*/

#include "core.hpp"
#include "toy_test.hpp"

namespace toy {

namespace {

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

// A pattern without placeholders returns its literal text.
TEST_CASE("format/literals") {
  CHECK(format<8>("hi") == "hi");
  CHECK(vformat<8>(StringView{"hi"}) == "hi");

  static_assert(format<8>("hi") == "hi", "a pattern without placeholders returns its literals");
  static_assert(vformat<8>(StringView{"hi"}) == "hi", "constexpr vformat returns literal text");
}

// Auto placeholders bind arguments in order and render characters and booleans.
TEST_CASE("format/auto_placeholders") {
  CHECK(format<16>("x={}", 'a') == "x=a");
  CHECK(vformat<16>(StringView{"x={}"}, 'a') == "x=a");
  CHECK(format<16>("{}-{}", true, false) == "true-false");
  CHECK(vformat<16>(StringView{"{}-{}"}, true, false) == "true-false");

  static_assert(format<16>("x={}", 'a') == "x=a", "constexpr format renders the character argument");
  static_assert(format<16>("{}-{}", true, false) == "true-false", "auto placeholders bind in order");
  static_assert(vformat<16>(StringView{"x={}"}, 'a') == "x=a", "constexpr vformat renders the character argument");
  static_assert(vformat<16>(StringView{"{}-{}"}, true, false) == "true-false",
                "constexpr vformat binds auto placeholders in order");
}

// Positional placeholders select arguments by index.
TEST_CASE("format/positional_placeholders") {
  CHECK(format<16>("{1} then {0}", 'x', true) == "true then x");
  CHECK(vformat<16>(StringView{"{1} then {0}"}, 'x', true) == "true then x");

  static_assert(format<16>("{1} then {0}", 'x', true) == "true then x", "positional placeholders index the pack");
  static_assert(vformat<16>(StringView{"{1} then {0}"}, 'x', true) == "true then x",
                "constexpr vformat indexes positional placeholders");
}

// Doubled braces collapse to single braces in the result.
TEST_CASE("format/escaped_braces") {
  CHECK(format<8>("a{{b}}c") == "a{b}c");
  CHECK(vformat<8>(StringView{"a{{b}}c"}) == "a{b}c");

  static_assert(format<8>("a{{b}}c") == "a{b}c", "doubled braces collapse to single braces");
  static_assert(vformat<8>(StringView{"a{{b}}c"}) == "a{b}c", "constexpr vformat collapses doubled braces");
}

// Integers render in decimal, negatives with a sign; constexpr and runtime agree.
TEST_CASE("format/integer_arguments") {
  CHECK(format<24>("{}-{}", int8_t{-5}, uint16_t{200}) == "-5-200");

  static_assert(format<24>("{}-{}", int8_t{-5}, uint16_t{200}) == "-5-200", "negative integers render with a sign");
}

// Every width renders its boundaries exactly, INT64_MIN included.
TEST_CASE("format/integer_boundaries") {
  CHECK(format<24>("{}", int8_t{-128}) == "-128");
  CHECK(format<24>("{}", int32_t{-2147483647 - 1}) == "-2147483648");
  CHECK(format<24>("{}", int64_t{-9223372036854775807LL - 1}) == "-9223372036854775808");
  CHECK(format<24>("{}", uint64_t{18446744073709551615ULL}) == "18446744073709551615");

  static_assert(format<24>("{}", int64_t{-9223372036854775807LL - 1}) == "-9223372036854775808",
                "INT64_MIN renders exactly");
}

// Floats and doubles render in the ftoa form at the default precision of their own type.
TEST_CASE("format/floating_point_arguments") {
  CHECK(format<8>("{}", 1.5F) == "1.5");
  CHECK(format<8>("{}", 0.1F) == "0.1"); // seven significant digits plus stripping, no double tail
  CHECK(format<8>("{}", 0.3F) == "0.3");
  CHECK(format<32>("{}", 3.141592653589793) == "3.14159265358979"); // fifteen digits, not float-narrowed
  CHECK(format<16>("{}-{}", 1.5F, -2.5) == "1.5--2.5");
  CHECK(vformat<8>(StringView{"{}"}, 2.5) == "2.5");

  CHECK(format<8>("{}", std::numeric_limits<float>::infinity()) == "+INF");
  CHECK(format<8>("{}", -std::numeric_limits<float>::infinity()) == "-INF");
  CHECK(format<8>("{}", std::numeric_limits<double>::quiet_NaN()) == "+NAN");
  CHECK(format<8>("{}", -std::numeric_limits<double>::quiet_NaN()) == "-NAN");
  CHECK(format<8>("{}", -0.0) == "0");

  // The notation switches when the decimal exponent magnitude reaches the precision.
  CHECK(format<16>("{}", 1e20F) == "1e+20");
  CHECK(format<16>("{}", 1e-7F) == "1e-7");
  CHECK(format<24>("{}", std::numeric_limits<float>::max()) == "3.402823e+38");
  CHECK(format<24>("{}", std::numeric_limits<float>::denorm_min()) == "1.401298e-45");

  static_assert(format<8>("{}", 1.5F) == "1.5", "constexpr format renders the float argument");
  static_assert(format<32>("{}", 3.141592653589793) == "3.14159265358979", "constexpr format renders the double");
  static_assert(format<8>("{}", -0.0) == "0", "a negative zero renders unsigned");
  static_assert(format<16>("{}", 1e20F) == "1e+20", "e-notation switches at the precision magnitude");
}

// String arguments render their characters; the pack borrows the bytes.
TEST_CASE("format/string_arguments") {
  CHECK(format<24>("hi {}", "there") == "hi there");
  CHECK(vformat<24>(StringView{"hi {}"}, "there") == "hi there");
  CHECK(format<24>("{}", StringView{"view"}) == "view");
  const FixedString<16> source{"fixed"};
  CHECK(format<24>("{}", source) == "fixed");

  static_assert(format<24>("hi {}", "there") == "hi there", "constexpr format renders a string literal");
  static_assert(format<24>("{}", StringView{"view"}) == "view", "constexpr format renders a string view");
}

TEST_CASE("format/nullptr_argument") {
  CHECK(format<8>("{}", nullptr) == "nullptr");
  CHECK(vformat<8>(StringView{"{}"}, nullptr) == "nullptr");

  static_assert(format<8>("{}", nullptr) == "nullptr", "nullptr prints as a word");
  static_assert(vformat<8>(StringView{"{}"}, nullptr) == "nullptr", "constexpr vformat prints nullptr as a word");
}

TEST_CASE("format/pointer_arguments") {
  int        value    = 0;
  int *      pointer  = &value;
  const auto expected = pointerText(reinterpret_cast<uintptr_t>(pointer));

  CHECK(format<64>("{}", pointer) == expected);
  CHECK(vformat<64>(StringView{"{}"}, pointer) == expected);

  char         text[]      = "text";
  char *       mutableText = text;
  const char * constText   = text;
  CHECK(format<64>("{}", mutableText) == pointerText(reinterpret_cast<uintptr_t>(mutableText)));
  CHECK(vformat<64>(StringView{"{}"}, mutableText) == pointerText(reinterpret_cast<uintptr_t>(mutableText)));
  CHECK(format<64>("{}", constText) == "text");
  CHECK(vformat<64>(StringView{"{}"}, constText) == "text");

  constexpr int *      nullPointer     = nullptr;
  constexpr StringView nullPointerText = sizeof(void *) == 4 ? StringView{"0x00000000"}
                                                             : StringView{"0x0000000000000000"};
  CHECK(format<20>("{}", nullPointer) == nullPointerText);
  CHECK(vformat<20>(StringView{"{}"}, nullPointer) == nullPointerText);

  static_assert(format<20>("{}", nullPointer) == nullPointerText,
                "a typed null pointer prints a full-width zero address");
  static_assert(vformat<20>(StringView{"{}"}, nullPointer) == nullPointerText,
                "constexpr vformat prints a typed null pointer as a full-width zero address");
}

// The two length paths diverge on an embedded terminator: StringLike keeps it, the pointer path scans to it.
TEST_CASE("format/string_embedded_terminator") {
  static constexpr char    raw[5] = {'a', '\x{0}', 'b', 'c', 'd'};
  constexpr FixedString<8> embedded{raw, 5};

  CHECK(format<16>("{}", embedded).size() == 5);
  CHECK(format<16>("{}", static_cast<const char *>(raw)).size() == 1);

  static_assert(format<16>("{}", embedded).size() == 5, "a StringLike argument keeps its embedded terminator");
  static_assert(format<16>("{}", static_cast<const char *>(raw)).size() == 1,
                "a pointer argument stops at its embedded terminator");
}

// Calendar readings format through the public entry points, without manual field assembly.
TEST_CASE("format/calendar_time_arguments") {
  constexpr chrono::CalendarTime calendar{.year            = 2026,
                                          .month           = 12,
                                          .day             = 4,
                                          .dayOfWeek       = 5,
                                          .hour            = 13,
                                          .minute          = 45,
                                          .second          = 7,
                                          .millisecond     = 123,
                                          .tzOffsetMinutes = 180};

  CHECK(format<64>("System clock: {} dow: {}", calendar, calendar.dayOfWeek)
        == "System clock: 2026-12-04T13:45:07.123+03:00 dow: 5");
  CHECK(vformat<64>(StringView{"{}"}, calendar) == "2026-12-04T13:45:07.123+03:00");

  static_assert(format<64>("{}", calendar) == "2026-12-04T13:45:07.123+03:00",
                "constexpr format renders a calendar reading");
  static_assert(vformat<64>(StringView{"{}"}, calendar) == "2026-12-04T13:45:07.123+03:00",
                "constexpr vformat renders a calendar reading");
}

// A default-constructed stamp is zero elapsed time and formats through the public entry points.
TEST_CASE("format/timestamp_argument") {
  CHECK(format<16>("[{}]", chrono::Timestamp{}) == "[00.000]");
  CHECK(vformat<16>(StringView{"{}"}, chrono::Timestamp{}) == "00.000");

  static_assert(format<16>("{}", chrono::Timestamp{}) == "00.000", "constexpr format renders a stamp");
  static_assert(vformat<16>(StringView{"{}"}, chrono::Timestamp{}) == "00.000", "constexpr vformat renders a stamp");
}

// Both chrono types keep their own rendering when one pattern names them by auto and positional placeholders.
TEST_CASE("format/mixed_chrono_arguments") {
  constexpr chrono::CalendarTime calendar{.year            = 2026,
                                          .month           = 12,
                                          .day             = 4,
                                          .hour            = 13,
                                          .minute          = 45,
                                          .second          = 7,
                                          .millisecond     = 123,
                                          .tzOffsetMinutes = 180};

  CHECK(format<128>("{} at {}", calendar, chrono::Timestamp{}) == "2026-12-04T13:45:07.123+03:00 at 00.000");
  CHECK(vformat<128>(StringView{"{0} at {1}"}, calendar, chrono::Timestamp{})
        == "2026-12-04T13:45:07.123+03:00 at 00.000");
  CHECK(vformat<128>(StringView{"{1} at {0}"}, calendar, chrono::Timestamp{})
        == "00.000 at 2026-12-04T13:45:07.123+03:00");

  static_assert(format<128>("{} at {}", calendar, chrono::Timestamp{}) == "2026-12-04T13:45:07.123+03:00 at 00.000",
                "auto placeholders render both chrono types");
}

// A type outside the packed set formats through the formatCustom() overload ADL finds in its namespace. The erased
// render is a runtime path in C++23: constant evaluation rejects the void pointer cast inside customThunk().
TEST_CASE("format/custom_type") {
  CHECK(format<32>("{}!", Label{"ok"}) == "ok!");
  CHECK(format<32>("{}!", Label{"tmp"}) == "tmp!");
}

} // namespace toy
