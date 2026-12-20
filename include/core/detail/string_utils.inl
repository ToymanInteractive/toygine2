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
  \file   string_utils.inl
  \brief  Inline implementations for the \ref toy::detail search, integer formatting, and ftoa functions.

  \note Included by string_utils.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_DETAIL_STRING_UTILS_INL_
#define INCLUDE_CORE_DETAIL_STRING_UTILS_INL_

namespace toy::detail {

namespace {

/// Limb count for the float path: 17-digit scaling of the smallest subnormal stays below 206 bits.
inline constexpr size_t ftoaFloatLimbs = 8;

/// Limb count for the double path: the same scaling stays below 1131 bits.
inline constexpr size_t ftoaDoubleLimbs = 48;

/*!
  \struct FtoaBigInt
  \brief Fixed-capacity unsigned integer over 32-bit limbs for exact digit extraction.

  Holds a non-negative value as little-endian limbs; only the first \c count limbs are significant, and zero has
  \c count equal to \c 0. Operations that can grow the value require the result to fit \c capacity, checked by
  assert_message in debug builds.

  \tparam Limbs Number of 32-bit limbs; the float path uses eight and the double path forty-eight.

  \note Usable in a constant expression; allocates nothing.
*/
template <size_t Limbs>
struct FtoaBigInt {
  static constexpr size_t capacity = Limbs; ///< Limb count of the fixed-capacity storage.

