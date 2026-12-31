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
  \file   tracer_pid_parser.test.cpp
  \brief  Unit tests for the chunked TracerPid parser.
*/

#include "core.hpp"
#include "core/detail/tracer_pid_parser.hpp"
#include "toy_test.hpp"

namespace toy::detail {

namespace {

constexpr TracerPidStatus feedChunk(TracerPidParser & parser, StringView chunk) noexcept {
  return parser.feed(span<const char>{chunk.data(), chunk.size()});
}

} // namespace

TEST_CASE("detail/tracer_pid_parser/reports_zero_and_positive_values") {
  TracerPidParser zero;
  CHECK(feedChunk(zero, StringView{"TracerPid:\t0\n"}) == TracerPidStatus::untraced);

  TracerPidParser positive;
  CHECK(feedChunk(positive, StringView{"TracerPid: \t007\n"}) == TracerPidStatus::traced);

  static_assert(
    [] {
      TracerPidParser zeroParser;
      TracerPidParser positiveParser;
      return feedChunk(zeroParser, StringView{"TracerPid:\t0\n"}) == TracerPidStatus::untraced
             && feedChunk(positiveParser, StringView{"TracerPid: \t007\n"}) == TracerPidStatus::traced;
    }(),
    "TracerPidParser must classify zero and positive values in a constant expression"
  );
}

TEST_CASE("detail/tracer_pid_parser/leaves_absent_field_untraced_at_end") {
  TracerPidParser parser;
  CHECK(feedChunk(parser, StringView{"Name:\tapp\nOther: TracerPid: 7\n"}) == TracerPidStatus::pending);
  CHECK(parser.finish() == TracerPidStatus::untraced);

  TracerPidParser nearMiss;
  CHECK(feedChunk(nearMiss, StringView{"Traces:\t7\n"}) == TracerPidStatus::pending);
  CHECK(nearMiss.finish() == TracerPidStatus::untraced);

  static_assert(
    [] {
      TracerPidParser absentParser;
      TracerPidParser nearMissParser;
      return feedChunk(absentParser, StringView{"Name:\tapp\nOther: TracerPid: 7\n"}) == TracerPidStatus::pending
             && absentParser.finish() == TracerPidStatus::untraced
             && feedChunk(nearMissParser, StringView{"Traces:\t7\n"}) == TracerPidStatus::pending
             && nearMissParser.finish() == TracerPidStatus::untraced;
    }(),
    "TracerPidParser must leave an absent field untraced at end of input in a constant expression"
  );
}

TEST_CASE("detail/tracer_pid_parser/rejects_malformed_value") {
  TracerPidParser text;
  CHECK(feedChunk(text, StringView{"TracerPid:\tvalue\n"}) == TracerPidStatus::untraced);

  TracerPidParser negative;
  CHECK(feedChunk(negative, StringView{"TracerPid: -1\n"}) == TracerPidStatus::untraced);

  TracerPidParser empty;
  CHECK(feedChunk(empty, StringView{"TracerPid:\n"}) == TracerPidStatus::untraced);

  static_assert(
    [] {
      TracerPidParser textParser;
      TracerPidParser negativeParser;
      TracerPidParser emptyParser;
      return feedChunk(textParser, StringView{"TracerPid:\tvalue\n"}) == TracerPidStatus::untraced
             && feedChunk(negativeParser, StringView{"TracerPid: -1\n"}) == TracerPidStatus::untraced
             && feedChunk(emptyParser, StringView{"TracerPid:\n"}) == TracerPidStatus::untraced;
    }(),
    "TracerPidParser must reject malformed values in a constant expression"
  );
}

TEST_CASE("detail/tracer_pid_parser/rejects_malformed_suffix") {
  TracerPidParser sameChunk;
  CHECK(feedChunk(sameChunk, StringView{"TracerPid:\t7x\n"}) == TracerPidStatus::untraced);

  TracerPidParser laterChunk;
  CHECK(feedChunk(laterChunk, StringView{"TracerPid:\t7"}) == TracerPidStatus::pending);
  CHECK(feedChunk(laterChunk, StringView{"x\n"}) == TracerPidStatus::untraced);

  static_assert(
    [] {
      TracerPidParser sameChunkParser;
      TracerPidParser laterChunkParser;
      return feedChunk(sameChunkParser, StringView{"TracerPid:\t7x\n"}) == TracerPidStatus::untraced
             && feedChunk(laterChunkParser, StringView{"TracerPid:\t7"}) == TracerPidStatus::pending
             && feedChunk(laterChunkParser, StringView{"x\n"}) == TracerPidStatus::untraced;
    }(),
    "TracerPidParser must reject a malformed suffix in the same or a later chunk in a constant expression"
  );
}

TEST_CASE("detail/tracer_pid_parser/reports_unterminated_value_at_end") {
  TracerPidParser positive;
  CHECK(feedChunk(positive, StringView{"TracerPid:\t5"}) == TracerPidStatus::pending);
  CHECK(positive.finish() == TracerPidStatus::traced);

  TracerPidParser zero;
  CHECK(feedChunk(zero, StringView{"TracerPid:\t0"}) == TracerPidStatus::pending);
  CHECK(zero.finish() == TracerPidStatus::untraced);

  static_assert(
    [] {
      TracerPidParser positiveParser;
      TracerPidParser zeroParser;
      return feedChunk(positiveParser, StringView{"TracerPid:\t5"}) == TracerPidStatus::pending
             && positiveParser.finish() == TracerPidStatus::traced
             && feedChunk(zeroParser, StringView{"TracerPid:\t0"}) == TracerPidStatus::pending
             && zeroParser.finish() == TracerPidStatus::untraced;
    }(),
    "TracerPidParser must report an unterminated value at end of input in a constant expression"
  );
}

TEST_CASE("detail/tracer_pid_parser/carries_split_key_across_chunks") {
  TracerPidParser parser;
  CHECK(feedChunk(parser, StringView{"Name:\tapp\n"}) == TracerPidStatus::pending);
  CHECK(feedChunk(parser, StringView{"Tracer"}) == TracerPidStatus::pending);
  CHECK(feedChunk(parser, StringView{"P"}) == TracerPidStatus::pending);
  CHECK(feedChunk(parser, StringView{"id:\t42\n"}) == TracerPidStatus::traced);

  static_assert(
    [] {
      TracerPidParser splitKeyParser;
      return feedChunk(splitKeyParser, StringView{"Name:\tapp\n"}) == TracerPidStatus::pending
             && feedChunk(splitKeyParser, StringView{"Tracer"}) == TracerPidStatus::pending
             && feedChunk(splitKeyParser, StringView{"P"}) == TracerPidStatus::pending
             && feedChunk(splitKeyParser, StringView{"id:\t42\n"}) == TracerPidStatus::traced;
    }(),
    "TracerPidParser must carry a split key across chunks in a constant expression"
  );
}

TEST_CASE("detail/tracer_pid_parser/carries_split_value_across_chunks") {
  TracerPidParser parser;
  CHECK(feedChunk(parser, StringView{"TracerPid:\t0"}) == TracerPidStatus::pending);
  CHECK(feedChunk(parser, StringView{"0"}) == TracerPidStatus::pending);
  CHECK(feedChunk(parser, StringView{"1"}) == TracerPidStatus::pending);
  CHECK(feedChunk(parser, StringView{"\n"}) == TracerPidStatus::traced);

  TracerPidParser zero;
  CHECK(feedChunk(zero, StringView{"TracerPid:"}) == TracerPidStatus::pending);
  CHECK(feedChunk(zero, StringView{"\t0"}) == TracerPidStatus::pending);
  CHECK(feedChunk(zero, StringView{"\n"}) == TracerPidStatus::untraced);

  static_assert(
    [] {
      TracerPidParser splitValueParser;
      TracerPidParser zeroParser;
      return feedChunk(splitValueParser, StringView{"TracerPid:\t0"}) == TracerPidStatus::pending
             && feedChunk(splitValueParser, StringView{"0"}) == TracerPidStatus::pending
             && feedChunk(splitValueParser, StringView{"1"}) == TracerPidStatus::pending
             && feedChunk(splitValueParser, StringView{"\n"}) == TracerPidStatus::traced
             && feedChunk(zeroParser, StringView{"TracerPid:"}) == TracerPidStatus::pending
             && feedChunk(zeroParser, StringView{"\t0"}) == TracerPidStatus::pending
             && feedChunk(zeroParser, StringView{"\n"}) == TracerPidStatus::untraced;
    }(),
    "TracerPidParser must carry a split value across chunks in a constant expression"
  );
}

} // namespace toy::detail
