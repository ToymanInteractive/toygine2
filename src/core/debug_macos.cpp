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
  \brief  Definitions for the \ref toy::debug functions over \c sysctl, \c stderr, \c backtrace(), \c dladdr(), and
          \c __cxa_demangle().
*/

#include "core.hpp"

namespace toy::debug {

namespace {

/// Maximum number of frames one capture records.
constexpr size_t stackFrameCapacity = 128;

/// API-internal frames skipped by each capture: the public function that calls \c backtrace().
constexpr size_t hiddenStackFrames = 1;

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

std::optional<StackFrame> topStackFrame(size_t skip) noexcept {
  if (skip >= stackFrameCapacity - hiddenStackFrames)
    return std::nullopt;

  array<void *, stackFrameCapacity> buffer{};

  const int count = backtrace(buffer.data(), static_cast<int>(buffer.size()));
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

  array<void *, stackFrameCapacity> buffer{};

  const int count = backtrace(buffer.data(), static_cast<int>(buffer.size()));
  if (count <= 0)
    return std::nullopt;

  if (rawIndex >= static_cast<size_t>(count))
    return std::nullopt;

  return StackFrame{.index = nextIndex, .returnAddress = buffer[rawIndex]};
}

std::optional<StringView> functionName(const StackFrame & frame) noexcept {
  const auto   address  = static_cast<const char *>(frame.returnAddress);
  // Step back one byte: a return address can point just past the calling function.
  const char * callSite = address == nullptr ? nullptr : address - 1;

  Dl_info info{};
  if (dladdr(callSite, &info) == 0 || info.dli_sname == nullptr)
    return std::nullopt;

  return StringView{info.dli_sname};
}

size_t demangle(StringView name, span<char> output) noexcept {
  if (name.starts_with("_Z")) {
    size_t length    = 0;
    int    status    = 0;
    // A caller buffer shorter than the result makes the runtime abort, so pass nullptr and free the buffer here.
    char * demangled = abi::__cxa_demangle(name.c_str(), nullptr, &length, &status);
    if (demangled != nullptr) {
      const StringView text{demangled};
      const size_t     size = text.size();
      const bool       fits = size <= output.size();
      if (fits)
        memcpy(output.data(), text.data(), size);

      std::free(demangled);
      if (fits)
        return size;
    }
  }

  const auto copied = min(name.size(), output.size());
  if (copied > 0)
    memcpy(output.data(), name.data(), copied);

  return copied;
}

} // namespace toy::debug
