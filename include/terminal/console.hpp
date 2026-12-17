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
  \file   console.hpp
  \brief  Free-function screen TTY API of the engine terminal module.

  Declares the free-function screen API over \ref toy::terminal::Terminal. The Mega Drive, Game Boy Advance and
  Nintendo DS backends define the functions; other targets leave them undefined at link time, and the template remains
  the portable core.
*/

#ifndef INCLUDE_TERMINAL_CONSOLE_HPP_
#define INCLUDE_TERMINAL_CONSOLE_HPP_

namespace toy::terminal {

/*!
  \brief Prepares the screen as a terminal and clears it.

  \post The screen is empty and the cursor is at the origin; a repeated call is equivalent to clearing the screen.

  \sa toy::terminal::write()
*/
void initialize() noexcept;

/*!
  \brief Prints \a text to the screen, interpreting the terminal control bytes.

  Handles \c '\\b', \c '\\n', \c '\\r', \c '\\t', and \c '\\v', wraps after the last column, and scrolls when the last
  row fills. Bytes \c 0x20..\c 0x7E render as glyphs, bytes at or above \c 0x80 render as \c '?', and other control
  bytes are dropped. The screen reflects the text when the call returns.

  \param text Bytes to print; need not be null-terminated.

  \pre initialize() has run; checked by assert_message in debug builds. A shipping build skips the check and draws
       into an unconfigured screen.
  \post The screen reflects \a text.

  \sa toy::terminal::initialize()
*/
void write(StringView text) noexcept;

/*!
  \brief Prints \a text to the screen in the error encoding.

  The backend's error encoding decides the appearance, including color where the screen supports it. Control-byte
  handling matches write().

  \param text Bytes to print; need not be null-terminated.

  \pre initialize() has run; checked by assert_message in debug builds. A shipping build skips the check and draws
       into an unconfigured screen.
  \post The screen reflects \a text in the error encoding.

  \sa toy::terminal::write()
*/
void writeError(StringView text) noexcept;

/*!
  \brief Prints \a text and a trailing newline to the screen in one upload.

  \param text    Bytes to print; need not be null-terminated.
  \param isError \c true selects the error encoding; \c false keeps the normal one.

  \pre initialize() has run; checked by assert_message in debug builds. A shipping build skips the check and draws
       into an unconfigured screen.
  \post The screen reflects \a text followed by a line advance.

  \sa toy::terminal::write()
*/
void writeLine(StringView text, bool isError) noexcept;

/*!
  \brief Sets the tab stop interval for subsequent write() calls.

  \param tabSize Columns between tab stops; \c 2 by default.

  \pre \a tabSize is above \c 0; checked by assert_message in debug builds. A shipping build keeps the previous
       interval when \a tabSize is \c 0.
  \post Tab stops sit at multiples of \a tabSize, clamped to the last column.

  \sa toy::terminal::write()
*/
void setTabSize(size_t tabSize) noexcept;

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_CONSOLE_HPP_
