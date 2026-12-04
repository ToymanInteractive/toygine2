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
  \file   string_utils.test.cpp
  \brief  Unit tests for the \ref toy::detail functions.
*/

#include "core.hpp"
#include "toy_test.hpp"

namespace toy::detail {

namespace {

// A literal whose groups repeat, so a search has more than one candidate to pick between.
constexpr const char * repeated               = "abracadabra";
constexpr size_t       repeatedLength         = std::char_traits<char>::length(repeated);
// The same literal with more after it, longer than the range the first one spans.
constexpr const char * repeatedLonger         = "abracadabra and then some";
// The same literal with its last character replaced, which only a comparison reading to the end can reject.
constexpr const char * repeatedLastDiffers    = "abracadabrx";
// The same again, differing in its first character and in one byte of its middle.
constexpr const char * repeatedFirstDiffers   = "xbracadabra";
constexpr const char * repeatedMiddleDiffers  = "abXacadabra";
// And again, differing in the byte just before the last, which a middle comparison short by one would skip.
constexpr const char * repeatedNearEndDiffers = "abracadabXa";
// A leading part of the literal that ends before its second "abra", 'b', and 'r'.
constexpr size_t       leadingLength          = 7;

// One character three times, then another just past the counted range.
constexpr const char * runOfA       = "aaab";
constexpr size_t       runOfALength = 3;

// A byte above the ASCII range inside a string, so a character-set search meets a value negative as a plain char.
constexpr const char * highByteInside       = "a\x{ff}"
                                              "b";
constexpr size_t       highByteInsideLength = std::char_traits<char>::length(highByteInside);

// The literal's characters without a terminator; reading past them fails constant evaluation.
constexpr char unterminated[] = {'a', 'b', 'r', 'a', 'c', 'a', 'd', 'a', 'b', 'r', 'a'};

// A terminator inside the range, which a measured length would stop at.
constexpr char embeddedNull[] = {'p', 'l', '\0', 'a', 'y'};

// The same ranges as spans, so the length travels with the pointer and a call cannot pair them wrongly.
constexpr span repeatedRange{repeated, repeatedLength};
constexpr span runOfARange{runOfA, runOfALength};
constexpr span unterminatedRange{unterminated};
constexpr span embeddedNullRange{embeddedNull};
constexpr span highByteInsideRange{highByteInside, highByteInsideLength};

// A literal as a measured range, its terminator left out, which is what a pattern or a set argument reads.
constexpr span<const char> asRange(const char * text) noexcept {
  return {text, std::char_traits<char>::length(text)};
}

constexpr span repeatedLongerRange         = asRange(repeatedLonger);
constexpr span repeatedFirstDiffersRange   = asRange(repeatedFirstDiffers);
constexpr span repeatedMiddleDiffersRange  = asRange(repeatedMiddleDiffers);
constexpr span repeatedNearEndDiffersRange = asRange(repeatedNearEndDiffers);
constexpr span repeatedLastDiffersRange    = asRange(repeatedLastDiffers);

// A null pointer naming bytes or units, which no literal turns into a span.
constexpr const char *     nullUtf8  = nullptr;
constexpr const char16_t * nullUtf16 = nullptr;
constexpr char *           nullBytes = nullptr;
constexpr char16_t *       nullUnits = nullptr;

// UTF-16 units as a measured range, the terminator code unit left out.
constexpr span<const char16_t> unitsRange(const char16_t * units) noexcept {
  return {units, std::char_traits<char16_t>::length(units)};
}

// Literals of one encoding width each, so an expected count derives from the byte length instead of a hand count.
constexpr const char * ascii    = "player";
constexpr const char * cyrillic = "привет";
constexpr const char * cjk      = "日本語";
constexpr const char * emoji    = "🎮🎲";

// The same four scripts in one string, the parts separated by three spaces.
constexpr const char * mixed = "player привет 日本語 🎮🎲";

// The shortest and the longest sequence each narrowed second-byte range admits: U+0800, U+D7FF, U+10000, U+10FFFF.
constexpr char lowestThreeByte[]  = {'\x{E0}', '\x{A0}', '\x{80}', '\0'};
constexpr char beforeSurrogates[] = {'\x{ED}', '\x{9F}', '\x{BF}', '\0'};
constexpr char lowestFourByte[]   = {'\x{F0}', '\x{90}', '\x{80}', '\x{80}', '\0'};
constexpr char highestCodePoint[] = {'\x{F4}', '\x{8F}', '\x{BF}', '\x{BF}', '\0'};

// A continuation byte, which the lookup table maps to a length of zero because it starts no sequence.
constexpr const char * continuationByte = "\x{80}";

// A three-byte lead byte the terminator cuts short after a single continuation byte.
constexpr char truncatedSymbol[] = {'a', '\x{E6}', '\x{97}', '\0'};

// A two-byte lead byte followed by an ASCII character rather than a byte of the 10xxxxxx form.
constexpr char lonelyLead[] = {'\x{C2}', 'A', '\0'};

// The ill-formed sequences the lead byte alone admits: an overlong '/', the surrogate U+D800, and the code point one
// past U+10FFFF.
constexpr char overlongSymbol[]  = {'\x{E0}', '\x{80}', '\x{AF}', '\0'};
constexpr char surrogateSymbol[] = {'\x{ED}', '\x{A0}', '\x{80}', '\0'};
constexpr char aboveRange[]      = {'\x{F4}', '\x{90}', '\x{80}', '\x{80}', '\0'};

// A terminator between two ASCII characters, which a counted range reads as one more character.
constexpr char innerTerminator[] = {'a', '\0', 'b'};

// The UTF-16 counterpart of innerTerminator.
constexpr char16_t utf16InnerTerminator[] = {u'a', u'\0', u'b'};

// A UTF-16 literal and the UTF-8 literal of the same text.
struct Utf16Sample {
  const char16_t * utf16;
  const char *     utf8;
};

// UTF-16 literals of one encoding width each, then all four widths in one string.
constexpr array<Utf16Sample, 5> utf16Samples{
  {
   {u"player", ascii},
   {u"привет", cyrillic},
   {u"日本語", cjk},
   {u"🎮🎲", emoji},
   {u"player привет 日本語 🎮🎲", mixed},
   }
};

// Surrogates outside a pair after an 'a': high before ASCII, high at the end, lone low, and a reversed pair.
constexpr array<array<char16_t, 4>, 4> loneSurrogates{
  {
   {u'a', 0xD83C, u'b', u'\0'},
   {u'a', 0xD83C, u'\0', u'\0'},
   {u'a', 0xDFAE, u'b', u'\0'},
   {u'a', 0xDFAE, 0xD83C, u'\0'},
   }
};

// The units at both ends of the surrogate range, alone or in a pair: U+D7FF, U+E000, U+10000, U+10FFFF.
constexpr char16_t utf16BeforeSurrogates[] = {0xD7FF, u'\0'};
constexpr char16_t utf16AfterSurrogates[]  = {0xE000, u'\0'};
constexpr char16_t utf16LowestPair[]       = {0xD800, 0xDC00, u'\0'};
constexpr char16_t utf16HighestCodePoint[] = {0xDBFF, 0xDFFF, u'\0'};

// The sequences toy::detail::validateUtf8() rejects, the three a narrowed second-byte range catches among them.
constexpr array<const char *, 5> rejectedSequences{continuationByte, lonelyLead, overlongSymbol, surrogateSymbol,
                                                   aboveRange};

// A byte the conversion never writes, so a surviving one shows where the call stopped.
constexpr char sentinel = '#';

// The UTF-16 counterpart of sentinel, for buffers of char16_t.
constexpr char16_t utf16Sentinel = u'#';

// Compares written digits with a literal, excluding its terminator.
template <size_t Size>
constexpr bool matchesText(const char * text, const char (&expected)[Size]) noexcept {
  return traits_type::compare(text, expected, Size - 1) == 0;
}

// Checks that a non-terminated formatter's digits close the window.
template <size_t Size, size_t Extent>
constexpr bool closesDigitsWindow(const char * start, const array<char, Extent> & window,
                                  const char (&)[Size]) noexcept {
  return start + (Size - 1) == window.data() + window.size();
}

// Copies exactly the written text to the front of a fixed array.
constexpr auto copiedToFront(const char * start, size_t size) noexcept {
  array<char, 24> text{};
  for (size_t index = 0; index < size; ++index)
    text[index] = start[index];

  return text;
}

// What toy::detail::itoa() writes for a signed value, in the smallest window its precondition allows.
template <typename T>
constexpr auto decimalText(T value) noexcept {
  array<char, std::numeric_limits<T>::digits10 + 2> buffer{};

  const char * const first = detail::itoa(span{buffer}, value);

  return copiedToFront(first, static_cast<size_t>(buffer.data() + buffer.size() - first));
}

// What toy::detail::utoa() writes into a window of destSize bytes.
template <std::unsigned_integral T>
constexpr auto unsignedText(T value, size_t destSize) noexcept {
  array<char, 24> buffer{};

  const char * const first = detail::utoa(span{buffer}.first(destSize), value);

  return copiedToFront(first, static_cast<size_t>(buffer.data() + destSize - first));
}

// What toy::detail::utoaHex() writes into a window of destSize bytes.
template <std::unsigned_integral T>
constexpr auto hexText(T value, size_t destSize) noexcept {
  array<char, 24> buffer{};

  const char * const first = detail::utoaHex(span{buffer}.first(destSize), value);

  return copiedToFront(first, static_cast<size_t>(buffer.data() + destSize - first));
}

} // namespace

// Where a character first occurs, counting from the offset the search starts at.
TEST_CASE("detail/string_utils/find/first_character_at_or_after_offset") {
  CHECK(detail::find(repeatedRange, 'a', 0) == 0);
  CHECK(detail::find(repeatedRange, 'a', 1) == 3);
  CHECK(detail::find(repeatedRange, 'd', 0) == 6);
  CHECK(detail::find(repeatedRange, 'z', 0) == npos);

  // A start at or past the end matches nowhere, and so does any start in an empty range.
  CHECK(detail::find(repeatedRange, 'a', repeatedLength) == npos);
  CHECK(detail::find(repeatedRange, 'a', npos) == npos);
  CHECK(detail::find(repeatedRange.first(0), 'a', 0) == npos);

  static_assert(detail::find(repeatedRange, 'a', 0) == 0, "the first occurrence wins");
  static_assert(detail::find(repeatedRange, 'a', 1) == 3, "the offset skips earlier matches");
  static_assert(detail::find(repeatedRange, 'z', 0) == npos, "an absent character reports npos");
  static_assert(detail::find(repeatedRange, 'a', repeatedLength) == npos, "a start at the end matches nowhere");
  static_assert(detail::find(repeatedRange, 'c', 0) == 4, "'c' sits at offset 4 of \"abracadabra\"");
  static_assert(detail::find(span<const char>{}, 'a', 0) == npos, "a range with no data holds no character");
}

// Where the first match of a character sequence starts, counting from the offset the search starts at.
TEST_CASE("detail/string_utils/find/first_sequence_at_or_after_offset") {
  CHECK(detail::find(repeatedRange, asRange("abra"), 0) == 0);
  CHECK(detail::find(repeatedRange, asRange("abra"), 1) == 7);
  CHECK(detail::find(repeatedRange, asRange("abra"), 8) == npos);
  CHECK(detail::find(repeatedRange, asRange("cad"), 0) == 4);
  CHECK(detail::find(repeatedRange, asRange("xyz"), 0) == npos);

  // A pattern longer than the range matches nowhere, decided on the lengths before any character is read.
  CHECK(detail::find(repeatedRange, repeatedLongerRange, 0) == npos);

  // An empty pattern matches at the start offset, up to the end of the range and no further.
  CHECK(detail::find(repeatedRange, asRange(""), 0) == 0);
  CHECK(detail::find(repeatedRange, asRange(""), 3) == 3);
  CHECK(detail::find(repeatedRange, asRange(""), repeatedLength) == repeatedLength);
  CHECK(detail::find(repeatedRange, asRange(""), repeatedLength + 1) == npos);

  // The pattern's own length bounds how much of it the search reads.
  CHECK(detail::find(repeatedRange, asRange("abrasive").first(4), 0) == 0);
  CHECK(detail::find(repeatedRange, asRange("abrasive").first(4), 1) == 7);

  // A pattern of one matches at the last position, where the comparison behind it reads nothing.
  CHECK(detail::find(repeatedRange, asRange("a"), repeatedLength - 1) == repeatedLength - 1);

  // A candidate sharing only its first characters must not end the scan.
  CHECK(detail::find(repeatedRange, asRange("abz"), 0) == npos);

  // A pattern the size of the range leaves a single candidate, which its last character decides.
  CHECK(detail::find(repeatedRange, repeatedRange, 0) == 0);
  CHECK(detail::find(repeatedRange, repeatedLastDiffersRange, 0) == npos);

  static_assert(detail::find(repeatedRange, asRange("abra"), 0) == 0, "the first match wins");
  static_assert(detail::find(repeatedRange, asRange("abra"), 1) == 7, "the offset skips earlier matches");
  static_assert(detail::find(repeatedRange, asRange("xyz"), 0) == npos, "an absent pattern reports npos");
  static_assert(detail::find(repeatedRange, repeatedLongerRange, 0) == npos,
                "a pattern longer than the range reports npos");
  static_assert(detail::find(repeatedRange, asRange(""), 3) == 3, "an empty pattern matches at the start offset");
  static_assert(detail::find(repeatedRange, asRange(""), repeatedLength + 1) == npos,
                "an empty pattern matches nowhere past the end");
  static_assert(detail::find(repeatedRange, asRange("abrasive").first(4), 1) == 7,
                "the pattern length bounds what is read");
  static_assert(detail::find(repeatedRange, asRange("a"), repeatedLength - 1) == repeatedLength - 1,
                "a pattern of one matches at the last position");
  static_assert(detail::find(repeatedRange, asRange("abz"), 0) == npos,
                "a candidate sharing only its first characters is rejected");
  static_assert(detail::find(repeatedRange, repeatedRange, 0) == 0,
                "a pattern the size of the range matches at the front");
  static_assert(detail::find(repeatedRange, repeatedLastDiffersRange, 0) == npos,
                "a pattern differing in its last character matches nowhere");

  // The range ends where its length says, so a terminator inside it is just another byte to match.
  static_assert(detail::find(embeddedNullRange, span{"\0", 1}, 0) == 2,
                "a pattern holding one terminator byte matches inside the range");
}

// Where a character last occurs, at or before the offset the search starts at.
TEST_CASE("detail/string_utils/rfind/last_character_at_or_before_offset") {
  CHECK(detail::rfind(repeatedRange, 'a', npos) == repeatedLength - 1);
  CHECK(detail::rfind(repeatedRange, 'a', 9) == 7);
  CHECK(detail::rfind(repeatedRange, 'd', npos) == 6);
  CHECK(detail::rfind(repeatedRange, 'd', 5) == npos);
  CHECK(detail::rfind(repeatedRange, 'z', npos) == npos);

  // An offset of zero leaves the first character as the only candidate.
  CHECK(detail::rfind(repeatedRange, 'b', 0) == npos);
  CHECK(detail::rfind(repeatedRange, 'a', 0) == 0);

  // Any offset past the range covers all of it, and an empty range holds no candidate.
  CHECK(detail::rfind(repeatedRange, 'a', repeatedLength + 5) == repeatedLength - 1);
  CHECK(detail::rfind(repeatedRange.first(0), 'a', npos) == npos);

  static_assert(detail::rfind(repeatedRange, 'a', npos) == repeatedLength - 1, "the last occurrence wins");
  static_assert(detail::rfind(repeatedRange, 'a', 9) == 7, "the offset caps how far back a match may sit");
  static_assert(detail::rfind(repeatedRange, 'z', npos) == npos, "an absent character reports npos");
  static_assert(detail::rfind(repeatedRange, 'b', 0) == npos, "an offset of zero leaves only the first character");
  static_assert(detail::rfind(repeatedRange, 'c', npos) == 4, "'c' occurs once, at offset 4 of \"abracadabra\"");
  static_assert(detail::rfind(span<const char>{}, 'a', npos) == npos, "a range with no data holds no character");
}

// Where the last match of a character sequence starts, at or before the offset the search starts at.
TEST_CASE("detail/string_utils/rfind/last_sequence_at_or_before_offset") {
  CHECK(detail::rfind(repeatedRange, asRange("abra"), npos) == 7);
  CHECK(detail::rfind(repeatedRange, asRange("abra"), 7) == 7);
  CHECK(detail::rfind(repeatedRange, asRange("abra"), 6) == 0);
  CHECK(detail::rfind(repeatedRange, asRange("abra"), 0) == 0);
  CHECK(detail::rfind(repeatedRange, asRange("cad"), npos) == 4);
  CHECK(detail::rfind(repeatedRange, asRange("cad"), 3) == npos);
  CHECK(detail::rfind(repeatedRange, asRange("xyz"), npos) == npos);
  CHECK(detail::rfind(repeatedRange, repeatedLongerRange, npos) == npos);

  // An empty pattern matches at the offset, capped at the end of the range.
  CHECK(detail::rfind(repeatedRange, asRange(""), 5) == 5);
  CHECK(detail::rfind(repeatedRange, asRange(""), repeatedLength) == repeatedLength);
  CHECK(detail::rfind(repeatedRange, asRange(""), repeatedLength + 1) == repeatedLength);
  CHECK(detail::rfind(repeatedRange, asRange(""), npos) == repeatedLength);

  // The pattern's own length bounds how much of it the search reads.
  CHECK(detail::rfind(repeatedRange, asRange("abrasive").first(4), npos) == 7);

  // A pattern the size of the range leaves one candidate, which any of its three parts can reject.
  CHECK(detail::rfind(repeatedRange, repeatedRange, npos) == 0);
  CHECK(detail::rfind(repeatedRange, repeatedFirstDiffersRange, npos) == npos);
  CHECK(detail::rfind(repeatedRange, repeatedMiddleDiffersRange, npos) == npos);
  CHECK(detail::rfind(repeatedRange, repeatedNearEndDiffersRange, npos) == npos);
  CHECK(detail::rfind(repeatedRange, repeatedLastDiffersRange, npos) == npos);

  // Patterns of one and two bytes, where the comparison behind the ends has nothing left to read.
  CHECK(detail::rfind(repeatedRange, asRange("a"), npos) == repeatedLength - 1);
  CHECK(detail::rfind(repeatedRange, asRange("ab"), npos) == 7);

  static_assert(detail::rfind(repeatedRange, asRange("abra"), npos) == 7, "the last match wins");
  static_assert(detail::rfind(repeatedRange, asRange("abra"), 6) == 0, "the offset caps where a match starts");
  static_assert(detail::rfind(repeatedRange, asRange("xyz"), npos) == npos, "an absent pattern reports npos");
  static_assert(detail::rfind(repeatedRange, repeatedLongerRange, npos) == npos,
                "a pattern longer than the range reports npos");
  static_assert(detail::rfind(repeatedRange, asRange(""), repeatedLength) == repeatedLength
                  && detail::rfind(repeatedRange, asRange(""), repeatedLength + 1) == repeatedLength,
                "an empty pattern must match at the end for an offset at or past it");
  static_assert(detail::rfind(repeatedRange, asRange(""), npos) == repeatedLength,
                "an empty pattern matches at the end of the range");
  static_assert(detail::rfind(repeatedRange, asRange("abrasive").first(4), npos) == 7,
                "the pattern length bounds what is read");
  static_assert(detail::rfind(repeatedRange, repeatedRange, npos) == 0,
                "a pattern the size of the range matches at the front");
  static_assert(detail::rfind(repeatedRange, repeatedFirstDiffersRange, npos) == npos,
                "a pattern differing in its first character matches nowhere");
  static_assert(detail::rfind(repeatedRange, repeatedMiddleDiffersRange, npos) == npos,
                "a pattern differing in its middle matches nowhere");
  static_assert(detail::rfind(repeatedRange, repeatedNearEndDiffersRange, npos) == npos,
                "a pattern differing just before its last character matches nowhere");
  static_assert(detail::rfind(repeatedRange, repeatedLastDiffersRange, npos) == npos,
                "a pattern differing in its last character matches nowhere");
  static_assert(detail::rfind(repeatedRange, asRange("ab"), npos) == 7, "a pattern of two is decided by its ends");
}

// Which character first belongs to a set, counting from the offset the search starts at.
TEST_CASE("detail/string_utils/find_first_of/first_member_of_set") {
  CHECK(detail::findFirstOf(repeatedRange, asRange("rc"), 0) == 2);
  CHECK(detail::findFirstOf(repeatedRange, asRange("rc"), 3) == 4);
  CHECK(detail::findFirstOf(repeatedRange, asRange("rc"), 10) == npos);
  CHECK(detail::findFirstOf(repeatedRange, asRange("xyz"), 0) == npos);

  // The count bounds how much of the set is read.
  CHECK(detail::findFirstOf(repeatedRange, asRange("rcxyz").first(2), 0) == 2);
  CHECK(detail::findFirstOf(repeatedRange, asRange("rcxyz").first(2), 3) == 4);

  // An empty set holds no character to match, unlike an empty pattern in a sequence search.
  CHECK(detail::findFirstOf(repeatedRange, asRange(""), 0) == npos);

  // Neither does a start past the end, nor an empty range.
  CHECK(detail::findFirstOf(repeatedRange, asRange("a"), repeatedLength) == npos);
  CHECK(detail::findFirstOf(repeatedRange.first(0), asRange("a"), 0) == npos);

  static_assert(detail::findFirstOf(repeatedRange, asRange("rc"), 0) == 2, "the first member of the set wins");
  static_assert(detail::findFirstOf(repeatedRange, asRange("rc"), 3) == 4, "the offset skips earlier matches");
  static_assert(detail::findFirstOf(repeatedRange, asRange("rcxyz").first(2), 3) == 4, "the count bounds what is read");
  static_assert(detail::findFirstOf(repeatedRange, asRange(""), 0) == npos, "an empty set matches nothing");
  static_assert(detail::findFirstOf(repeatedRange, span<const char>{}, 0) == npos,
                "a set with no data holds no character");
}

// Which character last belongs to a set, at or before the offset the search starts at.
TEST_CASE("detail/string_utils/find_last_of/last_member_of_set") {
  CHECK(detail::findLastOf(repeatedRange, asRange("rc"), npos) == 9);
  CHECK(detail::findLastOf(repeatedRange, asRange("rc"), 8) == 4);
  CHECK(detail::findLastOf(repeatedRange, asRange("rc"), 1) == npos);
  CHECK(detail::findLastOf(repeatedRange, asRange("xyz"), npos) == npos);

  // The count bounds how much of the set is read.
  CHECK(detail::findLastOf(repeatedRange, asRange("rcxyz").first(2), npos) == 9);
  CHECK(detail::findLastOf(repeatedRange, asRange("rcxyz").first(2), 8) == 4);

  // An empty set matches nothing, and an empty range holds nothing to match.
  CHECK(detail::findLastOf(repeatedRange, asRange(""), npos) == npos);
  CHECK(detail::findLastOf(repeatedRange.first(0), asRange("a"), npos) == npos);

  static_assert(detail::findLastOf(repeatedRange, asRange("rc"), npos) == 9, "the last member of the set wins");
  static_assert(detail::findLastOf(repeatedRange, asRange("rc"), 8) == 4,
                "the offset caps how far back a match may sit");
  static_assert(detail::findLastOf(repeatedRange, asRange("rcxyz").first(2), 8) == 4, "the count bounds what is read");
  static_assert(detail::findLastOf(repeatedRange, asRange(""), npos) == npos, "an empty set matches nothing");
}

// Which character first falls outside a single character or a set, counting from the start offset.
TEST_CASE("detail/string_utils/find_first_not_of/first_character_outside") {
  CHECK(detail::findFirstNotOf(repeatedRange, 'a', 0) == 1);
  CHECK(detail::findFirstNotOf(repeatedRange, 'a', 3) == 4);
  CHECK(detail::findFirstNotOf(runOfARange, 'a', 0) == npos);

  CHECK(detail::findFirstNotOf(repeatedRange, asRange("ab"), 0) == 2);
  CHECK(detail::findFirstNotOf(repeatedRange, asRange("ab"), 3) == 4);
  CHECK(detail::findFirstNotOf(repeatedRange, asRange("abr"), 0) == 4);
  CHECK(detail::findFirstNotOf(repeatedRange, asRange("ab"), 10) == npos);

  // A set holding every character the range uses leaves nothing to report.
  CHECK(detail::findFirstNotOf(repeatedRange, asRange("abcdr"), 0) == npos);

  // The count bounds how much of the set is read.
  CHECK(detail::findFirstNotOf(repeatedRange, asRange("abxyz").first(2), 0) == 2);
  CHECK(detail::findFirstNotOf(repeatedRange, asRange("abxyz").first(2), 3) == 4);

  // No character belongs to an empty set, so the start offset matches while it lies inside the range.
  CHECK(detail::findFirstNotOf(repeatedRange, asRange(""), 0) == 0);
  CHECK(detail::findFirstNotOf(repeatedRange, asRange(""), 2) == 2);
  CHECK(detail::findFirstNotOf(repeatedRange, asRange(""), repeatedLength) == npos);
  CHECK(detail::findFirstNotOf(repeatedRange.first(0), asRange(""), 0) == npos);

  static_assert(detail::findFirstNotOf(repeatedRange, 'a', 0) == 1,
                "the first character other than the skipped one wins");
  static_assert(detail::findFirstNotOf(runOfARange, 'a', 0) == npos, "a range of the skipped character reports npos");
  static_assert(detail::findFirstNotOf(span<const char>{}, 'a', 0) == npos,
                "a range with no data has no character to report");
  static_assert(detail::findFirstNotOf(repeatedRange, asRange("ab"), 3) == 4, "the offset skips earlier characters");
  static_assert(detail::findFirstNotOf(repeatedRange, asRange("abcdr"), 0) == npos,
                "a set covering every character reports npos");
  static_assert(detail::findFirstNotOf(repeatedRange, asRange("abxyz").first(2), 3) == 4,
                "the count bounds what is read");
  static_assert(detail::findFirstNotOf(repeatedRange, asRange(""), 2) == 2, "an empty set excludes nothing");
  static_assert(detail::findFirstNotOf(repeatedRange, span<const char>{}, 0) == 0,
                "a set with no data excludes nothing either");
}

// Which character last falls outside a single character or a set, at or before the start offset.
TEST_CASE("detail/string_utils/find_last_not_of/last_character_outside") {
  CHECK(detail::findLastNotOf(repeatedRange, 'a', npos) == 9);
  CHECK(detail::findLastNotOf(repeatedRange, 'a', 8) == 8);
  CHECK(detail::findLastNotOf(runOfARange, 'a', npos) == npos);

  CHECK(detail::findLastNotOf(repeatedRange, asRange("ab"), npos) == 9);
  CHECK(detail::findLastNotOf(repeatedRange, asRange("ab"), 8) == 6);
  CHECK(detail::findLastNotOf(repeatedRange, asRange("ab"), 1) == npos);
  CHECK(detail::findLastNotOf(repeatedRange, asRange("abcdr"), npos) == npos);

  // The count bounds how much of the set is read.
  CHECK(detail::findLastNotOf(repeatedRange, asRange("abxyz").first(2), npos) == 9);
  CHECK(detail::findLastNotOf(repeatedRange, asRange("abxyz").first(2), 8) == 6);

  // No character belongs to an empty set, so the offset matches, capped at the last character of the range.
  CHECK(detail::findLastNotOf(repeatedRange, asRange(""), npos) == repeatedLength - 1);
  CHECK(detail::findLastNotOf(repeatedRange, asRange(""), 2) == 2);
  CHECK(detail::findLastNotOf(repeatedRange.first(0), asRange(""), npos) == npos);

  static_assert(detail::findLastNotOf(repeatedRange, 'a', npos) == 9,
                "the last character other than the skipped one wins");
  static_assert(detail::findLastNotOf(span<const char>{}, 'a', npos) == npos,
                "a range with no data has no last character");
  static_assert(detail::findLastNotOf(repeatedRange, asRange("ab"), 8) == 6,
                "the offset caps how far back a match may sit");
  static_assert(detail::findLastNotOf(repeatedRange, asRange("abcdr"), npos) == npos,
                "a set covering every character reports npos");
  static_assert(detail::findLastNotOf(repeatedRange, asRange("abxyz").first(2), 8) == 6,
                "the count bounds what is read");
  static_assert(detail::findLastNotOf(repeatedRange, asRange(""), npos) == repeatedLength - 1,
                "an empty set excludes nothing");
  static_assert(detail::findLastNotOf(repeatedRange.first(0), asRange(""), npos) == npos,
                "an empty range has no last character");
}

// A byte above the ASCII range reaches a character-set search, where a signed index would read outside the table.
TEST_CASE("detail/string_utils/search/matches_high_byte_in_set") {
  CHECK(detail::findFirstOf(highByteInsideRange, asRange("\x{FF}"), 0) == 1);
  CHECK(detail::findLastOf(highByteInsideRange, asRange("\x{FF}"), npos) == 1);
  CHECK(detail::findFirstNotOf(highByteInsideRange, asRange("a\x{FF}"), 0) == 2);
  CHECK(detail::findLastNotOf(highByteInsideRange, asRange("b\x{FF}"), npos) == 0);

  static_assert(detail::findFirstOf(highByteInsideRange, asRange("\x{FF}"), 0) == 1, "a high byte is found in a set");
  static_assert(detail::findLastOf(highByteInsideRange, asRange("\x{FF}"), npos) == 1,
                "a high byte is found scanning backwards");
  static_assert(detail::findFirstNotOf(highByteInsideRange, asRange("a\x{FF}"), 0) == 2,
                "a high byte counts as a member of the set");
  static_assert(detail::findLastNotOf(highByteInsideRange, asRange("b\x{FF}"), npos) == 0,
                "a high byte counts as a member scanning backwards");
}

// What a search sees of a buffer the length cuts short: nothing past it, and no terminator required.
TEST_CASE("detail/string_utils/search/reads_only_the_counted_range") {
  // Every match below exists in the whole literal, but only past the leading part the length names.
  CHECK(detail::find(repeatedRange.first(leadingLength), 'b', 2) == npos);
  CHECK(detail::find(repeatedRange.first(leadingLength), asRange("abra"), 1) == npos);
  CHECK(detail::rfind(repeatedRange.first(leadingLength), 'a', npos) == 5);
  CHECK(detail::rfind(repeatedRange.first(leadingLength), asRange("abra"), npos) == 0);
  CHECK(detail::findFirstOf(repeatedRange.first(leadingLength), asRange("r"), 3) == npos);
  CHECK(detail::findLastOf(repeatedRange.first(leadingLength), asRange("br"), npos) == 2);
  CHECK(detail::findFirstNotOf(runOfARange, asRange("a"), 0) == npos);
  CHECK(detail::findLastNotOf(runOfARange, asRange("a"), npos) == npos);

  // Constant evaluation rejects a read past the array, so each assertion proves the search stays inside it.
  static_assert(detail::find(unterminatedRange, 'z', 0) == npos, "a full scan must stop at the end of the range");
  static_assert(detail::find(unterminatedRange, asRange("bra"), 2) == 8,
                "a sequence search must stop at the end of the range");
  static_assert(detail::rfind(unterminatedRange, asRange("bra"), npos) == 8,
                "a backward sequence search must start inside the range");
  static_assert(detail::findFirstOf(unterminatedRange, asRange("z"), 0) == npos,
                "a set search must stop at the end of the range");
  static_assert(detail::findLastNotOf(unterminatedRange, 'a', npos) == 9,
                "a backward search must start at the last character");
}

// What a search reads of its pattern or set: exactly the count, so either may end without a terminator.
TEST_CASE("detail/string_utils/search/reads_only_the_counted_pattern") {
  // The pattern and the one-byte sets end where the array does, so a read past the count runs off it.
  constexpr const char * lastByte = unterminated + std::size(unterminated) - 1;

  CHECK(detail::find(repeatedLongerRange, unterminatedRange, 0) == 0);
  CHECK(detail::rfind(repeatedLongerRange, unterminatedRange, npos) == 0);
  CHECK(detail::findFirstOf(repeatedRange, span{lastByte, 1}, 1) == 3);
  CHECK(detail::findLastOf(repeatedRange, span{lastByte, 1}, npos) == 10);
  CHECK(detail::findFirstNotOf(repeatedRange, span{lastByte, 1}, 0) == 1);
  CHECK(detail::findLastNotOf(repeatedRange, span{lastByte, 1}, npos) == 9);

  static_assert(detail::find(repeatedLongerRange, unterminatedRange, 0) == 0,
                "a forward search must read the pattern no further than its count");
  static_assert(detail::rfind(repeatedLongerRange, unterminatedRange, npos) == 0,
                "a backward search must read the pattern no further than its count");
  static_assert(detail::findFirstOf(repeatedRange, span{lastByte, 1}, 1) == 3,
                "a set search must read the set no further than its count");
  static_assert(detail::findLastOf(repeatedRange, span{lastByte, 1}, npos) == 10,
                "a backward set search must read the set no further than its count");
  static_assert(detail::findFirstNotOf(repeatedRange, span{lastByte, 1}, 0) == 1,
                "a search outside a set must read the set no further than its count");
  static_assert(detail::findLastNotOf(repeatedRange, span{lastByte, 1}, npos) == 9,
                "a backward search outside a set must read the set no further than its count");
}

// How a terminator inside the range compares: like any other character, in a pattern, in a set, and as a skip.
TEST_CASE("detail/string_utils/search/matches_embedded_null") {
  CHECK(detail::find(embeddedNullRange, '\0', 0) == 2);
  CHECK(detail::find(embeddedNullRange, 'a', 0) == 3);
  CHECK(detail::rfind(embeddedNullRange, span{"\0a", 2}, npos) == 2);
  CHECK(detail::findFirstOf(embeddedNullRange, span{"y\0", 2}, 0) == 2);
  CHECK(detail::findFirstNotOf(embeddedNullRange, asRange("pl"), 0) == 2);
  CHECK(detail::findLastNotOf(embeddedNullRange, 'y', npos) == 3);

  static_assert(detail::find(embeddedNullRange, 'a', 0) == 3,
                "a search must continue past a terminator inside the range");
  static_assert(detail::rfind(embeddedNullRange, span{"\0a", 2}, npos) == 2,
                "a terminator must match inside a sequence");
  static_assert(detail::findFirstOf(embeddedNullRange, span{"y\0", 2}, 0) == 2,
                "a terminator must count as a member of a set");
}

// What a null pointer with a zero length yields: the empty-range or empty-set answer, with nothing read.
TEST_CASE("detail/string_utils/search/accepts_null_with_zero_length") {
  CHECK(detail::find(span<const char>{}, asRange("a"), 0) == npos);
  CHECK(detail::find(span<const char>{}, span<const char>{}, 0) == 0);
  CHECK(detail::rfind(span<const char>{}, span<const char>{}, npos) == 0);
  CHECK(detail::findLastOf(span<const char>{}, asRange("a"), npos) == npos);
  CHECK(detail::findLastNotOf(span<const char>{}, span<const char>{}, npos) == npos);

  // A null pattern or set with a zero count, searched for in a non-empty range.
  CHECK(detail::find(repeatedRange, span<const char>{}, 4) == 4);
  CHECK(detail::findFirstNotOf(repeatedRange, span<const char>{}, 2) == 2);
  CHECK(detail::findLastNotOf(repeatedRange, span<const char>{}, npos) == repeatedLength - 1);

  static_assert(detail::find(span<const char>{}, span<const char>{}, 0) == 0,
                "an empty pattern matches at the start of an empty range");
  static_assert(detail::findFirstNotOf(repeatedRange, span<const char>{}, 2) == 2,
                "a null set with a zero count excludes nothing");
}

// How many characters a range encodes: one per byte outside the continuation form, read over exactly the range.
TEST_CASE("detail/string_utils/utf8_size/counts_characters_in_range") {
  constexpr size_t cyrillicLength = std::char_traits<char>::length(cyrillic);

  CHECK(detail::utf8Size(repeatedRange) == repeatedLength);
  CHECK(detail::utf8Size(asRange(cyrillic)) == cyrillicLength / 2);
  CHECK(detail::utf8Size(asRange(cyrillic).first(4)) == 2);
  CHECK(detail::utf8Size(span<const char>{}) == 0);

  // A null byte inside the range is a character of its own, not an end.
  CHECK(detail::utf8Size(embeddedNullRange) == std::size(embeddedNull));

  static_assert(detail::utf8Size(repeatedRange) == repeatedLength, "an ASCII range counts one per byte");
  static_assert(detail::utf8Size(asRange(cyrillic)) == cyrillicLength / 2, "a two-byte character counts once");
  static_assert(detail::utf8Size(asRange(cyrillic).first(4)) == 2, "only the bytes the range names must count");
  static_assert(detail::utf8Size(span<const char>{}) == 0, "an empty range must count nothing");
  static_assert(detail::utf8Size(embeddedNullRange) == std::size(embeddedNull),
                "a null byte inside the range must count as a character");
  static_assert(detail::utf8Size(unterminatedRange) == std::size(unterminated),
                "the count must stop at the end of the range");
}

// Two ranges holding the same characters compare equal, whichever buffers hold them.
TEST_CASE("detail/string_utils/compare/equal_ranges") {
  CHECK(detail::compare(repeatedRange, repeatedRange) == 0);
  CHECK(detail::compare(repeatedRange, unterminatedRange) == 0);

  // Two empty ranges compare equal, a null pointer with a zero length among them.
  CHECK(detail::compare(repeatedRange.first(0), asRange("")) == 0);
  CHECK(detail::compare(span<const char>{}, span<const char>{}) == 0);

  static_assert(detail::compare(repeatedRange, unterminatedRange) == 0,
                "the same characters in another buffer must compare equal");
  static_assert(detail::compare(span<const char>{}, span<const char>{}) == 0, "two empty ranges must compare equal");
}

// The first differing character decides the order, whatever the lengths, and swapping the ranges flips it.
TEST_CASE("detail/string_utils/compare/first_difference_decides") {
  CHECK(detail::compare(repeatedRange, repeatedFirstDiffersRange) < 0);
  CHECK(detail::compare(repeatedFirstDiffersRange, repeatedRange) > 0);
  CHECK(detail::compare(repeatedRange, repeatedMiddleDiffersRange) > 0);
  CHECK(detail::compare(repeatedRange, repeatedLastDiffersRange) < 0);

  // A difference in the first character outweighs a shorter length.
  CHECK(detail::compare(asRange("b"), repeatedRange) > 0);

  // Bytes order as unsigned char, so a byte above the ASCII range follows an ASCII one.
  CHECK(detail::compare(span{highByteInside + 1, 1}, span{highByteInside, 1}) > 0);

  static_assert(detail::compare(repeatedRange, repeatedFirstDiffersRange) < 0,
                "a smaller first character must order first");
  static_assert(detail::compare(repeatedFirstDiffersRange, repeatedRange) > 0,
                "swapping the ranges must flip the order");
  static_assert(detail::compare(repeatedRange, repeatedLastDiffersRange) < 0,
                "a difference in the last character must still decide");
  static_assert(detail::compare(asRange("b"), repeatedRange) > 0, "the first difference must outweigh the lengths");
  static_assert(detail::compare(span{highByteInside + 1, 1}, span{highByteInside, 1}) > 0,
                "a high byte must order after an ASCII one");
}

// When one range is a prefix of the other, the shorter one orders first.
TEST_CASE("detail/string_utils/compare/shorter_prefix_orders_first") {
  CHECK(detail::compare(repeatedRange, repeatedLongerRange) < 0);
  CHECK(detail::compare(repeatedLongerRange, repeatedRange) > 0);
  CHECK(detail::compare(repeatedRange.first(leadingLength), repeatedRange) < 0);

  // An empty range is a prefix of every other one.
  CHECK(detail::compare(span<const char>{}, repeatedRange) < 0);
  CHECK(detail::compare(repeatedRange, asRange("")) > 0);

  static_assert(detail::compare(repeatedRange, repeatedLongerRange) < 0, "a prefix must order before the longer range");
  static_assert(detail::compare(repeatedLongerRange, repeatedRange) > 0,
                "the longer range must order after its prefix");
  static_assert(detail::compare(span<const char>{}, repeatedRange) < 0, "an empty range must order first");
}

// What a comparison sees of its ranges: the counted characters only, a null byte among them included.
TEST_CASE("detail/string_utils/compare/reads_only_the_counted_ranges") {
  // The lengths cut both literals before they part, so the parts compare equal.
  CHECK(detail::compare(repeatedRange.first(leadingLength), repeatedLastDiffersRange.first(leadingLength)) == 0);

  // A null byte compares as a character ordering before any letter, where a terminator scan would stop.
  CHECK(detail::compare(embeddedNullRange, asRange("pl")) > 0);
  CHECK(detail::compare(embeddedNullRange, asRange("pla")) < 0);

  static_assert(detail::compare(repeatedRange.first(leadingLength), repeatedLastDiffersRange.first(leadingLength)) == 0,
                "characters past the lengths must not take part");
  static_assert(detail::compare(embeddedNullRange, asRange("pla")) < 0, "a null byte must compare as a character");

  // Constant evaluation rejects a read past the array, so the comparison stays inside both ranges.
  static_assert(detail::compare(unterminatedRange, repeatedLongerRange) < 0,
                "the comparison must stop at the end of the shorter range");
}

// How many characters a UTF-8 string holds, against the bytes it occupies.
TEST_CASE("detail/string_utils/utf8_len/counts_characters_not_bytes") {
  CHECK(detail::utf8Len(ascii) == std::char_traits<char>::length(ascii));
  CHECK(detail::utf8Len(cyrillic) == std::char_traits<char>::length(cyrillic) / 2);
  CHECK(detail::utf8Len(cjk) == std::char_traits<char>::length(cjk) / 3);
  CHECK(detail::utf8Len(emoji) == std::char_traits<char>::length(emoji) / 4);

  // A mixed string counts every character once, whatever width each one is stored in.
  CHECK(detail::utf8Len(mixed)
        == detail::utf8Len(ascii) + detail::utf8Len(cyrillic) + detail::utf8Len(cjk) + detail::utf8Len(emoji) + 3);

  CHECK(detail::utf8Len("") == 0);
}

// Which sequences the narrowed second-byte ranges still accept, at both ends of every narrowed range.
TEST_CASE("detail/string_utils/utf8_len/counts_sequences_at_the_range_edges") {
  CHECK(detail::utf8Len(lowestThreeByte) == 1);
  CHECK(detail::utf8Len(beforeSurrogates) == 1);
  CHECK(detail::utf8Len(lowestFourByte) == 1);
  CHECK(detail::utf8Len(highestCodePoint) == 1);
}

// A surrogate pair counts as one character, so every sample holds as many characters as its UTF-8 form.
TEST_CASE("detail/string_utils/utf16_len/counts_characters_not_units") {
  for (size_t index = 0; index < utf16Samples.size(); ++index) {
    INFO("index ", index);
    const auto & [utf16, utf8] = utf16Samples[index];

    CHECK(detail::utf16Len(utf16) == detail::utf8Len(utf8));
  }

  CHECK(detail::utf16Len(u"🎮🎲") == std::char_traits<char16_t>::length(u"🎮🎲") / 2);
  CHECK(detail::utf16Len(u"") == 0);
}

// A character at either edge of the surrogate range counts once, whether it takes one unit or a pair.
TEST_CASE("detail/string_utils/utf16_len/counts_units_at_the_surrogate_edges") {
  CHECK(detail::utf16Len(utf16BeforeSurrogates) == 1);
  CHECK(detail::utf16Len(utf16AfterSurrogates) == 1);
  CHECK(detail::utf16Len(utf16LowestPair) == 1);
  CHECK(detail::utf16Len(utf16HighestCodePoint) == 1);
}

// Which strings the validator accepts: every encoding width and both ends of every narrowed range.
TEST_CASE("detail/string_utils/validate_utf8/accepts_well_formed_sequences") {
  CHECK(detail::validateUtf8(ascii));
  CHECK(detail::validateUtf8(cyrillic));
  CHECK(detail::validateUtf8(cjk));
  CHECK(detail::validateUtf8(emoji));
  CHECK(detail::validateUtf8(mixed));

  CHECK(detail::validateUtf8(lowestThreeByte));
  CHECK(detail::validateUtf8(beforeSurrogates));
  CHECK(detail::validateUtf8(lowestFourByte));
  CHECK(detail::validateUtf8(highestCodePoint));

  // A string holding no character holds no ill-formed one either.
  CHECK(detail::validateUtf8(""));

  // The counted form accepts the same strings, measured by their length.
  CHECK(detail::validateUtf8(asRange(mixed)));
  CHECK(detail::validateUtf8(span{highestCodePoint}.first(std::size(highestCodePoint) - 1)));
  CHECK(detail::validateUtf8(span<const char>{}));
}

// Which strings it rejects, among them the sequences a lead byte alone admits.
TEST_CASE("detail/string_utils/validate_utf8/rejects_ill_formed_sequences") {
  // A null pointer names no string to check, which the validator answers rather than asserts.
  CHECK_FALSE(detail::validateUtf8(nullptr));

  CHECK_FALSE(detail::validateUtf8(continuationByte));
  CHECK_FALSE(detail::validateUtf8(truncatedSymbol));

  // A trailing byte outside the 10xxxxxx form, whatever width the lead byte announced.
  CHECK_FALSE(detail::validateUtf8(lonelyLead));

  // The three a narrowed second-byte range rejects: overlong, surrogate, and past U+10FFFF.
  CHECK_FALSE(detail::validateUtf8(overlongSymbol));
  CHECK_FALSE(detail::validateUtf8(surrogateSymbol));
  CHECK_FALSE(detail::validateUtf8(aboveRange));

  // The counted form rejects the same sequences, each bounded by its length.
  CHECK_FALSE(detail::validateUtf8(span{continuationByte, 1}));
  CHECK_FALSE(detail::validateUtf8(span{lonelyLead}.first(std::size(lonelyLead) - 1)));
  CHECK_FALSE(detail::validateUtf8(span{overlongSymbol}.first(std::size(overlongSymbol) - 1)));
  CHECK_FALSE(detail::validateUtf8(span{surrogateSymbol}.first(std::size(surrogateSymbol) - 1)));
  CHECK_FALSE(detail::validateUtf8(span{aboveRange}.first(std::size(aboveRange) - 1)));
}

// A counted range ends at its length: bytes past it go unread, and a terminator inside it is an ordinary byte.
TEST_CASE("detail/string_utils/validate_utf8/reads_only_the_counted_range") {
  // The ill-formed tail sits past the length, so the range holds the leading 'a' alone.
  CHECK(detail::validateUtf8(span{truncatedSymbol}.first(1)));

  // A length ending inside a sequence cuts it short, even where the bytes after it would complete it.
  CHECK_FALSE(detail::validateUtf8(asRange(cyrillic).first(1)));
  CHECK(detail::validateUtf8(asRange(cyrillic).first(2)));

  // A terminator inside the range is U+0000, a well-formed one-byte character.
  CHECK(detail::validateUtf8(span{innerTerminator}));
}

// Which strings the validator accepts: both widths and both ends of the surrogate range.
TEST_CASE("detail/string_utils/validate_utf16/accepts_well_formed_strings") {
  for (size_t index = 0; index < utf16Samples.size(); ++index) {
    INFO("index ", index);
    const char16_t * const utf16 = utf16Samples[index].utf16;

    CHECK(detail::validateUtf16(utf16));
    CHECK(detail::validateUtf16(unitsRange(utf16)));
  }

  CHECK(detail::validateUtf16(utf16BeforeSurrogates));
  CHECK(detail::validateUtf16(utf16AfterSurrogates));
  CHECK(detail::validateUtf16(utf16LowestPair));
  CHECK(detail::validateUtf16(utf16HighestCodePoint));

  // A string holding no character holds no ill-formed one either.
  CHECK(detail::validateUtf16(u""));
  CHECK(detail::validateUtf16(span<const char16_t>{}));
}

// Which strings it rejects: a surrogate outside a pair, wherever it sits, and a null pointer.
TEST_CASE("detail/string_utils/validate_utf16/rejects_ill_formed_strings") {
  // A null pointer names no string to check, which the validator answers rather than asserts.
  CHECK_FALSE(detail::validateUtf16(nullptr));

  for (size_t index = 0; index < loneSurrogates.size(); ++index) {
    INFO("index ", index);
    const char16_t * const units = loneSurrogates[index].data();

    CHECK_FALSE(detail::validateUtf16(units));
    CHECK_FALSE(detail::validateUtf16(unitsRange(units)));
  }
}

// A counted range ends at its length: units past it go unread, and a terminator inside it is an ordinary unit.
TEST_CASE("detail/string_utils/validate_utf16/reads_only_the_counted_range") {
  // The high surrogate sits past the length, so the range holds the leading 'a' alone.
  CHECK(detail::validateUtf16(span{loneSurrogates[1].data(), 1}));

  // A length ending between the halves of a pair cuts it short, even where the unit after it would complete it.
  CHECK_FALSE(detail::validateUtf16(span{u"a🎮", 2}));
  CHECK(detail::validateUtf16(span{u"a🎮", 3}));

  // A terminator inside the range is U+0000, a well-formed one-unit character.
  CHECK(detail::validateUtf16(span{utf16InnerTerminator}));
}

// Every width converts to the bytes of the matching UTF-8 literal, and the call hands back the buffer it wrote.
TEST_CASE("detail/string_utils/utf16_to_utf8/encodes_every_width") {
  for (size_t index = 0; index < utf16Samples.size(); ++index) {
    INFO("index ", index);
    const auto & [utf16, utf8] = utf16Samples[index];
    const auto length          = std::char_traits<char>::length(utf8);

    array<char, 64> buffer{};
    CHECK(detail::utf16ToUtf8(span{buffer}, unitsRange(utf16)) == buffer.data());
    CHECK(std::char_traits<char>::length(buffer.data()) == length);
    CHECK(std::char_traits<char>::compare(buffer.data(), utf8, length) == 0);
  }
}

// The unit count bounds the input: a terminator inside it is encoded, and a pair it cuts short ends the call.
TEST_CASE("detail/string_utils/utf16_to_utf8/reads_only_the_counted_units") {
  array<char, 8> inner{sentinel, sentinel, sentinel, sentinel, sentinel};
  detail::utf16ToUtf8(span{inner}, span{utf16InnerTerminator});
  CHECK(inner[0] == 'a');
  CHECK(inner[1] == '\0');
  CHECK(inner[2] == 'b');
  CHECK(inner[3] == '\0');

  // Three units of a two-byte script encode three characters and leave the rest unread.
  const auto prefixBytes = std::char_traits<char>::length("при");

  array<char, 16> prefix{};
  detail::utf16ToUtf8(span{prefix}, span{u"привет", 3});
  CHECK(std::char_traits<char>::length(prefix.data()) == prefixBytes);
  CHECK(std::char_traits<char>::compare(prefix.data(), "при", prefixBytes) == 0);

  // A count ending between the halves of a pair keeps what precedes the pair and stops there.
  array<char, 16> cut{sentinel, sentinel, sentinel, sentinel};
  detail::utf16ToUtf8(span{cut}, span{u"a🎮", 2});
  CHECK(cut[0] == 'a');
  CHECK(cut[1] == '\0');
}

// A character that does not fit whole stays out, and the terminator always fits.
TEST_CASE("detail/string_utils/utf16_to_utf8/stops_before_a_character_that_does_not_fit") {
  const auto length = std::char_traits<char>::length(cyrillic);
  const auto units  = std::char_traits<char16_t>::length(u"привет");

  // A buffer of exactly the encoded length plus the terminator holds the whole string.
  array<char, 32> exact{};
  detail::utf16ToUtf8(span{exact}.first(length + 1), span{u"привет", units});
  CHECK(std::char_traits<char>::length(exact.data()) == length);

  // One byte less leaves out the whole last two-byte character.
  array<char, 32> shorter{};
  detail::utf16ToUtf8(span{shorter}.first(length), span{u"привет", units});
  CHECK(std::char_traits<char>::length(shorter.data()) == length - 2);
  CHECK(std::char_traits<char>::compare(shorter.data(), cyrillic, length - 2) == 0);

  // ASCII and a three-byte script each take their own branch of the encoder and stop at a full buffer the same way.
  const auto asciiLength = std::char_traits<char>::length(ascii);

  array<char, 16> asciiShorter{};
  detail::utf16ToUtf8(span{asciiShorter}.first(asciiLength), unitsRange(u"player"));
  CHECK(std::char_traits<char>::length(asciiShorter.data()) == asciiLength - 1);
  CHECK(std::char_traits<char>::compare(asciiShorter.data(), ascii, asciiLength - 1) == 0);

  const auto cjkLength    = std::char_traits<char>::length(cjk);
  const auto cjkCharBytes = cjkLength / detail::utf8Len(cjk);

  array<char, 16> cjkShorter{};
  detail::utf16ToUtf8(span{cjkShorter}.first(cjkLength), unitsRange(u"日本語"));
  CHECK(std::char_traits<char>::length(cjkShorter.data()) == cjkLength - cjkCharBytes);
  CHECK(std::char_traits<char>::compare(cjkShorter.data(), cjk, cjkLength - cjkCharBytes) == 0);

  // A single byte holds the terminator alone, and nothing past the size is written.
  array<char, 4> single{sentinel, sentinel, sentinel, sentinel};
  detail::utf16ToUtf8(span{single}.first(1), span{u"привет", units});
  CHECK(single[0] == '\0');
  CHECK(single[1] == sentinel);
}

// A surrogate pair goes in as one four-byte sequence or not at all.
TEST_CASE("detail/string_utils/utf16_to_utf8/writes_a_surrogate_pair_whole_or_not_at_all") {
  const auto pairBytes = std::char_traits<char>::length("🎮");
  const auto pairUnits = std::char_traits<char16_t>::length(u"🎮");

  array<char, 8> pairShort{sentinel, sentinel, sentinel, sentinel};
  detail::utf16ToUtf8(span{pairShort}.first(pairBytes), span{u"🎮", pairUnits});
  CHECK(pairShort[0] == '\0');

  array<char, 8> pairWhole{};
  detail::utf16ToUtf8(span{pairWhole}.first(pairBytes + 1), span{u"🎮", pairUnits});
  CHECK(std::char_traits<char>::compare(pairWhole.data(), "🎮", pairBytes + 1) == 0);
}

// A surrogate outside a pair encodes no code point, so the call keeps what precedes it and stops there.
TEST_CASE("detail/string_utils/utf16_to_utf8/stops_before_a_lone_surrogate") {
  for (size_t index = 0; index < loneSurrogates.size(); ++index) {
    INFO("index ", index);

    const char16_t * const units = loneSurrogates[index].data();

    array<char, 16> buffer{};
    detail::utf16ToUtf8(span{buffer}, unitsRange(units));
    CHECK(std::char_traits<char>::length(buffer.data()) == 1);
    CHECK(buffer[0] == 'a');
  }
}

// A null or empty source converts as an empty string; a buffer that cannot hold the terminator gets no write at all.
TEST_CASE("detail/string_utils/utf16_to_utf8/handles_null_and_empty_arguments") {
  array<char, 4> untouched{sentinel, sentinel, sentinel, sentinel};
  CHECK(detail::utf16ToUtf8(span{nullBytes, untouched.size()}, unitsRange(u"player").first(1)) == nullptr);
  CHECK(detail::utf16ToUtf8(span{untouched}.first(0), unitsRange(u"player").first(1)) == nullptr);
  CHECK(untouched[0] == sentinel);

  array<char, 4> fromNull{sentinel, sentinel, sentinel, sentinel};
  CHECK(detail::utf16ToUtf8(span{fromNull}, span{nullUtf16, 4}) == fromNull.data());
  CHECK(fromNull[0] == '\0');

  array<char, 4> fromEmpty{sentinel, sentinel, sentinel, sentinel};
  CHECK(detail::utf16ToUtf8(span{fromEmpty}, unitsRange(u"player").first(0)) == fromEmpty.data());
  CHECK(fromEmpty[0] == '\0');
}

// Every width measures the byte length of the matching UTF-8 literal.
TEST_CASE("detail/string_utils/utf16_in_utf8_size/matches_every_width") {
  for (size_t index = 0; index < utf16Samples.size(); ++index) {
    INFO("index ", index);
    const auto & [utf16, utf8] = utf16Samples[index];

    CHECK(detail::utf16InUtf8Size(unitsRange(utf16)) == std::char_traits<char>::length(utf8));
  }
}

// Each width boundary counts on its side: U+007F one byte, U+0080 and U+07FF two, U+0800 three, a pair four.
TEST_CASE("detail/string_utils/utf16_in_utf8_size/counts_the_width_edges") {
  constexpr char16_t widthEdges[] = {0x7F, 0x80, 0x7FF, 0x800};

  CHECK(detail::utf16InUtf8Size(span{&widthEdges[0], 1}) == 1);
  CHECK(detail::utf16InUtf8Size(span{&widthEdges[1], 1}) == 2);
  CHECK(detail::utf16InUtf8Size(span{&widthEdges[2], 1}) == 2);
  CHECK(detail::utf16InUtf8Size(span{&widthEdges[3], 1}) == 3);
  CHECK(detail::utf16InUtf8Size(span{utf16BeforeSurrogates}.first(1)) == 3);
  CHECK(detail::utf16InUtf8Size(span{utf16AfterSurrogates}.first(1)) == 3);
  CHECK(detail::utf16InUtf8Size(span{utf16LowestPair}.first(2)) == 4);
  CHECK(detail::utf16InUtf8Size(span{utf16HighestCodePoint}.first(2)) == 4);
}

// The unit count bounds the input: a terminator inside it counts one byte, and a pair it cuts short ends the count.
TEST_CASE("detail/string_utils/utf16_in_utf8_size/reads_only_the_counted_units") {
  CHECK(detail::utf16InUtf8Size(span{utf16InnerTerminator}) == 3);
  CHECK(detail::utf16InUtf8Size(span{u"привет", 3}) == std::char_traits<char>::length("при"));
  CHECK(detail::utf16InUtf8Size(span{u"a🎮", 2}) == 1);
}

// A surrogate outside a pair ends the count where toy::detail::utf16ToUtf8() stops encoding.
TEST_CASE("detail/string_utils/utf16_in_utf8_size/stops_before_a_lone_surrogate") {
  for (size_t index = 0; index < loneSurrogates.size(); ++index) {
    INFO("index ", index);

    const char16_t * const units = loneSurrogates[index].data();
    const auto             count = std::char_traits<char16_t>::length(units);

    array<char, 16> buffer{};
    detail::utf16ToUtf8(span{buffer}, span{units, count});
    CHECK(detail::utf16InUtf8Size(span{units, count}) == std::char_traits<char>::length(buffer.data()));
    CHECK(detail::utf16InUtf8Size(span{units, count}) == 1);
  }
}

// Over the units a decode wrote, the count gives the bytes the decode consumed before an ill-formed sequence.
TEST_CASE("detail/string_utils/utf16_in_utf8_size/measures_the_bytes_a_decode_consumed") {
  for (size_t index = 0; index < rejectedSequences.size(); ++index) {
    INFO("index ", index);
    const char * const rejected = rejectedSequences[index];

    array<char, 64> input{};
    const auto      prefixLength = std::char_traits<char>::length(mixed);
    std::char_traits<char>::copy(input.data(), mixed, prefixLength);
    std::char_traits<char>::copy(input.data() + prefixLength, rejected, std::char_traits<char>::length(rejected));

    array<char16_t, 64> decoded{};
    detail::utf8ToUtf16(span{decoded}, asRange(input.data()));
    CHECK(detail::utf16InUtf8Size(unitsRange(decoded.data())) == prefixLength);
  }
}

// A null or empty source measures nothing, whatever the count.
TEST_CASE("detail/string_utils/utf16_in_utf8_size/handles_null_and_empty_arguments") {
  CHECK(detail::utf16InUtf8Size(span<const char16_t>{}) == 0);
  CHECK(detail::utf16InUtf8Size(span{nullUtf16, 4}) == 0);
  CHECK(detail::utf16InUtf8Size(span{u"player", 0}) == 0);
}

// Every width decodes to the matching UTF-16 literal, a pair for four bytes, and the call hands back its buffer.
TEST_CASE("detail/string_utils/utf8_to_utf16/decodes_every_width") {
  for (size_t index = 0; index < utf16Samples.size(); ++index) {
    INFO("index ", index);
    const auto & [utf16, utf8] = utf16Samples[index];
    const auto length          = std::char_traits<char16_t>::length(utf16);

    array<char16_t, 64> buffer{};
    CHECK(detail::utf8ToUtf16(span{buffer}, asRange(utf8)) == buffer.data());
    CHECK(std::char_traits<char16_t>::length(buffer.data()) == length);
    CHECK(std::char_traits<char16_t>::compare(buffer.data(), utf16, length) == 0);
  }
}

// The byte count bounds the input: a terminator inside it is decoded, and a sequence it cuts short ends the call.
TEST_CASE("detail/string_utils/utf8_to_utf16/reads_only_the_counted_bytes") {
  array<char16_t, 8> inner{};
  detail::utf8ToUtf16(span{inner}, span{innerTerminator});
  CHECK(inner[0] == u'a');
  CHECK(inner[1] == u'\0');
  CHECK(inner[2] == u'b');
  CHECK(inner[3] == u'\0');

  // Three bytes of a two-byte script hold one whole character and the lead byte of the next.
  array<char16_t, 8> cut{};
  detail::utf8ToUtf16(span{cut}, span{cyrillic, 3});
  CHECK(std::char_traits<char16_t>::length(cut.data()) == 1);
  CHECK(cut[0] == u'п');
}

// A sequence the validator rejects ends the call, and the characters before it stay.
TEST_CASE("detail/string_utils/utf8_to_utf16/stops_at_a_sequence_it_cannot_decode") {
  for (size_t index = 0; index < rejectedSequences.size(); ++index) {
    INFO("index ", index);
    const char * const sequence = rejectedSequences[index];

    array<char16_t, 4> buffer{utf16Sentinel, utf16Sentinel, utf16Sentinel, utf16Sentinel};
    detail::utf8ToUtf16(span{buffer}, asRange(sequence));
    CHECK(buffer[0] == u'\0');
  }

  array<char16_t, 4> prefix{};
  detail::utf8ToUtf16(span{prefix}, span{truncatedSymbol}.first(std::size(truncatedSymbol) - 1));
  CHECK(prefix[0] == u'a');
  CHECK(prefix[1] == u'\0');
}

// A character that does not fit stays out, and the terminator always fits.
TEST_CASE("detail/string_utils/utf8_to_utf16/stops_when_the_buffer_is_full") {
  const auto bytes  = std::char_traits<char>::length(cyrillic);
  const auto length = detail::utf8Len(cyrillic);

  // A buffer of exactly the character count plus the terminator holds the whole string.
  array<char16_t, 16> exact{};
  detail::utf8ToUtf16(span{exact}.first(length + 1), span{cyrillic, bytes});
  CHECK(std::char_traits<char16_t>::compare(exact.data(), u"привет", length) == 0);
  CHECK(exact[length] == u'\0');

  // One element less leaves out the last character.
  array<char16_t, 16> shorter{};
  detail::utf8ToUtf16(span{shorter}.first(length), span{cyrillic, bytes});
  CHECK(std::char_traits<char16_t>::length(shorter.data()) == length - 1);
  CHECK(std::char_traits<char16_t>::compare(shorter.data(), u"привет", length - 1) == 0);

  // ASCII takes a shorter path through the decoder and stops at a full buffer the same way.
  const auto asciiLength = std::char_traits<char>::length(ascii);

  array<char16_t, 16> asciiShorter{};
  detail::utf8ToUtf16(span{asciiShorter}.first(asciiLength), asRange(ascii));
  CHECK(std::char_traits<char16_t>::length(asciiShorter.data()) == asciiLength - 1);
  CHECK(std::char_traits<char16_t>::compare(asciiShorter.data(), u"player", asciiLength - 1) == 0);

  // A single element holds the terminator alone, and nothing past the size is written.
  array<char16_t, 4> single{utf16Sentinel, utf16Sentinel, utf16Sentinel, utf16Sentinel};
  detail::utf8ToUtf16(span{single}.first(1), span{cyrillic, bytes});
  CHECK(single[0] == u'\0');
  CHECK(single[1] == utf16Sentinel);
}

// A four-byte character goes in as a whole surrogate pair or not at all.
TEST_CASE("detail/string_utils/utf8_to_utf16/writes_a_surrogate_pair_whole_or_not_at_all") {
  const auto pairBytes = std::char_traits<char>::length("🎮");
  const auto pairUnits = std::char_traits<char16_t>::length(u"🎮");

  array<char16_t, 4> pairShort{utf16Sentinel, utf16Sentinel, utf16Sentinel, utf16Sentinel};
  detail::utf8ToUtf16(span{pairShort}.first(pairUnits), span{"🎮", pairBytes});
  CHECK(pairShort[0] == u'\0');

  array<char16_t, 4> pairWhole{};
  detail::utf8ToUtf16(span{pairWhole}.first(pairUnits + 1), span{"🎮", pairBytes});
  CHECK(std::char_traits<char16_t>::compare(pairWhole.data(), u"🎮", pairUnits + 1) == 0);
}

// A null or empty source decodes as an empty string; a buffer that cannot hold the terminator gets no write at all.
TEST_CASE("detail/string_utils/utf8_to_utf16/handles_null_and_empty_arguments") {
  array<char16_t, 4> untouched{utf16Sentinel, utf16Sentinel, utf16Sentinel, utf16Sentinel};
  CHECK(detail::utf8ToUtf16(span{nullUnits, untouched.size()}, asRange(ascii).first(1)) == nullptr);
  CHECK(detail::utf8ToUtf16(span{untouched}.first(0), asRange(ascii).first(1)) == nullptr);
  CHECK(untouched[0] == utf16Sentinel);

  array<char16_t, 4> fromNull{utf16Sentinel, utf16Sentinel, utf16Sentinel, utf16Sentinel};
  CHECK(detail::utf8ToUtf16(span{fromNull}, span{nullUtf8, 4}) == fromNull.data());
  CHECK(fromNull[0] == u'\0');

  array<char16_t, 4> fromEmpty{utf16Sentinel, utf16Sentinel, utf16Sentinel, utf16Sentinel};
  CHECK(detail::utf8ToUtf16(span{fromEmpty}, asRange(ascii).first(0)) == fromEmpty.data());
  CHECK(fromEmpty[0] == u'\0');
}

// A non-negative value prints its digits in order, including zero, and ends at the buffer's last byte.
TEST_CASE("detail/string_utils/itoa/writes_non_negative_values_in_order") {
  array<char, 16> buffer{};

  const char * start = detail::itoa(span{buffer}, 0);
  CHECK(matchesText(start, "0"));
  CHECK(closesDigitsWindow(start, buffer, "0"));

  // The digits arrive from the least significant, so the printed order shows no reversal step is missing.
  start = detail::itoa(span{buffer}, 12345);
  CHECK(matchesText(start, "12345"));

  start = detail::itoa(span{buffer}, std::numeric_limits<int32_t>::max());
  CHECK(matchesText(start, "2147483647"));
  CHECK(closesDigitsWindow(start, buffer, "2147483647"));

  static_assert(matchesText(decimalText(0).data(), "0"), "zero must print alone");
  static_assert(matchesText(decimalText(10).data(), "10"), "a ten must take two digits");
  static_assert(matchesText(decimalText(12345).data(), "12345"), "the digits must come out in order");
  static_assert(matchesText(decimalText<int32_t>(std::numeric_limits<int32_t>::max()).data(), "2147483647"),
                "the largest value of the width must print in full");
}

// A minus before the digits of a negative value, and each type's minimum printed whole by the overflow guard.
TEST_CASE("detail/string_utils/itoa/writes_a_minus_before_negative_values") {
  array<char, 16> buffer{};

  const char * start = detail::itoa(span{buffer}, -1);
  CHECK(matchesText(start, "-1"));
  CHECK(closesDigitsWindow(start, buffer, "-1"));

  start = detail::itoa(span{buffer}, -12345);
  CHECK(matchesText(start, "-12345"));

  array<char, 32> wide{};

  start = detail::itoa(span{wide}, std::numeric_limits<int32_t>::min());
  CHECK(matchesText(start, "-2147483648"));

  start = detail::itoa(span{wide}, std::numeric_limits<int64_t>::min());
  CHECK(matchesText(start, "-9223372036854775808"));

  static_assert(matchesText(decimalText(-1).data(), "-1"), "a negative value must start with a minus");
  static_assert(matchesText(decimalText(-12345).data(), "-12345"),
                "the sign must precede digits that come out in order");
  static_assert(matchesText(decimalText<int8_t>(std::numeric_limits<int8_t>::min()).data(), "-128"),
                "an 8-bit value must print its minimum in full");
  static_assert(matchesText(decimalText<int16_t>(std::numeric_limits<int16_t>::min()).data(), "-32768"),
                "a 16-bit value must print its minimum in full");
  static_assert(matchesText(decimalText<int32_t>(std::numeric_limits<int32_t>::min()).data(), "-2147483648"),
                "a 32-bit value must print its minimum in full");
  static_assert(matchesText(decimalText<int64_t>(std::numeric_limits<int64_t>::min()).data(), "-9223372036854775808"),
                "a 64-bit value must print its minimum in full");
}

// itoa right-aligns in the window it is given and leaves the bytes before the string as the caller left them.
TEST_CASE("detail/string_utils/itoa/keeps_the_bytes_before_the_string") {
  array<char, 16> buffer{};
  buffer.fill(sentinel);

  const char * start = detail::itoa(span{buffer}, 12345);
  CHECK(closesDigitsWindow(start, buffer, "12345"));
  CHECK(buffer[10] == sentinel);
  CHECK(buffer[15] == '5');

  // An eleven-byte window is the minimum int32_t asserts, so this value fills it from the first byte.
  array<char, 16> tight{};
  tight.fill(sentinel);

  start = detail::itoa(span{tight}.first(11), std::numeric_limits<int32_t>::min());
  CHECK(start == tight.data());
  CHECK(tight[10] == '8');
  CHECK(tight[11] == sentinel);

  constexpr auto filled = [] {
    array<char, 16> text{};
    text.fill(sentinel);
    (void)detail::itoa(span{text}.first(11), std::numeric_limits<int32_t>::min());
    return text;
  }();

  static_assert(filled[0] == '-' && filled[10] == '8', "the widest value must fit the asserted minimum whole");
  static_assert(filled[11] == sentinel, "a byte past the window must stay as the caller left it");
}

// The shortest decimal form of an unsigned value: as many digits as the value needs, without padding.
TEST_CASE("detail/string_utils/utoa/writes_the_shortest_decimal_form") {
  array<char, 16> buffer{};
  buffer.fill(sentinel);

  const char * start = detail::utoa(span{buffer}, uint32_t{0});
  CHECK(matchesText(start, "0"));
  CHECK(closesDigitsWindow(start, buffer, "0"));

  // A value below a hundred takes both digits from the pair table in one read.
  start = detail::utoa(span{buffer}, uint32_t{42});
  CHECK(matchesText(start, "42"));
  CHECK(closesDigitsWindow(start, buffer, "42"));
  CHECK(buffer[13] == sentinel);
  CHECK(buffer[15] == '2');

  start = detail::utoa(span{buffer}, UINT64_C(987654321));
  CHECK(matchesText(start, "987654321"));

  start = detail::utoa(span{buffer}.first(10), std::numeric_limits<uint32_t>::max());
  CHECK(matchesText(start, "4294967295"));
  CHECK(start == buffer.data());
  CHECK(buffer[9] == '5');

  // u8 prints three digits and u64 prints nineteen, each in a window that holds exactly the string.
  array<char, 3> byteWindow{};
  CHECK(detail::utoa(span{byteWindow}, uint8_t{200}) == byteWindow.data());
  CHECK(matchesText(byteWindow.data(), "200"));
  CHECK(byteWindow[2] == '0');

  array<char, 19> wideWindow{};
  CHECK(detail::utoa(span{wideWindow}, UINT64_C(1234567890123456789)) == wideWindow.data());
  CHECK(matchesText(wideWindow.data(), "1234567890123456789"));
  CHECK(wideWindow[18] == '9');

  constexpr auto tenDigits = unsignedText(std::numeric_limits<uint32_t>::max(), 10);

  static_assert(matchesText(tenDigits.data(), "4294967295"), "the widest u32 value must fit its digit count exactly");
  static_assert(matchesText(unsignedText(uint8_t{200}, 3).data(), "200"), "u8 prints up to three digits");
  static_assert(matchesText(unsignedText(uint32_t{42}, 2).data(), "42"),
                "a two-digit value must print both of its digits");
  static_assert(matchesText(unsignedText(UINT64_C(1234567890123456789), 19).data(), "1234567890123456789"),
                "u64 must fill a window sized to its digits");
  constexpr auto closesTheWindow = [] {
    array<char, 16> window{};

    return closesDigitsWindow(detail::utoa(span{window}, uint32_t{42}), window, "42");
  }();

  static_assert(closesTheWindow, "a constant expression must close the window the way the runtime call does");
}

// A window too narrow for the value keeps its low digits, and a one-byte window holds the lowest digit.
TEST_CASE("detail/string_utils/utoa/truncates_a_window_too_narrow_for_the_value") {
  array<char, 16> buffer{};

  const char * start = detail::utoa(span{buffer}.first(4), uint32_t{123456});
  CHECK(matchesText(start, "3456"));
  CHECK(start == buffer.data());

  array<char, 4> oneByte{};
  oneByte.fill(sentinel);
  CHECK(detail::utoa(span{oneByte}.first(1), uint32_t{7}) == oneByte.data());
  CHECK(oneByte[0] == '7');
  CHECK(oneByte[1] == sentinel);

  // A four-byte window keeps the four low-order digits of 123456: "3456".
  constexpr auto cut = unsignedText(uint32_t{123456}, 4);

  constexpr auto singleByteWindow = [] {
    array<char, 4> window{};
    window.fill(sentinel);
    (void)detail::utoa(span{window}.first(1), uint32_t{7});

    return window;
  }();

  static_assert(matchesText(cut.data(), "3456"), "a truncated value must keep its low digits in order");
  static_assert(matchesText(unsignedText(uint32_t{7}, 1).data(), "7"), "a one-byte window holds the lowest digit");
  static_assert(singleByteWindow[0] == '7' && singleByteWindow[1] == sentinel,
                "a one-byte window must hold the lowest digit and leave the next byte alone");
}

// Full-width uppercase hexadecimal of each unsigned type, zero-padded, without a prefix.
TEST_CASE("detail/string_utils/utoa_hex/formats_the_full_width_of_the_type") {
  array<char, 3> byteWindow{};
  byteWindow.fill(sentinel);

  const char * start = detail::utoaHex(span{byteWindow}.first(2), uint8_t{0x0F});
  CHECK(start == byteWindow.data());
  CHECK(matchesText(start, "0F"));
  CHECK(byteWindow[2] == sentinel);

  array<char, 9> hexWindow{};
  hexWindow.fill(sentinel);

  start = detail::utoaHex(span{hexWindow}.first(8), 0x1234ABCDU);
  CHECK(matchesText(start, "1234ABCD"));
  CHECK(start == hexWindow.data());
  CHECK(hexWindow[8] == sentinel);

  array<char, 17> wideWindow{};
  wideWindow.fill(sentinel);

  start = detail::utoaHex(span{wideWindow}.first(16), UINT64_C(0xDEADBEEFCAFEBABE));
  CHECK(matchesText(start, "DEADBEEFCAFEBABE"));
  CHECK(start == wideWindow.data());
  CHECK(wideWindow[16] == sentinel);

  // Zero padding fills the high nibbles, so u16 prints four digits and u64 sixteen digits.
  array<char, 4> padded16{};
  CHECK(matchesText(detail::utoaHex(span{padded16}, uint16_t{0x0021}), "0021"));

  array<char, 16> padded64{};
  CHECK(matchesText(detail::utoaHex(span{padded64}, UINT64_C(1)), "0000000000000001"));

  static_assert(matchesText(hexText(uint16_t{0x0021}, 4).data(), "0021"), "u16 pads to four digits");
  static_assert(matchesText(hexText(std::numeric_limits<uint32_t>::max(), 8).data(), "FFFFFFFF"),
                "u32 pads to eight digits");
  static_assert(matchesText(hexText(UINT64_C(1), 16).data(), "0000000000000001"), "u64 pads to sixteen digits");

  constexpr auto hexClosesTheWindow = [] {
    array<char, 2> window{};

    return closesDigitsWindow(detail::utoaHex(span{window}, uint8_t{0x0F}), window, "0F");
  }();

  static_assert(hexClosesTheWindow, "a constant expression must close the window the way the runtime call does");
}

TEST_CASE("detail/string_utils/utoa_hex/truncates_a_window_shorter_than_the_width") {
  array<char, 7> window{};
  window.fill(sentinel);

  const char * start = detail::utoaHex(span{window}.first(6), uint32_t{0x12345678});
  CHECK(matchesText(start, "345678"));
  CHECK(start == window.data());
  CHECK(window[6] == sentinel);

  array<char, 4> oneByte{};
  oneByte.fill(sentinel);
  CHECK(detail::utoaHex(span{oneByte}.first(1), uint8_t{0xAB}) == oneByte.data());
  CHECK(oneByte[0] == 'B');
  CHECK(oneByte[1] == sentinel);

  static_assert(matchesText(hexText(uint32_t{0x12345678}, 6).data(), "345678"),
                "a truncated window must keep its low nibbles");
  static_assert(matchesText(hexText(uint8_t{0xAB}, 1).data(), "B"), "a one-byte window holds the lowest nibble");

  constexpr auto singleByteWindow = [] {
    array<char, 4> buffer{};
    buffer.fill(sentinel);
    (void)detail::utoaHex(span{buffer}.first(1), uint8_t{0xAB});

    return buffer;
  }();

  static_assert(singleByteWindow[0] == 'B' && singleByteWindow[1] == sentinel,
                "a one-byte window must hold the lowest nibble and leave the next byte alone");
}

namespace {

// Builds a big integer of the requested width from a small value.
template <size_t Limbs = ftoaDoubleLimbs>
constexpr FtoaBigInt<Limbs> bigFrom(uint64_t value) noexcept {
  FtoaBigInt<Limbs> out{};
  biSet(out, value);
  return out;
}

// Compares two big integers through biCompare.
constexpr bool bigEquals(const FtoaBigInt<ftoaDoubleLimbs> & a, const FtoaBigInt<ftoaDoubleLimbs> & b) noexcept {
  return biCompare(a, b) == 0;
}

} // namespace

// FtoaBigInt is an allocation-free unsigned integer of fixed capacity in 32-bit limbs, usable in a constant expression.
TEST_CASE("detail/string_utils/ftoa_big_int/set_and_compare") {
  const FtoaBigInt<ftoaDoubleLimbs> zero = bigFrom(0);
  const FtoaBigInt<ftoaDoubleLimbs> one  = bigFrom(1);
  const FtoaBigInt<ftoaDoubleLimbs> big  = bigFrom(0xFFFFFFFFFFFFFFFFULL);

  CHECK(zero.count == 0);
  CHECK(biIsZero(zero));
  CHECK(!biIsZero(one));
  CHECK(big.count == 2);
  CHECK(bigEquals(one, bigFrom(1)));
  CHECK(biCompare(zero, one) < 0);
  CHECK(biCompare(one, zero) > 0);
  CHECK(biCompare(big, one) > 0);
  CHECK(biCompare(one, one) == 0);

  static_assert(bigFrom(0).count == 0, "zero has no limbs");
  static_assert(bigFrom(0xFFFFFFFFFFFFFFFFULL).count == 2, "a 64-bit value occupies two limbs");
  static_assert(biCompare(bigFrom(1), bigFrom(2)) < 0, "compare orders values");
}

// biAdd propagates carry, accepts operands of different lengths, and leaves the value unchanged for a zero addend.
TEST_CASE("detail/string_utils/ftoa_big_int/add_with_carry") {
  const FtoaBigInt<ftoaDoubleLimbs> carried = [] {
    FtoaBigInt<ftoaDoubleLimbs> a   = bigFrom(0xFFFFFFFFFFFFFFFFULL);
    FtoaBigInt<ftoaDoubleLimbs> one = bigFrom(1);
    biAdd(a, one);
    return a;
  }();

  CHECK(carried.count == 3);
  CHECK(carried.limbs[0] == 0);
  CHECK(carried.limbs[1] == 0);
  CHECK(carried.limbs[2] == 1);

  const FtoaBigInt<ftoaDoubleLimbs> unequal = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(0x1'0000'0000ULL);
    FtoaBigInt<ftoaDoubleLimbs> b = bigFrom(1);
    biAdd(a, b);
    return a;
  }();

