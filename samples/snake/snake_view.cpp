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

#include "snake_view.hpp"
#include "terminal_screen.hpp"

namespace snake::view {
namespace {

constexpr uint8_t c_colorFrame = 244;
constexpr uint8_t c_colorText  = 252;
constexpr uint8_t c_colorBody  = 40;
constexpr uint8_t c_colorHead  = 46;
constexpr uint8_t c_colorFood  = 208;
constexpr uint8_t c_colorBonus = 226;
constexpr uint8_t c_colorBarBg = 240;

constexpr int32_t c_bonusBarSegments = 8; // сегментов полоски бонуса: ширина внутренней части панели

// Стирает width клеток ряда — фон под плашками наложений.
void wipeRow(terminal::Screen & screen, int32_t row, int32_t column, int32_t width) noexcept {
  for (int32_t offset = 0; offset < width; ++offset)
    screen.put(column + offset, row, U' ', 0);
}

void putCentered(terminal::Screen & screen, int32_t row, toy::StringView text, uint8_t color) noexcept {
  const int32_t innerColumn = c_fieldColumn + 1;
  const int32_t innerWidth  = c_fieldColumns * c_cellColumns;
  screen.putText(innerColumn + (innerWidth - static_cast<int32_t>(text.utf8_size())) / 2, row, text, color);
}

void appendText(char * line, size_t & length, toy::StringView text) noexcept {
  for (size_t index = 0; index < text.size(); ++index)
    line[length++] = text[index];
}

void putValueLine(terminal::Screen & screen, int32_t row, toy::StringView label, uint32_t value,
                  uint8_t color) noexcept {
  char   line[32];
  size_t length = 0;

  appendText(line, length, label);
  line[length++]  = ' ';
  length         += terminal::writeDecimal(line + length, value);
  line[length]    = '\0';

  putCentered(screen, row, toy::StringView{line}, color);
}

} // namespace

void drawLayout(terminal::Screen & screen) noexcept {
  drawBox(screen, c_fieldColumn, c_fieldRow, c_fieldColumns * c_cellColumns + 2, c_fieldRows + 2, c_colorFrame);
  drawBox(screen, c_panelColumn, c_fieldRow, c_panelWidth, c_fieldRows + 2, c_colorFrame);

  const int32_t panelTextColumn = c_panelColumn + 1;

  screen.putText(panelTextColumn, c_fieldRow + 1, toy::StringView{"SCORE"}, c_colorFrame);
  drawSeparator(screen, c_panelColumn, c_fieldRow + 3, c_panelWidth, c_colorFrame);
  screen.putText(panelTextColumn, c_fieldRow + 4, toy::StringView{"SPEED"}, c_colorFrame);
  drawSeparator(screen, c_panelColumn, c_fieldRow + 6, c_panelWidth, c_colorFrame);
  screen.putText(panelTextColumn, c_fieldRow + 7, toy::StringView{"LENGTH"}, c_colorFrame);
  drawSeparator(screen, c_panelColumn, c_fieldRow + 9, c_panelWidth, c_colorFrame);
  screen.putText(panelTextColumn, c_fieldRow + 10, toy::StringView{"BONUS"}, c_colorFrame);

  screen.putText(c_fieldColumn, c_fieldRow + c_fieldRows + 2,
                 toy::StringView{"←/↑/→/↓ направление · P пауза · R заново"}, c_colorFrame);
  screen.putText(c_fieldColumn, c_fieldRow + c_fieldRows + 3, toy::StringView{"Q или Ctrl-C — выход"}, c_colorFrame);
}

void drawField(terminal::Screen & screen, const GameState & state) noexcept {
  const int32_t tailIndex = (state.headIndex + 1 - state.length + c_maxSegments) % c_maxSegments;

  for (int32_t step = 0; step < state.length; ++step) {
    const Position & segment = state.segments[(tailIndex + step) % c_maxSegments];
    const int32_t    column  = c_fieldColumn + 1 + segment.column * c_cellColumns;
    const int32_t    row     = c_fieldRow + 1 + segment.row;
    screen.put(column, row, U'▓', c_colorBody);
    screen.put(column + 1, row, U'▓', c_colorBody);
  }

  const Position & head   = state.segments[state.headIndex];
  const int32_t    column = c_fieldColumn + 1 + head.column * c_cellColumns;
  const int32_t    row    = c_fieldRow + 1 + head.row;
  screen.put(column, row, U'█', c_colorHead);
  screen.put(column + 1, row, U'█', c_colorHead);

  screen.put(c_fieldColumn + 1 + state.food.column * c_cellColumns, c_fieldRow + 1 + state.food.row, U'●', c_colorFood);

  if (state.bonusRemainingMicroseconds > 0)
    screen.put(c_fieldColumn + 1 + state.bonusFood.column * c_cellColumns, c_fieldRow + 1 + state.bonusFood.row, U'❋',
               c_colorBonus);
}

void drawCounters(terminal::Screen & screen, const GameState & state) noexcept {
  const int32_t panelTextColumn = c_panelColumn + 1;

  char   digits[16];
  size_t length  = terminal::writeDecimal(digits, static_cast<uint32_t>(state.score));
  digits[length] = '\0';
  screen.putText(panelTextColumn, c_fieldRow + 2, toy::StringView{digits}, c_colorText);

  length         = terminal::writeDecimal(digits, state.speedTier);
  digits[length] = '\0';
  screen.putText(panelTextColumn, c_fieldRow + 5, toy::StringView{digits}, c_colorText);

  length         = terminal::writeDecimal(digits, static_cast<uint32_t>(state.length));
  digits[length] = '\0';
  screen.putText(panelTextColumn, c_fieldRow + 8, toy::StringView{digits}, c_colorText);

  // Полоска тает вместе с таймером бонуса; без бонуса пустая.
  const int32_t filled = static_cast<int32_t>(state.bonusRemainingMicroseconds * c_bonusBarSegments
                                              / c_bonusLifetimeMicroseconds);
  for (int32_t segment = 0; segment < c_bonusBarSegments; ++segment)
    screen.put(panelTextColumn + segment, c_fieldRow + 11, segment < filled ? U'▓' : U'░',
               segment < filled ? c_colorFood : c_colorBarBg);
}

void drawOverlay(terminal::Screen & screen, const GameState & state, toy::StringView versionText) noexcept {
  if (state.phase == Phase::playing)
    return;

  const int32_t innerColumn = c_fieldColumn + 1;
  const int32_t innerWidth  = c_fieldColumns * c_cellColumns;

  if (state.phase == Phase::paused) {
    const int32_t row = c_fieldRow + 1 + c_fieldRows / 2;
    wipeRow(screen, row, innerColumn, innerWidth);
    putCentered(screen, row, toy::StringView{"ПАУЗА"}, c_colorText);
    return;
  }

  const int32_t topRow = c_fieldRow + 3;

  wipeRow(screen, topRow, innerColumn, innerWidth);
  putCentered(screen, topRow, toy::StringView{"GAME OVER"}, c_colorText);

  putValueLine(screen, topRow + 2, toy::StringView{"SCORE"}, static_cast<uint32_t>(state.score), c_colorText);
  putValueLine(screen, topRow + 3, toy::StringView{"LENGTH"}, static_cast<uint32_t>(state.length), c_colorText);
  putValueLine(screen, topRow + 4, toy::StringView{"FOOD"}, state.foodsEatenTotal, c_colorText);
  putValueLine(screen, topRow + 5, toy::StringView{"SPEED"}, state.speedTier, c_colorText);

  wipeRow(screen, topRow + 7, innerColumn, innerWidth);
  putCentered(screen, topRow + 7, toy::StringView{"R — заново · Q — выход"}, c_colorFrame);
  putCentered(screen, topRow + 8, versionText, c_colorFrame);
}

} // namespace snake::view
