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
  \file   application_tty.cpp
  \brief  Implementation of the system-console calls of \ref toy::terminal::Application for the tile-screen terminals.

  Shared by the Sega Mega Drive, Nintendo Game Boy Advance, and Nintendo DS targets, whose terminal output goes through
  the tty free functions.
*/

#include "terminal.hpp"

namespace toy::terminal {

bool Application::initializeSystemTerminal() noexcept {
  terminal::initialize();

  return true;
}

void Application::writeToSystemTerminal(StringView text, bool isError, bool newLine) noexcept {
  if (text.empty() && !newLine)
    return;

  if (newLine)
    terminal::writeLine(text, isError ? TextStyle::Error : TextStyle::Normal);
  else if (isError)
    terminal::writeError(text);
  else
    terminal::write(text);
}

} // namespace toy::terminal
