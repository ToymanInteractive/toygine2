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

constexpr FormatArg packArg(int8_t value) noexcept {
  return FormatArg{.int8 = value, .type = FormatArgType::int8Value};
}

constexpr FormatArg packArg(int16_t value) noexcept {
  return FormatArg{.int16 = value, .type = FormatArgType::int16Value};
}

constexpr FormatArg packArg(int32_t value) noexcept {
  return FormatArg{.int32 = value, .type = FormatArgType::int32Value};
}

constexpr FormatArg packArg(int64_t value) noexcept {
  return FormatArg{.int64 = value, .type = FormatArgType::int64Value};
}

constexpr FormatArg packArg(uint8_t value) noexcept {
  return FormatArg{.uint8 = value, .type = FormatArgType::uint8Value};
}

constexpr FormatArg packArg(uint16_t value) noexcept {
  return FormatArg{.uint16 = value, .type = FormatArgType::uint16Value};
}

constexpr FormatArg packArg(uint32_t value) noexcept {
  return FormatArg{.uint32 = value, .type = FormatArgType::uint32Value};
}

constexpr FormatArg packArg(uint64_t value) noexcept {
  return FormatArg{.uint64 = value, .type = FormatArgType::uint64Value};
}

constexpr FormatArg packArg(const char * value) noexcept {
  return FormatArg{.string = StringView{value}, .type = FormatArgType::stringValue};
}

template <StringLike StringType>
constexpr FormatArg packArg(const StringType & value) noexcept {
  return FormatArg{.string = StringView{value}, .type = FormatArgType::stringValue};
}

} // namespace toy::detail

#endif // INCLUDE_CORE_DETAIL_FORMAT_ARG_INL_