  array<uint32_t, capacity> limbs{};        ///< Little-endian limbs; only the first \c count are significant.
  size_t                    count = 0;      ///< Number of significant limbs.
};

// Each capacity exceeds the worst-case scaling (206 and 1131 bits) and leaves headroom for the long division.
static_assert(FtoaBigInt<ftoaFloatLimbs>::capacity * 32 >= 224,
              "the float FtoaBigInt capacity must cover worst-case scaling");
static_assert(FtoaBigInt<ftoaDoubleLimbs>::capacity * 32 >= 1500,
              "the double FtoaBigInt capacity must cover worst-case scaling");

/*!
  \brief Removes trailing zero limbs.

  \tparam Limbs Limb count of \a b.

  \param b Big integer to trim in place.

  \post trailing zero limbs removed; value unchanged.
*/
template <size_t Limbs>
constexpr void biTrim(FtoaBigInt<Limbs> & b) noexcept {
  while (b.count > 0 && b.limbs[b.count - 1] == 0)
    --b.count;
}

/*!
  \brief Sets \a b to \a value.

  \tparam Limbs Limb count of \a b.

  \param b     Big integer to overwrite.
  \param value New value.

  \pre \a value fits \c Limbs limbs, checked by assert_message in debug builds.

  \post \a b equals \a value; all other limbs zero.
*/
template <size_t Limbs>
constexpr void biSet(FtoaBigInt<Limbs> & b, uint64_t value) noexcept {
  b.limbs.fill(0);
  b.count = 0;

  while (value != 0) {
    assert_message(b.count < Limbs, "the value exceeds FtoaBigInt capacity");
    b.limbs[b.count++]   = static_cast<uint32_t>(value);
    value              >>= 32;
  }
}

/*!
  \brief Returns \c true when \a b is zero.

  \tparam Limbs Limb count of \a b.

  \param b Big integer to test.

  \return \c true when \a b has no significant limbs.
*/
template <size_t Limbs>
[[nodiscard]] constexpr bool biIsZero(const FtoaBigInt<Limbs> & b) noexcept {
  return b.count == 0;
}

/*!
  \brief Three-way compare.

  \tparam Limbs Limb count of both operands.

  \param a Left operand.
  \param b Right operand.

  \return Negative when \a a < \a b, zero when equal, positive when \a a > \a b.
*/
template <size_t Limbs>
[[nodiscard]] constexpr int biCompare(const FtoaBigInt<Limbs> & a, const FtoaBigInt<Limbs> & b) noexcept {
  if (a.count != b.count)
    return a.count < b.count ? -1 : 1;

  for (size_t i = a.count; i-- > 0;)
    if (a.limbs[i] != b.limbs[i])
      return a.limbs[i] < b.limbs[i] ? -1 : 1;

  return 0;
}

/*!
  \brief Adds \a a to \a b in place.

  \tparam Limbs Limb count of both operands.

  \param b Augend, modified in place.
  \param a Addend.

  \pre The result fits the \c capacity limbs of \c FtoaBigInt<Limbs>, checked by assert_message in debug builds.

  \post \a b increased by \a a.
*/
template <size_t Limbs>
constexpr void biAdd(FtoaBigInt<Limbs> & b, const FtoaBigInt<Limbs> & a) noexcept {
  const auto n = b.count > a.count ? b.count : a.count;

  uint64_t carry = 0;
  size_t   i     = 0;

  for (; i < n; ++i) {
    const uint64_t sum = carry + (i < b.count ? b.limbs[i] : 0U) + (i < a.count ? a.limbs[i] : 0U);
    b.limbs[i]         = static_cast<uint32_t>(sum);
    carry              = sum >> 32;
  }

  if (carry != 0) {
    assert_message(i < Limbs, "the sum exceeds FtoaBigInt capacity");
    b.limbs[i++] = static_cast<uint32_t>(carry);
  }

  b.count = i;
  biTrim(b);
}

/*!
  \brief Subtracts \a a from \a b in place.

  \tparam Limbs Limb count of both operands.

  \param b Minuend, modified in place.
  \param a Subtrahend.

  \pre \a b is greater than or equal to \a a, checked by assert_message in debug builds.

  \post \a b reduced by \a a.
*/
template <size_t Limbs>
constexpr void biSub(FtoaBigInt<Limbs> & b, const FtoaBigInt<Limbs> & a) noexcept {
  assert_message(biCompare(b, a) >= 0, "the subtrahend must not exceed the minuend");

  int64_t borrow = 0;

  for (size_t i = 0; i < b.count; ++i) {
    const int64_t sub = static_cast<int64_t>(i < a.count ? a.limbs[i] : 0U) + borrow;
    int64_t       cur = b.limbs[i];
    if (cur < sub) {
      cur    += int64_t{1} << 32;
      borrow  = 1;
    } else {
      borrow = 0;
    }

    b.limbs[i] = static_cast<uint32_t>(cur - sub);
  }

  biTrim(b);
}

/*!
  \brief Shifts \a b left by \a bits.

  A no-op when \a b is zero or \a bits is not positive.

  \tparam Limbs Limb count of \a b.

  \param b    Big integer, modified in place.
  \param bits Number of bits to shift.

  \pre The result fits \c Limbs limbs, checked by assert_message in debug builds.

  \post \a b multiplied by \c 2^bits.
*/
template <size_t Limbs>
constexpr void biShlBits(FtoaBigInt<Limbs> & b, int bits) noexcept {
  if (b.count == 0 || bits <= 0)
    return;

  const size_t words = static_cast<size_t>(bits) / 32;
  const int    rem   = bits % 32;
  const size_t old   = b.count;

  assert_message(old + words <= Limbs, "the shift exceeds FtoaBigInt capacity");

  for (size_t i = old; i-- > 0;)
    b.limbs[i + words] = b.limbs[i];

  for (size_t i = 0; i < words; ++i)
    b.limbs[i] = 0;

  size_t newcount = old + words;
  if (rem != 0) {
    uint32_t carry = 0;
    for (size_t i = 0; i < newcount; ++i) {
      const uint32_t v = b.limbs[i];
      b.limbs[i]       = (v << rem) | carry;
      carry            = v >> (32 - rem);
    }

    if (carry != 0) {
      assert_message(newcount < Limbs, "the shift exceeds FtoaBigInt capacity");
      b.limbs[newcount++] = carry;
    }
  }

  b.count = newcount;
  biTrim(b);
}

/*!
  \brief Multiplies \a b by \a m in place.

  \tparam Limbs Limb count of \a b.

  \param b Big integer, modified in place.
  \param m Small factor.

  \pre The result fits \c Limbs limbs, checked by assert_message in debug builds.

  \post \a b multiplied by \a m.
*/
template <size_t Limbs>
constexpr void biMulSmall(FtoaBigInt<Limbs> & b, uint32_t m) noexcept {
  if (m == 0 || b.count == 0) {
    biSet(b, 0);

    return;
  }

  uint64_t carry = 0;
  for (size_t i = 0; i < b.count; ++i) {
    const uint64_t cur = carry + static_cast<uint64_t>(b.limbs[i]) * m;
    b.limbs[i]         = static_cast<uint32_t>(cur);
    carry              = cur >> 32;
  }

  size_t n = b.count;
  while (carry != 0) {
    assert_message(n < Limbs, "the product exceeds FtoaBigInt capacity");
    b.limbs[n++]   = static_cast<uint32_t>(carry);
    carry        >>= 32;
  }

  b.count = n;
  biTrim(b);
}

/*!
  \brief Sets \a out to \c 10^p.

  \tparam Limbs Limb count of \a out.

  \param out Result.
  \param p   Non-negative exponent.

  \pre \a p >= 0.
  \pre \a out can hold \c 10^p, checked by assert_message in debug builds.

  \post \a out equals \c 10^p.
*/
template <size_t Limbs>
constexpr void biPow10(FtoaBigInt<Limbs> & out, int p) noexcept {
  biSet(out, 1);
  for (int i = 0; i < p; ++i)
    biMulSmall(out, 10);
}

/*!
  \brief Number of significant bits; zero counts as zero.

  \tparam Limbs Limb count of \a b.

  \param b Big integer to measure.

  \return Position of the highest set bit plus one; \c 0 for zero.
*/
template <size_t Limbs>
[[nodiscard]] constexpr int biBitLength(const FtoaBigInt<Limbs> & b) noexcept {
  if (b.count == 0)
    return 0;

  return static_cast<int>(b.count - 1) * 32 + static_cast<int>(std::bit_width(b.limbs[b.count - 1]));
}

/*!
  \brief Number of decimal digits; zero counts as one.

  \tparam Limbs Limb count of \a b.

  \param b Big integer to measure.

  \return Decimal digit count: \c 1 for zero, otherwise floor(log10(b)) + 1.

  \pre \a b leaves at least seven bits of headroom below the \c Limbs capacity: the next-decade probe needs them,
       checked by assert_message in debug builds.
*/
template <size_t Limbs>
[[nodiscard]] constexpr int biDigits10(const FtoaBigInt<Limbs> & b) noexcept {
  if (b.count == 0)
    return 1;
  assert_message(biBitLength(b) + 7 <= static_cast<int>(Limbs * 32),
                 "the big integer leaves no headroom for the decimal digit probe");

  int digits = static_cast<int>((static_cast<int64_t>(biBitLength(b)) * 1233) >> 12); // floor(log10(2) * bits)

  FtoaBigInt<Limbs> p10{};
  for (;;) {
    biPow10(p10, digits);
    if (biCompare(b, p10) < 0) {
      --digits;
      if (digits < 0)
        return 1;
    } else {
      break;
    }
  }

  for (;;) {
    biPow10(p10, digits + 1);
    if (biCompare(b, p10) >= 0)
      ++digits;
    else
      break;
  }

  return digits + 1;
}

/*!
  \brief Divides \a b by ten in place.

  \tparam Limbs Limb count of \a b.

  \param b Big integer, modified in place.

  \return Least significant decimal digit removed, in \c [0,9].

  \post \a b divided by ten.
*/
template <size_t Limbs>
constexpr uint32_t biDivMod10(FtoaBigInt<Limbs> & b) noexcept {
  uint64_t rem = 0;
  for (size_t i = b.count; i-- > 0;) {
    const uint64_t cur = (rem << 32) | b.limbs[i];
    b.limbs[i]         = static_cast<uint32_t>(cur / 10);
    rem                = cur % 10;
  }

  biTrim(b);

  return static_cast<uint32_t>(rem);
}

/*!
  \struct FtoaFloatParts
  \brief  Sign, special-value flags, and exact magnitude of one IEEE-754 value.

  A finite nonzero value has the magnitude \c mant times two raised to \c binExp. Common factors of two are removed, so
  \c mant is odd. Zero, infinity, and NaN leave both fields at zero; a NaN payload is classified but not kept.
*/
struct FtoaFloatParts {
  bool     neg    = false; ///< Sign bit; set for negative values, including negative zero and NaN.
  bool     isInf  = false; ///< Set for either infinity.
  bool     isNaN  = false; ///< Set for any NaN, regardless of payload.
  bool     isZero = false; ///< Set for positive or negative zero.
  uint64_t mant   = 0;     ///< Odd mantissa of a finite nonzero value; \c 0 for zero and special values.
  int      binExp = 0;     ///< Binary exponent; magnitude is \c mant times two raised to \c binExp.
};

/*!
  \brief Removes common factors of two from a mantissa without changing the represented value.

  Shifts \a mant right and increments \a binExp until \a mant is odd or zero.

  \param mant   Mantissa to reduce in place.
  \param binExp Binary exponent, increased to preserve the value.

  \post \a mant is odd or \c 0, and the represented value is unchanged.

  \note Usable in a constant expression; allocates nothing.
*/
constexpr void reducePow2(uint64_t & mant, int & binExp) noexcept {
  while (mant != 0 && (mant & 1U) == 0) {
    mant >>= 1;
    ++binExp;
  }
}

/*!
  \brief Splits a \c float into sign, classification flags, and a canonical binary magnitude.

  A finite nonzero value has the magnitude \c mant times two raised to \c binExp, with \c mant odd. Subnormals use the
  same form without a hidden bit. Zero, infinity, and NaN carry no magnitude, and NaN payload bits are discarded.

  \param value Value to decompose.

  \return Classification plus the reduced \c mant and \c binExp.

  \note Usable in a constant expression; allocates nothing.

  \sa decomposeDouble(), reducePow2()
*/
[[nodiscard]] constexpr FtoaFloatParts decomposeFloat(float value) noexcept {
  const auto     u    = bit_cast<uint32_t>(value);
  const bool     neg  = (u >> 31) != 0;
  const uint32_t exp  = (u >> 23) & 0xFFU;
  const uint32_t frac = u & 0x007FFFFFU;

  if (exp == 0xFFU)
    return FtoaFloatParts{.neg = neg, .isInf = frac == 0, .isNaN = frac != 0};

  FtoaFloatParts p{};
  p.neg = neg;
  if (exp == 0) {
    p.mant   = frac;
    p.binExp = -149; // 2^-126 * 2^-23
  } else {
    p.mant   = frac | 0x00800000U;
    p.binExp = static_cast<int>(exp) - 150; // 2^(exp-127) * 2^-23
  }
  p.isZero = p.mant == 0;
  if (p.isZero)
    p.binExp = 0;
  else
    reducePow2(p.mant, p.binExp);

  return p;
}

/*!
  \brief  Splits a \c double into sign, classification flags, and a canonical binary magnitude.

  Same contract as decomposeFloat() for \c double.

  \param value Value to decompose.

  \return Classification plus the reduced \c mant and \c binExp.

  \note Usable in a constant expression; allocates nothing.

  \sa decomposeFloat(), reducePow2()
*/
[[nodiscard]] constexpr FtoaFloatParts decomposeDouble(double value) noexcept {
  const auto     u    = bit_cast<uint64_t>(value);
  const bool     neg  = (u >> 63) != 0;
  const uint64_t exp  = (u >> 52) & 0x7FFU;
  const uint64_t frac = u & 0x000FFFFFFFFFFFFFULL;

  if (exp == 0x7FFU)
    return FtoaFloatParts{.neg = neg, .isInf = frac == 0, .isNaN = frac != 0};

  FtoaFloatParts p{};
  p.neg = neg;
  if (exp == 0) {
    p.mant   = frac;
    p.binExp = -1074; // 2^-1022 * 2^-52
  } else {
    p.mant   = frac | 0x0010000000000000ULL;
    p.binExp = static_cast<int>(exp) - 1075; // 2^(exp-1023) * 2^-52
  }
  p.isZero = p.mant == 0;
  if (p.isZero)
    p.binExp = 0;
  else
    reducePow2(p.mant, p.binExp);

  return p;
}

/*!
  \struct FtoaDigitResult
  \brief Significant digits and post-rounding decimal exponent returned by exactDigits().
*/
struct FtoaDigitResult {
  int    exp10 = 0; ///< Decimal exponent, where the value is \c 0.d1..dn times \c 10^(exp10+1).
  size_t count = 0; ///< Number of digits written to the output span.
};

/*!
  \brief Compares \a num1 / \a den1 with \c 10^e using integer arithmetic.

  \tparam Limbs Limb count of both operands and the scratch value.

  \param num1 Positive numerator.
  \param den1 Positive denominator.
  \param e    Power of ten.

  \return Negative when \a num1 / \a den1 is less than \c 10^e, zero when equal, positive when greater.
*/
template <size_t Limbs>
[[nodiscard]] constexpr int compareValuePow10(const FtoaBigInt<Limbs> & num1, const FtoaBigInt<Limbs> & den1,
                                              int e) noexcept {
  FtoaBigInt<Limbs> rhs{};
  if (e >= 0) {
    biSet(rhs, 0);

    for (size_t i = 0; i < den1.count; ++i)
      rhs.limbs[i] = den1.limbs[i];

    rhs.count = den1.count;

    for (int i = 0; i < e; ++i)
      biMulSmall(rhs, 10);

    return biCompare(num1, rhs);
  }

  // value >= 10^e  <=>  num1 * 10^(-e) >= den1
  for (size_t i = 0; i < num1.count; ++i)
    rhs.limbs[i] = num1.limbs[i];

  rhs.count = num1.count;

  for (int i = 0; i < -e; ++i)
    biMulSmall(rhs, 10);

  return biCompare(rhs, den1);
}

/*!
  \brief Produces \a k significant decimal digits of \a mant times two raised to \a binExp, rounded half up.

  Integer-only exact conversion that uses no \c std::string and no libc. \a outDigits receives \c count ASCII digits
  (\c '0'..\c '9'), with \c count >= 1, \c count <= \a k, no leading zero, and no trailing zeros. The returned
  \c exp10 is post-rounding: the value reads as \c 0.d1..dn times \c 10^(exp10+1).

  \tparam Limbs Limb count of every big integer the conversion uses; the float path fits eight limbs, and the double
          path needs forty-eight.

  \param mant      Reduced mantissa; the magnitude is \a mant times two raised to \a binExp.
  \param binExp    Binary exponent.
  \param k         Significant digit count.
  \param outDigits Buffer receiving \c count ASCII digits.

  \return \c FtoaDigitResult with the exponent and digit count.

  \pre \a mant != 0.
  \pre \a k >= 1.
  \pre \a k <= \ref toy::detail::maxSignificantDigits, checked by assert_message in debug builds.
  \pre \a outDigits has room for \a k digits.
  \pre Every intermediate value fits \c Limbs limbs, checked by assert_message in debug builds.
*/
template <size_t Limbs>
[[nodiscard]] constexpr FtoaDigitResult exactDigits(uint64_t mant, int binExp, size_t k,
                                                    span<char> outDigits) noexcept {
  assert_message(k <= static_cast<int>(maxSignificantDigits),
                 "the significant digit count exceeds the supported precision");

  FtoaBigInt<Limbs> num1{};
  FtoaBigInt<Limbs> den1{};
  biSet(num1, mant);
  biSet(den1, 1);
  if (binExp >= 0)
    biShlBits(num1, binExp);
  else
    biShlBits(den1, -binExp);

  // x estimates floor(log10(num1/den1)); the two comparisons below correct it.
  int x = biDigits10(num1) - biDigits10(den1);
  while (compareValuePow10(num1, den1, x) < 0)
    --x;
  while (compareValuePow10(num1, den1, x + 1) >= 0)
    ++x;

  const int         p    = static_cast<int>(k) - 1 - x; // scale so integer part has k digits
  FtoaBigInt<Limbs> sNum = num1;
  FtoaBigInt<Limbs> sDen = den1;
  if (p >= 0)
    for (int i = 0; i < p; ++i)
      biMulSmall(sNum, 10);
  else
    for (int i = 0; i < -p; ++i)
      biMulSmall(sDen, 10);

  // bitwise long division: q = sNum / sDen, rem = sNum % sDen
  FtoaBigInt<Limbs> q{};
  FtoaBigInt<Limbs> rem{};
  const int         totalBits = biBitLength(sNum);
  for (int i = totalBits - 1; i >= 0; --i) {
    biShlBits(rem, 1);
    if (((sNum.limbs[static_cast<size_t>(i) / 32] >> (static_cast<size_t>(i) % 32)) & 1U) != 0) {
      FtoaBigInt<Limbs> one{};
      biSet(one, 1);
      biAdd(rem, one);
    }
    if (biCompare(rem, sDen) >= 0) {
      biSub(rem, sDen);
      const size_t limb  = static_cast<size_t>(i) / 32;
      q.limbs[limb]     |= uint32_t{1} << (static_cast<size_t>(i) % 32);
      if (q.count <= limb)
        q.count = limb + 1;
    }
  }

  // round half up: 2*rem >= sDen
  FtoaBigInt<Limbs> rem2 = rem;
  biShlBits(rem2, 1);
  if (biCompare(rem2, sDen) >= 0) {
    FtoaBigInt<Limbs> one{};
    biSet(one, 1);
    biAdd(q, one);
  }

  array<char, 64> rev{};
  size_t          revLen = 0;
  {
    FtoaBigInt<Limbs> tmp = q;
    while (!biIsZero(tmp))
      rev[revLen++] = static_cast<char>('0' + biDivMod10(tmp));
  }

  array<char, 64> digits{};
  size_t          len = revLen;
  for (size_t i = 0; i < len; ++i)
    digits[i] = rev[len - 1 - i];

  // A carry leaves k+1 digits (10^k): drop the trailing zero and increment x.
  if (len > k) {
    ++x;
    len = k;
  }

  while (len > 1 && digits[len - 1] == '0')
    --len;

  for (size_t i = 0; i < len; ++i)
    outDigits[i] = digits[i];

  return FtoaDigitResult{x, len};
}

/*!
  \brief Emits the digits of an unsigned decimal integer leftward from \a out.

  Writes the lowest digit first and moves \a out left, so the digits land in reading order. The window drops digits
  that do not fit before \a first.

  \param out   Write cursor, moved left past every digit written.
  \param first Left bound of the window.
  \param value Value to emit.

  \post \a out is at or after \a first.
*/
constexpr void emitUIntBackward(char *& out, char * first, unsigned value) noexcept {
  do {
    if (out != first)
      *--out = static_cast<char>('0' + (value % 10U));
    value /= 10U;
  } while (value != 0);
}

/*!
  \brief Writes the ftoa form of \a p right-aligned against the last byte of \a dest.

  The form uses e-notation when the decimal exponent magnitude reaches the clamped significant-digit count. A
  leading minus appears when the sign bit is set. Infinities and NaNs print as \c +INF, \c -INF, \c +NAN, or \c
  -NAN, and both zeros print \c "0". Trailing zeros are stripped, and the conversion calls no libc. No terminator
  is written: the text ends at the buffer's last byte. A window narrower than the form keeps its right-most
  characters, and an empty \a dest is a no-op. The requested precision is clamped to
  [1, \ref toy::detail::maxSignificantDigits].

  \tparam Limbs Limb count of the big integers behind exactDigits(); the float path passes eight limbs, and the
          double path passes forty-eight.

  \param dest      Buffer receiving the output; empty or null is a no-op.
  \param p         Decomposed value.
  \param precision Requested significant-digit count; clamped as above.

  \return Pointer to the form's first character, a position in \a dest at or after its data; \a dest.data() when
          \a dest is empty or names no data. The form ends at dest.data() + dest.size().

  \note The result is a suffix of the full form: a narrow window drops leading characters, never trailing ones.

  \sa toy::detail::ftoa(toy::span<char>, float, size_t), toy::detail::ftoa(toy::span<char>, double, size_t)
*/
template <size_t Limbs>
constexpr char * formatFloatParts(span<char> dest, FtoaFloatParts p, int precision) noexcept {
  if (dest.data() == nullptr || dest.empty())
    return dest.data();

  const int k = clamp(precision, 1, static_cast<int>(maxSignificantDigits));

  char * const first = dest.data();
  char * const last  = first + dest.size();
  char *       out   = last;
  const auto   put   = [&](char c) noexcept {
    if (out != first)
      *--out = c;
  };
  const auto putStr = [&](const char * s) noexcept {
    size_t length = 0;
    while (s[length] != '\0')
      ++length;
    while (length > 0)
      put(s[--length]);
  };

  if (p.isNaN) {
    putStr("NAN");
    put(p.neg ? '-' : '+');
  } else if (p.isInf) {
    putStr("INF");
    put(p.neg ? '-' : '+');
  } else if (p.isZero) {
    put('0');
  } else {
    array<char, 32>       digitBuf;
    const FtoaDigitResult r     = exactDigits<Limbs>(p.mant, p.binExp, static_cast<size_t>(k), span<char>(digitBuf));
    const size_t          count = r.count;
    const int             exp10 = r.exp10;

    // Every branch emits the tokens of the final form from its last character to its first.
    const bool eNotation = exp10 >= k || exp10 <= -k;
    if (!eNotation) {
      if (exp10 >= 0) {
        if (static_cast<size_t>(exp10) + 1 >= count) {
          for (size_t i = count; i < static_cast<size_t>(exp10) + 1; ++i)
            put('0');
          for (size_t i = count; i > 0; --i)
            put(digitBuf[i - 1]);
        } else {
          for (size_t i = count; i > static_cast<size_t>(exp10) + 1; --i)
            put(digitBuf[i - 1]);
          put('.');
          for (size_t i = static_cast<size_t>(exp10) + 1; i > 0; --i)
            put(digitBuf[i - 1]);
        }
      } else {
        for (size_t i = count; i > 0; --i)
          put(digitBuf[i - 1]);
        for (int i = 0; i < -exp10 - 1; ++i)
          put('0');
        put('.');
        put('0');
      }
    } else {
      emitUIntBackward(out, first, static_cast<unsigned>(exp10 >= 0 ? exp10 : -exp10));
      put(exp10 >= 0 ? '+' : '-');
      put('e');
      for (size_t i = count; i > 1; --i)
        put(digitBuf[i - 1]);
      if (count > 1)
        put('.');
      put(digitBuf[0]);
    }

    if (p.neg)
      put('-');
  }

  return out;
}

} // namespace

/*!
  \brief Builds the membership table of \a set.

  \param set Characters to mark.

  \return Table holding \c true at every byte value found in the set and \c false elsewhere.

  \pre The characters of \a set are readable; a null \a set comes with an empty range.
*/
constexpr array<bool, 256> membershipTable(span<const char> set) noexcept {
  array<bool, 256> table{};

  for (const char ch : set)
    table[static_cast<unsigned char>(ch)] = true;

  return table;
}

/*!
  \brief Tests whether \a ch belongs to the set \a table was built from.

  Reads \a ch as \c unsigned \c char, so a byte above \c 0x7f indexes the table at 128 to 255.

  \param table Membership table from membershipTable().
  \param ch    Character to test.

  \return \c true when \a ch belongs to the set.
*/
constexpr bool isMember(const array<bool, 256> & table, char ch) noexcept {
  return table[static_cast<unsigned char>(ch)];
}

/// The two decimal digits of every value below 100, so a pair reads as two adjacent bytes.
inline constexpr array<char, 200> digitPairs = [] {
  array<char, 200> pairs{};

  for (size_t number = 0; number < 100; ++number) {
    pairs[number * 2]     = static_cast<char>('0' + number / 10);
    pairs[number * 2 + 1] = static_cast<char>('0' + number % 10);
  }

  return pairs;
}();

/// Sixteen digits of the hexadecimal alphabet, indexed by nibble.
inline constexpr array hexDigits{'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};

constexpr size_t find(span<const char> data, char ch, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");

  if (pos >= data.size())
    return npos;

  // memchr at runtime, a plain scan under constant evaluation; neither reads a byte before pos.
  const char * found = traits_type::find(data.data() + pos, data.size() - pos, ch);

  return found != nullptr ? static_cast<size_t>(found - data.data()) : npos;
}

constexpr size_t find(span<const char> data, span<const char> pattern, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");
  assert_message(pattern.data() != nullptr || pattern.empty(), "a null pointer names no characters to search for");

  const size_t size  = data.size();
  const size_t count = pattern.size();

  if (count == 0)
    return pos <= size ? pos : npos;
  else if (count > size)
    return npos;

  const size_t last = size - count;
  for (size_t index = pos; index <= last;) {
    // memchr at runtime: skips to the next position that can start a match instead of comparing at every one.
    const char * candidate = traits_type::find(data.data() + index, last - index + 1, pattern[0]);
    if (candidate == nullptr)
      return npos;

    index = static_cast<size_t>(candidate - data.data());

    // The first character matched already, so the comparison starts behind it.
    if (traits_type::compare(candidate + 1, pattern.data() + 1, count - 1) == 0)
      return index;

    ++index;
  }

  return npos;
}

constexpr size_t rfind(span<const char> data, char ch, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");

  for (size_t remaining = pos < data.size() ? pos + 1 : data.size(); remaining > 0; --remaining)
    if (traits_type::eq(data[remaining - 1], ch))
      return remaining - 1;

  return npos;
}

constexpr size_t rfind(span<const char> data, span<const char> pattern, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");
  assert_message(pattern.data() != nullptr || pattern.empty(), "a null pointer names no characters to search for");

  const size_t size  = data.size();
  const size_t count = pattern.size();

  if (count == 0)
    return min(pos, size);
  else if (count > size)
    return npos;

  for (size_t remaining = min(pos, size - count) + 1; remaining > 0; --remaining) {
    const size_t index = remaining - 1;

    // Ends reject most positions before compare(); the backward walk keeps the early exit a forward scan loses.
    if (!traits_type::eq(data[index], pattern[0]))
      continue;
    if (count > 1 && !traits_type::eq(data[index + count - 1], pattern[count - 1]))
      continue;
    if (count <= 2 || traits_type::compare(data.data() + index + 1, pattern.data() + 1, count - 2) == 0)
      return index;
  }

  return npos;
}

constexpr size_t findFirstOf(span<const char> data, span<const char> set, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");
  assert_message(set.data() != nullptr || set.empty(), "a null pointer names no characters to search for");

  if (set.empty())
    return npos;

  const auto members = membershipTable(set);
  for (size_t index = pos; index < data.size(); ++index)
    if (isMember(members, data[index]))
      return index;

  return npos;
}

constexpr size_t findLastOf(span<const char> data, span<const char> set, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");
  assert_message(set.data() != nullptr || set.empty(), "a null pointer names no characters to search for");

  if (set.empty())
    return npos;

  const auto members = membershipTable(set);
  for (size_t remaining = pos < data.size() ? pos + 1 : data.size(); remaining > 0; --remaining)
    if (isMember(members, data[remaining - 1]))
      return remaining - 1;

  return npos;
}

constexpr size_t findFirstNotOf(span<const char> data, char ch, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");

  for (size_t index = pos; index < data.size(); ++index)
    if (!traits_type::eq(data[index], ch))
      return index;

  return npos;
}

constexpr size_t findFirstNotOf(span<const char> data, span<const char> set, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");
  assert_message(set.data() != nullptr || set.empty(), "a null pointer names no characters to search for");

  if (set.empty())
    return pos < data.size() ? pos : npos;

  const auto members = membershipTable(set);
  for (size_t index = pos; index < data.size(); ++index)
    if (!isMember(members, data[index]))
      return index;

  return npos;
}

constexpr size_t findLastNotOf(span<const char> data, char ch, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");

  for (size_t remaining = pos < data.size() ? pos + 1 : data.size(); remaining > 0; --remaining)
    if (!traits_type::eq(data[remaining - 1], ch))
      return remaining - 1;

  return npos;
}

constexpr size_t findLastNotOf(span<const char> data, span<const char> set, size_t pos) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to search");
  assert_message(set.data() != nullptr || set.empty(), "a null pointer names no characters to search for");

  if (set.empty())
    return data.empty() ? npos : min(pos, data.size() - 1);

  const auto members = membershipTable(set);
  for (size_t remaining = pos < data.size() ? pos + 1 : data.size(); remaining > 0; --remaining)
    if (!isMember(members, data[remaining - 1]))
      return remaining - 1;

  return npos;
}

constexpr int compare(span<const char> lhs, span<const char> rhs) noexcept {
  assert_message(lhs.data() != nullptr || lhs.empty(), "a null pointer names no characters to compare");
  assert_message(rhs.data() != nullptr || rhs.empty(), "a null pointer names no characters to compare with");

  // memcmp behind std::char_traits::compare takes no null pointer, even for an empty range.
  const size_t common = min(lhs.size(), rhs.size());
  if (const int result = common != 0 ? traits_type::compare(lhs.data(), rhs.data(), common) : 0; result != 0)
    return result;

  if (lhs.size() == rhs.size())
    return 0;

  return lhs.size() < rhs.size() ? -1 : 1;
}

constexpr size_t utf8Size(span<const char> data) noexcept {
  assert_message(data.data() != nullptr || data.empty(), "a null pointer names no characters to count");
  if !consteval {
    assert_message(validateUtf8(data), "the counted bytes must hold well-formed UTF-8");
  }

  return static_cast<size_t>(std::count_if(data.begin(), data.end(), [](char byte) {
    return (static_cast<unsigned char>(byte) & 0xC0) != 0x80;
  }));
}

template <std::signed_integral T>
constexpr char * itoa(span<char> dest, T value) noexcept {
  assert_message(dest.data() != nullptr, "a null pointer names no buffer to write into");
  assert_message(dest.size() >= std::numeric_limits<T>::digits10 + 2,
                 "the capacity must hold the widest value of the type");

  if (value >= 0)
    return utoa(dest, static_cast<std::make_unsigned_t<T>>(value));

  if (dest.data() == nullptr || dest.size() == 0)
    return dest.data();

  // The sum is computed in unsigned int; the outer cast keeps utoa on the width of T, as the non-negative branch does.
  using Unsigned           = std::make_unsigned_t<T>;
  const Unsigned magnitude = static_cast<Unsigned>(static_cast<Unsigned>(-(value + 1)) + 1U);

  char * digits = utoa(span<char>(dest.data() + 1, dest.size() - 1), magnitude);
  *--digits     = '-';

  return digits;
}

template <std::unsigned_integral T>
constexpr char * utoa(span<char> dest, T value) noexcept {
  assert_message(dest.data() != nullptr, "a null pointer names no buffer to write into");
  assert_message(dest.size() > 0, "a zero capacity cannot hold a digit");

  if (dest.data() == nullptr || dest.size() == 0)
    return dest.data();

  char * const base = dest.data();

  // A single digit comes from the value with no division; the loop below divides once per digit.
  if (value < 10) {
    base[dest.size() - 1] = static_cast<char>('0' + static_cast<uint8_t>(value));

    return base + dest.size() - 1;
  }

  // Two digits need two bytes.
  if (value < 100 && dest.size() >= 2) {
    const char * const digits = &digitPairs[static_cast<size_t>(value) * 2];
    char * const       start  = base + dest.size() - 2;
    start[0]                  = digits[0];
    start[1]                  = digits[1];

    return start;
  }

  char * end = base + dest.size();

  // A window that holds the widest value of T needs no room test per digit; a narrower one truncates.
  const bool fullWindow = dest.size() >= std::numeric_limits<T>::digits10 + 1;

  while (value >= 100 && (fullWindow || end - base >= 2)) {
    const T    quotient  = value / static_cast<T>(100);
    const auto remainder = static_cast<size_t>(value - quotient * static_cast<T>(100));
    value                = quotient;

    end    -= 2;
    end[0]  = digitPairs[remainder * 2];
    end[1]  = digitPairs[remainder * 2 + 1];
  }

  // Single digits finish the value: the leading one or two, or the single digit a narrow window has room for.
  do {
    if (!fullWindow && end == base)
      break;

    *--end = static_cast<char>('0' + static_cast<uint8_t>(value % 10));
  } while ((value /= static_cast<T>(10)) > 0);

  return end;
}

template <std::unsigned_integral T>
constexpr char * utoaHex(span<char> dest, T value) noexcept {
  assert_message(dest.data() != nullptr, "a null pointer names no buffer to write into");
  assert_message(dest.size() > 0, "a zero capacity cannot hold a digit");

  if (dest.data() == nullptr || dest.size() == 0)
    return dest.data();

  char * end = dest.data() + dest.size();

  const size_t digits = sizeof(T) * 2;
  const auto   count  = min(digits, dest.size());

  for (size_t index = count; index > 0; --index) {
    const auto nibble   = static_cast<unsigned>(value & 0x0FU);
    *--end              = hexDigits[nibble];
    value             >>= 4;
  }

  return end;
}

constexpr char * ftoa(span<char> dest, float value, size_t precision) noexcept {
  assert_message(dest.data() != nullptr || dest.empty(), "ftoa destination must not be null with nonzero size");
  if (dest.data() == nullptr || dest.empty())
    return dest.data();

  assert_message(precision >= 1 && precision <= maxSignificantDigits, "precision must be in [1, maxSignificantDigits]");
  const size_t k = precision < 1 ? 1 : (precision > maxSignificantDigits ? maxSignificantDigits : precision);

  return formatFloatParts<ftoaFloatLimbs>(dest, decomposeFloat(value), static_cast<int>(k));
}

constexpr char * ftoa(span<char> dest, double value, size_t precision) noexcept {
  assert_message(dest.data() != nullptr || dest.empty(), "ftoa destination must not be null with nonzero size");
  if (dest.data() == nullptr || dest.empty())
    return dest.data();

  assert_message(precision >= 1 && precision <= maxSignificantDigits, "precision must be in [1, maxSignificantDigits]");
  const size_t k = precision < 1 ? 1 : (precision > maxSignificantDigits ? maxSignificantDigits : precision);

  return formatFloatParts<ftoaDoubleLimbs>(dest, decomposeDouble(value), static_cast<int>(k));
}

} // namespace toy::detail

#endif // INCLUDE_CORE_DETAIL_STRING_UTILS_INL_
