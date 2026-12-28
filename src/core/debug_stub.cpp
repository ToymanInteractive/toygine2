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
  \file   debug_stub.cpp
  \brief  No-op definitions for the \ref toy::debug functions on targets without a debug backend.
*/

#include "core.hpp"

namespace toy::debug {

bool isDebuggerPresent() noexcept {
  return false;
}

void write(StringView) noexcept {}

std::optional<StackFrame> topStackFrame(size_t) noexcept {
  return std::nullopt;
}

std::optional<StackFrame> nextStackFrame(const StackFrame &) noexcept {
  return std::nullopt;
}

std::optional<StringView> functionName(const StackFrame &) noexcept {
  return std::nullopt;
}

size_t demangle(StringView name, span<char> output) noexcept {
  const auto copied = min(name.size(), output.size());
  if (copied > 0)
    memmove(output.data(), name.data(), copied);

  return copied;
}

} // namespace toy::debug
