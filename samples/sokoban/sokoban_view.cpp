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

#include "sokoban_view.hpp"

namespace sokoban::view {
namespace {

// Раскладка: поле в рамке отстоит на 1 клетку слева и сверху, зазор до панели — 2 клетки, панель — 18 колонок.
inline constexpr uint8_t c_frameColor     = 244;
inline constexpr uint8_t c_labelColor     = 244;
inline constexpr uint8_t c_valueColor     = 252;
inline constexpr uint8_t c_goalColor      = 71;
inline constexpr uint8_t c_boxColor       = 208;
inline constexpr uint8_t c_boxOnGoalColor = 226;
inline constexpr uint8_t c_playerColor    = 51;

inline constexpr int32_t c_panelColumns = 18;
inline constexpr int32_t c_fieldColumn  = 2; // верхняя левая клетка поля — внутри рамки
inline constexpr int32_t c_fieldRow     = 2;
inline constexpr int32_t c_plateColumns = 39;

// Разряды значения в буфер, выровненные вправо по column включительно.
void putNumber(terminal::Screen & screen, int32_t column, int32_t row, int32_t value) noexcept {
  char   digits[11]{};
  size_t used = 0;

  do {
    digits[used++]  = static_cast<char>('0' + value % 10);
    value          /= 10;
  } while (value != 0);

  for (size_t left = 0; left < used / 2; ++left) {
    const char swap         = digits[left];
    digits[left]            = digits[used - 1 - left];
    digits[used - 1 - left] = swap;
  }

  screen.putText(column - static_cast<int32_t>(used) + 1, row, toy::StringView{digits}, c_valueColor);
}

int32_t panelColumn(const GameState & state) noexcept {
  return state.level.columns + 6;
}

} // namespace

void drawLayout(terminal::Screen & screen, const Level & level) noexcept {
  const int32_t fieldColumns = level.columns + 2;
  const int32_t fieldRows    = level.rows + 2;

  terminal::drawBox(screen, 1, 1, fieldColumns, fieldRows, c_frameColor);
  terminal::drawBox(screen, 1 + fieldColumns + 2, 1, c_panelColumns + 2, fieldRows, c_frameColor);
  screen.putText(1, 1 + fieldRows, toy::StringView{"←↑→↓ шаг · U откат · R заново · Q выход"}, c_frameColor);
}

void drawField(terminal::Screen & screen, const GameState & state) noexcept {
  for (int32_t row = 0; row < state.level.rows; ++row)
    for (int32_t column = 0; column < state.level.columns; ++column) {
      const Cell cell = cellAt(state.level, Position{static_cast<int8_t>(column), static_cast<int8_t>(row)});
      switch (cell) {
        case Cell::wall:
          screen.put(c_fieldColumn + column, c_fieldRow + row, U'#', c_frameColor);
          break;
        case Cell::goal:
          screen.put(c_fieldColumn + column, c_fieldRow + row, U'.', c_goalColor);
          break;
        case Cell::floor:
          screen.put(c_fieldColumn + column, c_fieldRow + row, U' ', 0);
          break;
      }
    }

  for (int32_t box = 0; box < state.boxCount; ++box) {
    const Position position = state.boxes[box];
    const bool     onGoal   = cellAt(state.level, position) == Cell::goal;
    screen.put(c_fieldColumn + position.column, c_fieldRow + position.row, onGoal ? U'*' : U'$',
               onGoal ? c_boxOnGoalColor : c_boxColor);
  }

  const bool playerOnGoal = cellAt(state.level, state.player) == Cell::goal;
  screen.put(c_fieldColumn + state.player.column, c_fieldRow + state.player.row, playerOnGoal ? U'+' : U'@',
             c_playerColor);
}

void drawPanel(terminal::Screen & screen, const GameState & state) noexcept {
  const int32_t label = panelColumn(state) + 2;
  const int32_t value = panelColumn(state) + c_panelColumns - 2;
  const int32_t row   = 2;

  char title[c_maxTitleLength + 1]{};
  for (int32_t index = 0; index < state.level.titleLength; ++index)
    title[index] = state.level.title[static_cast<size_t>(index)];

  screen.putText(label, row, toy::StringView{"LEVEL"}, c_labelColor);
  putNumber(screen, label + 7, row, state.levelIndex + 1);
  screen.putText(label + 9, row, toy::StringView{"OF"}, c_labelColor);
  putNumber(screen, label + 13, row, state.levelTotal);
  screen.putText(label, row + 1, toy::StringView{title}, c_valueColor);

  screen.putText(label, row + 3, toy::StringView{"MOVES"}, c_labelColor);
  putNumber(screen, value, row + 3, state.moves);
  screen.putText(label, row + 4, toy::StringView{"PUSHES"}, c_labelColor);
  putNumber(screen, value, row + 4, state.pushes);
  screen.putText(label, row + 5, toy::StringView{"ON GOALS"}, c_labelColor);
  putNumber(screen, value - 2, row + 5, boxesOnGoals(state));
  screen.putText(value - 1, row + 5, toy::StringView{"/"}, c_valueColor);
  putNumber(screen, value, row + 5, state.boxCount);
}

void drawOverlay(terminal::Screen & screen, const GameState & state) noexcept {
  if (state.phase == Phase::playing)
    return;

  const bool    completeSet  = state.phase == Phase::setComplete;
  const int32_t plateRows    = completeSet ? 6 : 4;
  const int32_t fieldRows    = state.level.rows + 2;
  const int32_t plateColumns = c_plateColumns > screen.columns() ? screen.columns() : c_plateColumns;

  // Плашка центрируется по всей раскладке: подпись длиннее поля коротких уровней.
  int32_t column = (layoutMetrics(state.level).columns - plateColumns) / 2;
  int32_t row    = 1 + (fieldRows - plateRows) / 2;
  if (column < 0)
    column = 0;
  if (row < 1)
    row = 1;

  terminal::drawBox(screen, column, row, plateColumns, plateRows, c_frameColor);

  // Нутро плашки вычищается: под ней поле и панель, а present пишет только изменившиеся клетки.
  for (int32_t plateRow = row + 1; plateRow < row + plateRows - 1; ++plateRow)
    for (int32_t plateColumn = column + 1; plateColumn < column + plateColumns - 1; ++plateColumn)
      screen.put(plateColumn, plateRow, U' ', 0);

  if (!completeSet) {
    screen.putText(column + 2, row + 1, toy::StringView{"УРОВЕНЬ ПРОЙДЕН"}, c_valueColor);
    screen.putText(column + 2, row + 2, toy::StringView{"U — откат · любая клавиша — дальше"}, c_labelColor);
    return;
  }

  const int32_t value = column + plateColumns - 3;
  screen.putText(column + 2, row + 1, toy::StringView{"НАБОР ПРОЙДЕН"}, c_valueColor);
  screen.putText(column + 2, row + 2, toy::StringView{"SET MOVES"}, c_labelColor);
  putNumber(screen, value, row + 2, state.setMoves);
  screen.putText(column + 2, row + 3, toy::StringView{"SET PUSHES"}, c_labelColor);
  putNumber(screen, value, row + 3, state.setPushes);
  screen.putText(column + 2, row + 4, toy::StringView{"любая клавиша — заново"}, c_labelColor);
}

void drawTooSmall(terminal::Screen & screen, const GameState & state) noexcept {
  const LayoutMetrics  metrics = layoutMetrics(state.level);
  const terminal::Size size    = terminal::querySize();

  screen.clear(U' ', 0);

  const int32_t middle = screen.rows() / 2;
  const int32_t column = (screen.columns() - 16) / 2;

  screen.putText((screen.columns() - 18) / 2, middle - 2, toy::StringView{"TERMINAL TOO SMALL"}, c_valueColor);
  screen.putText(column, middle, toy::StringView{"need"}, c_labelColor);
  putNumber(screen, column + 6, middle, metrics.columns);
  screen.putText(column + 8, middle, toy::StringView{"×"}, c_labelColor);
  putNumber(screen, column + 11, middle, metrics.rows);
  screen.putText(column, middle + 1, toy::StringView{"got"}, c_labelColor);
  putNumber(screen, column + 6, middle + 1, size.columns);
  screen.putText(column + 8, middle + 1, toy::StringView{"×"}, c_labelColor);
  putNumber(screen, column + 11, middle + 1, size.rows);
}

} // namespace sokoban::view

static_assert(
  [] {
    sokoban::Level level{};
    level.columns                              = sokoban::c_maxColumns;
    level.rows                                 = sokoban::c_maxRows;
    const sokoban::view::LayoutMetrics metrics = sokoban::view::layoutMetrics(level);
    return metrics.columns == 73 && metrics.rows == 35 && metrics.columns <= terminal::c_maxColumns
           && metrics.rows <= terminal::c_maxRows;
  }(),
  "уровень 48 × 30 с обвязкой влезает в буфер кадра 240 × 80"
);
