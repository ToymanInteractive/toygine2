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

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "terminal_screen.hpp"

namespace terminal {

static_assert(sizeof(ScreenCell) == 8, "cell must hold a codepoint and an xterm-256 index in 8 bytes");
static_assert(c_maxColumns == 240 && c_maxRows == 80, "frame buffer capacity is fixed by the spec");
static_assert(c_outputBufferBytes == 32 * 1024, "output buffer capacity is fixed by the spec");
static_assert(sizeof(Screen)
                >= 2 * static_cast<size_t>(c_maxRows) * static_cast<size_t>(c_maxColumns) * sizeof(ScreenCell),
              "both frame buffers belong to the Screen object, so the object goes to static storage, not the stack");

namespace {

constexpr ScreenCell c_invalidCell{U'\0', 0};

constexpr char32_t c_replacementCodepoint = U'\uFFFD';

constexpr uint8_t c_utf8LeadMasks[5] = {0x00, 0x7F, 0x1F, 0x0F, 0x07};

// Недопустимый глиф заменяется видимым: иначе ячейка-метка {U+0000, 0} стала бы достижимой через
// put и клетка пропала бы из перерисовки, а управляющий байт сдвинул бы курсор мимо учёта экрана.
char32_t printableCodepoint(char32_t codepoint) noexcept {
  const bool control   = codepoint < 0x20 || (codepoint >= 0x7F && codepoint <= 0x9F);
  const bool surrogate = codepoint >= 0xD800 && codepoint <= 0xDFFF;

  return (control || surrogate || codepoint > 0x10FFFF) ? c_replacementCodepoint : codepoint;
}

size_t utf8SequenceLength(uint8_t lead) noexcept {
  if (lead < 0x80)
    return 1;
  if ((lead & 0xE0) == 0xC0)
    return 2;
  if ((lead & 0xF0) == 0xE0)
    return 3;
  if ((lead & 0xF8) == 0xF0)
    return 4;
  return 1;
}

char32_t decodeUtf8(const char * sequence, size_t length) noexcept {
  char32_t codepoint = static_cast<uint8_t>(sequence[0]) & c_utf8LeadMasks[length];
  for (size_t i = 1; i < length; ++i)
    codepoint = (codepoint << 6) | (static_cast<uint8_t>(sequence[i]) & 0x3F);

  return codepoint;
}

size_t encodeUtf8(char * destination, char32_t codepoint) noexcept {
  if (codepoint < 0x80) {
    destination[0] = static_cast<char>(codepoint);
    return 1;
  }
  if (codepoint < 0x800) {
    destination[0] = static_cast<char>(0xC0 | (codepoint >> 6));
    destination[1] = static_cast<char>(0x80 | (codepoint & 0x3F));
    return 2;
  }
  if (codepoint < 0x10000) {
    destination[0] = static_cast<char>(0xE0 | (codepoint >> 12));
    destination[1] = static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
    destination[2] = static_cast<char>(0x80 | (codepoint & 0x3F));
    return 3;
  }

  destination[0] = static_cast<char>(0xF0 | (codepoint >> 18));
  destination[1] = static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F));
  destination[2] = static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
  destination[3] = static_cast<char>(0x80 | (codepoint & 0x3F));
  return 4;
}

bool differs(const ScreenCell & left, const ScreenCell & right) noexcept {
  return left.codepoint != right.codepoint || left.color != right.color;
}

termios savedTermios{};
Size    originalSize{0, 0};
bool    insideAlternateScreen = false;

std::atomic_flag resizePending = ATOMIC_FLAG_INIT;

constexpr char c_enterSequence[] = "\x1b[?1049h\x1b[?25l";
constexpr char c_leaveSequence[] = "\x1b[0m\x1b[?25h\x1b[?1049l";

// write() вправе вернуть меньше запрошенного, а пойманный сигнал без SA_RESTART прерывает его с
// EINTR; потерянный хвост рассинхронизировал бы дифференциальную перерисовку до следующего resize.
void writeAll(const char * bytes, size_t length) noexcept {
  size_t offset = 0;
  while (offset < length) {
    const ssize_t written = write(STDOUT_FILENO, bytes + offset, length - offset);
    if (written > 0)
      offset += static_cast<size_t>(written);
    else if (written < 0 && errno == EINTR)
      continue;
    else
      return;
  }
}

void restoreTerminalAndReraise(int signalNumber) noexcept {
  leave();

  struct sigaction defaultAction{};
  defaultAction.sa_handler = SIG_DFL;
  const int restored       = sigaction(signalNumber, &defaultAction, nullptr);
  static_cast<void>(restored);

  std::raise(signalNumber);
}

