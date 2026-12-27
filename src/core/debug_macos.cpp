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
  \file   debug_macos.cpp
  \brief  macOS definitions for the \ref toy::debug functions: sysctl detection, stderr output, and backtrace() frames.
*/

#include "core.hpp"

namespace toy::debug {

namespace {

/// Maximum depth one call into the stack walker captures.
constexpr size_t stackFrameCapacity = 128;

/// Frames inside this API: captureStack() and the public function that calls it.
constexpr size_t hiddenStackFrames = 2;

/*!
  \brief Captures the current call stack into \a buffer.

  \param buffer Destination for up to stackFrameCapacity return addresses.

  \return Number of addresses written; may be zero.
*/
[[gnu::noinline]] int captureStack(void ** buffer) noexcept {
  return backtrace(buffer, static_cast<int>(stackFrameCapacity));
}

} // namespace

bool isDebuggerPresent() noexcept {
  array<int, 4> mib{CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid()};
  kinfo_proc    info{};

  if (size_t size = sizeof(info); sysctl(mib.data(), static_cast<u_int>(mib.size()), &info, &size, nullptr, 0) != 0)
    return false;

  return (info.kp_proc.p_flag & P_TRACED) != 0;
}

void write(StringView text) noexcept {
  if (text.empty())
    return;

  flockfile(stderr);
  fwrite(text.data(), 1, text.size(), stderr);
  if (text.back() != '\n')
    fwrite("\n", 1, 1, stderr);
  funlockfile(stderr);
}

#ifdef TOYGINE_DEBUG

void debugBreak() noexcept {
  __builtin_debugtrap();
}

#endif // TOYGINE_DEBUG

std::optional<StackFrame> topStackFrame(size_t skip) noexcept {
  if (skip >= stackFrameCapacity - hiddenStackFrames)
    return std::nullopt;

  std::array<void *, stackFrameCapacity> buffer{};

  const int count = captureStack(buffer.data());
  if (count <= 0)
    return std::nullopt;

  const size_t rawIndex = skip + hiddenStackFrames;
  if (rawIndex >= static_cast<size_t>(count))
    return std::nullopt;

  return StackFrame{.index = skip, .returnAddress = buffer[rawIndex]};
}

std::optional<StackFrame> nextStackFrame(const StackFrame & frame) noexcept {
  if (frame.index >= stackFrameCapacity)
    return std::nullopt;

  const size_t nextIndex = frame.index + 1;
  const size_t rawIndex  = nextIndex + hiddenStackFrames;
  if (rawIndex >= stackFrameCapacity)
    return std::nullopt;

  std::array<void *, stackFrameCapacity> buffer{};

  const int count = captureStack(buffer.data());
  if (count <= 0)
    return std::nullopt;

  if (rawIndex >= static_cast<size_t>(count))
    return std::nullopt;

  return StackFrame{.index = nextIndex, .returnAddress = buffer[rawIndex]};
}

} // namespace toy::debug
