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

  Reports whether a debugger is attached, writes a line with toy::debug::write(), and walks the call stack, printing
  each frame resolved through toy::debug::resolve(). A resolved frame prints its return address, image file name, and
  image load address for offline symbolication with a dSYM or debug info; a named frame also prints the symbol name
  and the offset from its start. A frame the lookup cannot resolve prints only its return address. With
  \c TOYGINE_DEBUG defined and a debugger attached, it also expands \c TOYGINE_DEBUG_BREAK(). IMPLEMENT_TERMINAL_APP
  supplies the entry point on every target.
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
  bool captured = false;
  for (auto frame = toy::debug::topStackFrame(); frame; frame = toy::debug::nextStackFrame(*frame)) {
    captured          = true;
    const auto symbol = toy::debug::resolve(*frame);
    if (!symbol)
      writeOutputLine(toy::format<256>("  #{} {}", frame->index, frame->returnAddress));
    else if (symbol->name.empty())
      writeOutputLine(toy::format<1024>("  #{} {} in {} (load {})", frame->index, frame->returnAddress, symbol->image,
                                        symbol->imageBase));
    else
      writeOutputLine(toy::format<1024>("  #{} {} in {} (load {}) {} +{}", frame->index, frame->returnAddress,
                                        symbol->image, symbol->imageBase, symbol->name, symbol->offset));
  }
  if (!captured)
    writeOutputLine(toy::StringView{"  no frames captured"});

#ifdef TOYGINE_DEBUG
  if (debuggerPresent) {
    writeOutputLine(toy::StringView{"Calling TOYGINE_DEBUG_BREAK(); continue in the debugger to resume"});
    TOYGINE_DEBUG_BREAK();
    writeOutputLine(toy::StringView{"Resumed after TOYGINE_DEBUG_BREAK()"});
  } else {
    writeOutputLine(toy::StringView{"Skipped TOYGINE_DEBUG_BREAK(): run under a debugger to hit it"});
  }
#else
  writeOutputLine(toy::StringView{"Shipping build: TOYGINE_DEBUG_BREAK() is not available"});
#endif

  return true;
}

IMPLEMENT_TERMINAL_APP(DebugApp)