  CHECK(bigEquals(unequal, bigFrom(0x1'0000'0001ULL)));

  const FtoaBigInt<ftoaDoubleLimbs> plusZero = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(42);
    biAdd(a, bigFrom(0));
    return a;
  }();

  CHECK(bigEquals(plusZero, bigFrom(42)));

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a   = bigFrom(0xFFFFFFFFFFFFFFFFULL);
      FtoaBigInt<ftoaDoubleLimbs> one = bigFrom(1);
      biAdd(a, one);
      return a.limbs[0] == 0 && a.limbs[1] == 0 && a.limbs[2] == 1 && a.count == 3;
    }(),
    "carry propagates across limbs in constant evaluation"
  );
  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(0x1'0000'0000ULL);
      FtoaBigInt<ftoaDoubleLimbs> b = bigFrom(1);
      biAdd(a, b);
      return biCompare(a, bigFrom(0x1'0000'0001ULL)) == 0;
    }(),
    "operands of different lengths add in constant evaluation"
  );
}

// biAdd writes its final carry into the last limb when the result reaches capacity.
TEST_CASE("detail/string_utils/ftoa_big_int/add_reaches_capacity") {
  const FtoaBigInt<ftoaDoubleLimbs> result = [] {
    FtoaBigInt<ftoaDoubleLimbs> a{};
    a.count = FtoaBigInt<ftoaDoubleLimbs>::capacity - 1;
    for (size_t i = 0; i < a.count; ++i)
      a.limbs[i] = 0xFFFFFFFFU;

    biAdd(a, bigFrom(1));
    return a;
  }();

  CHECK(result.count == FtoaBigInt<ftoaDoubleLimbs>::capacity);
  CHECK(result.limbs[0] == 0);
  CHECK(result.limbs[FtoaBigInt<ftoaDoubleLimbs>::capacity - 2] == 0);
  CHECK(result.limbs[FtoaBigInt<ftoaDoubleLimbs>::capacity - 1] == 1);

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a{};
      a.count = FtoaBigInt<ftoaDoubleLimbs>::capacity - 1;
      for (size_t i = 0; i < a.count; ++i)
        a.limbs[i] = 0xFFFFFFFFU;
      biAdd(a, bigFrom(1));
      return a.count == FtoaBigInt<ftoaDoubleLimbs>::capacity && a.limbs[a.count - 1] == 1;
    }(),
    "a carry into the last limb stays within capacity"
  );
}