bool installTerminationHandlers() noexcept {
  struct sigaction action{};
  action.sa_handler = restoreTerminalAndReraise;
  sigemptyset(&action.sa_mask);
  action.sa_flags = 0;

  return sigaction(SIGINT, &action, nullptr) == 0 && sigaction(SIGTERM, &action, nullptr) == 0
         && sigaction(SIGHUP, &action, nullptr) == 0;
}

// Единственное действие в обработчике: выставить флаг. Всё остальное делает цикл по consumeResizeFlag.
void markResize(int) noexcept {
  resizePending.test_and_set(std::memory_order_relaxed);
}

} // namespace

bool installResizeHandler() noexcept {
  struct sigaction action{};
  action.sa_handler = markResize;
  sigemptyset(&action.sa_mask);
  action.sa_flags = 0; // без SA_RESTART: poll вернёт EINTR, а waitForInput уже пересчитывает остаток

  return sigaction(SIGWINCH, &action, nullptr) == 0;
}

bool consumeResizeFlag() noexcept {
  if (!resizePending.test_and_set(std::memory_order_relaxed))
    return false;
  resizePending.clear(std::memory_order_relaxed);
  return true;
}

Size querySize() noexcept {
  winsize windowSize{};
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &windowSize) != 0)
    return {0, 0};

  return {windowSize.ws_col, windowSize.ws_row};
}

EnterResult enter(int32_t minColumns, int32_t minRows) noexcept {
  if (isatty(STDIN_FILENO) == 0 || isatty(STDOUT_FILENO) == 0)
    return EnterResult::notATerminal;

  const Size size = querySize();
  if (size.columns < minColumns || size.rows < minRows || size.columns > c_maxColumns || size.rows > c_maxRows)
    return EnterResult::tooSmall;

  if (tcgetattr(STDIN_FILENO, &savedTermios) != 0)
    return EnterResult::setupFailed;

  if (!installTerminationHandlers())
    return EnterResult::setupFailed;

  termios rawMode = savedTermios;
  cfmakeraw(&rawMode);
  if (tcsetattr(STDIN_FILENO, TCSANOW, &rawMode) != 0)
    return EnterResult::setupFailed;

  originalSize = size;
  writeAll(c_enterSequence, sizeof(c_enterSequence) - 1);
  insideAlternateScreen = true;
  return EnterResult::ok;
}

void leave() noexcept {
  if (!insideAlternateScreen)
    return;

  writeAll(c_leaveSequence, sizeof(c_leaveSequence) - 1);

  const int restored = tcsetattr(STDIN_FILENO, TCSANOW, &savedTermios);
  static_cast<void>(restored);
  insideAlternateScreen = false;
}

void Screen::resize(int32_t columns, int32_t rows) noexcept {
  assert_message(columns >= 0 && rows >= 0, "terminal size cannot be negative");

  // Ёмкость буферов — потолок: больший терминал рисуется в угол ёмкости, а не рвёт утверждение.
  const int32_t fittedColumns = std::clamp(columns, 0, c_maxColumns);
  const int32_t fittedRows    = std::clamp(rows, 0, c_maxRows);
  if (fittedColumns == _columns && fittedRows == _rows)
    return;

  _columns = fittedColumns;
  _rows    = fittedRows;
  // Содержимое терминала после смены размера неизвестно, поэтому оба буфера приводятся к метке.
  for (cell_buffer_type & buffer : _buffers)
    for (std::array<ScreenCell, c_maxColumns> & bufferRow : buffer)
      bufferRow.fill(c_invalidCell);
}

int32_t Screen::columns() const noexcept {
  return _columns;
}

int32_t Screen::rows() const noexcept {
  return _rows;
}

void Screen::clear(char32_t codepoint, uint8_t color) noexcept {
  const ScreenCell   cell{printableCodepoint(codepoint), color};
  cell_buffer_type & buffer = _buffers[_current];

  for (size_t row = 0; row < static_cast<size_t>(_rows); ++row)
    for (size_t column = 0; column < static_cast<size_t>(_columns); ++column)
      buffer[row][column] = cell;
}

void Screen::put(int32_t column, int32_t row, char32_t codepoint, uint8_t color) noexcept {
  if (column < 0 || row < 0 || column >= _columns || row >= _rows)
    return;

  const ScreenCell cell{printableCodepoint(codepoint), color};
  _buffers[_current][static_cast<size_t>(row)][static_cast<size_t>(column)] = cell;
}

void Screen::putText(int32_t column, int32_t row, toy::StringView text, uint8_t color) noexcept {
  const size_t size = text.size();
  size_t       byte = 0;

  while (byte < size && column < _columns) {
    const size_t length = utf8SequenceLength(static_cast<uint8_t>(text[byte]));
    if (byte + length > size)
      return;

    put(column, row, decodeUtf8(text.data() + byte, length), color);
    ++column;
    byte += length;
  }
}

