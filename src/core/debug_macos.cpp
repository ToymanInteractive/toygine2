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
  \brief  Definitions for \ref toy::debug over \c sysctl, \c stderr, \c backtrace(), \c dladdr(), \c __cxa_demangle().
*/

#include "core.hpp"

namespace toy::debug {

namespace {

/// Maximum number of frames one capture records.
constexpr size_t stackFrameCapacity = 128;

/// API-internal frames skipped by each capture: the public function that calls \c backtrace().
constexpr size_t hiddenStackFrames = 1;

/*!
  \brief Copies \a text into \a destination, cut to the destination capacity.

  \param destination  String that receives the characters.
  \param text         Characters to copy.
*/
void copyTruncated(FixedString<256> & destination, StringView text) noexcept {
  const size_t count = min(text.size(), destination.capacity());

  destination.resize_and_overwrite(count, [&text](char * out, size_t length) {
    if (length > 0)
      memcpy(out, text.data(), length);

    return length;
  });
}

/*!
  \brief Takes the file name from an image path.

  \param path  Image path reported by the dynamic linker.

  \return Characters after the last \c '/', or all of \a path when there is no slash.
*/
StringView imageFileName(StringView path) noexcept {
  if (const size_t slash = path.rfind('/'); slash != StringView::npos)
    path.remove_prefix(slash + 1);

  return path;
}

/*!
  \brief Returns \a name in source form when it demangles, otherwise its linker spelling, cut to capacity.

  \param name  Symbol name the linker emitted.

  \return The demangled name, or \a name cut to 255 bytes.
*/
FixedString<256> demangleName(StringView name) noexcept {
  FixedString<256> result;
  copyTruncated(result, name);

  if (name.starts_with("_Z")) {
    size_t length = 0;
    int    status = 0;
    // The runtime aborts on a short caller buffer, so it allocates and this call frees.
    if (char * demangled = abi::__cxa_demangle(name.c_str(), nullptr, &length, &status); demangled != nullptr) {
      if (const StringView text{demangled}; text.size() <= result.capacity())
        copyTruncated(result, text);

      std::free(demangled);
    }
  }

  return result;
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
    copyTruncated(symbol.image, imageFileName(StringView{info.dli_fname}));

  symbol.offset = static_cast<size_t>(bit_cast<uintptr_t>(callSite) - bit_cast<uintptr_t>(start));

  return symbol;
}

} // namespace toy::debug
