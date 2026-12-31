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
  \file   debug_utils.hpp
  \brief  Helpers shared by the platform debug backends.

  Defines toy::detail::copyTruncated() and toy::detail::imageFileName(), the helpers shared by the Linux and macOS
  debug backends when filling symbol fields from dynamic-linker data.
*/

#ifndef INCLUDE_CORE_DETAIL_DEBUG_UTILS_HPP_
#define INCLUDE_CORE_DETAIL_DEBUG_UTILS_HPP_

#include "core/string.hpp"
#include "core/string_view.hpp"

namespace toy::detail {

/*!
  \brief Copies \a text into \a destination, cutting it at capacity.

  \param destination  String that receives the characters.
  \param text         Characters to copy.

  \post \a destination holds all of \a text when it fits and the first destination.capacity() characters otherwise.

  \note Allocates nothing.
*/
void copyTruncated(FixedString<256> & destination, StringView text) noexcept;

/*!
  \brief Returns the file name portion of an image path.

  \param path  Image path reported by the dynamic linker.

  \return Characters after the last \c '/', or all of \a path when there is no slash; an empty view when \a path ends
          with \c '/'.

  \note The result views the same buffer as \a path and stays valid while that buffer lives.
  \note Allocates nothing.
*/
[[nodiscard]] StringView imageFileName(StringView path) noexcept;

} // namespace toy::detail

#include "debug_utils.inl"

#endif // INCLUDE_CORE_DETAIL_DEBUG_UTILS_HPP_
