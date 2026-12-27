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
  \file   debug.inl
  \brief  Inline implementations for toy::debug::demangle().

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_DEBUG_INL_
#define INCLUDE_CORE_DEBUG_INL_

namespace toy::debug {

template <size_t Capacity>
FixedString<Capacity> demangle(StringView name) noexcept
  requires(Capacity >= 1) {
  FixedString<Capacity> result;

  result.resize_and_overwrite(result.capacity(), [name](char * out, size_t capacity) {
    if (const auto size = detail::demangleTo(name, span<char>{out, capacity}))
      return *size;

    const size_t copied = std::min(name.size(), capacity);
    if (copied > 0)
      std::memcpy(out, name.data(), copied);
    return copied;
  });

  return result;
}

} // namespace toy::debug

#endif // INCLUDE_CORE_DEBUG_INL_
