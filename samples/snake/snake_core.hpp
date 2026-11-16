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

#ifndef SAMPLES_SNAKE_SNAKE_CORE_HPP_
#define SAMPLES_SNAKE_SNAKE_CORE_HPP_

#include <array>
#include <cstdint>
#include <utility>

namespace snake {

enum class Direction : uint8_t {
  up,
  right,
  down,
  left,
};
enum class Phase : uint8_t {
  playing,
  paused,
  gameOver,
};

struct Position {
  int8_t column;
  int8_t row;
};

inline constexpr int32_t c_fieldColumns        = 28;
inline constexpr int32_t c_fieldRows           = 14;
inline constexpr int32_t c_maxSegments         = c_fieldColumns * c_fieldRows; // 392
inline constexpr int32_t c_speedTiers          = 9;
inline constexpr int32_t c_foodsPerTier        = 5;
inline constexpr int32_t c_startLength         = 4;
inline constexpr int32_t c_directionQueueDepth = 2;

inline constexpr uint32_t c_simulationStepMicroseconds   = 8333;
inline constexpr uint32_t c_maxFrameMicroseconds         = 250000;
inline constexpr uint32_t c_maxStepsPerFrame             = 8;
inline constexpr uint32_t c_bonusLifetimeMicroseconds    = 10000000;
inline constexpr uint32_t c_baseMoveIntervalMicroseconds = 240000;
inline constexpr uint32_t c_tierMoveStepMicroseconds     = 20000;

inline constexpr uint64_t splitmix64(uint64_t & state) noexcept {
  state          += 0x9E3779B97F4A7C15ULL;
  uint64_t mixed  = state;
  mixed           = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9ULL;
  mixed           = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBULL;
  return mixed ^ (mixed >> 31);
}

// Открытый агрегат: презентация читает поля напрямую, меняет их только набор функций ниже.
struct GameState {
  std::array<Position, c_maxSegments>          segments;          // кольцевой буфер тела
  std::array<uint8_t, c_maxSegments>           occupied;          // индекс row * c_fieldColumns + column
  int32_t                                      headIndex;         // индекс головы в segments
  int32_t                                      length;            // текущая длина тела
  int32_t                                      growthRemaining;   // сегменты, которые предстоит дорастить
  std::array<Direction, c_directionQueueDepth> pendingDirections; // очередь направлений
  int32_t                                      pendingCount;
  Direction                                    direction;
  Position                                     food;
  Position                                     bonusFood;
  uint32_t                                     bonusRemainingMicroseconds; // 0 — бонуса нет
  uint32_t                                     foodsSinceBonus;
  uint32_t                                     foodsEatenTotal;
  uint64_t                                     score;
  uint32_t                                     speedTier;
  uint32_t                                     moveElapsedMicroseconds;
  uint64_t                                     seed; // состояние RNG, тянется из startGame
  Phase                                        phase;
};

constexpr Position wrapStep(Position from, Direction direction) noexcept {
  switch (direction) {
    case Direction::up:
      from.row = static_cast<int8_t>((from.row + c_fieldRows - 1) % c_fieldRows);
      break;
    case Direction::right:
      from.column = static_cast<int8_t>((from.column + 1) % c_fieldColumns);
      break;
    case Direction::down:
      from.row = static_cast<int8_t>((from.row + 1) % c_fieldRows);
      break;
    case Direction::left:
      from.column = static_cast<int8_t>((from.column + c_fieldColumns - 1) % c_fieldColumns);
      break;
  }
  return from;
}

constexpr int32_t cellIndexOf(Position position) noexcept {
  return position.row * c_fieldColumns + position.column;
}

// Микросекунды до следующего шага при тире: 240000 − 20000 × speedTier; ограничение тира — забота вызывающих.
constexpr uint32_t moveInterval(uint32_t speedTier) noexcept {
  return c_baseMoveIntervalMicroseconds - c_tierMoveStepMicroseconds * speedTier;
}

// Тир по числу съеденных обычной еды: min(9, 1 + foodsEatenTotal / 5).
constexpr uint32_t speedTierOf(uint32_t foodsEatenTotal) noexcept {
  const uint32_t tier = 1 + foodsEatenTotal / c_foodsPerTier;
  return tier < c_speedTiers ? tier : c_speedTiers;
}

// Очки за бонус по остатку таймера: speedTier × (1 + 4 × remaining / lifetime), целочисленно.
constexpr uint32_t bonusPoints(uint32_t speedTier, uint32_t remainingMicroseconds) noexcept {
  return speedTier * (1 + 4 * remainingMicroseconds / c_bonusLifetimeMicroseconds);
}

namespace detail {

// Еда — на свободной клетке: подсчёт свободных, бросок splitmix64 по счёту, проход row-major до выпавшей.
// Свободная клетка живого бонуса едой не становится; свободных нет — расти некуда, партия кончена.
constexpr void spawnFood(GameState & state) noexcept {
  const bool    bonusAlive = state.bonusRemainingMicroseconds > 0;
  const int32_t bonusIndex = bonusAlive ? cellIndexOf(state.bonusFood) : -1;

  int32_t freeCells = 0;
  for (int32_t index = 0; index < c_maxSegments; ++index)
    freeCells += state.occupied[index] == 0 && index != bonusIndex;

  if (freeCells == 0) {
    state.phase = Phase::gameOver;
    return;
  }

  const int32_t roll = static_cast<int32_t>(splitmix64(state.seed) % static_cast<uint64_t>(freeCells));

  int32_t seen = 0;
  for (int32_t row = 0; row < c_fieldRows; ++row)
    for (int32_t column = 0; column < c_fieldColumns; ++column) {
      const Position cell{static_cast<int8_t>(column), static_cast<int8_t>(row)};
      const int32_t  index = cellIndexOf(cell);
      if (state.occupied[index] != 0 || index == bonusIndex)
        continue;
      if (seen == roll) {
        state.food = cell;
        return;
      }
      ++seen;
    }
}

// Бонус — на свободной клетке тем же перебором, число из того же потока seed; клетка обычной еды не занимается,
// свободных нет — бонуса просто нет до следующей пятёрки.
constexpr void spawnBonus(GameState & state) noexcept {
  const int32_t foodIndex = cellIndexOf(state.food);

  int32_t freeCells = 0;
  for (int32_t index = 0; index < c_maxSegments; ++index)
    freeCells += state.occupied[index] == 0 && index != foodIndex;

  if (freeCells == 0)
    return;

  const int32_t roll = static_cast<int32_t>(splitmix64(state.seed) % static_cast<uint64_t>(freeCells));

  int32_t seen = 0;
  for (int32_t row = 0; row < c_fieldRows; ++row)
    for (int32_t column = 0; column < c_fieldColumns; ++column) {
      const Position cell{static_cast<int8_t>(column), static_cast<int8_t>(row)};
      const int32_t  index = cellIndexOf(cell);
      if (state.occupied[index] != 0 || index == foodIndex)
        continue;
      if (seen == roll) {
        state.bonusFood                  = cell;
        state.bonusRemainingMicroseconds = c_bonusLifetimeMicroseconds;
        return;
      }
      ++seen;
    }
}

// Один шаг тела: хвост освобождается до занятия головы — буфер корректен при любой длине.
constexpr void doStep(GameState & state) noexcept {
  // Одна команда из очереди на шаг: пара нажатий быстрее шага срабатывает в два последовательных тика.
  if (state.pendingCount > 0) {
    const Direction command = state.pendingDirections[0];
    for (int32_t index = 1; index < state.pendingCount; ++index)
      state.pendingDirections[index - 1] = state.pendingDirections[index];
    state.pendingCount -= 1;
    state.direction     = command;
  }

  const Position newHead   = wrapStep(state.segments[state.headIndex], state.direction);
  const int32_t  newIndex  = (state.headIndex + 1) % c_maxSegments;
  const int32_t  tailIndex = (newIndex - state.length + c_maxSegments) % c_maxSegments;

  // Клетка освобождающегося хвоста легальна для головы; при росте хвост не освобождается, и его клетка — укус.
  if (state.occupied[cellIndexOf(newHead)] != 0
      && (state.growthRemaining != 0 || cellIndexOf(state.segments[tailIndex]) != cellIndexOf(newHead))) {
    state.phase = Phase::gameOver;
    return;
  }

  // Поедание считается по позиции до записи головы, а спавны — после: клетка новой головы занята телом
  // и не достаётся новой еде, иначе она ложилась бы под змейку невидимой и недостижимой.
  const bool eatsFood  = cellIndexOf(newHead) == cellIndexOf(state.food);
  const bool eatsBonus = state.bonusRemainingMicroseconds > 0 && cellIndexOf(newHead) == cellIndexOf(state.bonusFood);

  if (eatsFood) {
    // Очки — по тиру, действовавшему до пересчёта: пятая еда в пятёрке оплачивается старым тиром.
    state.score           += state.speedTier;
    state.foodsEatenTotal += 1;
    state.speedTier        = speedTierOf(state.foodsEatenTotal);
    state.growthRemaining += 1;
    state.foodsSinceBonus += 1;
  }

  if (eatsBonus) {
    state.score                      += bonusPoints(state.speedTier, state.bonusRemainingMicroseconds);
    state.growthRemaining            += 2;
    state.bonusRemainingMicroseconds  = 0;
  }

  // Отложенный рост: пока есть начисленный, хвост держится и длина растёт; иначе хвост освобождается до записи
  // головы — при входе головы в клетку хвоста флаг клетки не теряется.
  if (state.growthRemaining > 0) {
    state.growthRemaining -= 1;
    state.length          += 1;
  } else {
    state.occupied[cellIndexOf(state.segments[tailIndex])] = 0;
  }

  state.segments[newIndex]             = newHead;
  state.occupied[cellIndexOf(newHead)] = 1;
  state.headIndex                      = newIndex;

  if (eatsFood) {
    spawnFood(state);

    // Каждые пять съеденных обычных — свежий бонус: живой прошлый заменяется, счётчик пятёрки обнуляется.
    if (state.foodsSinceBonus == c_foodsPerTier) {
      state.foodsSinceBonus = 0;
      spawnBonus(state);
    }
  }
}

} // namespace detail

constexpr void startGame(GameState & state, uint64_t seed) noexcept {
  state                         = GameState{};
  state.seed                    = seed;
  state.length                  = c_startLength;
  state.headIndex               = c_startLength - 1;
  state.direction               = Direction::right;
  state.speedTier               = 1;
  state.phase                   = Phase::playing;
  state.moveElapsedMicroseconds = 0;

  // Старт: голова (14, 7), тело горизонтально слева от головы.
  for (int32_t index = 0; index < c_startLength; ++index) {
    const Position cell{static_cast<int8_t>(11 + index), 7};
    state.segments[index]             = cell;
    state.occupied[cellIndexOf(cell)] = 1;
  }

  detail::spawnFood(state);
}

constexpr void advance(GameState & state, uint32_t elapsedMicroseconds) noexcept {
  if (state.phase != Phase::playing)
    return;

  // Таймер бонуса тает только в playing: пауза и gameOver возвращаются раньше.
  if (state.bonusRemainingMicroseconds > 0)
    state.bonusRemainingMicroseconds = state.bonusRemainingMicroseconds > elapsedMicroseconds
                                         ? state.bonusRemainingMicroseconds - elapsedMicroseconds
                                         : 0;

  state.moveElapsedMicroseconds += elapsedMicroseconds;
  while (state.moveElapsedMicroseconds >= moveInterval(state.speedTier)) {
    state.moveElapsedMicroseconds -= moveInterval(state.speedTier);
    detail::doStep(state);
  }
}

// Перечисление циклично: up, right, down, left — противоположность через два шага по кругу.
constexpr bool isOpposite(Direction first, Direction second) noexcept {
  return (std::to_underlying(first) + 2) % 4 == std::to_underlying(second);
}

constexpr void setDirection(GameState & state, Direction direction) noexcept {
  if (state.pendingCount == c_directionQueueDepth)
    return;

  // Опорное направление — последняя поставленная команда, при пустой очереди — текущий курс. Разворот проверяется
  // против опоры, а не против direction: пара быстрых нажатий up, left при курсе right валидна целиком.
  const Direction reference = state.pendingCount > 0 ? state.pendingDirections[state.pendingCount - 1]
                                                     : state.direction;
  if (direction == reference || isOpposite(reference, direction))
    return;

  state.pendingDirections[state.pendingCount]  = direction;
  state.pendingCount                          += 1;
}

// Переключает playing и paused; на gameOver не действует.
constexpr void togglePause(GameState & state) noexcept {
  if (state.phase == Phase::playing)
    state.phase = Phase::paused;
  else if (state.phase == Phase::paused)
    state.phase = Phase::playing;
}

} // namespace snake

#endif // SAMPLES_SNAKE_SNAKE_CORE_HPP_