void Screen::present() noexcept {
  const cell_buffer_type & current  = _buffers[_current];
  const cell_buffer_type & previous = _buffers[1 - _current];
  const size_t             columns  = static_cast<size_t>(_columns);
  const size_t             rows     = static_cast<size_t>(_rows);

  size_t  length    = 0;
  int32_t lastColor = -1;

  for (size_t row = 0; row < rows; ++row) {
    const std::array<ScreenCell, c_maxColumns> & currentRow  = current[row];
    const std::array<ScreenCell, c_maxColumns> & previousRow = previous[row];

    size_t column = 0;
    while (column < columns) {
      if (!differs(currentRow[column], previousRow[column])) {
        ++column;
        continue;
      }

      const size_t runStart = column;
      while (column < columns && differs(currentRow[column], previousRow[column]))
        ++column;

      appendCursor(length, static_cast<int32_t>(row) + 1, static_cast<int32_t>(runStart) + 1);
      for (size_t cell = runStart; cell < column; ++cell) {
        const ScreenCell & screenCell = currentRow[cell];
        if (static_cast<int32_t>(screenCell.color) != lastColor) {
          appendColor(length, screenCell.color);
          lastColor = screenCell.color;
        }
        appendGlyph(length, screenCell.codepoint);
      }
    }
  }

  flushOutput(length);
  _current = static_cast<uint8_t>(1 - _current);
}

void Screen::appendOutput(size_t & length, const char * bytes, size_t count) noexcept {
  assert_message(count <= _output.size(), "one frame chunk must fit the whole output buffer");

  if (length + count > _output.size())
    flushOutput(length);

  std::memcpy(_output.data() + length, bytes, count);
  length += count;
}

void Screen::flushOutput(size_t & length) noexcept {
  if (length == 0)
    return;

  writeAll(_output.data(), length);
  length = 0;
}

void Screen::appendCursor(size_t & length, int32_t row, int32_t column) noexcept {
  char   escape[24];
  size_t count     = 0;
  escape[count++]  = '\x1b';
  escape[count++]  = '[';
  count           += writeDecimal(escape + count, static_cast<uint32_t>(row));
  escape[count++]  = ';';
  count           += writeDecimal(escape + count, static_cast<uint32_t>(column));
  escape[count++]  = 'H';

  appendOutput(length, escape, count);
}

void Screen::appendColor(size_t & length, uint8_t color) noexcept {
  constexpr char prefix[] = "\x1b[38;5;";

  char   escape[16];
  size_t count = sizeof(prefix) - 1;
  std::memcpy(escape, prefix, count);
  count           += writeDecimal(escape + count, color);
  escape[count++]  = 'm';

  appendOutput(length, escape, count);
}

void Screen::appendGlyph(size_t & length, char32_t codepoint) noexcept {
  char glyph[4];
  appendOutput(length, glyph, encodeUtf8(glyph, codepoint));
}

size_t writeDecimal(char * destination, uint32_t value) noexcept {
  char   reversed[10];
  size_t count = 0;
  do {
    reversed[count++]  = static_cast<char>('0' + (value % 10));
    value             /= 10;
  } while (value != 0);

  for (size_t i = 0; i < count; ++i)
    destination[i] = reversed[count - 1 - i];

  return count;
}

void drawBox(Screen & screen, int32_t column, int32_t row, int32_t columns, int32_t rows, uint8_t color) noexcept {
  const int32_t lastColumn = column + columns - 1;
  const int32_t lastRow    = row + rows - 1;

  screen.put(column, row, U'╔', color);
  screen.put(lastColumn, row, U'╗', color);
  screen.put(column, lastRow, U'╚', color);
  screen.put(lastColumn, lastRow, U'╝', color);

  for (int32_t offset = 1; offset < columns - 1; ++offset) {
    screen.put(column + offset, row, U'═', color);
    screen.put(column + offset, lastRow, U'═', color);
  }

  for (int32_t offset = 1; offset < rows - 1; ++offset) {
    screen.put(column, row + offset, U'║', color);
    screen.put(lastColumn, row + offset, U'║', color);
  }
}

void drawSeparator(Screen & screen, int32_t column, int32_t row, int32_t columns, uint8_t color) noexcept {
  screen.put(column, row, U'╟', color);
  screen.put(column + columns - 1, row, U'╢', color);

  for (int32_t offset = 1; offset < columns - 1; ++offset)
    screen.put(column + offset, row, U'─', color);
}

} // namespace terminal
