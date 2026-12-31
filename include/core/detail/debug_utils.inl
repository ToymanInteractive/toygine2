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
  \file   debug_utils.inl
  \brief  Inline implementations for toy::detail::copyTruncated() and toy::detail::imageFileName().

  \note Included by debug_utils.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_DETAIL_DEBUG_UTILS_INL_
#define INCLUDE_CORE_DETAIL_DEBUG_UTILS_INL_

namespace toy::detail {

inline void copyTruncated(FixedString<256> & destination, StringView text) noexcept {
  const auto count = min(text.size(), destination.capacity());

  destination.resize_and_overwrite(count, [&text](char * out, size_t length) {
    if (length > 0)
      memcpy(out, text.data(), length);

    return length;
  });
}

inline StringView imageFileName(StringView path) noexcept {
  if (const size_t slash = path.rfind('/'); slash != StringView::npos)
    path.remove_prefix(slash + 1);

  return path;
}

} // namespace toy::detail

#endif // INCLUDE_CORE_DETAIL_DEBUG_UTILS_INL_
