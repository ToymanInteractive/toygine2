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
  \file   terminal_application.inl
  \brief  Inline implementations for \ref toy::terminal::TerminalApplication construction and terminal output.

  \note Included by terminal.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_TERMINAL_TERMINAL_APPLICATION_INL_
#define INCLUDE_TERMINAL_TERMINAL_APPLICATION_INL_

namespace toy::terminal {

void TerminalApplication::writeOutput(const StringLike auto & text) noexcept {
  writeToSystemTerminal(text, false, false);
}

void TerminalApplication::writeOutputLine(const StringLike auto & text) noexcept {
  writeToSystemTerminal(text, false, true);
}

void TerminalApplication::writeError(const StringLike auto & text) noexcept {
  writeToSystemTerminal(text, true, false);
}

void TerminalApplication::writeErrorLine(const StringLike auto & text) noexcept {
  writeToSystemTerminal(text, true, true);
}

constexpr bool TerminalApplication::supportsUtf8() noexcept {
  return toy::platform::detail::terminalSupportsUtf8;
}

constexpr TerminalApplication::TerminalApplication(const application::Version & version) noexcept
  : BaseApplication(version) {}

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_TERMINAL_APPLICATION_INL_
