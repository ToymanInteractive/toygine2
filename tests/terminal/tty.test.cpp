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
  \file   tty.test.cpp
  \brief  Unit tests for the signatures of the free-function screen TTY API.
*/

#include "terminal.hpp"
#include "toy_test.hpp"

namespace toy::terminal {

namespace {

using InitializeFunction = void (*)() noexcept;
using WriteFunction      = void      (*)(StringView) noexcept;
using WriteLineFunction  = void  (*)(StringView, TextStyle) noexcept;
using SetTabSizeFunction = void (*)(size_t) noexcept;

} // namespace

// The free functions keep their non-throwing signatures, and writeLine() selects the encoding with TextStyle.
TEST_CASE("terminal/tty/signatures") {
  static_assert(std::is_same_v<decltype(&toy::terminal::initialize), InitializeFunction>,
                "initialize() must take no arguments and be non-throwing");
  static_assert(std::is_same_v<decltype(&toy::terminal::write), WriteFunction>,
                "write() must take a StringView and be non-throwing");
  static_assert(std::is_same_v<decltype(&toy::terminal::writeError), WriteFunction>,
                "writeError() must take a StringView and be non-throwing");
  static_assert(std::is_same_v<decltype(&toy::terminal::writeLine), WriteLineFunction>,
                "writeLine() must take a StringView and a TextStyle and be non-throwing");
  static_assert(std::is_same_v<decltype(&toy::terminal::setTabSize), SetTabSizeFunction>,
                "setTabSize() must take a size_t and be non-throwing");
  static_assert(!std::is_convertible_v<bool, TextStyle>,
                "writeLine() must select the encoding with TextStyle, not a bare bool");
}

} // namespace toy::terminal
