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
  \file   tty.hpp
  \brief  Free-function screen TTY API of the engine terminal module.

  The free functions initialize(), write(), writeError(), writeLine(), and setTabSize() forward to one default
  \ref toy::terminal::Terminal instance per target. The Mega Drive, Game Boy Advance, and Nintendo DS backends define
  them; other targets leave them undefined at link time.

  \note Included by terminal.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_TERMINAL_TTY_HPP_
#define INCLUDE_TERMINAL_TTY_HPP_

namespace toy::terminal {

/*!
  \brief Prepares the default terminal screen and clears it.

  Same contract as toy::terminal::Terminal::initialize(), applied to the default instance.

  \sa toy::terminal::write()
*/
void initialize() noexcept;

/*!
  \brief Prints \a text to the default terminal screen, interpreting the terminal control bytes.

  Same contract as toy::terminal::Terminal::write(), applied to the default instance.

  \param text Bytes to print; need not be null-terminated.

  \sa toy::terminal::initialize(), toy::terminal::writeError()
*/
void write(StringView text) noexcept;

/*!
  \brief Prints \a text to the default terminal screen in the error encoding.

  Same contract as toy::terminal::Terminal::writeError(), applied to the default instance.

  \param text Bytes to print; need not be null-terminated.

  \sa toy::terminal::write()
*/
void writeError(StringView text) noexcept;

/*!
  \brief Prints \a text and a trailing newline to the default terminal screen in one upload.

  Same contract as toy::terminal::Terminal::writeLine(), applied to the default instance.

  \param text  Bytes to print; need not be null-terminated.
  \param style Appearance of the text; \ref toy::terminal::TextStyle::Error selects the error encoding.

  \sa toy::terminal::write()
*/
void writeLine(StringView text, TextStyle style) noexcept;

/*!
  \brief Sets the tab stop interval of the default terminal for subsequent write() calls.

  Same contract as toy::terminal::Terminal::setTabSize(), applied to the default instance.

  \param tabSize Columns between tab stops; \c 2 by default.

  \sa toy::terminal::write()
*/
void setTabSize(size_t tabSize) noexcept;

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_TTY_HPP_
