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
  \file   format_arg.hpp
  \brief  Type-erased format arguments and the packers that build them.

  Defines \ref toy::detail::FormatArg, one tagged value per packable argument, and the toy::detail::packArg() overloads
  that pack a character, a truth value, or an integer into it. Used by any caller that assembles an argument pack for a
  later format walk by hand.
*/

#ifndef INCLUDE_CORE_DETAIL_FORMAT_ARG_HPP_
#define INCLUDE_CORE_DETAIL_FORMAT_ARG_HPP_

#include "core/string_view.hpp"
#include "format_arg_type.hpp"

namespace toy::detail {

/*!
  \struct FormatArg
  \brief One format argument as a tag plus the scalar value the packer reduced it to.

  The toy::detail::packArg() overloads build the value at the call site; the tag names the union member that holds it.
  The packers reduce argument types to tags as follows:

  | Argument type                 | Tag                                          | Rule                                   |
  |-------------------------------|----------------------------------------------|----------------------------------------|
  | \c char                       | \ref toy::detail::FormatArgType::charValue   | exact overload                         |
  | \c bool                       | \ref toy::detail::FormatArgType::boolValue   | exact overload                         |
  | \c int8_t through int64_t     | \ref toy::detail::FormatArgType::int8Value   | exact overload, value keeps its width  |
  | \c uint8_t through uint64_t   | \ref toy::detail::FormatArgType::uint8Value  | exact overload, value keeps its width  |
  | \c const \c char \c *         | \ref toy::detail::FormatArgType::stringValue | exact overload, scan to the terminator |
  | anything \ref toy::StringLike | \ref toy::detail::FormatArgType::stringValue | template overload, length from size()  |

  \section format_arg_features Key Features

  * **Tagged value**: one \ref toy::detail::FormatArgType selects the union member that holds the value.
  * **Trivially copyable**: a tag and a plain scalar, so a pack copies by \c memcpy and rides the stack.
  * **Fixed footprint**: the tag plus the widest union member; twenty-four bytes on a 64-bit target, ten to
    sixteen on a 32-bit one by the alignment of 64-bit integers.
  * **Constexpr support**: packing a value evaluates in a constant expression.

  \section format_arg_usage Usage Example

  \code
  #include "core.hpp"

  constexpr toy::detail::FormatArg packed = toy::detail::packArg(true);
  static_assert(packed.type == toy::detail::FormatArgType::boolValue && packed.boolean,
                "a truth value packs to its slot");
  \endcode

  \section format_arg_performance Performance Characteristics

  * **Construction**: one tag store plus one scalar store, constant time.
  * **Memory usage**: twenty-four bytes on a 64-bit target, ten to sixteen on a 32-bit one by the alignment of
    64-bit integers.

  \section format_arg_safety Safety Guarantees

  * **Type safety**: reading a union member the tag does not name reads an inactive member.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \sa \ref toy::detail::FormatArgType
*/
struct FormatArg {
  /// The value the tag names; every other member is inactive.
  union {
    /// A single byte.
    char character;

    /// A truth value.
    bool boolean;

    /// An 8-bit signed integer.
    int8_t int8;

    /// A 16-bit signed integer.
    int16_t int16;

    /// A 32-bit signed integer.
    int32_t int32;

    /// A 64-bit signed integer.
    int64_t int64;

    /// An 8-bit unsigned integer.
    uint8_t uint8;

    /// A 16-bit unsigned integer.
    uint16_t uint16;

    /// A 32-bit unsigned integer.
    uint32_t uint32;

    /// A 64-bit unsigned integer.
    uint64_t uint64;

    /// A borrowed character range.
    StringView string;
  };

  /// Which union member holds the packed value.
  FormatArgType type = FormatArgType::none;
};

/*!
  \brief Packs a single byte to the character slot.

  \param value Byte to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::charValue.
*/
constexpr FormatArg packArg(char value) noexcept;

/*!
  \brief Packs a truth value to the boolean slot.

  \param value Value to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::boolValue.
*/
constexpr FormatArg packArg(bool value) noexcept;

/*!
  \brief Packs an 8-bit signed integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::int8Value.
*/
constexpr FormatArg packArg(int8_t value) noexcept;

/*!
  \brief Packs a 16-bit signed integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::int16Value.
*/
constexpr FormatArg packArg(int16_t value) noexcept;

/*!
  \brief Packs a 32-bit signed integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::int32Value.
*/
constexpr FormatArg packArg(int32_t value) noexcept;

/*!
  \brief Packs a 64-bit signed integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::int64Value.
*/
constexpr FormatArg packArg(int64_t value) noexcept;

/*!
  \brief Packs an 8-bit unsigned integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint8Value.
*/
constexpr FormatArg packArg(uint8_t value) noexcept;

/*!
  \brief Packs a 16-bit unsigned integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint16Value.
*/
constexpr FormatArg packArg(uint16_t value) noexcept;

/*!
  \brief Packs a 32-bit unsigned integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint32Value.
*/
constexpr FormatArg packArg(uint32_t value) noexcept;

/*!
  \brief Packs a 64-bit unsigned integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint64Value.
*/
constexpr FormatArg packArg(uint64_t value) noexcept;

/*!
  \brief Packs a C string to the string slot.

  The length is the scan to the terminator, so a terminator among the characters ends the range there.

  \param value C string to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::stringValue.

  \pre \a value is non-null, checked by assert_message in debug builds.
*/
constexpr FormatArg packArg(const char * value) noexcept;

/*!
  \brief Packs a string-like object to the string slot.

  The length is size() of the source, so a terminator among the characters stays inside the range. Every type
  satisfying \ref toy::StringLike packs, \ref toy::StringView and \ref toy::String included.

  \tparam StringType Source type; satisfies \ref toy::StringLike.

  \param value String to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::stringValue.
*/
template <StringLike StringType>
constexpr FormatArg packArg(const StringType & value) noexcept;

/*!
  \brief Deleted: any argument type the packers do not serve.

  A pointer, a pointer to member, a null pointer constant, a floating-point type, or a class converting to \c bool
  stops at the call site; the packed types are unaffected.

  \tparam T Type of the rejected argument.

  \param value Argument the pack rejects.

  \warning Calling this overload is a compile error; only the packed types pack.
*/
template <typename T>
constexpr FormatArg packArg(const T & value) noexcept = delete;

} // namespace toy::detail

#include "format_arg.inl"

#endif // INCLUDE_CORE_DETAIL_FORMAT_ARG_HPP_
