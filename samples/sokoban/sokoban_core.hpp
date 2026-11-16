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

#ifndef SAMPLES_SOKOBAN_SOKOBAN_CORE_HPP_
#define SAMPLES_SOKOBAN_SOKOBAN_CORE_HPP_

#include <array>
#include <cstdint>

#include <core.hpp>

#include "sokoban_level.hpp"

namespace sokoban {

enum class Direction : uint8_t {
  up,
  right,
  down,
  left,
};

enum class Phase : uint8_t {
  playing,
  levelComplete,
  setComplete,
};

// Запись журнала undo: противоход возвращает игрока и, если был толчок, ящик.
struct MoveRecord {
  Direction direction;
  bool      pushed;
};

inline constexpr int32_t c_maxUndoDepth = 1024;

// Открытый агрегат dynamics уровня: статика в `level` не меняется, ящики дублируются позиционным списком и сеткой
// занятости для проверки «здесь ящик» за O(1).
struct GameState {
  Level                                         level;
  int32_t                                       levelIndex; // с нуля
  int32_t                                       levelTotal;
  Position                                      player;
  std::array<Position, c_maxBoxes>              boxes;
  int32_t                                       boxCount;
  std::array<uint8_t, c_maxColumns * c_maxRows> boxAt; // индекс ящика + 1, 0 — свободно
  int32_t                                       moves;
  int32_t                                       pushes;
  int32_t                                       setMoves;  // ходы с начала набора
  int32_t                                       setPushes; // толчки с начала набора
  std::array<MoveRecord, c_maxUndoDepth>        undoLog;   // кольцо: пишет в undoHead, читается через undoCount
  int32_t                                       undoHead;
  int32_t                                       undoCount;
  Phase                                         phase;
};

// Старт уровня: динамика собирается из статики, итоги набора обнуляются только на нулевом уровне — рестарте набора.
constexpr void startLevel(GameState & state, const Level & level, int32_t index, int32_t total) noexcept {
  state.level      = level;
  state.levelIndex = index;
  state.levelTotal = total;
  state.player     = level.player;
  state.boxes      = level.boxes;
  state.boxCount   = level.boxCount;
  state.boxAt.fill(0);
  for (int32_t box = 0; box < level.boxCount; ++box)
    state.boxAt[cellIndexOf(level.boxes[static_cast<size_t>(box)])] = static_cast<uint8_t>(box + 1);
  state.moves  = 0;
  state.pushes = 0;
  if (index == 0) {
    state.setMoves  = 0;
    state.setPushes = 0;
  }
  state.undoHead  = 0;
  state.undoCount = 0;
  state.phase     = Phase::playing;
}

namespace detail {

// Клетка рядом с given в направлении хода; за пределы карты она может вывести — cellAt трактовает её как стену.
constexpr Position offsetFrom(Position position, Direction direction) noexcept {
  switch (direction) {
    case Direction::up:
      return Position{position.column, static_cast<int8_t>(position.row - 1)};
    case Direction::right:
      return Position{static_cast<int8_t>(position.column + 1), position.row};
    case Direction::down:
      return Position{position.column, static_cast<int8_t>(position.row + 1)};
    case Direction::left:
      return Position{static_cast<int8_t>(position.column - 1), position.row};
  }

  // Switch полон: default спрятал бы новый enumerator, а хвост требует GCC под -Werror=return-type.
  return position;
}

// Обратное направление: по нему клетка, с которой игрок ушёл.
constexpr Direction opposite(Direction direction) noexcept {
  switch (direction) {
    case Direction::up:
      return Direction::down;
    case Direction::right:
      return Direction::left;
    case Direction::down:
      return Direction::up;
    case Direction::left:
      return Direction::right;
  }

  return direction;
}

} // namespace detail

// Сколько ящиков стоит на целях: O(boxCount), зовётся раз на толчок.
constexpr int32_t boxesOnGoals(const GameState & state) noexcept {
  int32_t onGoal = 0;
  for (int32_t box = 0; box < state.boxCount; ++box)
    if (cellAt(state.level, state.boxes[box]) == Cell::goal)
      ++onGoal;
  return onGoal;
}

// Ход: шаг в стену и упёршийся толчок — не ход. Полное кольцо журнала забывает старейший ход.
constexpr void step(GameState & state, Direction direction) noexcept {
  if (state.phase != Phase::playing)
    return;

  const Position target = detail::offsetFrom(state.player, direction);
  if (cellAt(state.level, target) == Cell::wall)
    return;

  const int32_t targetBox = state.boxAt[cellIndexOf(target)];
  bool          pushed    = false;
  if (targetBox != 0) {
    const Position beyond = detail::offsetFrom(target, direction);
    // cellAt обязан проверить границу до boxAt: вне карты он даёт стену, и boxAt за ней не индексуется.
    if (cellAt(state.level, beyond) == Cell::wall || state.boxAt[cellIndexOf(beyond)] != 0)
      return;

    state.boxAt[cellIndexOf(beyond)] = static_cast<uint8_t>(targetBox);
    state.boxAt[cellIndexOf(target)] = 0;
    state.boxes[targetBox - 1]       = beyond;
    ++state.pushes;
    ++state.setPushes;
    pushed = true;
  }

  state.player = target;
  ++state.moves;
  ++state.setMoves;

  state.undoLog[state.undoHead] = MoveRecord{direction, pushed};
  state.undoHead                = (state.undoHead + 1) % c_maxUndoDepth;
  if (state.undoCount < c_maxUndoDepth)
    ++state.undoCount;

  // Победа считается только по успешному толчку: проход игрока уровень закончить не может.
  if (pushed && boxesOnGoals(state) == state.boxCount)
    state.phase = Phase::levelComplete;
}

// Откат последнего хода: `false` — журнал пуст или набор пройден. Из levelComplete возвращает в playing, чтобы
// случайный финальный толчок не запирал партию на экране победы.
constexpr bool undo(GameState & state) noexcept {
  if (state.phase == Phase::setComplete || state.undoCount == 0)
    return false;

  state.undoHead          = (state.undoHead + c_maxUndoDepth - 1) % c_maxUndoDepth;
  const MoveRecord record = state.undoLog[state.undoHead];
  --state.undoCount;

  if (record.pushed) {
    // Ящик уехал на клетку впереди игрока и возвращается под него, игрок — на клетку позади.
    const Position boxCell                 = detail::offsetFrom(state.player, record.direction);
    const int32_t  boxIndex                = state.boxAt[cellIndexOf(boxCell)];
    state.boxAt[cellIndexOf(boxCell)]      = 0;
    state.boxAt[cellIndexOf(state.player)] = static_cast<uint8_t>(boxIndex);
    state.boxes[boxIndex - 1]              = state.player;
    --state.pushes;
    --state.setPushes;
  }

  state.player = detail::offsetFrom(state.player, detail::opposite(record.direction));
  --state.moves;
  --state.setMoves;
  state.phase = Phase::playing;
  return true;
}

// Рестарт текущего уровня из любой фазы: чистые журнал и счётчики уровня. Перекладывания остаются в итогах набора —
// заново с первого уровня набор начинает приложение прямым startLevel, а не этим вызовом.
constexpr void restartLevel(GameState & state) noexcept {
  const int32_t setMoves  = state.setMoves;
  const int32_t setPushes = state.setPushes;
  startLevel(state, state.level, state.levelIndex, state.levelTotal);
  state.setMoves  = setMoves;
  state.setPushes = setPushes;
}

// Следующий уровень набора; после последнего — setComplete, уровень не меняется.
constexpr void openNextLevel(GameState & state, const LevelSet & set) noexcept {
  if (state.levelIndex + 1 < state.levelTotal) {
    startLevel(state, set.levels[static_cast<size_t>(state.levelIndex + 1)], state.levelIndex + 1, state.levelTotal);
    return;
  }

  state.phase = Phase::setComplete;
}

} // namespace sokoban

#endif // SAMPLES_SOKOBAN_SOKOBAN_CORE_HPP_
