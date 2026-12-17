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
  \file   terminal.inl
  \brief  Inline implementations for \ref toy::terminal::Terminal initialize, write, and the cursor helpers.

  \note Included by terminal.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_TERMINAL_TERMINAL_INL_
#define INCLUDE_TERMINAL_TERMINAL_INL_

namespace toy::terminal {

template <TerminalBackend Backend>
void Terminal<Backend>::initialize() noexcept {
  _cursorX = 0;
  _cursorY = 0;

  Backend::initialize();

  assert_message(Backend::columns > 0 && Backend::rows > 0,
                 "terminal::initialize: active columns and rows must be positive");
  assert_message(Backend::columns <= Backend::capacityColumns && Backend::rows <= Backend::capacityRows,
                 "terminal::initialize: active geometry must fit the buffer capacity");

  // The blank cell may depend on the backend setup, so fill after initialize().
  std::ranges::fill(_buffer, Backend::blankCell());

  _initialized = true;
}

template <TerminalBackend Backend>
size_t Terminal<Backend>::columns() noexcept {
  return Backend::columns;
}

template <TerminalBackend Backend>
size_t Terminal<Backend>::rows() noexcept {
  return Backend::rows;
}

template <TerminalBackend Backend>
void Terminal<Backend>::setTabSize(size_t tabSize) noexcept {
  assert_message(tabSize > 0, "terminal::setTabSize: tab size must be positive");

  if (tabSize == 0)
    return;

  _tabSize = tabSize;
}

template <TerminalBackend Backend>
void Terminal<Backend>::write(StringView text) noexcept {
  writeText(text, TextStyle::Normal);
  upload();
}

template <TerminalBackend Backend>
void Terminal<Backend>::writeError(StringView text) noexcept {
  writeText(text, TextStyle::Error);
  upload();
}

template <TerminalBackend Backend>
void Terminal<Backend>::writeLine(StringView text, TextStyle style) noexcept {
  writeText(text, style);
  writeText(StringView{"\n"}, style);
  upload();
}

template <TerminalBackend Backend>
void Terminal<Backend>::writeText(StringView text, TextStyle style) noexcept {
  assert_message(_initialized, "terminal::write: initialize() has not run");

  for (size_t index = 0; index < text.size(); ++index) {
    const auto character = static_cast<unsigned char>(text[index]);

    if (character == '\b')
      _cursorX = _cursorX > 0 ? _cursorX - 1 : 0;
    else if (character == '\n') {
      _cursorX = 0;
      lineAdvance();
    } else if (character == '\r')
      _cursorX = 0;
    else if (character == '\t') {
      // The early clamp protects the distance arithmetic from size_t underflow.
      const size_t last = Backend::columns - 1;
      if (_cursorX >= last)
        _cursorX = last;
      else {
        const size_t distance = _tabSize - _cursorX % _tabSize;
        _cursorX              = distance > last - _cursorX ? last : _cursorX + distance;
      }
    } else if (character == '\v')
      lineAdvance();
    else if (character >= 0x80)
      writeCharacter(style == TextStyle::Error ? Backend::encodeErrorCharacter('?') : Backend::encodeCharacter('?'));
    else if (character >= 0x20 && character <= 0x7E)
      writeCharacter(style == TextStyle::Error ? Backend::encodeErrorCharacter(static_cast<char>(character))
                                               : Backend::encodeCharacter(static_cast<char>(character)));
    // Control bytes the terminal does not handle are dropped.
  }
}

template <TerminalBackend Backend>
void Terminal<Backend>::upload() noexcept {
  Backend::upload(span<const Cell>(_buffer, Backend::rows * Backend::columns));
}

template <TerminalBackend Backend>
void Terminal<Backend>::writeCharacter(Cell cell) noexcept {
  if (_cursorX == Backend::columns) {
    _cursorX = 0;
    lineAdvance();
  }

  _buffer[_cursorY * Backend::columns + _cursorX] = cell;
  ++_cursorX;
}

template <TerminalBackend Backend>
void Terminal<Backend>::lineAdvance() noexcept {
  ++_cursorY;

  if (_cursorY == Backend::rows) {
    std::memmove(_buffer, _buffer + Backend::columns, (Backend::rows - 1) * Backend::columns * sizeof(Cell));
    std::ranges::fill(_buffer + (Backend::rows - 1) * Backend::columns, _buffer + Backend::rows * Backend::columns,
                      Backend::blankCell());
    _cursorY = Backend::rows - 1;
  }
}

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_TERMINAL_INL_
