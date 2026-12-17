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
  \file   text_style.hpp
  \brief  Text appearance selector of the terminal module.

  Defines \ref toy::terminal::TextStyle, the appearance a write call gives its text. Used by the terminal core,
  the free-function TTY API, and the platform screen backends.

  \note Included by terminal.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_TERMINAL_TEXT_STYLE_HPP_
#define INCLUDE_TERMINAL_TEXT_STYLE_HPP_

namespace toy::terminal {

/*!
  \enum  TextStyle
  \brief Appearance a write call gives the text it prints.

  Selects the backend encoding: ordinary text or error text. The backend decides how errors look, including color where
  the screen supports it.

  \sa \ref toy::terminal::Terminal
*/
enum class TextStyle : uint8_t {
  Normal, ///< Ordinary encoding: the backend's encodeCharacter().
  Error,  ///< Error encoding: the backend's encodeErrorCharacter().
};

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_TEXT_STYLE_HPP_
