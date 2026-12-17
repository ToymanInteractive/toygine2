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
  \file   terminal_application_wii_u.cpp
  \brief  Implementations of the toy::application::TerminalApplication system-console calls for Nintendo Wii U.
*/

#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <whb/proc.h>

#include "application.hpp"

namespace toy::application {

bool TerminalApplication::initializeSystemTerminal() noexcept {
  ::WHBProcInit();
  // WHBLogConsoleInit() returns FALSE even on success, so the return is ignored.
  ::WHBLogConsoleInit();

  return true;
}

void TerminalApplication::writeToSystemTerminal(StringView text, [[maybe_unused]] bool isError, bool newLine) noexcept {
  if (text.empty() && !newLine)
    return;

  if (!text.empty())
    ::WHBLogWrite(text.data());

  if (newLine)
    ::WHBLogWrite("\n");

  ::WHBLogConsoleDraw();
}

void TerminalApplication::idleSystemTerminal() noexcept {
  while (::WHBProcIsRunning()) {
    ::WHBLogConsoleDraw();
    ::OSSleepTicks(OSMillisecondsToTicks(100));
  }

  ::WHBLogConsoleFree();
  ::WHBProcShutdown();
  ::exit(0);
}

} // namespace toy::application
