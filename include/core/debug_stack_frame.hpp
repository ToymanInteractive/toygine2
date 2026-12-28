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
  \file   debug_stack_frame.hpp
  \brief  Value type of the debug stack-walk functions.

  Defines \ref toy::debug::StackFrame, returned by toy::debug::topStackFrame() and toy::debug::nextStackFrame().

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_STACK_FRAME_HPP_
#define INCLUDE_CORE_STACK_FRAME_HPP_

namespace toy::debug {

/*!
  \struct StackFrame
  \brief One position in the current call stack: its depth and the address it returns to.

  Returned by toy::debug::topStackFrame() and toy::debug::nextStackFrame(). toy::debug::resolve() turns the return
  address into a \ref toy::debug::StackSymbol with the nearest symbol in source form where the backend demangles it,
  the image that holds it, and the offset inside the symbol; a host symbolicator such as \c atos or \c addr2line takes
  that symbol to file and line.

  \section stack_frame_features Key Features

  * **Aggregate initialization**: no constructor, so designated initializers name both fields.
  * **Value semantics**: trivially copyable; a copy names the same stack position.
  * **Position, not snapshot**: the frame records an index into the current stack.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \section stack_frame_usage Usage Example

  \code
  #include "core.hpp"

  const auto top = toy::debug::topStackFrame();
  const void * address = top.has_value() ? top->returnAddress : nullptr;
  \endcode

  \section stack_frame_performance Performance Characteristics

  * **Access**: O(1); every field is read directly.
  * **Memory usage**: a toy::size_t and a pointer; 16 bytes where both are 8 bytes, 8 where both are 4.

  \section stack_frame_safety Safety Guarantees

  * **Validity**: a frame returned by the API carries an index below the captured depth and a non-null return address.
  * **Lifetime**: the only pointer is a code address inside the image.
  * **Memory safety**: nothing allocates, and the frame owns no memory.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \sa toy::debug::topStackFrame()
  \sa toy::debug::nextStackFrame()
  \sa toy::debug::resolve()
*/
struct StackFrame {
  size_t index;               ///< Depth from the caller of topStackFrame(); \c 0 names the immediate caller.

  const void * returnAddress; ///< Return address of the frame; non-null for a valid frame.
};

} // namespace toy::debug

#endif // INCLUDE_CORE_STACK_FRAME_HPP_
