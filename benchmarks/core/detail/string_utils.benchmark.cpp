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
  \file   string_utils.benchmark.cpp
  \brief  Benchmarks for text conversion, validation and integer formatting through the core text utilities.
*/

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
#include <charconv>
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE

#include "core.hpp"
#include "toy_benchmark.hpp"

namespace toy {

namespace {

// Text in all four encoded widths, so a conversion meets each of them, a surrogate pair included.
// About 100 units, under 600 bytes with the largest buffer, so a desktop run stays inside the L1 data cache.
constexpr const char16_t * utf16Text
  = u"the quick brown fox, съешь же ещё этих мягких французских булок, すばやい茶色の狐 🎮🎲 jumps over the lazy dog";

// The same text in UTF-8.
constexpr const char * utf8Text
  = "the quick brown fox, съешь же ещё этих мягких французских булок, すばやい茶色の狐 🎮🎲 jumps over the lazy dog";

constexpr size_t utf16Length = std::char_traits<char16_t>::length(utf16Text);
constexpr size_t utf8Length  = std::char_traits<char>::length(utf8Text);

// Hands a pointer through an opaque barrier, so a measured call reads the text instead of a folded constant.
template <typename Char>
[[nodiscard]] const Char * opaque(const Char * string) noexcept {
  benchmark::doNotOptimizeAway(string);

  return string;
}

// Hands an integer through an opaque barrier, so a measured call converts the value instead of a folded constant.
template <typename Value>
[[nodiscard]] Value opaqueValue(Value value) noexcept {
  benchmark::doNotOptimizeAway(value);

  return value;
}

// The decimal ladder 1, 11, 111, up to nineteen digits, the count an int64_t still holds whole.
constexpr array<int64_t, 19> digitLadder = [] {
  array<int64_t, 19> values{};
  int64_t            digits = 0;
  for (size_t index = 0; index < values.size(); ++index) {
    digits        = digits * 10 + 1;
    values[index] = digits;
  }

  return values;
}();

// Converts one rung of the ladder with detail::itoa(); std::to_chars is the reference row.
void runDigitLadderCase(benchmark::Bench & bench, size_t digitCount) {
  const int64_t value = opaqueValue(digitLadder[digitCount - 1]);

  // The sign and nineteen digits fit the window.
  array<char, 20> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::itoa", [&] {
    benchmark::doNotOptimizeAway(detail::itoa(out, value));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  // The standard equivalent writes the same digits.
  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), value));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

// Measures detail::ftoa() against std::to_chars at the same significant-digit count. The notation switches differ
// below exponent -4.
template <std::floating_point T>
void runFtoaCase(benchmark::Bench & bench, T value, size_t requestedPrecision) {
  const T      input     = opaqueValue(value);
  const size_t precision = opaqueValue(requestedPrecision);

  // A sign, seventeen significant digits, a separator, a four-digit exponent, and the terminator fit the window.
  array<char, 32> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::ftoa", [&] {
    benchmark::doNotOptimizeAway(detail::ftoa(out, input, precision));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  // The floating-point overloads need macOS 13.3, and libc++ publishes no feature macro for them.
#if !defined(__APPLE__) || __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ >= 130300
  const int digits = static_cast<int>(precision);

  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), input,
                                               std::chars_format::general, digits));
  });
#endif // !__APPLE__ || macOS >= 13.3
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

} // namespace

BENCHMARK_CASE("core/detail/string_utils/utf16_to_utf8") {
  const char16_t * const text = opaque(utf16Text);

  // Room for every unit at its widest encoding plus the terminator, so the whole text converts every time.
  array<char, utf16Length * detail::utf16InUtf8MaxSize + 1> buffer{};

  bench.unit("conversion");

  const span out{buffer};
  const span in{text, utf16Length};

  bench.run("toy::detail::utf16ToUtf8", [&] {
    benchmark::doNotOptimizeAway(detail::utf16ToUtf8(out, in));
  });
}

