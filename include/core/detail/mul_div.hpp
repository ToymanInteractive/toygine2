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
  \file   mul_div.hpp
  \brief  Overflow-free multiply-divide for the chrono counter-scale conversions.

  Defines toy::detail::mulDiv(), the two-term form the chrono backends convert counter deltas with: the quotient
  term and the remainder term are computed separately, so no intermediate product exceeds 64 bits.
*/

#ifndef INCLUDE_CORE_DETAIL_MUL_DIV_HPP_
#define INCLUDE_CORE_DETAIL_MUL_DIV_HPP_

namespace toy::detail {

/*!
  \brief  Multiplies \a value by \a multiplier, then divides by \a divisor, without an overflowing intermediate.

  The two-term form computes the quotient term and the remainder term separately: no intermediate exceeds 64 bits
  while \a divisor * \a multiplier fits in int64_t. The result truncates toward zero.

  \param  value       Count being converted.
  \param  multiplier  Units per second of the target scale.
  \param  divisor     Units per second of the source scale, the rate of \a value.

  \return \a value * \a multiplier / \a divisor.

  \pre    \a divisor is nonzero.
*/
[[nodiscard]] constexpr int64_t mulDiv(int64_t value, int64_t multiplier, int64_t divisor) noexcept;

} // namespace toy::detail

#include "mul_div.inl"

#endif // INCLUDE_CORE_DETAIL_MUL_DIV_HPP_