// biSub propagates borrow, returns zero for equal operands, and leaves the value unchanged for a zero subtrahend.
TEST_CASE("detail/string_utils/ftoa_big_int/subtract") {
  const FtoaBigInt<ftoaDoubleLimbs> borrowed = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(0x1'0000'0000ULL);
    FtoaBigInt<ftoaDoubleLimbs> b = bigFrom(1);
    biSub(a, b);
    return a;
  }();

  CHECK(borrowed.count == 1);
  CHECK(borrowed.limbs[0] == 0xFFFFFFFFU);

  const FtoaBigInt<ftoaDoubleLimbs> equal = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(0x1'0000'0001ULL);
    biSub(a, a);
    return a;
  }();

  CHECK(biIsZero(equal));

  const FtoaBigInt<ftoaDoubleLimbs> minusZero = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(7);
    biSub(a, bigFrom(0));
    return a;
  }();

  CHECK(bigEquals(minusZero, bigFrom(7)));

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(0x1'0000'0000ULL);
      FtoaBigInt<ftoaDoubleLimbs> b = bigFrom(1);
      biSub(a, b);
      return a.count == 1 && a.limbs[0] == 0xFFFFFFFFU;
    }(),
    "borrow propagates in constant evaluation"
  );
  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(9);
      biSub(a, a);
      return biIsZero(a);
    }(),
    "subtracting a value from itself gives zero in constant evaluation"
  );
}

