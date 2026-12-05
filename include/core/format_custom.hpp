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
  \file   format_custom.hpp
  \brief  The custom-formatter contract a type outside the packed set satisfies.

  Defines \ref toy::CustomFormattable, the concept a type satisfies when a formatCustom() free function renders it
  through \ref toy::detail::FormatContext, and \ref toy::CustomWriteFunction, the erased signature
  \ref toy::detail::FormatArg stores for such a type. Used when a caller passes a project type to toy::format().

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_FORMAT_CUSTOM_HPP_
#define INCLUDE_CORE_FORMAT_CUSTOM_HPP_

#include <concepts>
#include <type_traits>

#include "core/detail/format_context.hpp"

namespace toy {

/*!
  \brief Erased entry a packed custom-formattable object renders through.

  Receives the sink as \ref toy::detail::FormatContext and the object's address as stored at packing time, and returns
  the count of bytes handed to the sink. The packer resolves it to toy::detail::customThunk(), which forwards to the
  formatCustom() overload the concept requires.

  \param sink   Sink the rendering goes to.
  \param object Address the packer stored; a \c const reference to the packed type.

  \return Count of bytes handed to \a sink.

  \sa \ref toy::CustomFormattable
*/
using CustomWriteFunction = size_t (*)(detail::FormatContext sink, const void * object) noexcept;

/*!
  \concept CustomFormattable
  \brief Concept satisfied when \a T renders through a formatCustom() free function found in a namespace associated
         with \a T.

  Constrains the toy::detail::packArg() overload that packs a type the built-in slots do not serve. The formatter
  receives a \ref toy::detail::FormatContext and returns the count of bytes it hands to the sink.

  \section custom_formattable_requirements Requirements

  A type satisfies CustomFormattable if and only if, for a value \a value of type \c const \a T and a
  \a sink of type \ref toy::detail::FormatContext, the type is not volatile-qualified, and the call
  formatCustom(sink, value):
  * resolves through argument-dependent lookup to a free function declared in a namespace associated with \a T,
  * is \c noexcept,
  * returns \c size_t, the count of bytes handed to \a sink.

  \note A type that also satisfies \ref toy::StringLike packs to neither slot: the packArg() overload resolution is
        ambiguous, which fails the build at the call site.

  \note Volatile-qualified types are excluded: the packed argument stores a plain address, which would erase the
        qualifier.

  \sa \ref toy::CustomWriteFunction
*/
template <typename T>
concept CustomFormattable = !std::is_volatile_v<T> && requires(detail::FormatContext sink, const T & value) {
  { formatCustom(sink, value) } noexcept -> std::same_as<size_t>;
};

} // namespace toy

#endif // INCLUDE_CORE_FORMAT_CUSTOM_HPP_
