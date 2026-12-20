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
  that pack a character, a truth value, an integer, a floating-point value, a string, an object pointer, \c nullptr,
  a calendar reading, a millisecond stamp, or a custom-formattable object. Callers use these to assemble an argument
  pack before a format walk.
*/

#ifndef INCLUDE_CORE_DETAIL_FORMAT_ARG_HPP_
#define INCLUDE_CORE_DETAIL_FORMAT_ARG_HPP_

#include "core/chrono_calendar_time.hpp"
#include "core/chrono_time_stamp.hpp"
#include "core/format_custom.hpp"
#include "core/string_view.hpp"
#include "format_arg_type.hpp"

namespace toy::detail {

/*!
  \struct CustomValue
  \brief The value of a custom-formattable argument: the borrowed object and its erased formatter.

  Construction stores the two pointers and nothing else.

  \note Assembled by the toy::detail::packArg() overload for \ref toy::CustomFormattable types.

  \sa \ref toy::CustomWriteFunction
*/
struct CustomValue {
  /// The object to render; borrowed for the duration of the format call.
  const void * object;

  /// Erased entry that renders the object.
  CustomWriteFunction write;
};

/*!
  \struct FormatArg
  \brief One format argument as a tag plus the scalar value the packer reduced it to.

  The toy::detail::packArg() overloads build the value at the call site; the tag names the union member that holds it.
  \ref toy::detail::FormatArgType::nullptrValue reads no union member. A millisecond stamp shares the \c int64 member
  with a signed 64-bit integer; the tag tells them apart.

  \section format_arg_features Key Features

  * **Tagged value**: one \ref toy::detail::FormatArgType selects the union member that holds the value.
  * **Trivially copyable**: a tag and a plain scalar, so a pack copies by \c memcpy and rides the stack.
  * **Fixed footprint**: the tag plus the widest union member; twenty-four bytes on a 64-bit target, fourteen to
    twenty-four on a 32-bit one by the alignment of 64-bit integers.
  * **Constexpr support**: scalar values, calendar readings, millisecond stamps, custom-formattable objects, strings,
    \c nullptr, and null pointers pack in a constant expression; a non-null pointer address requires runtime evaluation.

  \section format_arg_usage Usage Example

  \code
  #include "core.hpp"

  constexpr toy::detail::FormatArg packed = toy::detail::packArg(true);
  static_assert(packed.type == toy::detail::FormatArgType::boolValue && packed.boolean,
                "a truth value packs to its slot");
  \endcode

  \section format_arg_performance Performance Characteristics

  * **Construction**: one tag store plus one scalar store, constant time.
  * **Memory usage**: twenty-four bytes on a 64-bit target, fourteen to twenty-four on a 32-bit one by the alignment
    of 64-bit integers.

  \section format_arg_safety Safety Guarantees

  * **Type safety**: reading a union member the tag does not name reads an inactive member.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \sa \ref toy::detail::FormatArgType
*/
struct FormatArg {
  /// The value the tag names; every other member is inactive.
  union {
    /// A single byte.
    char character{};

    /// A truth value.
    bool boolean;

    /// An 8-bit signed integer.
    int8_t int8;

    /// A 16-bit signed integer.
    int16_t int16;

    /// A 32-bit signed integer.
    int32_t int32;

    /// A 64-bit signed integer or a millisecond stamp.
    int64_t int64;

    /// An 8-bit unsigned integer.
    uint8_t uint8;

    /// A 16-bit unsigned integer.
    uint16_t uint16;

    /// A 32-bit unsigned integer.
    uint32_t uint32;

    /// A 64-bit unsigned integer.
    uint64_t uint64;

    /// A single-precision floating-point value.
    float floatValue;

    /// A double-precision floating-point value.
    double doubleValue;

    /// A borrowed character range.
    StringView string;

    /// Object pointer address; zero for a null pointer.
    uintptr_t address;

    /// A broken-down calendar reading.
    chrono::CalendarTime calendarTime;