// biShlBits shifts left across limbs and by whole words.
TEST_CASE("detail/string_utils/ftoa_big_int/shift_left") {
  const FtoaBigInt<ftoaDoubleLimbs> result = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(1);
    biShlBits(a, 33);
    return a;
  }();

  CHECK(result.count == 2);
  CHECK(result.limbs[0] == 0);
  CHECK(result.limbs[1] == 2);

  const FtoaBigInt<ftoaDoubleLimbs> byWord = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(1);
    biShlBits(a, 32);
    return a;
  }();

  CHECK(byWord.count == 2);
  CHECK(byWord.limbs[1] == 1);

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(1);
      biShlBits(a, 33);
      return a.limbs[0] == 0 && a.limbs[1] == 2 && a.count == 2;
    }(),
    "shift across a limb boundary in constant evaluation"
  );
}

// biMulSmall multiplies by a small factor with carry.
TEST_CASE("detail/string_utils/ftoa_big_int/multiply_small") {
  const FtoaBigInt<ftoaDoubleLimbs> result = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(0xFFFFFFFFU);
    biMulSmall(a, 10);
    return a;
  }();

  CHECK(bigEquals(result, bigFrom(0x9'FFFFFFF6ULL)));

  const FtoaBigInt<ftoaDoubleLimbs> byZero = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(12345);
    biMulSmall(a, 0);
    return a;
  }();

  CHECK(biIsZero(byZero));

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(0xFFFFFFFFU);
      biMulSmall(a, 10);
      return biCompare(a, bigFrom(0x9'FFFFFFF6ULL)) == 0;
    }(),
    "small multiply with carry in constant evaluation"
  );
}

// biPow10 returns 10^p.
TEST_CASE("detail/string_utils/ftoa_big_int/power_of_ten") {
  const FtoaBigInt<ftoaDoubleLimbs> p0 = [] {
    FtoaBigInt<ftoaDoubleLimbs> a{};
    biPow10(a, 0);
    return a;
  }();
  const FtoaBigInt<ftoaDoubleLimbs> p1 = [] {
    FtoaBigInt<ftoaDoubleLimbs> a{};
    biPow10(a, 1);
    return a;
  }();
  const FtoaBigInt<ftoaDoubleLimbs> p20 = [] {
    FtoaBigInt<ftoaDoubleLimbs> a{};
    biPow10(a, 20);
    return a;
  }();

  CHECK(bigEquals(p0, bigFrom(1)));
  CHECK(bigEquals(p1, bigFrom(10)));
  // 10^20 is built independently as 5^20 times 2^20, since 5^20 fits a uint64_t.
  const FtoaBigInt<ftoaDoubleLimbs> expected20 = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(95367431640625ULL);
    biShlBits(a, 20);
    return a;
  }();
  CHECK(bigEquals(p20, expected20));
  CHECK(p20.count == 3);

  const FtoaBigInt<ftoaDoubleLimbs> p9 = [] {
    FtoaBigInt<ftoaDoubleLimbs> a{};
    biPow10(a, 9);
    return a;
  }();
  CHECK(bigEquals(p9, bigFrom(1000000000ULL)));

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a{};
      biPow10(a, 9);
      return biCompare(a, bigFrom(1000000000ULL)) == 0;
    }(),
    "power of ten in constant evaluation"
  );
}

