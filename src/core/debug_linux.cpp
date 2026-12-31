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
  \file   debug_linux.cpp
  \brief  Definitions for \ref toy::debug over \c /proc/self/status, \c backtrace(), \c dladdr(), \c __cxa_demangle().
*/

#include "core.hpp"
#include "core/detail/debug_utils.hpp"
#include "core/detail/tracer_pid_parser.hpp"

namespace toy::debug {

namespace {

/// Maximum number of frames one capture records.
constexpr size_t stackFrameCapacity = 128;

/// API-internal frames skipped by each capture: the public function that calls \c backtrace().
constexpr size_t hiddenStackFrames = 1;

/*!
  \brief Returns \a name in source form when it demangles, otherwise its linker spelling, cut to capacity.

  \param name  Symbol name the linker emitted.

  \return The demangled name when demangling succeeds, otherwise \a name; cut to 255 bytes.
*/
FixedString<256> demangleName(StringView name) noexcept {
  FixedString<256> result;
  detail::copyTruncated(result, name);

  if (name.starts_with("_Z")) {
    size_t length = 0;
    int    status = 0;
    // The runtime aborts on a short caller buffer, so it allocates and this call frees.
    if (char * demangled = abi::__cxa_demangle(name.c_str(), nullptr, &length, &status); demangled != nullptr) {
      detail::copyTruncated(result, StringView{demangled});

      std::free(demangled);
    }
  }

  return result;
}

/*!
  \brief Reports whether the \c TracerPid field in the status text from a descriptor is positive.

  Reads the descriptor in chunks and stops once the parser settles the field or the input ends.

  \param fd  Open descriptor of \c /proc/self/status; the call leaves it open.

  \return \c true when the field carries a positive decimal value, \c false when it is zero, missing, malformed, or
          the read fails.
*/
bool tracerPidIsPositive(int fd) noexcept {
  array<char, 4096>       buffer{};
  detail::TracerPidParser parser;

  for (;;) {
    using enum toy::detail::TracerPidStatus;
    const auto count = read(fd, buffer.data(), buffer.size());
    if (count < 0) {
      if (errno == EINTR)
        continue;

      return false;
    } else if (count == 0)
      return parser.finish() == traced;

    const auto status = parser.feed(span<const char>{buffer.data(), static_cast<size_t>(count)});
    if (status != pending)
      return status == traced;
  }
}

} // namespace

bool isDebuggerPresent() noexcept {
  const int fd = open("/proc/self/status", O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return false;

  const bool traced = tracerPidIsPositive(fd);
  close(fd);
  return traced;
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

[[gnu::noinline]] std::optional<StackFrame> topStackFrame(size_t skip) noexcept {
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

[[gnu::noinline]] std::optional<StackFrame> nextStackFrame(const StackFrame & frame) noexcept {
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

std::optional<StackSymbol> resolve(const StackFrame & frame) noexcept {
  const auto   address  = static_cast<const char *>(frame.returnAddress);
  // Step back one byte: a return address can sit just past the calling function.
  const char * callSite = address == nullptr ? nullptr : address - 1;

  Dl_info info{};
  if (dladdr(callSite, &info) == 0)
    return std::nullopt;

  StackSymbol  symbol{.name = {}, .image = {}, .imageBase = info.dli_fbase, .offset = 0};
  const char * start = static_cast<const char *>(info.dli_fbase);
  if (info.dli_sname != nullptr) {
    symbol.name = demangleName(StringView{info.dli_sname});
    start       = static_cast<const char *>(info.dli_saddr);
  }
  if (info.dli_fname != nullptr)
    detail::copyTruncated(symbol.image, detail::imageFileName(StringView{info.dli_fname}));

  symbol.offset = static_cast<size_t>(bit_cast<uintptr_t>(callSite) - bit_cast<uintptr_t>(start));

  return symbol;
}

} // namespace toy::debug
