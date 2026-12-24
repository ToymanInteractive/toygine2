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
  \file   aliases.hpp
  \brief  Standard-library names the engine re-exports into \ref toy.

  Defines the aliases every engine header spells unqualified: the fixed-width integers, byte, size_t, span, array,
  strong_ordering, and the bit and min-max helpers. Used so signatures carry one engine-wide spelling and a header
  compiles on its own, without the umbrella.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_ALIASES_HPP_
#define INCLUDE_CORE_ALIASES_HPP_

namespace toy {

/// Unsigned integer type for object and array sizes, and for indexing: https://cppreference.com/cpp/types/size_t
using std::size_t;

/// Signed integer type of the result of subtracting two pointers: https://cppreference.com/cpp/types/ptrdiff_t
using std::ptrdiff_t;

/// Type of the null pointer literal nullptr, not itself a pointer type: https://cppreference.com/cpp/types/nullptr_t
using std::nullptr_t;

/// Signed integer type with width of exactly 8 bits and no padding bits
using std::int8_t;

/// Signed integer type with width of exactly 16 bits and no padding bits
using std::int16_t;

/// Signed integer type with width of exactly 32 bits and no padding bits
using std::int32_t;

/// Signed integer type with width of exactly 64 bits and no padding bits
using std::int64_t;

/// Unsigned integer type with width of exactly 8 bits and no padding bits
using std::uint8_t;

/// Unsigned integer type with width of exactly 16 bits and no padding bits
using std::uint16_t;

/// Unsigned integer type with width of exactly 32 bits and no padding bits
using std::uint32_t;

/// Unsigned integer type with width of exactly 64 bits and no padding bits
using std::uint64_t;

/// Byte type that accesses the object representation of other objects and supports only bitwise operators
using std::byte;

//--------------------------------------------------------------------------------------------------------------------

/// Reinterprets the bits of a value as another type of the same size: https://cppreference.com/cpp/numeric/bit_cast
using std::bit_cast;

//--------------------------------------------------------------------------------------------------------------------

/// Container that encapsulates a fixed-size array: https://cppreference.com/cpp/container/array
using std::array;

/// Returns the value clamped to the given range: https://cppreference.com/cpp/algorithm/clamp
using std::clamp;

/// Returns the larger of two values or the greatest of an initializer list: https://cppreference.com/cpp/algorithm/max
using std::max;

/// Returns the smaller of two values or the smallest of an initializer list: https://cppreference.com/cpp/algorithm/min
using std::min;

/// Non-owning view over a contiguous sequence, of static or dynamic extent: https://cppreference.com/cpp/container/span
using std::span;

/// Three-way comparison result, every pair comparable: https://cppreference.com/cpp/utility/compare/strong_ordering
using std::strong_ordering;

} // namespace toy

#endif // INCLUDE_CORE_ALIASES_HPP_