// biDigits10 returns number of decimal digits; 0 -> 1.
TEST_CASE("detail/string_utils/ftoa_big_int/decimal_digit_count") {
  const FtoaBigInt<ftoaDoubleLimbs> zero = bigFrom(0);
  const FtoaBigInt<ftoaDoubleLimbs> nine = bigFrom(9);
  const FtoaBigInt<ftoaDoubleLimbs> ten  = bigFrom(10);

  CHECK(biDigits10(zero) == 1);
  CHECK(biDigits10(nine) == 1);
  CHECK(biDigits10(ten) == 2);
  CHECK(biDigits10(bigFrom(999)) == 3);
  CHECK(biDigits10(bigFrom(1000)) == 4);
  CHECK(biDigits10(bigFrom(0xFFFFFFFFU)) == 10);

  // A 681-bit value sits just above a power of ten: the exponent estimate misses by one digit.
  const FtoaBigInt<ftoaDoubleLimbs> straddle = [] {
    FtoaBigInt<ftoaDoubleLimbs> a{};
    a.count = 22;
    for (size_t i = 0; i < 21; ++i)
      a.limbs[i] = 0xFFFFFFFFU;
    a.limbs[21] = 0x1FFU;
    return a;
  }();

  CHECK(biDigits10(straddle) == 206);

  static_assert(biDigits10(bigFrom(10)) == 2, "digit count in constant evaluation");
  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a{};
      a.count = 22;
      for (size_t i = 0; i < 21; ++i)
        a.limbs[i] = 0xFFFFFFFFU;
      a.limbs[21] = 0x1FFU;
      return biDigits10(a) == 206;
    }(),
    "the digit count corrects an underestimated exponent in constant evaluation"
  );
}

