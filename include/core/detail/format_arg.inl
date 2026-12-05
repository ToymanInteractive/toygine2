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
  \file   format_arg.inl
  \brief  Inline implementations for the toy::detail::packArg() overloads.
*/

#ifndef INCLUDE_CORE_DETAIL_FORMAT_ARG_INL_
#define INCLUDE_CORE_DETAIL_FORMAT_ARG_INL_

namespace toy::detail {

constexpr FormatArg packArg(char value) noexcept {
  return FormatArg{.character = value, .type = FormatArgType::charValue};
}

constexpr FormatArg packArg(bool value) noexcept {
  return FormatArg{.boolean = value, .type = FormatArgType::boolValue};
}

constexpr FormatArg packArg(signed char value) noexcept {
  static_assert(sizeof(value) == sizeof(int8_t), "Unsupported value size");

  return FormatArg{.int8 = value, .type = FormatArgType::int8Value};
}

constexpr FormatArg packArg(short value) noexcept {
  static_assert(sizeof(value) == sizeof(int16_t), "Unsupported value size");

  return FormatArg{.int16 = value, .type = FormatArgType::int16Value};
}

constexpr FormatArg packArg(int value) noexcept {
  static_assert(sizeof(value) == sizeof(int16_t) || sizeof(value) == sizeof(int32_t), "Unsupported value size");

  if constexpr (sizeof(value) == sizeof(int16_t))
    return FormatArg{.int16 = static_cast<int16_t>(value), .type = FormatArgType::int16Value};
  else
    return FormatArg{.int32 = static_cast<int32_t>(value), .type = FormatArgType::int32Value};
}

constexpr FormatArg packArg(long value) noexcept {
  static_assert(sizeof(value) == sizeof(int32_t) || sizeof(value) == sizeof(int64_t), "Unsupported value size");

  if constexpr (sizeof(value) == sizeof(int32_t))
    return FormatArg{.int32 = static_cast<int32_t>(value), .type = FormatArgType::int32Value};
  else
    return FormatArg{.int64 = static_cast<int64_t>(value), .type = FormatArgType::int64Value};
}

constexpr FormatArg packArg(long long value) noexcept {
  return FormatArg{.int64 = value, .type = FormatArgType::int64Value};
}

constexpr FormatArg packArg(unsigned char value) noexcept {
  static_assert(sizeof(value) == sizeof(uint8_t), "Unsupported value size");

  return FormatArg{.uint8 = value, .type = FormatArgType::uint8Value};
}

constexpr FormatArg packArg(unsigned short value) noexcept {
  static_assert(sizeof(value) == sizeof(uint16_t), "Unsupported value size");

  return FormatArg{.uint16 = value, .type = FormatArgType::uint16Value};
}

constexpr FormatArg packArg(unsigned int value) noexcept {
  static_assert(sizeof(value) == sizeof(uint16_t) || sizeof(value) == sizeof(uint32_t), "Unsupported value size");

  if constexpr (sizeof(value) == sizeof(uint16_t))
    return FormatArg{.uint16 = static_cast<uint16_t>(value), .type = FormatArgType::uint16Value};
  else
    return FormatArg{.uint32 = static_cast<uint32_t>(value), .type = FormatArgType::uint32Value};
}

constexpr FormatArg packArg(unsigned long value) noexcept {
  static_assert(sizeof(value) == sizeof(uint32_t) || sizeof(value) == sizeof(uint64_t), "Unsupported value size");

  if constexpr (sizeof(value) == sizeof(uint32_t))
    return FormatArg{.uint32 = static_cast<uint32_t>(value), .type = FormatArgType::uint32Value};
  else
    return FormatArg{.uint64 = static_cast<uint64_t>(value), .type = FormatArgType::uint64Value};
}

constexpr FormatArg packArg(unsigned long long value) noexcept {
  return FormatArg{.uint64 = value, .type = FormatArgType::uint64Value};
}

constexpr FormatArg packArg(float value) noexcept {
  return FormatArg{.floatValue = value, .type = FormatArgType::floatValue};
}

constexpr FormatArg packArg(double value) noexcept {
  return FormatArg{.doubleValue = value, .type = FormatArgType::doubleValue};
}

constexpr FormatArg packArg(const chrono::CalendarTime & value) noexcept {
  return FormatArg{.calendarTime = value, .type = FormatArgType::calendarTimeValue};
}

constexpr FormatArg packArg(const chrono::Timestamp & value) noexcept {
  return FormatArg{.int64 = value.milliseconds(), .type = FormatArgType::timestampValue};
}

constexpr FormatArg packArg(const char * value) noexcept {
  return FormatArg{.string = StringView{value}, .type = FormatArgType::stringValue};
}

template <StringLike StringType>
constexpr FormatArg packArg(const StringType & value) noexcept {
  return FormatArg{.string = StringView{value}, .type = FormatArgType::stringValue};
}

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
constexpr size_t customThunk(FormatContext sink, const void * object) noexcept {
  return formatCustom(sink, *static_cast<const T *>(object));
}

template <CustomFormattable ObjectType>
constexpr FormatArg packArg(const ObjectType & value) noexcept {
  return FormatArg{.custom = {std::addressof(value), &customThunk<ObjectType>}, .type = FormatArgType::customValue};
}

template <typename T>
  requires(!std::is_function_v<T> && !std::is_same_v<T, const char>)
constexpr FormatArg packArg(T * value) noexcept {
  static_assert(sizeof(uintptr_t) == sizeof(void *), "uintptr_t must have pointer width");

  if (value == nullptr)
    return FormatArg{.address = 0, .type = FormatArgType::pointerValue};

  return FormatArg{.address = bit_cast<uintptr_t>(value), .type = FormatArgType::pointerValue};
}

constexpr FormatArg packArg(std::nullptr_t) noexcept {
  return FormatArg{.address = 0, .type = FormatArgType::nullptrValue};
}

} // namespace toy::detail

#endif // INCLUDE_CORE_DETAIL_FORMAT_ARG_INL_
