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
  \file   color.hpp
  \brief  Basic palette of the terminal module.

  Defines \ref toy::terminal::Color, the eight colors every screen backend registers in its palette, and the default
  text and background colors initialize() applies. Used wherever a terminal call selects the color of text or of the
  screen backdrop.

  \note Included by terminal.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_TERMINAL_COLOR_HPP_
#define INCLUDE_TERMINAL_COLOR_HPP_

namespace toy::terminal {

/*!
  \enum  Color
  \brief One of the eight colors the screen backends register in their palettes.

  Names the classic text-console palette: the primaries, their complements, and the two extremes. A color selects a
  palette entry, never an arbitrary RGB value; the exact rendering is the backend's.

  \note The values are contract wherever a color is stored or transmitted: never renumbered, never reused.

  \sa toy::terminal::Terminal::setTextColor(), toy::terminal::Terminal::setBackgroundColor()
*/
enum class Color : uint8_t {
  Black   = 0, ///< Darkest end of the palette.
  Red     = 1, ///< Primary red.
  Green   = 2, ///< Primary green.
  Yellow  = 3, ///< Red and green combined.
  Blue    = 4, ///< Primary blue.
  Magenta = 5, ///< Red and blue combined.
  Cyan    = 6, ///< Green and blue combined.
  White   = 7, ///< Brightest end of the palette.
};

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_COLOR_HPP_
