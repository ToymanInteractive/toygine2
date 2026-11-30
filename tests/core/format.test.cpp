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
  // CHECK(format<16>("x={}", 42) == "x=42");
  // CHECK(vformat<16>(StringView{"x={}"}, 42) == "x=42");
  CHECK(format<24>("{}-{}", int8_t{-5}, uint16_t{200}) == "-5-200");

  // static_assert(format<16>("x={}", 42) == "x=42", "constexpr format renders the integer argument");
  static_assert(format<24>("{}-{}", int8_t{-5}, uint16_t{200}) == "-5-200", "negative integers render with a sign");
}

// Every width renders its boundaries exactly, INT64_MIN included.
TEST_CASE("format/integer_boundaries") {
  CHECK(format<24>("{}", int8_t{-128}) == "-128");
  CHECK(format<24>("{}", int32_t{-2147483647 - 1}) == "-2147483648");
  CHECK(format<24>("{}", int64_t{-9223372036854775807LL - 1}) == "-9223372036854775808");
  CHECK(format<24>("{}", uint64_t{18446744073709551615ULL}) == "18446744073709551615");
  // CHECK(format<8>("{}", 0) == "0");

  static_assert(format<24>("{}", int64_t{-9223372036854775807LL - 1}) == "-9223372036854775808",
                "INT64_MIN renders exactly");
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

} // namespace toy
