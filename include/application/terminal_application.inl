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
  \brief  Inline implementations for \ref toy::application::TerminalApplication construction and console output.

  \note Included by application.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_APPLICATION_TERMINAL_APPLICATION_INL_
#define INCLUDE_APPLICATION_TERMINAL_APPLICATION_INL_

namespace toy::application {

void TerminalApplication::writeOutput(const StringLike auto & text) noexcept {
  writeToSystemConsole(text, false, false);
}

void TerminalApplication::writeOutputLine(const StringLike auto & text) noexcept {
  writeToSystemConsole(text, false, true);
}

void TerminalApplication::writeError(const StringLike auto & text) noexcept {
  writeToSystemConsole(text, true, false);
}

void TerminalApplication::writeErrorLine(const StringLike auto & text) noexcept {
  writeToSystemConsole(text, true, true);
}

constexpr bool TerminalApplication::supportsUtf8() noexcept {
  return toy::platform::detail::consoleSupportsUtf8;
}

constexpr TerminalApplication::TerminalApplication(const Version & version) noexcept
  : BaseApplication(version) {}

} // namespace toy::application

#endif // INCLUDE_APPLICATION_TERMINAL_APPLICATION_INL_
