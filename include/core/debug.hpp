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
  \file   debug.hpp
  \brief  Debugger integration and stack-frame inspection.

  Defines the free functions that detect an attached debugger, write a line to the debug channel, walk the call stack
  one \ref toy::debug::StackFrame at a time, and resolve a frame to a \ref toy::debug::StackSymbol. The breakpoint is
  \c TOYGINE_DEBUG_BREAK(), the macro each platform config defines.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_DEBUG_HPP_
#define INCLUDE_CORE_DEBUG_HPP_

#include <optional>

#include "debug_stack_frame.hpp"
#include "debug_stack_symbol.hpp"
#include "string_view.hpp"

namespace toy::debug {

/*!
  \brief Reports whether a debugger is attached to the process.

  Queries the platform at every call with no cached result, so a debugger attached after an earlier call is seen by
  the next one. The stub returns \c false.

  \return \c true when the platform reports an attached debugger; \c false otherwise, including when the query fails.

  \note Allocates nothing.
  \note \c TOYGINE_DEBUG_BREAK(), the breakpoint macro of the platform layer, exists in Debug and RelWithDebInfo builds;
        guard its expansion with this result to stop only under a debugger.
*/
[[nodiscard]] bool isDebuggerPresent() noexcept;

/*!
  \brief Writes text to the debug channel, ending the line.

  Writes \a text to \c stderr under the stdio lock and appends a newline when the last byte is not one. The stub writes
  nothing.

  \param text  Text to write; an empty view leaves the channel unchanged.

  \note Allocates nothing, truncates nothing, and never flushes explicitly: libc owns the buffering.
  \note Safe to call from any thread: the stdio lock keeps a call's text and newline contiguous, while the order of
        lines from different threads is unspecified.

  \sa toy::debug::isDebuggerPresent()
*/
void write(StringView text) noexcept;

/*!
  \brief Returns the frame at a depth below the caller.

  Captures the current stack and skips the frames internal to this API. Each backend fixes the capture depth (128 frames
  on macOS and Linux).

  \param skip Number of caller frames to skip (default: \c 0, the immediate caller).

  \return The frame whose toy::debug::StackFrame::index equals \a skip, or \c std::nullopt when \a skip reaches past the
          end of the stack or the capture depth. The stub always returns \c std::nullopt.

  \note The call captures into a fixed stack array. On Linux, the first stack capture in a process may allocate while
        the C runtime loads its unwinder; later calls allocate nothing.

  \sa toy::debug::nextStackFrame()
*/
[[nodiscard]] std::optional<StackFrame> topStackFrame(size_t skip = 0) noexcept;

/*!
  \brief Returns the frame one step closer to the stack root than \a frame.

  Re-reads the stack on every call, so the walk must stay at the depth of the toy::debug::topStackFrame() call that
  produced \a frame. Walking within that function keeps the indices in step; calling from a helper or any other depth
  shifts them.

  \param frame Frame returned by toy::debug::topStackFrame() or a previous call to this function.

  \return The frame with index equal to \c frame.index \c + \c 1, or \c std::nullopt at the end of the stack, at the
          capture depth, or when the next index would overflow. The stub always returns \c std::nullopt.

  \pre \a frame was returned by this API on the calling thread, and the walk runs at the same stack depth as the call
       that produced it.

  \note Each call captures the stack again into a fixed stack array. On Linux, the first stack capture in a process may
        allocate while the C runtime loads its unwinder; later calls allocate nothing.

  \sa toy::debug::topStackFrame()
*/
[[nodiscard]] std::optional<StackFrame> nextStackFrame(const StackFrame & frame) noexcept;

/*!
  \brief Resolves the frame's call site to the nearest symbol and to the image that holds it.

  Reads only the return address of \a frame, so a frame can be resolved after the walk that returned it has ended.
  Where the image keeps its symbols, the nearest symbol is the enclosing function. A C++ name arrives in source form
  when demangling succeeds, otherwise in its linker spelling; names longer than 255 bytes are cut.

  \param frame Frame whose call site to resolve.

  \return A \ref toy::debug::StackSymbol, or \c std::nullopt when the address lies outside every loaded image or is
          \c nullptr. The stub always returns \c std::nullopt.

  \note Allocates: the C++ runtime demangles into a heap buffer, and the call frees that buffer before it returns. The
        stub allocates nothing.
  \note The lookup runs inside the dynamic linker and may stall while another thread loads or unloads an image.
  \note Keep it out of the engine's frame loop, the mixer callback, and signal handlers: the lookup may stall and
        demangling allocates.
  \note On Linux, the lookup searches only the dynamic symbol table. \c Debug and \c RelWithDebInfo executables link
        with \c -rdynamic, which exports global and weak symbols; \c static functions, anonymous-namespace functions,
        and lambdas stay unnamed.

  \sa toy::debug::topStackFrame()
  \sa toy::debug::nextStackFrame()
  \sa \ref toy::debug::StackSymbol
*/
[[nodiscard]] std::optional<StackSymbol> resolve(const StackFrame & frame) noexcept;

} // namespace toy::debug

#endif // INCLUDE_CORE_DEBUG_HPP_
