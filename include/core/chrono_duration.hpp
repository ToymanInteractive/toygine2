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
  \file   chrono_duration.hpp
  \brief  Duration and time-point vocabulary of the chrono module.

  Defines \ref toy::chrono::Duration and \ref toy::chrono::TimePoint, transparent aliases over the standard-library
  templates. The clocks and \ref toy::chrono::Stopwatch build their member types from them, and
  toy::chrono::durationCast() converts a duration between periods.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_CHRONO_DURATION_HPP_
#define INCLUDE_CORE_CHRONO_DURATION_HPP_

namespace toy::detail {

/*!
  \concept DurationCastable
  \brief Concept satisfied when \a From and \a To count in integral ticks, the computation type keeps the sign of
         \a From, and the product of their reduced period ratio fits that type.

  Constrains toy::chrono::durationCast(), which scales the quotient and the remainder of the tick count separately.
  Both products stay inside the computation type for any tick count only while the numerator times the denominator
  fits that type. A signed \c rep also needs a signed computation type: an unsigned one reads a negative count as a
  large positive one.

  \section duration_castable_requirements Requirements

  \a From and \a To satisfy DurationCastable if and only if:
  * Both expose a \c rep and a \c period, and both \c rep types are integral.
  * \c CommonRep, the common type of both \c rep types and \c std::intmax_t, is signed whenever the \c rep of
    \a From is.
  * With \c Ratio the reduced ratio of the periods, \c Ratio::num times \c Ratio::den fits \c CommonRep.

  \sa toy::chrono::durationCast()
*/
template <typename From, typename To>
concept DurationCastable = std::is_integral_v<typename From::rep> && std::is_integral_v<typename To::rep> && [] {
  using Ratio     = std::ratio_divide<typename From::period, typename To::period>;
  using CommonRep = std::common_type_t<typename From::rep, typename To::rep, std::intmax_t>;

  return Ratio::num <= std::numeric_limits<CommonRep>::max() / Ratio::den
         && (!std::is_signed_v<typename From::rep> || std::is_signed_v<CommonRep>);
}();

} // namespace toy::detail

namespace toy::chrono {

/*!
  \brief Time span of \a Rep ticks, each \a Period of a second long.

  Alias of std::chrono::duration with no runtime behavior of its own; every operation of the standard template applies.

  \tparam Rep    Arithmetic type of the tick count, or a class emulating one.
  \tparam Period std::ratio giving the seconds per tick.

  \sa \ref toy::chrono::TimePoint
*/
template <typename Rep, typename Period>
using Duration = std::chrono::duration<Rep, Period>;

/*!
  \brief Instant on \a Clock's timeline, stored as a \a Dur since the clock's epoch.

  Alias of std::chrono::time_point. Subtracting two points of one clock yields a \ref toy::chrono::Duration; the epoch
  itself is whatever the clock defines.

  \tparam Clock Clock type whose epoch the point counts from; satisfies the CppClock requirements.
  \tparam Dur   \ref toy::chrono::Duration measuring the offset from the epoch (default: the clock's own duration).

  \sa \ref toy::chrono::Duration
  \sa \ref toy::chrono::SteadyClock
*/
template <typename Clock, typename Dur = typename Clock::duration>
using TimePoint = std::chrono::time_point<Clock, Dur>;

//--------------------------------------------------------------------------------------------------------------------

/// Converts a duration to another period, truncating toward zero: https://cppreference.com/cpp/chrono/duration_cast
using std::chrono::duration_cast;

/*!
  \brief Converts a duration to another period without overflowing the intermediate product.

  Agrees with duration_cast() wherever the intermediate product of that cast stays inside its computation type, and
  truncates toward zero the same way. duration_cast() multiplies the tick count by the numerator of the period ratio
  before it divides, so a source period coarser than the target unit overflows the product on long spans; this
  function divides first.

  \tparam To     Target duration type; satisfies \ref toy::detail::DurationCastable together with the source type.
  \tparam Rep    Integral tick count type of \a from.
  \tparam Period std::ratio giving the seconds per tick of \a from.

  \param from Duration to convert.
  \return \a from expressed in the period of \a To, with the fraction of a target tick dropped.
  \pre    The converted count fits the \c rep of \a To; a count outside it is undefined behavior.

  \note Works in a constant expression.
  \note Costs two integer divisions where duration_cast() costs one multiplication and one division.

  \sa \ref toy::chrono::SteadyClock
*/
template <typename To, typename Rep, typename Period>
  requires(toy::detail::DurationCastable<Duration<Rep, Period>, To>)
[[nodiscard]] constexpr To durationCast(const Duration<Rep, Period> & from) noexcept;

/// Duration counting whole hours
using std::chrono::hours;

/// Duration counting whole minutes
using std::chrono::minutes;

/// Duration counting whole seconds
using std::chrono::seconds;

/// Duration counting whole milliseconds
using std::chrono::milliseconds;

/// Duration counting whole microseconds
using std::chrono::microseconds;

/// Duration counting whole nanoseconds
using std::chrono::nanoseconds;

} // namespace toy::chrono

#endif // INCLUDE_CORE_CHRONO_DURATION_HPP_
