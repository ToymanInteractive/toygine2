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

  Defines the free functions that detect an attached debugger, emit a line to the debug channel, stop at a breakpoint,
  and walk the stack frame by frame, returning \ref toy::debug::StackFrame from debug_stack_frame.hpp.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_DEBUG_HPP_
#define INCLUDE_CORE_DEBUG_HPP_

#include <optional>

#include "aliases.hpp"
#include "debug_stack_frame.hpp"

namespace toy {

class StringView;

} // namespace toy

namespace toy::debug {

/*!
  \brief Reports whether a debugger is attached to the process right now.

  Queries the platform at every call with no cached result, so a debugger attached after an earlier call is seen by
  the next one. macOS asks \c sysctl for \c P_TRACED and reads a failed query as \c false; every other target currently
  gets the stub, which returns \c false.

  \return \c true when the process runs under a debugger; \c false otherwise, including when the query fails.

  \note Allocates nothing and keeps no state.

  \sa toy::debug::debugBreak()
*/
[[nodiscard]] bool isDebuggerPresent() noexcept;

/*!
  \brief Writes one line of text to the debug channel.

  macOS writes the first toy::StringView::size() bytes of \a text to \c stderr under the stdio lock and appends a
  newline when the last byte is not one, so one call produces one line. The stub keeps nothing.

  \param text  Null-terminated text to write; the channel reads its first toy::StringView::size() bytes, and an empty
               view leaves the channel unchanged.

  \note No allocation, no truncation, and no explicit flush: libc owns the buffering.
  \note One call may come from any thread; the macOS channel holds the stdio lock so a line's text and newline stay
        contiguous, while calls from different threads still order among themselves unspecified.

  \sa toy::debug::isDebuggerPresent()
*/
void write(StringView text) noexcept;

#ifdef TOYGINE_DEBUG
/*!
  \brief Stops execution under a debugger; without one ends the process.

  Calls \c TOYGINE_DEBUG_BREAK(), which on macOS is \c __builtin_debugtrap(). The function exists only where
  \c TOYGINE_DEBUG is defined, so a shipping build carries no such symbol.

  \note Declared and defined only in Debug and RelWithDebInfo builds.
  \warning With no debugger attached the trap instruction terminates the process abnormally.
*/
void debugBreak() noexcept;
#endif // TOYGINE_DEBUG

/*!
  \brief Returns the frame at a depth below the caller.

  Captures the current stack and skips the frames internal to this API, so with \a skip equal to zero the returned
  frame is the caller of topStackFrame(). The capture depth is fixed in the implementation (128 frames on macOS); a
  depth at or past the end returns \c std::nullopt rather than a partial or wrapped result.

  \param skip How many caller frames to skip; \c 0 names the immediate caller.

  \return The frame with toy::debug::StackFrame::index equal to \a skip and its captured return address, or
          \c std::nullopt when \a skip reaches past the end of the stack or the capture depth. The stub always returns
          \c std::nullopt.

  \note macOS captures into a fixed stack array with \c backtrace(), so the call allocates nothing.
  \note A frame is a position in the stack as it is at the call, not a snapshot: see toy::debug::nextStackFrame().

  \sa toy::debug::nextStackFrame()
*/
[[nodiscard]] std::optional<StackFrame> topStackFrame(size_t skip = 0) noexcept;

/*!
  \brief Returns the frame one step closer to the stack root than \a frame.

  Re-reads the stack from the current call, so the result describes the same stack and thread that produced \a frame.
  Walking with this function inside the same function that called toy::debug::topStackFrame() keeps the indices in
  step; calling from deeper in the stack shifts them. An index whose successor would overflow does not wrap: the call
  returns \c std::nullopt.

  \param frame Frame returned by toy::debug::topStackFrame() or a previous call to this function, taken on the same
               thread.

  \return The frame with index equal to \c frame.index \c + \c 1, or \c std::nullopt at the end of the stack, at the
          capture depth, or when the next index would overflow.

  \pre \a frame was returned by this API on the calling thread, and the walk runs at the same stack depth as the call
       that produced it.

  \note Each call captures the stack again into a fixed stack array; nothing is allocated.
  \note The stub always returns \c std::nullopt.

  \sa toy::debug::topStackFrame()
*/
[[nodiscard]] std::optional<StackFrame> nextStackFrame(const StackFrame & frame) noexcept;

} // namespace toy::debug

#endif // INCLUDE_CORE_DEBUG_HPP_