// biBitLength counts significant bits, and zero counts as zero.
TEST_CASE("detail/string_utils/ftoa_big_int/bit_length") {
  CHECK(biBitLength(bigFrom(0)) == 0);
  CHECK(biBitLength(bigFrom(1)) == 1);
  CHECK(biBitLength(bigFrom(0xFFFFFFFFU)) == 32);
  CHECK(biBitLength(bigFrom(0x1'0000'0000ULL)) == 33);

  static_assert(biBitLength(bigFrom(0)) == 0, "zero has no significant bits");
  static_assert(biBitLength(bigFrom(0x1'0000'0000ULL)) == 33, "the bit count spans limbs");
}

// biDivMod10 removes last decimal digit, returning it.
TEST_CASE("detail/string_utils/ftoa_big_int/divide_mod_ten") {
  const FtoaBigInt<ftoaDoubleLimbs> result = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(12345);
    (void)biDivMod10(a);
    return a;
  }();

  CHECK(bigEquals(result, bigFrom(1234)));

  const uint32_t rem = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(12345);
    return biDivMod10(a);
  }();
  CHECK(rem == 5);

  const FtoaBigInt<ftoaDoubleLimbs> tenResult = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(10);
    (void)biDivMod10(a);
    return a;
  }();
  CHECK(bigEquals(tenResult, bigFrom(1)));

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(12345);
      return biDivMod10(a) == 5 && biCompare(a, bigFrom(1234)) == 0;
    }(),
    "divmod10 in constant evaluation"
  );
}

// The float path uses eight limbs and the double path forty-eight, each capacity fixed at compile time.
TEST_CASE("detail/string_utils/ftoa_big_int/capacity_per_precision") {
  CHECK(ftoaFloatLimbs == 8);
  CHECK(ftoaDoubleLimbs == 48);

  static_assert(ftoaFloatLimbs == 8, "float conversion uses eight limbs");
  static_assert(ftoaDoubleLimbs == 48, "double conversion uses forty-eight limbs");
  static_assert(FtoaBigInt<ftoaFloatLimbs>::capacity == 8, "float big integer capacity");
  static_assert(FtoaBigInt<ftoaDoubleLimbs>::capacity == 48, "double big integer capacity");
  static_assert(sizeof(FtoaBigInt<ftoaFloatLimbs>) < sizeof(FtoaBigInt<ftoaDoubleLimbs>),
                "the float big integer is smaller than the double one");
}

// A shift onto the top bit of the last limb lands in the last limb for either width.
TEST_CASE("detail/string_utils/ftoa_big_int/capacity_boundary") {
  const FtoaBigInt<ftoaFloatLimbs> floatTop = [] {
    FtoaBigInt<ftoaFloatLimbs> a = bigFrom<ftoaFloatLimbs>(1);
    biShlBits(a, int(FtoaBigInt<ftoaFloatLimbs>::capacity * 32 - 1));
    return a;
  }();

  CHECK(floatTop.count == FtoaBigInt<ftoaFloatLimbs>::capacity);
  CHECK(floatTop.limbs[FtoaBigInt<ftoaFloatLimbs>::capacity - 1] == 0x80000000U);

  const FtoaBigInt<ftoaDoubleLimbs> doubleTop = [] {
    FtoaBigInt<ftoaDoubleLimbs> a = bigFrom<ftoaDoubleLimbs>(1);
    biShlBits(a, int(FtoaBigInt<ftoaDoubleLimbs>::capacity * 32 - 1));
    return a;
  }();

  CHECK(doubleTop.count == FtoaBigInt<ftoaDoubleLimbs>::capacity);
  CHECK(doubleTop.limbs[FtoaBigInt<ftoaDoubleLimbs>::capacity - 1] == 0x80000000U);

  static_assert(FtoaBigInt<ftoaFloatLimbs>::capacity * 32 == 256, "the float width holds 256 bits");
  static_assert(FtoaBigInt<ftoaDoubleLimbs>::capacity * 32 == 1536, "the double width holds 1536 bits");

  static_assert(
    [] {
      FtoaBigInt<ftoaFloatLimbs> a = bigFrom<ftoaFloatLimbs>(1);
      biShlBits(a, int(FtoaBigInt<ftoaFloatLimbs>::capacity * 32 - 1));
      return a.count == FtoaBigInt<ftoaFloatLimbs>::capacity
             && a.limbs[FtoaBigInt<ftoaFloatLimbs>::capacity - 1] == 0x80000000U;
    }(),
    "the float top-bit shift mirrors the runtime result in constant evaluation"
  );

  static_assert(
    [] {
      FtoaBigInt<ftoaDoubleLimbs> a = bigFrom<ftoaDoubleLimbs>(1);
      biShlBits(a, int(FtoaBigInt<ftoaDoubleLimbs>::capacity * 32 - 1));
      return a.count == FtoaBigInt<ftoaDoubleLimbs>::capacity
             && a.limbs[FtoaBigInt<ftoaDoubleLimbs>::capacity - 1] == 0x80000000U;
    }(),
    "the double top-bit shift mirrors the runtime result in constant evaluation"
  );
}

