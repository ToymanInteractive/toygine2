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
  \file   debug_stack_symbol.hpp
  \brief  Resolved symbol and image of a debug stack frame.

  Defines \ref toy::debug::StackSymbol, which toy::debug::resolve() returns with a frame's call site resolved to the
  nearest symbol and the image that holds it.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_DEBUG_STACK_SYMBOL_HPP_
#define INCLUDE_CORE_DEBUG_STACK_SYMBOL_HPP_

#include "string.hpp"

namespace toy::debug {

/*!
  \struct StackSymbol
  \brief A stack frame's call site resolved to the nearest symbol and the image holding it.

  Returned by toy::debug::resolve(). The fields own their text, so \c name and \c image stay readable after the image
  is unloaded. \c image names the file the call site lies in, and \c imageBase the address the loader placed it at.

  \section stack_symbol_features Key Features

  * **Aggregate initialization**: no constructor, so designated initializers name all four fields.
  * **Owned text**: \c name and \c image keep their characters inside the object, cut to capacity when longer.
  * **Source form**: \c name carries the demangled name when demangling succeeds, otherwise the linker spelling; both
    are cut to capacity when longer.

  \section stack_symbol_usage Usage Example

  \code
  #include "core.hpp"

  const auto top = toy::debug::topStackFrame();
  if (top.has_value()) {
    if (const auto symbol = toy::debug::resolve(*top); symbol.has_value() && !symbol->name.empty())
      toy::debug::write(toy::format<1024>("{} +{} in {}", symbol->name, symbol->offset, symbol->image));
  }
  \endcode

  \section stack_symbol_performance Performance Characteristics

  * **Memory usage**: 544 bytes where a pointer and a toy::size_t are 8 bytes, 528 where they are 4.
  * **Copy**: copies both strings without allocating.

  \section stack_symbol_safety Safety Guarantees

  * **Validity**: \c imageBase is non-null, and \c offset counts from the start of the symbol, or from \c imageBase
    where \c name is empty.
  * **Lifetime**: the fields own their data; unloading the image leaves them readable.
  * **Memory safety**: the object allocates nothing; only toy::debug::resolve() allocates while demangling.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \note The name comes from the symbol table the platform lookup exposes. On Linux that is the dynamic symbol table:
        \c static functions, anonymous-namespace functions, and lambdas stay unnamed even when the image keeps them in
        \c .symtab; the lookup never falls back to a preceding symbol.
  \note On macOS, when the image keeps global symbols but none for the enclosing function, as in a build stripped of
        non-global symbols, the name comes from the function before it in link order, and the offset counts from that
        function's start.

  \warning A file name longer than 255 bytes is cut, so it no longer names the image on disk.

  \sa toy::debug::resolve()
  \sa \ref toy::debug::StackFrame
*/
struct StackSymbol {
  FixedString<256> name;  ///< Demangled name or linker spelling, cut to capacity; empty where the lookup finds none.
  FixedString<256> image; ///< File name of the image holding the call site, cut to capacity.
  const void *     imageBase; ///< Address the loader placed the image at.
  size_t           offset;    ///< Bytes from the start of \c name, or from \c imageBase when \c name is empty.
};

} // namespace toy::debug

#endif // INCLUDE_CORE_DEBUG_STACK_SYMBOL_HPP_
