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
  \file   version.inl
  \brief  Inline implementations for \ref toy::application::Version ordering and its custom formatter.

  \note Included by application.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_APPLICATION_VERSION_INL_
#define INCLUDE_APPLICATION_VERSION_INL_

namespace toy::application {

constexpr strong_ordering operator<=>(const Version & lhs, const Version & rhs) noexcept {
  if (const auto cmp = lhs.major <=> rhs.major; cmp != strong_ordering::equal)
    return cmp;

  if (const auto cmp = lhs.minor <=> rhs.minor; cmp != strong_ordering::equal)
    return cmp;

  if (const auto cmp = lhs.patch <=> rhs.patch; cmp != strong_ordering::equal)
    return cmp;

  return lhs.revision <=> rhs.revision;
}

constexpr size_t formatCustom(detail::FormatContext sink, const Version & value) noexcept {
  char   buffer[3 * 10 + 3];
  char * anchor = buffer + 1;

  char * first = detail::utoa(span<char>{anchor, sizeof(buffer) - 1}, value.patch);
  *--first     = '.';
  first        = detail::utoa(span<char>{anchor, static_cast<size_t>(first - anchor)}, value.minor);
  *--first     = '.';
  first        = detail::utoa(span<char>{anchor, static_cast<size_t>(first - anchor)}, value.major);

  auto count = static_cast<size_t>(anchor + sizeof(buffer) - 1 - first);
  sink.write(span<const char>{first, count});

  if (!value.revision.empty()) {
    sink.write(span<const char>{" (", 2});
    sink.write(span<const char>{value.revision.data(), value.revision.size()});
    sink.put(')');
    count += 2 + value.revision.size() + 1;
  }

  return count;
}

} // namespace toy::application

#endif // INCLUDE_APPLICATION_VERSION_INL_