BENCHMARK_CASE("core/detail/string_utils/utf8_to_utf16") {
  const char * const text = opaque(utf8Text);

  // One unit per byte at most, plus the terminator, so the whole text converts every time.
  array<char16_t, utf8Length + 1> buffer{};

  bench.unit("conversion");

  const span out{buffer};
  const span in{text, utf8Length};

  bench.run("toy::detail::utf8ToUtf16", [&] {
    benchmark::doNotOptimizeAway(detail::utf8ToUtf16(out, in));
  });
}

BENCHMARK_CASE("core/detail/string_utils/utf8_len") {
  const char * const text = opaque(utf8Text);

  bench.unit("count");

  bench.run("toy::detail::utf8Len", [&] {
    benchmark::doNotOptimizeAway(detail::utf8Len(text));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  // Counts bytes up to the terminator, not characters: the floor of any walk over the same text.
  bench.run("std::char_traits<char>::length", [&] {
    benchmark::doNotOptimizeAway(std::char_traits<char>::length(text));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

BENCHMARK_CASE("core/detail/string_utils/utf16_len") {
  const char16_t * const text = opaque(utf16Text);

  bench.unit("count");

  bench.run("toy::detail::utf16Len", [&] {
    benchmark::doNotOptimizeAway(detail::utf16Len(text));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  // Counts units up to the terminator, not characters: the floor of any walk over the same text.
  bench.run("std::char_traits<char16_t>::length", [&] {
    benchmark::doNotOptimizeAway(std::char_traits<char16_t>::length(text));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

BENCHMARK_CASE("core/detail/string_utils/validate_utf8") {
  // The text is well-formed, so each row walks it to the end through every sequence width.
  const char * const text = opaque(utf8Text);

  bench.unit("validation");

  bench.run("toy::detail::validateUtf8(const char *)", [&] {
    benchmark::doNotOptimizeAway(detail::validateUtf8(text));
  });

  const span range{text, utf8Length};

  bench.run("toy::detail::validateUtf8(toy::span<const char>)", [&] {
    benchmark::doNotOptimizeAway(detail::validateUtf8(range));
  });
}

BENCHMARK_CASE("core/detail/string_utils/validate_utf16") {
  // The text is well-formed, so each row walks it to the end, its surrogate pairs included.
  const char16_t * const text = opaque(utf16Text);

  bench.unit("validation");

  bench.run("toy::detail::validateUtf16(const char16_t *)", [&] {
    benchmark::doNotOptimizeAway(detail::validateUtf16(text));
  });

  const span range{text, utf16Length};

  bench.run("toy::detail::validateUtf16(toy::span<const char16_t>)", [&] {
    benchmark::doNotOptimizeAway(detail::validateUtf16(range));
  });
}

// The type's most negative value: a sign, the widest digit count, and the division by ten behind every digit.
BENCHMARK_CASE("core/detail/string_utils/itoa") {
  const int32_t value = opaqueValue(std::numeric_limits<int32_t>::min());

  // The sign and ten digits fit the window.
  array<char, 11> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::itoa", [&] {
    benchmark::doNotOptimizeAway(detail::itoa(out, value));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), value));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

// The same conversion one width up, where digit extraction runs through 64-bit division.
BENCHMARK_CASE("core/detail/string_utils/itoa_int64") {
  const int64_t value = opaqueValue(std::numeric_limits<int64_t>::min());

  // The sign and nineteen digits fit the window.
  array<char, 20> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::itoa", [&] {
    benchmark::doNotOptimizeAway(detail::itoa(out, value));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), value));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

BENCHMARK_CASE("core/detail/string_utils/itoa_1_digit") {
  runDigitLadderCase(bench, 1);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_2_digits") {
  runDigitLadderCase(bench, 2);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_3_digits") {
  runDigitLadderCase(bench, 3);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_4_digits") {
  runDigitLadderCase(bench, 4);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_5_digits") {
  runDigitLadderCase(bench, 5);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_6_digits") {
  runDigitLadderCase(bench, 6);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_7_digits") {
  runDigitLadderCase(bench, 7);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_8_digits") {
  runDigitLadderCase(bench, 8);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_9_digits") {
  runDigitLadderCase(bench, 9);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_10_digits") {
  runDigitLadderCase(bench, 10);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_11_digits") {
  runDigitLadderCase(bench, 11);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_12_digits") {
  runDigitLadderCase(bench, 12);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_13_digits") {
  runDigitLadderCase(bench, 13);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_14_digits") {
  runDigitLadderCase(bench, 14);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_15_digits") {
  runDigitLadderCase(bench, 15);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_16_digits") {
  runDigitLadderCase(bench, 16);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_17_digits") {
  runDigitLadderCase(bench, 17);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_18_digits") {
  runDigitLadderCase(bench, 18);
}

BENCHMARK_CASE("core/detail/string_utils/itoa_19_digits") {
  runDigitLadderCase(bench, 19);
}

BENCHMARK_CASE("core/detail/string_utils/utoa") {
  const uint32_t value = opaqueValue(std::numeric_limits<uint32_t>::max());

  // Ten digits fit the window.
  array<char, 10> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::utoa", [&] {
    benchmark::doNotOptimizeAway(detail::utoa(out, value));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), value));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

BENCHMARK_CASE("core/detail/string_utils/utoa_uint64") {
  const uint64_t value = opaqueValue(std::numeric_limits<uint64_t>::max());

  // Twenty digits, the longest decimal form of any standard type.
  array<char, 20> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::utoa", [&] {
    benchmark::doNotOptimizeAway(detail::utoa(out, value));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), value));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

// Fixed-width hexadecimal: eight uppercase digits, zero-padded and without a prefix.
// std::to_chars prints the same digits unpadded and lowercase, so its time is a lower bound for the engine row.
BENCHMARK_CASE("core/detail/string_utils/utoa_hex") {
  const uint32_t value = opaqueValue(uint32_t(0xDEADBEEF));

  array<char, 8> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::utoaHex", [&] {
    benchmark::doNotOptimizeAway(detail::utoaHex(out, value));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

BENCHMARK_CASE("core/detail/string_utils/utoa_hex_uint64") {
  const uint64_t value = opaqueValue(UINT64_C(0xDEADBEEFCAFEBABE));

  array<char, 16> buffer{};

  bench.unit("conversion");

  const span out{buffer};

  bench.run("toy::detail::utoaHex", [&] {
    benchmark::doNotOptimizeAway(detail::utoaHex(out, value));
  });

#if defined(TOYGINE_BENCHMARKS_STD_REFERENCE)
  bench.run("std::to_chars", [&] {
    benchmark::doNotOptimizeAway(std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16));
  });
#endif // TOYGINE_BENCHMARKS_STD_REFERENCE
}

// The default precision on a value that rounds at the seventh digit. std::to_chars is the reference row.
BENCHMARK_CASE("core/detail/string_utils/ftoa") {
  runFtoaCase(bench, 3.1415927F, 7);
}

// Nine significant digits: the shortest precision that reproduces every float.
BENCHMARK_CASE("core/detail/string_utils/ftoa_9_digits") {
  runFtoaCase(bench, 3.1415927F, 9);
}

// The largest precision ftoa accepts, where each extra digit adds big-integer division work.
BENCHMARK_CASE("core/detail/string_utils/ftoa_17_digits") {
  runFtoaCase(bench, 3.1415927F, 17);
}

// The smallest positive float, which scales the widest and has the largest power-of-two denominator.
BENCHMARK_CASE("core/detail/string_utils/ftoa_denormal") {
  runFtoaCase(bench, std::numeric_limits<float>::denorm_min(), 17);
}

// The largest finite float: a long digit string behind a three-digit exponent.
BENCHMARK_CASE("core/detail/string_utils/ftoa_max") {
  runFtoaCase(bench, std::numeric_limits<float>::max(), 7);
}

// The double path at its default precision.
BENCHMARK_CASE("core/detail/string_utils/ftoa_double") {
  runFtoaCase(bench, 3.141592653589793, 15);
}

} // namespace toy
