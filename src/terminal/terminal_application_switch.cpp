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
  \file   terminal_application_switch.cpp
  \brief  Implementations of the toy::application::TerminalApplication system-console calls for Nintendo Switch.
*/

#include <switch.h>

#include "application.hpp"

namespace toy::application {

bool TerminalApplication::initializeSystemTerminal() noexcept {
  auto * const console = ::consoleInit(nullptr);
  if (console == nullptr || !console->consoleInitialised)
    return false;

  ::consoleDebugInit(debugDevice_CONSOLE);
  return true;
}

void TerminalApplication::writeToSystemTerminal(StringView text, bool isError, bool newLine) noexcept {
  if (text.empty() && !newLine)
    return;

  FILE * const stream = isError ? stderr : stdout;

  if (isError)
    ::fputs(CONSOLE_RED, stream);

  if (!text.empty())
    ::fwrite(text.data(), 1, text.size(), stream);

  if (newLine)
    ::fputc('\n', stream);

  if (isError)
    ::fputs(CONSOLE_RESET, stream);
}

// appletMainLoop() ends when the applet asks the app to exit; exit(0) keeps [[noreturn]] honest (OGC precedent).
void TerminalApplication::idleSystemTerminal() noexcept {
  while (::appletMainLoop())
    ::consoleUpdate(nullptr);

  ::consoleExit(nullptr);
  ::exit(0);
}

} // namespace toy::application
