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
  \file   color.test.cpp
  \brief  Unit tests for the \ref toy::terminal::Color basic palette.
*/

#include <type_traits>
#include <utility>

#include "terminal.hpp"
#include "toy_test.hpp"

TEST_CASE("terminal/color/values_and_defaults") {
  static_assert(std::to_underlying(toy::terminal::Color::Black) == 0, "Color::Black must keep the value 0");
  static_assert(std::to_underlying(toy::terminal::Color::Red) == 1, "Color::Red must keep the value 1");
  static_assert(std::to_underlying(toy::terminal::Color::Green) == 2, "Color::Green must keep the value 2");
  static_assert(std::to_underlying(toy::terminal::Color::Yellow) == 3, "Color::Yellow must keep the value 3");
  static_assert(std::to_underlying(toy::terminal::Color::Blue) == 4, "Color::Blue must keep the value 4");
  static_assert(std::to_underlying(toy::terminal::Color::Magenta) == 5, "Color::Magenta must keep the value 5");
  static_assert(std::to_underlying(toy::terminal::Color::Cyan) == 6, "Color::Cyan must keep the value 6");
  static_assert(std::to_underlying(toy::terminal::Color::White) == 7, "Color::White must keep the value 7");

  static_assert(toy::terminal::defaultTextColor == toy::terminal::Color::White, "the default text color must be white");
  static_assert(toy::terminal::defaultBackgroundColor == toy::terminal::Color::Black,
                "the default background color must be black");

  static_assert(std::is_trivially_copyable_v<toy::terminal::Color>, "the palette entry must copy as bytes");
}
