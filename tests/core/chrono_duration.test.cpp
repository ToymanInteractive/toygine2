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
  \file   chrono_duration.test.cpp
  \brief  Unit tests for \ref toy::chrono::Duration and \ref toy::chrono::TimePoint.
*/

#include "core.hpp"
#include "toy_test.hpp"

namespace toy::chrono {
namespace {

using Tick3ds    = Duration<int64_t, std::ratio<1, 268'111'856>>;
using TickGba    = Duration<int64_t, std::ratio<1, 16'777'216>>;
using TickNds    = Duration<int64_t, std::ratio<1, 523'655>>;
using TickSwitch = Duration<int64_t, std::ratio<1, 19'200'000>>;
using TickMd     = Duration<int64_t, std::ratio<1, 300>>;

template <typename Rep>
concept AcceptsRep = requires { durationCast<nanoseconds>(Duration<Rep, std::nano>{1}); };

template <std::intmax_t Denominator>
concept AcceptsPeriod = requires { durationCast<nanoseconds>(Duration<int64_t, std::ratio<1, Denominator>>{1}); };

template <typename Source, typename Target>
concept AcceptsPair = requires { durationCast<Target>(Source{1}); };

} // namespace

TEST_CASE("chrono/duration/types") {
  static_assert(std::is_same_v<Duration<int64_t, std::milli>, std::chrono::duration<int64_t, std::milli>>,
                "Duration must be a transparent alias over the standard duration");
  static_assert(std::is_same_v<TimePoint<SteadyClock>, std::chrono::time_point<SteadyClock>>,
                "TimePoint must be a transparent alias over the standard time point");
}

TEST_CASE("chrono/duration/duration_cast") {
  constexpr auto ms = duration_cast<milliseconds>(Duration<int64_t, std::nano>{1'500'000'000});

  static_assert(ms.count() == 1500, "duration_cast must convert through the re-exported name");
}

// Both sides of zero, on native tick periods and on the nanosecond clock of the desktop targets.
TEST_CASE("chrono/duration/duration_cast_matches_std") {
  for (int64_t count = -16; count <= 16; ++count) {
    INFO("count ", count);

    CHECK(durationCast<nanoseconds>(Tick3ds{count}).count() == duration_cast<nanoseconds>(Tick3ds{count}).count());
    CHECK(durationCast<nanoseconds>(TickGba{count}).count() == duration_cast<nanoseconds>(TickGba{count}).count());
    CHECK(durationCast<nanoseconds>(TickMd{count}).count() == duration_cast<nanoseconds>(TickMd{count}).count());
    CHECK(durationCast<microseconds>(Tick3ds{count}).count() == duration_cast<microseconds>(Tick3ds{count}).count());
    CHECK(durationCast<milliseconds>(nanoseconds{count}).count()
          == duration_cast<milliseconds>(nanoseconds{count}).count());
    CHECK(durationCast<microseconds>(nanoseconds{count}).count()
          == duration_cast<microseconds>(nanoseconds{count}).count());
    CHECK(durationCast<seconds>(nanoseconds{count}).count() == duration_cast<seconds>(nanoseconds{count}).count());
  }

  static_assert(
    [] {
      for (int64_t count = -256; count <= 256; ++count)
        if (durationCast<nanoseconds>(Tick3ds{count}).count() != duration_cast<nanoseconds>(Tick3ds{count}).count()
            || durationCast<nanoseconds>(TickGba{count}).count() != duration_cast<nanoseconds>(TickGba{count}).count()
            || durationCast<milliseconds>(nanoseconds{count}).count()
                 != duration_cast<milliseconds>(nanoseconds{count}).count())
          return false;

      return true;
    }(),
    "durationCast must agree with duration_cast wherever duration_cast does not overflow"
  );
}

// The reduced 3DS tick to nanosecond ratio is 62'500'000 / 16'756'991, and 8'806 denominators are the last whole
// multiple of it whose product with 62'500'000 fits int64.
TEST_CASE("chrono/duration/duration_cast_window_edge") {
  for (int64_t multiple = 8'805; multiple <= 8'806; ++multiple) {
    for (int64_t offset = -1; offset <= 1; ++offset) {
      const int64_t count = multiple * 16'756'991 + offset;

      INFO("count ", count);

      CHECK(durationCast<nanoseconds>(Tick3ds{count}).count() == duration_cast<nanoseconds>(Tick3ds{count}).count());
    }
  }

  static_assert(
    [] {
      for (int64_t offset = -1; offset <= 1; ++offset) {
        const int64_t count = 8'806LL * 16'756'991 + offset;

        if (durationCast<nanoseconds>(Tick3ds{count}).count() != duration_cast<nanoseconds>(Tick3ds{count}).count())
          return false;
      }

      return true;
    }(),
    "the last span inside the duration_cast window must still agree with duration_cast"
  );
}

// Spans past the point where duration_cast overflows the product on each counter; each expectation is seconds times the
// ticks per second of the target unit.
TEST_CASE("chrono/duration/duration_cast_long_span") {
  constexpr int64_t secondsPerDay  = 86'400;
  constexpr int64_t secondsPerYear = 365 * secondsPerDay;

  CHECK(durationCast<nanoseconds>(Tick3ds{600LL * 268'111'856}).count() == 600LL * 1'000'000'000);
  CHECK(durationCast<nanoseconds>(TickNds{2LL * secondsPerDay * 523'655}).count()
        == 2LL * secondsPerDay * 1'000'000'000);
  CHECK(durationCast<nanoseconds>(TickGba{4LL * secondsPerDay * 16'777'216}).count()
        == 4LL * secondsPerDay * 1'000'000'000);
  CHECK(durationCast<nanoseconds>(TickSwitch{25LL * secondsPerYear * 19'200'000}).count()
        == 25LL * secondsPerYear * 1'000'000'000);
  CHECK(durationCast<nanoseconds>(TickMd{100LL * secondsPerYear * 300}).count()
        == 100LL * secondsPerYear * 1'000'000'000);
  CHECK(durationCast<microseconds>(Tick3ds{10LL * secondsPerDay * 268'111'856}).count()
        == 10LL * secondsPerDay * 1'000'000);
  CHECK(durationCast<milliseconds>(Tick3ds{9LL * secondsPerYear * 268'111'856}).count()
        == 9LL * secondsPerYear * 1'000);

  static_assert(durationCast<nanoseconds>(Tick3ds{600LL * 268'111'856}).count() == 600LL * 1'000'000'000
                  && durationCast<nanoseconds>(TickNds{2LL * secondsPerDay * 523'655}).count()
                       == 2LL * secondsPerDay * 1'000'000'000
                  && durationCast<nanoseconds>(TickGba{4LL * secondsPerDay * 16'777'216}).count()
                       == 4LL * secondsPerDay * 1'000'000'000
                  && durationCast<nanoseconds>(TickSwitch{25LL * secondsPerYear * 19'200'000}).count()
                       == 25LL * secondsPerYear * 1'000'000'000
                  && durationCast<nanoseconds>(TickMd{100LL * secondsPerYear * 300}).count()
                       == 100LL * secondsPerYear * 1'000'000'000
                  && durationCast<microseconds>(Tick3ds{10LL * secondsPerDay * 268'111'856}).count()
                       == 10LL * secondsPerDay * 1'000'000
                  && durationCast<milliseconds>(Tick3ds{9LL * secondsPerYear * 268'111'856}).count()
                       == 9LL * secondsPerYear * 1'000,
                "spans past the duration_cast window must convert exactly");
}

// One 3DS tick is 3.73 ns: the fraction is dropped on both sides of zero.
TEST_CASE("chrono/duration/duration_cast_truncation") {
  CHECK(durationCast<nanoseconds>(Tick3ds{1}).count() == 3);
  CHECK(durationCast<nanoseconds>(Tick3ds{-1}).count() == -3);
  CHECK(durationCast<nanoseconds>(Tick3ds{4}).count() == 14);
  CHECK(durationCast<nanoseconds>(Tick3ds{-4}).count() == -14);
  CHECK(durationCast<nanoseconds>(nanoseconds{42}).count() == 42);

  static_assert(durationCast<nanoseconds>(Tick3ds{-1}).count() == -3
                  && durationCast<nanoseconds>(Tick3ds{-4}).count() == -14
                  && durationCast<nanoseconds>(nanoseconds{42}).count() == 42,
                "a negative span must truncate toward zero, and an equal period must keep the count");
}

// The constraints live in the requires clause, so an unsafe input is a rejected overload, not a build error inside.
TEST_CASE("chrono/duration/duration_cast_rejects_unsafe_inputs") {
  static_assert(AcceptsRep<int64_t>, "an integral count converts");
  static_assert(!AcceptsRep<double>, "a floating-point count has no integer product to keep overflow-free");

  static_assert(AcceptsPeriod<268'111'856>, "a console counter period converts");
  static_assert(!AcceptsPeriod<9'223'372'036'854'775>,
                "a reduced ratio whose numerator times denominator overflows the computation type is rejected");

  static_assert(!AcceptsPair<Duration<int64_t, std::nano>, Duration<uint64_t, std::nano>>,
                "a signed count would lose its sign in an unsigned computation type");
  static_assert(AcceptsPair<Duration<int64_t, std::nano>, Duration<uint32_t, std::nano>>,
                "a narrower unsigned count keeps the signed computation type");
  static_assert(AcceptsPair<Duration<uint64_t, std::nano>, nanoseconds>,
                "an unsigned count converts to a signed target");
}

} // namespace toy::chrono