// The type is trivially copyable and noexcept, and a copy is independent of its source.
TEST_CASE("detail/string_utils/ftoa_big_int/trivially_copyable_noexcept") {
  CHECK(std::is_trivially_copyable_v<FtoaBigInt<ftoaFloatLimbs>>);
  CHECK(std::is_trivially_copyable_v<FtoaBigInt<ftoaDoubleLimbs>>);
  CHECK(std::is_nothrow_copy_constructible_v<FtoaBigInt<ftoaDoubleLimbs>>);

  const FtoaBigInt<ftoaDoubleLimbs> a = bigFrom(5);
  static_assert(std::is_trivially_copyable_v<FtoaBigInt<ftoaFloatLimbs>>, "trivially copyable");
  static_assert(std::is_trivially_copyable_v<FtoaBigInt<ftoaDoubleLimbs>>, "trivially copyable");
  static_assert(noexcept(biIsZero(a)), "noexcept");
  static_assert(noexcept(biCompare(a, a)), "noexcept");
  static_assert(noexcept(biDigits10(a)), "noexcept");

  FtoaBigInt<ftoaDoubleLimbs> b = a;
  b.limbs[0]                    = 9;
  CHECK(bigEquals(a, bigFrom(5))); // copy independent
  CHECK(b.limbs[0] == 9);
}

namespace {

// Compares FtoaFloatParts fields.
constexpr bool partsEqual(const FtoaFloatParts & p, bool neg, bool isInf, bool isNaN, bool isZero, uint64_t mant,
                          int binExp) noexcept {
  return p.neg == neg && p.isInf == isInf && p.isNaN == isNaN && p.isZero == isZero && p.mant == mant
         && p.binExp == binExp;
}

} // namespace

// decompose* reduce a finite IEEE-754 value to mant * 2^binExp; classify +/-0, +/-INF, NaN incl. payload + sign bit.
TEST_CASE("detail/string_utils/ftoa_float_parts/decompose_float") {
  CHECK(partsEqual(decomposeFloat(0.0F), false, false, false, true, 0, 0));
  CHECK(partsEqual(decomposeFloat(-0.0F), true, false, false, true, 0, 0));
  CHECK(partsEqual(decomposeFloat(1.0F), false, false, false, false, 1, 0));
  CHECK(partsEqual(decomposeFloat(-1.0F), true, false, false, false, 1, 0));
  CHECK(partsEqual(decomposeFloat(0.5F), false, false, false, false, 1, -1));
  CHECK(partsEqual(decomposeFloat(1.5F), false, false, false, false, 3, -1));

  CHECK(partsEqual(decomposeFloat(std::numeric_limits<float>::infinity()), false, true, false, false, 0, 0));
  CHECK(partsEqual(decomposeFloat(-std::numeric_limits<float>::infinity()), true, true, false, false, 0, 0));
  CHECK(partsEqual(decomposeFloat(bit_cast<float>(uint32_t{0x7FC00000U})), false, false, true, false, 0, 0));
  CHECK(partsEqual(decomposeFloat(bit_cast<float>(uint32_t{0xFFC00000U})), true, false, true, false, 0, 0));
  // NaN payload still classifies as NaN.
  CHECK(decomposeFloat(bit_cast<float>(uint32_t{0x7FC00001U})).isNaN);
  CHECK(decomposeFloat(bit_cast<float>(uint32_t{0xFFC00001U})).isNaN);

  // Subnormal: no hidden bit; binExp = -149.
  CHECK(partsEqual(decomposeFloat(std::numeric_limits<float>::denorm_min()), false, false, false, false, 1, -149));
  // Max finite.
  constexpr auto maxF = decomposeFloat(std::numeric_limits<float>::max());
  CHECK(!maxF.isInf);
  CHECK(!maxF.isNaN);
  CHECK(!maxF.isZero);
  CHECK(maxF.binExp == 104);

  static_assert(partsEqual(decomposeFloat(1.0F), false, false, false, false, 1, 0), "1.0f");
  static_assert(decomposeFloat(-0.0F).neg && decomposeFloat(-0.0F).isZero, "negative zero");
  static_assert(decomposeFloat(std::numeric_limits<float>::infinity()).isInf, "inf");
  static_assert(decomposeFloat(std::numeric_limits<float>::denorm_min()).mant == 1
                  && decomposeFloat(std::numeric_limits<float>::denorm_min()).binExp == -149,
                "subnormal");
}

// decomposeDouble for double: hidden bit, binExp = exp - 1075; subnormal -1074; NaN/Inf on 0x7FF.
TEST_CASE("detail/string_utils/ftoa_float_parts/decompose_double") {
  CHECK(partsEqual(decomposeDouble(0.0), false, false, false, true, 0, 0));
  CHECK(partsEqual(decomposeDouble(-0.0), true, false, false, true, 0, 0));
  CHECK(partsEqual(decomposeDouble(1.0), false, false, false, false, 1, 0));
  CHECK(partsEqual(decomposeDouble(-1.0), true, false, false, false, 1, 0));
  CHECK(partsEqual(decomposeDouble(0.5), false, false, false, false, 1, -1));

  CHECK(partsEqual(decomposeDouble(std::numeric_limits<double>::infinity()), false, true, false, false, 0, 0));
  CHECK(partsEqual(decomposeDouble(-std::numeric_limits<double>::infinity()), true, true, false, false, 0, 0));
  CHECK(partsEqual(decomposeDouble(bit_cast<double>(uint64_t{0x7FF8000000000000ULL})), false, false, true, false, 0,
                   0));
  CHECK(partsEqual(decomposeDouble(bit_cast<double>(uint64_t{0xFFF8000000000000ULL})), true, false, true, false, 0, 0));
  CHECK(decomposeDouble(bit_cast<double>(uint64_t{0x7FF8000000000001ULL})).isNaN);

  CHECK(partsEqual(decomposeDouble(std::numeric_limits<double>::denorm_min()), false, false, false, false, 1, -1074));
  constexpr auto maxD = decomposeDouble(std::numeric_limits<double>::max());
  CHECK(!maxD.isInf);
  CHECK(!maxD.isNaN);
  CHECK(!maxD.isZero);
  CHECK(maxD.binExp == 971);

  static_assert(partsEqual(decomposeDouble(1.0), false, false, false, false, 1, 0), "1.0");
  static_assert(decomposeDouble(-0.0).neg && decomposeDouble(-0.0).isZero, "negative zero");
  static_assert(decomposeDouble(std::numeric_limits<double>::denorm_min()).binExp == -1074, "subnormal");
}

// reducePow2 strips common factor 2 from mant, adding it to binExp; zero unaffected.
TEST_CASE("detail/string_utils/ftoa_float_parts/reduce_pow2") {
  const auto reduced = [] {
    uint64_t mant   = 12;
    int      binExp = -5;
    reducePow2(mant, binExp);
    return std::pair{mant, binExp};
  }();

  CHECK(reduced.first == 3);
  CHECK(reduced.second == -3); // 12*2^-5 == 3*2^-3

  const auto odd = [] {
    uint64_t mant   = 7;
    int      binExp = 4;
    reducePow2(mant, binExp);
    return std::pair{mant, binExp};
  }();
  CHECK(odd.first == 7);
  CHECK(odd.second == 4);

  const auto zero = [] {
    uint64_t mant   = 0;
    int      binExp = 9;
    reducePow2(mant, binExp);
    return std::pair{mant, binExp};
  }();
  CHECK(zero.first == 0);
  CHECK(zero.second == 9);

  static_assert(
    [] {
      uint64_t mant   = 8;
      int      binExp = 1;
      reducePow2(mant, binExp);
      return mant == 1 && binExp == 4;
    }(),
    "reduce powers of two in constant evaluation"
  );

  static_assert(
    [] {
      uint64_t mant   = 12;
      int      binExp = -5;
      reducePow2(mant, binExp);
      return mant == 3 && binExp == -3;
    }(),
    "reduced pairs mirror the runtime input in constant evaluation"
  );

  static_assert(
    [] {
      uint64_t mant   = 7;
      int      binExp = 4;
      reducePow2(mant, binExp);
      return mant == 7 && binExp == 4;
    }(),
    "odd pairs mirror the runtime input in constant evaluation"
  );

  static_assert(
    [] {
      uint64_t mant   = 0;
      int      binExp = 9;
      reducePow2(mant, binExp);
      return mant == 0 && binExp == 9;
    }(),
    "zero pairs mirror the runtime input in constant evaluation"
  );
}

namespace {

// exactDigits result split into a buffer and an exponent for readable assertions.
struct DigitResult {
  array<char, 32> buffer{};
  int             exp10;
  size_t          count;
};

// Runs exactDigits on a decomposed finite nonzero value.
constexpr DigitResult digitsOf(FtoaFloatParts p, size_t k) noexcept {
  DigitResult r{};
  const auto  res = exactDigits<ftoaDoubleLimbs>(p.mant, p.binExp, k, span<char>(r.buffer));
  r.exp10         = res.exp10;
  r.count         = res.count;
  return r;
}

// Runs exactDigits on the float-width limbs used by the float overload.
constexpr DigitResult digitsOfFloat(FtoaFloatParts p, size_t k) noexcept {
  DigitResult r{};
  const auto  res = exactDigits<ftoaFloatLimbs>(p.mant, p.binExp, k, span<char>(r.buffer));
  r.exp10         = res.exp10;
  r.count         = res.count;
  return r;
}

// Compares extracted digits against a null-terminated literal.
constexpr bool digitsEq(const DigitResult & got, const char * expected) noexcept {
  size_t i = 0;
  while (expected[i] != '\0') {
    if (i >= got.count || got.buffer[i] != expected[i])
      return false;
    ++i;
  }
  return i == got.count;
}

// Formats the parts into a zero-filled buffer and returns it.
constexpr array<char, 64> formatParts(FtoaFloatParts p, int precision) noexcept {
  array<char, 64> b{};
  formatFloatParts<ftoaDoubleLimbs>(span<char>(b), p, precision);
  return b;
}

} // namespace

// exactDigits produces K significant digits, rounded half up and stripped of trailing zeros, with a post-rounding
// exponent.
TEST_CASE("detail/string_utils/ftoa_digit_result/pi_k") {
  const auto pi7 = digitsOf(decomposeDouble(3.14159265358979323846), 7);
  CHECK(pi7.exp10 == 0);
  CHECK(pi7.count == 7);
  for (size_t i = 0; i < pi7.count; ++i) {
    INFO("index ", i);
    CHECK(pi7.buffer[i] == "3141593"[i]);
  }

  const auto pi17 = digitsOf(decomposeDouble(3.14159265358979323846), 17);
  CHECK(pi17.exp10 == 0);
  CHECK(pi17.count == 17);
  for (size_t i = 0; i < pi17.count; ++i) {
    INFO("index ", i);
    CHECK(pi17.buffer[i] == "31415926535897931"[i]);
  }

  const auto pif7 = digitsOfFloat(decomposeFloat(3.14159265358979323846F), 7);
  CHECK(pif7.count == 7);
  for (size_t i = 0; i < pif7.count; ++i) {
    INFO("index ", i);
    CHECK(pif7.buffer[i] == "3141593"[i]);
  }

  static_assert(digitsEq(digitsOf(decomposeDouble(3.14159265358979323846), 7), "3141593"),
                "pi K=7 in constant evaluation");
}

// Rounds half up on the exact value, detects an exact tie with integer arithmetic, and leaves the sign to the caller.
TEST_CASE("detail/string_utils/ftoa_digit_result/rounding") {
  CHECK(digitsEq(digitsOf(decomposeDouble(1.25), 2), "13")); // exact tie up
  CHECK(digitsEq(digitsOf(decomposeDouble(1.35), 2), "14")); // 1.3500...088 up
  CHECK(digitsEq(digitsOf(decomposeDouble(1.005), 2), "1")); // actual 1.004999...99 down
  CHECK(digitsEq(digitsOf(decomposeDouble(1.2499999), 2), "12"));
  CHECK(digitsEq(digitsOf(decomposeDouble(0.5), 1), "5"));   // one significant digit
  CHECK(digitsEq(digitsOf(decomposeDouble(1.5), 1), "2"));   // half-up
  CHECK(digitsEq(digitsOf(decomposeDouble(2.5), 1), "3"));   // half-up (not half-even)
  CHECK(digitsEq(digitsOf(decomposeDouble(0.05), 1), "5"));  // one significant digit

  static_assert(digitsEq(digitsOf(decomposeDouble(1.25), 2), "13"), "tie half-up in constant evaluation");
}

// A post-rounding carry of 10^K drops the trailing zero and increments exp10.
TEST_CASE("detail/string_utils/ftoa_digit_result/carry_propagation") {
  const auto nine = digitsOf(decomposeDouble(9.999), 2);
  CHECK(digitsEq(nine, "1"));
  CHECK(nine.exp10 == 1);

  const auto nnine = digitsOf(decomposeDouble(99.99), 2);
  CHECK(digitsEq(nnine, "1"));
  CHECK(nnine.exp10 == 2);

  const auto pt = digitsOf(decomposeDouble(0.9999), 3);
  CHECK(digitsEq(pt, "1"));
  CHECK(pt.exp10 == 0);

  constexpr auto carry = digitsOf(decomposeDouble(9.999), 2);
  static_assert(digitsEq(carry, "1") && carry.exp10 == 1, "carry digits and exponent in constant evaluation");
}

// Covers the decimal exponent that selects the notation.
TEST_CASE("detail/string_utils/ftoa_digit_result/exponent") {
  CHECK(digitsOf(decomposeDouble(1e7), 7).exp10 == 7);
  CHECK(digitsOf(decomposeDouble(1e6), 7).exp10 == 6);
  CHECK(digitsOf(decomposeDouble(1e-7), 7).exp10 == -7);
  CHECK(digitsOf(decomposeDouble(1e-5), 7).exp10 == -5);
  CHECK(digitsOf(decomposeDouble(1234.5678), 4).exp10 == 3);
  CHECK(digitsEq(digitsOf(decomposeDouble(1234.5678), 4), "1235"));
  CHECK(digitsEq(digitsOf(decomposeDouble(0.0012345678), 6), "123457"));
  CHECK(digitsOf(decomposeDouble(0.0012345678), 6).exp10 == -3);

  static_assert(digitsOf(decomposeDouble(1234.5678), 4).exp10 == 3, "exp10 in constant evaluation");
}

// Trailing zeros are stripped, and at least one digit remains.
TEST_CASE("detail/string_utils/ftoa_digit_result/strip_trailing_zeros") {
  const auto r = digitsOf(decomposeDouble(1.0), 5);
  CHECK(digitsEq(r, "1"));
  CHECK(r.count == 1);
  CHECK(r.exp10 == 0);

  CHECK(digitsEq(digitsOf(decomposeDouble(100.0), 3), "1"));
  CHECK(digitsOf(decomposeDouble(100.0), 3).exp10 == 2);
  CHECK(digitsEq(digitsOf(decomposeDouble(1.2), 4), "12"));
}

// Extreme finite values and subnormals round exactly.
TEST_CASE("detail/string_utils/ftoa_digit_result/extremes_subnormal") {
  CHECK(digitsEq(digitsOfFloat(decomposeFloat(std::numeric_limits<float>::max()), 9), "340282347"));
  CHECK(digitsEq(digitsOf(decomposeDouble(std::numeric_limits<double>::max()), 17), "17976931348623157"));
  CHECK(digitsEq(digitsOf(decomposeDouble(std::numeric_limits<double>::min()), 17), "22250738585072014"));

  const auto denf = digitsOfFloat(decomposeFloat(std::numeric_limits<float>::denorm_min()), 9);
  CHECK(digitsEq(denf, "140129846"));
  CHECK(denf.exp10 == -45);

  const auto dend = digitsOf(decomposeDouble(std::numeric_limits<double>::denorm_min()), 17);
  CHECK(digitsEq(dend, "49406564584124654"));
  CHECK(dend.exp10 == -324);

  // The denorm_min mirror spends most of clang's default constexpr step budget; keep additions to it small.
  constexpr auto denormDigits = digitsOf(decomposeDouble(std::numeric_limits<double>::denorm_min()), 17);
  static_assert(digitsEq(denormDigits, "49406564584124654") && denormDigits.exp10 == -324,
                "denorm_min digits and exponent in constant evaluation");
}