    /// A borrowed custom-formattable object paired with its erased formatter.
    CustomValue custom;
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
constexpr FormatArg packArg(signed char value) noexcept;

/*!
  \brief Packs a short signed integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::int16Value.
*/
constexpr FormatArg packArg(short value) noexcept;

/*!
  \brief Packs a signed integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::int32Value.
*/
constexpr FormatArg packArg(int value) noexcept;

/*!
  \brief Packs a long integer to the slot matching its width.

  \param value Integer to pack.

  \return \ref toy::detail::FormatArgType::int32Value when \c long is 32 bits, otherwise
          \ref toy::detail::FormatArgType::int64Value.
*/
constexpr FormatArg packArg(long value) noexcept;

/*!
  \brief Packs a long long integer to the signed 64-bit slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::int64Value.
*/
constexpr FormatArg packArg(long long value) noexcept;

/*!
  \brief Packs an 8-bit unsigned integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint8Value.
*/
constexpr FormatArg packArg(unsigned char value) noexcept;

/*!
  \brief Packs a short unsigned integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint16Value.
*/
constexpr FormatArg packArg(unsigned short value) noexcept;

/*!
  \brief Packs an unsigned integer to its own slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint32Value.
*/
constexpr FormatArg packArg(unsigned int value) noexcept;

/*!
  \brief Packs an unsigned long integer to the slot matching its width.

  \param value Integer to pack.

  \return \ref toy::detail::FormatArgType::uint32Value when \c unsigned long is 32 bits, otherwise
          \ref toy::detail::FormatArgType::uint64Value.
*/
constexpr FormatArg packArg(unsigned long value) noexcept;

/*!
  \brief Packs an unsigned long long integer to the unsigned 64-bit slot.

  \param value Integer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::uint64Value.
*/
constexpr FormatArg packArg(unsigned long long value) noexcept;

/*!
  \brief Packs a \c float to its own slot.

  The value packs without widening: \c float and \c double keep separate slots, so each renders at its own default
  precision.

  \param value Value to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::floatValue.
*/
constexpr FormatArg packArg(float value) noexcept;

/*!
  \brief Packs a \c double to its own slot.

  \param value Value to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::doubleValue.
*/
constexpr FormatArg packArg(double value) noexcept;

/*!
  \brief Packs a calendar reading to the calendar slot.

  \param value Calendar reading to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::calendarTimeValue.
*/
constexpr FormatArg packArg(const chrono::CalendarTime & value) noexcept;

/*!
  \brief Packs a millisecond stamp to the signed 64-bit slot.

  \param value Stamp to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::timeStampValue.
*/
constexpr FormatArg packArg(const chrono::TimeStamp & value) noexcept;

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
  \brief Packs an object pointer to the pointer slot.

  Stores the address as \c uintptr_t; a null pointer stores zero. A \c const \c char pointer uses packArg(const char *)
  and packs its text.

  \tparam T Pointee type; \c const \c char and function types do not satisfy the requires clause.

  \param value Object pointer to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::pointerValue.

  \note A non-null pointer address requires runtime evaluation.
*/
template <typename T>
  requires(!std::is_function_v<T> && !std::is_same_v<T, const char>)
constexpr FormatArg packArg(T * value) noexcept;

/*!
  \brief Packs a null pointer constant to the nullptr slot.

  \param value Null pointer constant to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::nullptrValue.
*/
constexpr FormatArg packArg(std::nullptr_t value) noexcept;

/*!
  \brief Erased entry for a packed custom-formattable object.

  Forwards to the formatCustom() overload the namespace of \a T provides; the object arrives as the address the packer
  stored, and the call casts it back to \c const \a T.

  \tparam T Packed type; satisfies \ref toy::CustomFormattable.

  \param sink   Sink the rendering goes to.
  \param object Address the packer stored; a \c const reference to a \a T.

  \return Count of bytes handed to \a sink, as returned by formatCustom().

  \pre \a object names a live object of type \a T for the duration of the call, as the packer's borrow guarantees.
*/
template <CustomFormattable T>
constexpr size_t customThunk(FormatContext sink, const void * object) noexcept;

/*!
  \brief Packs a custom-formattable object to the custom slot.

  Stores the object's address and the erased entry that resolves to the formatCustom() overload found in the namespace
  of \a value. Every type satisfying \ref toy::CustomFormattable packs.

  \tparam ObjectType Object type; satisfies \ref toy::CustomFormattable.

  \param value Object to pack.

  \return The argument tagged \ref toy::detail::FormatArgType::customValue.

  \note The object is borrowed; see \ref toy::detail::CustomValue.
*/
template <CustomFormattable ObjectType>
constexpr FormatArg packArg(const ObjectType & value) noexcept;

/*!
  \brief Deleted: any argument type the packers do not serve.

  A function pointer, a pointer to member, or a class converting to \c bool stops at the call
  site; the packed types are unaffected.

  \tparam T Type of the rejected argument.

  \param value Argument the pack rejects.

  \warning Calling this overload is a compile error; only the packed types pack.
*/
template <typename T>
constexpr FormatArg packArg(const T & value) noexcept = delete;

} // namespace toy::detail

#include "format_arg.inl"

#endif // INCLUDE_CORE_DETAIL_FORMAT_ARG_HPP_
