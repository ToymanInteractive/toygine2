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
  \file   debug_app.cpp
  \brief  Debug API sample: debugger detection, debug channel output, stack walk, and breakpoint.

  Reports whether a debugger is attached, writes a line with toy::debug::write(), and walks the call stack with
  toy::debug::topStackFrame() and toy::debug::nextStackFrame(). With \c TOYGINE_DEBUG defined and a debugger attached,
  it also calls toy::debug::debugBreak(). IMPLEMENT_TERMINAL_APP supplies the entry point on every target.
*/

#include "toygine.hpp"

class DebugApp final : public toy::terminal::Application {
public:
  constexpr explicit DebugApp(const toy::application::Version & version) noexcept
    : Application(version) {}

private:
  bool runInternal() noexcept override;
};

bool DebugApp::runInternal() noexcept {
  const bool debuggerPresent = toy::debug::isDebuggerPresent();

  writeOutputLine(toy::StringView{"Debug API sample"});
  writeOutputLine(toy::StringView{""});
  writeOutputLine(toy::format<64>("Debugger attached: {}", debuggerPresent));

  toy::debug::write(toy::StringView{"Line from toy::debug::write()"});
  writeOutputLine(toy::StringView{"Debug channel write() call issued"});

  writeOutputLine(toy::StringView{"Stack frames:"});
  if (const auto top = toy::debug::topStackFrame()) {
    auto frame = *top;
    for (;;) {
      writeOutputLine(toy::format<64>("  #{} return address {}", frame.index, frame.returnAddress));

      const auto next = toy::debug::nextStackFrame(frame);
      if (!next)
        break;
      frame = *next;
    }
  } else {
    writeOutputLine(toy::StringView{"  no frames captured"});
  }

#ifdef TOYGINE_DEBUG
  if (debuggerPresent) {
    writeOutputLine(toy::StringView{"Calling toy::debug::debugBreak(); continue in the debugger to resume"});
    toy::debug::debugBreak();
    writeOutputLine(toy::StringView{"Resumed after toy::debug::debugBreak()"});
  } else {
    writeOutputLine(toy::StringView{"Skipped toy::debug::debugBreak(): run under a debugger to hit it"});
  }
#else
  writeOutputLine(toy::StringView{"Shipping build: toy::debug::debugBreak() is not available"});
#endif

  return true;
}

IMPLEMENT_TERMINAL_APP(DebugApp)