// Precision above maxSignificantDigits clamps to the maximum; without the clamp the digit buffer would overflow.
TEST_CASE("detail/string_utils/format_float_parts/precision_above_max_clamps") {
  array<char, 64> buffer{};
  buffer.fill('x');
  formatFloatParts<ftoaDoubleLimbs>(span<char>(buffer), decomposeDouble(3.14159265358979323846), 50);

  CHECK(matchesText(buffer.data(), "3.1415926535897931"));
  CHECK(buffer[18] == '\0');
  CHECK(buffer[19] == 'x');
}

// formatFloatParts produces bounded, NUL-terminated output and handles the sign, notation, and trailing zeros.
TEST_CASE("detail/string_utils/format_float_parts/formats") {
  constexpr auto pos = formatParts(decomposeDouble(1.5), 15);
  CHECK(pos[0] == '1');
  CHECK(pos[1] == '.');
  CHECK(pos[2] == '5');
  CHECK(pos[3] == '\0');

  constexpr auto neg = formatParts(decomposeDouble(-1.5), 15);
  CHECK(neg[0] == '-');
  CHECK(neg[1] == '1');
  CHECK(neg[2] == '.');
  CHECK(neg[3] == '5');
  CHECK(neg[4] == '\0');

  // Pi at 15 significant digits.
  constexpr auto pi = formatParts(decomposeDouble(3.14159265358979323846), 15);
  CHECK(pi[0] == '3');
  CHECK(pi[1] == '.');
  CHECK(pi[2] == '1');
  CHECK(pi[3] == '4');
  CHECK(pi[15] == '9');

  static_assert(formatParts(decomposeDouble(1.5), 15)[0] == '1', "constexpr");
}

// Special values print as +INF, -INF, +NAN, -NAN, or 0 for either zero.
TEST_CASE("detail/string_utils/format_float_parts/specials") {
  CHECK(formatParts(decomposeDouble(std::numeric_limits<double>::infinity()), 15)[0] == '+');
  constexpr auto inf = formatParts(decomposeDouble(std::numeric_limits<double>::infinity()), 15);
  CHECK(inf[0] == '+');
  CHECK(inf[1] == 'I');
  CHECK(inf[2] == 'N');
  CHECK(inf[3] == 'F');
  CHECK(inf[4] == '\0');

  constexpr auto ninf = formatParts(decomposeDouble(-std::numeric_limits<double>::infinity()), 15);
  CHECK(ninf[0] == '-');
  CHECK(ninf[1] == 'I');
  CHECK(ninf[2] == 'N');
  CHECK(ninf[3] == 'F');

  constexpr auto nan = formatParts(decomposeDouble(std::numeric_limits<double>::quiet_NaN()), 15);
  CHECK(nan[0] == '+');
  CHECK(nan[1] == 'N');
  CHECK(nan[2] == 'A');
  CHECK(nan[3] == 'N');

  constexpr auto nnan = formatParts(decomposeDouble(-std::numeric_limits<double>::quiet_NaN()), 15);
  CHECK(nnan[0] == '-');
  CHECK(nnan[1] == 'N');

  constexpr auto z = formatParts(decomposeDouble(0.0), 15);
  CHECK(z[0] == '0');
  CHECK(z[1] == '\0');
  constexpr auto nz = formatParts(decomposeDouble(-0.0), 15);
  CHECK(nz[0] == '0');
  CHECK(nz[1] == '\0');

  static_assert(formatParts(decomposeDouble(std::numeric_limits<double>::infinity()), 15)[1] == 'I', "+INF constexpr");
}

// Uses e-notation when abs(exp10) reaches precision, prints exponents without padding, and strips trailing zeros.
TEST_CASE("detail/string_utils/format_float_parts/notation") {
  // 1e7 at precision 7: abs(7) >= 7, so e-notation.
  constexpr auto e7 = formatParts(decomposeDouble(1e7), 7);
  CHECK(e7[0] == '1');
  CHECK(e7[1] == 'e');
  CHECK(e7[2] == '+');
  CHECK(e7[3] == '7');
  CHECK(e7[4] == '\0');

  // 1e6 at precision 7 stays positional: 1000000.
  constexpr auto e6 = formatParts(decomposeDouble(1e6), 7);
  CHECK(e6[0] == '1');
  CHECK(e6[6] == '0');
  CHECK(e6[7] == '\0');

  // 1e-7 at precision 7 prints as 1e-7.
  constexpr auto en = formatParts(decomposeDouble(1e-7), 7);
  CHECK(en[0] == '1');
  CHECK(en[1] == 'e');
  CHECK(en[2] == '-');
  CHECK(en[3] == '7');

  // 1e-5 at precision 7 stays positional: 0.00001.
  constexpr auto e5 = formatParts(decomposeDouble(1e-5), 7);
  CHECK(e5[0] == '0');
  CHECK(e5[1] == '.');

  // The positional form below one also runs at runtime.
  array<char, 16> subUnit{};
  formatFloatParts<ftoaDoubleLimbs>(span<char>(subUnit), decomposeDouble(1e-5), 7);
  CHECK(matchesText(subUnit.data(), "0.00001"));

  array<char, 16> thousandths{};
  formatFloatParts<ftoaDoubleLimbs>(span<char>(thousandths), decomposeDouble(0.0012345678), 6);
  CHECK(matchesText(thousandths.data(), "0.00123457"));

  // 1234.5678 at precision 4 rounds to 1235.
  constexpr auto p4 = formatParts(decomposeDouble(1234.5678), 4);
  CHECK(p4[0] == '1');
  CHECK(p4[1] == '2');
  CHECK(p4[2] == '3');
  CHECK(p4[3] == '5');

  // Trailing zeros are removed: 1.20 becomes 1.2, and 100 stays 100.
  constexpr auto t = formatParts(decomposeDouble(1.2), 4);
  CHECK(t[0] == '1');
  CHECK(t[1] == '.');
  CHECK(t[2] == '2');
  CHECK(t[3] == '\0');

  static_assert(formatParts(decomposeDouble(1e7), 7)[1] == 'e', "e-notation constexpr");
}

// A post-rounding carry changes notation: 99.99 at precision 2 prints as 1e+2.
TEST_CASE("detail/string_utils/format_float_parts/post_rounding_carry") {
  constexpr auto r = formatParts(decomposeDouble(99.99), 2);
  CHECK(r[0] == '1');
  CHECK(r[1] == 'e');
  CHECK(r[2] == '+');
  CHECK(r[3] == '2');

  constexpr auto n9 = formatParts(decomposeDouble(9.999), 2);
  CHECK(n9[0] == '1');
  CHECK(n9[1] == '0');
}

// Writes no byte past the span, NUL-terminates when non-empty, and truncates silently; an empty span is a no-op.
TEST_CASE("detail/string_utils/format_float_parts/bounded_output") {
  array<char, 4> tiny{};
  tiny.fill('x');
  formatFloatParts<ftoaDoubleLimbs>(span<char>(tiny), decomposeDouble(1.2345678), 15);
  CHECK(tiny[3] == '\0');
  CHECK(tiny[0] == '1');
  // No write past the end is verified under sanitizers.

  array<char, 1> one{};
  one[0] = 'x';
  formatFloatParts<ftoaDoubleLimbs>(span<char>(one), decomposeDouble(1.5), 15);
  CHECK(one[0] == '\0');

  char canary = 'x';
  formatFloatParts<ftoaDoubleLimbs>(span<char>(), decomposeDouble(1.5), 15);
  formatFloatParts<ftoaDoubleLimbs>(span<char>(&canary, 0), decomposeDouble(1.5), 15);
  CHECK(canary == 'x');

  static_assert(
    [] {
      char c = 'x';
      formatFloatParts<ftoaDoubleLimbs>(span<char>(&c, 0), decomposeDouble(1.5), 15);
      return c == 'x';
    }(),
    "an empty destination is a no-op in constant evaluation"
  );

  static_assert(
    [] {
      array<char, 4> b{};
      b.fill('x');
      formatFloatParts<ftoaDoubleLimbs>(span<char>(b), decomposeDouble(1.2345678), 15);
      return b[3] == '\0';
    }(),
    "bounded and NUL-terminated in constant evaluation"
  );
}

namespace {

// Formats into a zero-filled buffer and returns it.
constexpr array<char, 64> ftoaFloat(float value, size_t precision) noexcept {
  array<char, 64> b{};
  (void)ftoa(span<char>(b), value, precision);
  return b;
}

constexpr array<char, 64> ftoaDouble(double value, size_t precision) noexcept {
  array<char, 64> b{};
  (void)ftoa(span<char>(b), value, precision);
  return b;
}

constexpr array<char, 64> ftoaFloatDefault(float value) noexcept {
  array<char, 64> b{};
  (void)ftoa(span<char>(b), value);
  return b;
}

constexpr array<char, 64> ftoaDoubleDefault(double value) noexcept {
  array<char, 64> b{};
  (void)ftoa(span<char>(b), value);
  return b;
}

// Compares a null-terminated formatted buffer to a literal.
constexpr bool ftoaEq(const array<char, 64> & got, const char * expected) noexcept {
  size_t i = 0;
  while (expected[i] != '\0') {
    if (got[i] != expected[i])
      return false;
    ++i;
  }
  return got[i] == '\0';
}

// Hands a formatted buffer through a call that cannot fold, so the CHECK_FTOA_EQ copy runs ftoa at runtime.
array<char, 64> runtimeBuffer(array<char, 64> value) noexcept {
  return value;
}

} // namespace

// CHECK_FTOA_EQ copies the produced text, so a failure prints what ftoa wrote beside the expected literal.
// The info entry stores a pointer, and a temporary dies before the failure prints.
#define CHECK_FTOA_EQ(got, expected)                                                                                   \
  do {                                                                                                                 \
    array<char, 64> ftoaEqGot = runtimeBuffer((got));                                                                  \
    INFO(ftoaEqGot.data());                                                                                            \
    CHECK(ftoaEq(ftoaEqGot, expected));                                                                                \
  } while (false)

// Covers the public ftoa contract on the float and double overloads.
TEST_CASE("detail/string_utils/ftoa/float_and_double") {
  CHECK_FTOA_EQ(ftoaFloatDefault(3.14159265358979323846F), "3.141593");         // correctly rounded at 7 digits
  CHECK_FTOA_EQ(ftoaDoubleDefault(3.14159265358979323846), "3.14159265358979"); // 15 digits, not float-narrowed
  CHECK_FTOA_EQ(ftoaFloat(1.5F, 7), "1.5");
  CHECK_FTOA_EQ(ftoaDouble(1.5, 15), "1.5");
  CHECK_FTOA_EQ(ftoaFloat(-1.5F, 7), "-1.5");
  CHECK_FTOA_EQ(ftoaDouble(-3.14159265358979323846, 15), "-3.14159265358979");

  CHECK(maxSignificantDigits == 17);
  CHECK_FTOA_EQ(ftoaDouble(3.14159265358979323846, maxSignificantDigits), "3.1415926535897931");
  CHECK_FTOA_EQ(ftoaDouble(3.14159265358979323846, 1), "3");

  static_assert(ftoaEq(ftoaDoubleDefault(1.5), "1.5"), "constexpr double");
  static_assert(ftoaEq(ftoaFloatDefault(1.5F), "1.5"), "constexpr float");
  static_assert(maxSignificantDigits == 17, "maxSignificantDigits");
}

// Covers the format contract: zeros, signed specials, notation, trailing zeros, and no double-to-float narrowing.
TEST_CASE("detail/string_utils/ftoa/format_contract") {
  CHECK_FTOA_EQ(ftoaDouble(0.0, 15), "0");
  CHECK_FTOA_EQ(ftoaDouble(-0.0, 15), "0");
  CHECK_FTOA_EQ(ftoaFloat(-0.0F, 7), "0");
  CHECK_FTOA_EQ(ftoaDouble(std::numeric_limits<double>::infinity(), 15), "+INF");
  CHECK_FTOA_EQ(ftoaDouble(-std::numeric_limits<double>::infinity(), 15), "-INF");
  CHECK_FTOA_EQ(ftoaFloat(std::numeric_limits<float>::infinity(), 7), "+INF");
  CHECK_FTOA_EQ(ftoaDouble(std::numeric_limits<double>::quiet_NaN(), 15), "+NAN");
  CHECK_FTOA_EQ(ftoaDouble(-std::numeric_limits<double>::quiet_NaN(), 15), "-NAN");
  CHECK_FTOA_EQ(ftoaDouble(1e7, 7), "1e+7");
  CHECK_FTOA_EQ(ftoaDouble(1e-7, 7), "1e-7");
  CHECK_FTOA_EQ(ftoaDouble(1e6, 7), "1000000");
  // A double must not narrow to float:
  CHECK_FTOA_EQ(ftoaDouble(3.14159265358979323846, 15), "3.14159265358979");
  const auto narrowed = ftoaDouble(3.14159265358979323846, 15);
  INFO(narrowed.data());
  CHECK(!ftoaEq(narrowed, "3.14159244298935")); // would be float-narrowed

  // Subnormals.
  CHECK_FTOA_EQ(ftoaDouble(std::numeric_limits<double>::denorm_min(), 15), "4.94065645841247e-324");
  CHECK_FTOA_EQ(ftoaFloat(std::numeric_limits<float>::denorm_min(), 7), "1.401298e-45");
  // Largest finite values.
  CHECK_FTOA_EQ(ftoaDouble(std::numeric_limits<double>::max(), 15), "1.79769313486232e+308");
  CHECK_FTOA_EQ(ftoaFloat(std::numeric_limits<float>::max(), 7), "3.402823e+38");

  static_assert(ftoaEq(ftoaDouble(1e7, 7), "1e+7"), "constexpr e-notation");
}

// Covers bounded output, an empty destination, NUL termination, and truncation.
TEST_CASE("detail/string_utils/ftoa/bounded_output") {
  array<char, 4> tiny{};
  tiny.fill('x');
  (void)ftoa(span<char>(tiny), 1.2345678, 15);
  CHECK(tiny[3] == '\0');
  CHECK(tiny[0] == '1');

  array<char, 1> one{};
  one[0] = 'x';
  (void)ftoa(span<char>(one), 1.5, 15);
  CHECK(one[0] == '\0');

  char canary = 'x';
  (void)ftoa(span<char>(), 1.5, 15);
  (void)ftoa(span<char>(&canary, 0), 1.5, 15);
  (void)ftoa(span<char>(), 1.5F, 15);
  (void)ftoa(span<char>(&canary, 0), 1.5F, 15);
  CHECK(canary == 'x');

  static_assert(
    [] {
      array<char, 4> b{};
      b.fill('x');
      (void)ftoa(span<char>(b), 1.2345678, 15);
      return b[3] == '\0';
    }(),
    "bounded output in constant evaluation"
  );
}

// Covers noexcept, the returned pointer, and constant evaluation.
TEST_CASE("detail/string_utils/ftoa/noexcept_returns_dest") {
  array<char, 32> b{};
  static_assert(noexcept(ftoa(span<char>(b), 1.0, 15)), "noexcept double");
  static_assert(noexcept(ftoa(span<char>(b), 1.0F, 7)), "noexcept float");

  char * base = b.data();
  CHECK(ftoa(span<char>(b), 1.5, 15) == base);
  CHECK(ftoa(span<char>(), 1.5, 15) == nullptr);
  CHECK(ftoa(span<char>(), 1.5F, 15) == nullptr);

  static_assert(
    [] {
      array<char, 32> a{};
      return ftoa(span<char>(a), 1.5, 15) == a.data();
    }(),
    "returns dest in constant evaluation"
  );
}

// constexpr and runtime output agree on a half-up tie.
TEST_CASE("detail/string_utils/ftoa/constexpr_runtime_parity") {
  CHECK_FTOA_EQ(ftoaDouble(2.5, 1), "3");
  static_assert(ftoaEq(ftoaDouble(2.5, 1), "3"), "half-up in constant evaluation");
}

} // namespace toy::detail
