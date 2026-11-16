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

#ifndef SAMPLES_SOKOBAN_TERMINAL_SCREEN_HPP_
#define SAMPLES_SOKOBAN_TERMINAL_SCREEN_HPP_

#include <array>
#include <cstddef>
#include <cstdint>

#include <core.hpp>

namespace terminal {

struct Size {
  int32_t columns;
  int32_t rows;
};

enum class EnterResult : uint8_t {
  ok,
  notATerminal,
  tooSmall,
  setupFailed,
};

struct ScreenCell {
  char32_t codepoint;
  uint8_t  color;
};

inline constexpr int32_t c_maxColumns = 240;
inline constexpr int32_t c_maxRows    = 80;

inline constexpr size_t c_outputBufferBytes = 32 * 1024;

Size querySize() noexcept;

// Порог входа задаёт вызывающий: у сокобана он вычисляется из раскладки текущего уровня.
EnterResult enter(int32_t minColumns, int32_t minRows) noexcept;
void        leave() noexcept;

// Навешивает sigaction на SIGWINCH; обработчик только выставляет флаг, всё остальное делает игровой цикл.
bool installResizeHandler() noexcept;

// true — с прошлого вызова приходил SIGWINCH; флаг сбрасывается.
bool consumeResizeFlag() noexcept;

// Пишет десятичное представление value в destination, возвращает число цифр; терминатор '\0' не добавляет.
size_t writeDecimal(char * destination, uint32_t value) noexcept;

class Screen {
public:
  Screen() noexcept = default;

  Screen(const Screen &)             = delete;
  Screen & operator=(const Screen &) = delete;
  Screen(Screen &&)                  = delete;
  Screen & operator=(Screen &&)      = delete;

  ~Screen() noexcept = default;

  void    resize(int32_t columns, int32_t rows) noexcept;
  int32_t columns() const noexcept;
  int32_t rows() const noexcept;
  void    clear(char32_t codepoint, uint8_t color) noexcept;
  void    put(int32_t column, int32_t row, char32_t codepoint, uint8_t color) noexcept;
  void    putText(int32_t column, int32_t row, toy::StringView text, uint8_t color) noexcept;
  void    present() noexcept;

private:
  using cell_buffer_type = std::array<std::array<ScreenCell, c_maxColumns>, c_maxRows>;

  void appendOutput(size_t & length, const char * bytes, size_t count) noexcept;
  void flushOutput(size_t & length) noexcept;
  void appendCursor(size_t & length, int32_t row, int32_t column) noexcept;
  void appendColor(size_t & length, uint8_t color) noexcept;
  void appendGlyph(size_t & length, char32_t codepoint) noexcept;

  std::array<cell_buffer_type, 2>       _buffers{};
  std::array<char, c_outputBufferBytes> _output{};
  int32_t                               _columns = 0;
  int32_t                               _rows    = 0;
  uint8_t                               _current = 0;
};

void drawBox(Screen & screen, int32_t column, int32_t row, int32_t columns, int32_t rows, uint8_t color) noexcept;
void drawSeparator(Screen & screen, int32_t column, int32_t row, int32_t columns, uint8_t color) noexcept;

} // namespace terminal

#endif // SAMPLES_SOKOBAN_TERMINAL_SCREEN_HPP_
