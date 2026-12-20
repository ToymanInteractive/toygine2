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
  \file   mul_div.test.cpp
  \brief  Unit tests for the toy::detail::mulDiv() overflow-free multiply-divide.
*/

#include "core.hpp"
#include "core/detail/mul_div.hpp"
#include "toy_test.hpp"

namespace toy::detail {

namespace {

// One exact quotient, one positive remainder, one negative: the last pins truncation toward zero.
static_assert(mulDiv(6'000, 1000, 60) == 100'000, "mulDiv must divide exactly when divisible");
static_assert(mulDiv(907, 1000, 60) == 15'116, "mulDiv must truncate the positive quotient");
static_assert(mulDiv(-907, 1000, 60) == -15'116, "mulDiv must truncate toward zero for negatives");

// (1 << 62) * 2 overflows int64_t: the two-term form must not form that product.
static_assert(mulDiv(int64_t{1} << 62, 2, 4) == int64_t{1} << 61,
              "mulDiv must not form the overflowing intermediate product");

} // namespace

TEST_CASE("detail/mul_div/divides_without_overflowing_intermediate") {
  CHECK(mulDiv(907, 1000, 60) == 15'116);
  CHECK(mulDiv(int64_t{1} << 62, 2, 4) == int64_t{1} << 61);
}

} // namespace toy::detail
