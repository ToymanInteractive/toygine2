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

#include "snake_core.hpp"

static_assert(snake::c_maxSegments == 392, "28 * 14 клеток поля");

static_assert(snake::wrapStep({27, 7}, snake::Direction::right).column == 0, "края проскальзываются");
static_assert(snake::wrapStep({0, 13}, snake::Direction::down).row == 0, "края проскальзываются");
static_assert(snake::wrapStep({0, 0}, snake::Direction::up).row == 13, "края проскальзываются");

static_assert([] {
  snake::GameState state{};
  snake::startGame(state, 42);
  return state.segments[state.headIndex].column == 14 && state.length == 4 && state.phase == snake::Phase::playing;
}());
static_assert([] {
  snake::GameState state{};
  snake::startGame(state, 42);
  int32_t filled = 0;
  for (uint8_t cell : state.occupied)
    filled += cell != 0;
  return filled == 4 && state.occupied[snake::cellIndexOf(state.food)] == 0;
}());

static_assert(snake::moveInterval(1) == 220000, "тир 1 — 220 мс на клетку");
static_assert(snake::moveInterval(5) == 140000, "тир 5 — 140 мс на клетку");
static_assert(snake::moveInterval(9) == 60000, "тир 9 — 60 мс на клетку");

namespace {

// Ручное состояние для проверек движения: тело длиной 3 в ряд, голова (7, 7), курс вправо.
constexpr snake::GameState movingState() noexcept {
  snake::GameState state{};
  state.direction = snake::Direction::right;
  state.phase     = snake::Phase::playing;
  state.speedTier = 1;
  state.length    = 3;
  state.headIndex = 2;
  state.food      = snake::Position{0, 0};
  for (int32_t index = 0; index < state.length; ++index) {
    const snake::Position cell{static_cast<int8_t>(5 + index), 7};
    state.segments[index]                    = cell;
    state.occupied[snake::cellIndexOf(cell)] = 1;
  }
  return state;
}

constexpr int32_t occupiedCount(const snake::GameState & state) noexcept {
  int32_t count = 0;
  for (uint8_t cell : state.occupied)
    count += cell != 0;
  return count;
}

} // namespace

static_assert([] {
  snake::GameState state = movingState();
  snake::advance(state, 220000);
  return state.segments[state.headIndex].column == 8 && state.segments[state.headIndex].row == 7
         && state.occupied[snake::cellIndexOf(snake::Position{5, 7})] == 0 && state.length == 3
         && occupiedCount(state) == 3;
}());

static_assert([] {
  snake::GameState state = movingState();
  snake::advance(state, 220000);
  snake::advance(state, 220000);
  return state.segments[state.headIndex].column == 9;
}());

static_assert([] {
  snake::GameState state                                     = movingState();
  state.segments[2]                                          = snake::Position{27, 7};
  state.occupied[snake::cellIndexOf(snake::Position{7, 7})]  = 0;
  state.occupied[snake::cellIndexOf(snake::Position{27, 7})] = 1;
  snake::advance(state, 220000);
  return state.segments[state.headIndex].column == 0 && occupiedCount(state) == 3
         && state.occupied[snake::cellIndexOf(snake::Position{5, 7})] == 0
         && state.occupied[snake::cellIndexOf(snake::Position{6, 7})] == 1
         && state.occupied[snake::cellIndexOf(snake::Position{27, 7})] == 1
         && state.occupied[snake::cellIndexOf(snake::Position{0, 7})] == 1;
}());

namespace {

// Ручное состояние укуса: свёрнутое тело, голова (7, 8), курс влево — в шею.
constexpr snake::GameState bitingState() noexcept {
  snake::GameState state{};
  state.direction                = snake::Direction::left;
  state.phase                    = snake::Phase::playing;
  state.speedTier                = 1;
  state.length                   = 4;
  state.headIndex                = 3;
  state.food                     = snake::Position{0, 0};
  state.score                    = 77;
  const snake::Position cells[4] = {
    {5, 7},
    {6, 7},
    {6, 8},
    {7, 8}
  };
  for (int32_t index = 0; index < 4; ++index) {
    state.segments[index]                            = cells[index];
    state.occupied[snake::cellIndexOf(cells[index])] = 1;
  }
  return state;
}

} // namespace

static_assert([] {
  snake::GameState state = bitingState();
  snake::advance(state, 220000);
  return state.phase == snake::Phase::gameOver && state.score == 77 && state.segments[state.headIndex].column == 7
         && state.segments[state.headIndex].row == 8 && occupiedCount(state) == 4;
}());

static_assert([] {
  snake::GameState state{};
  state.direction                                            = snake::Direction::left;
  state.phase                                                = snake::Phase::playing;
  state.speedTier                                            = 1;
  state.length                                               = 2;
  state.headIndex                                            = 1;
  state.food                                                 = snake::Position{0, 0};
  state.segments[0]                                          = snake::Position{27, 7};
  state.segments[1]                                          = snake::Position{0, 7};
  state.occupied[snake::cellIndexOf(snake::Position{27, 7})] = 1;
  state.occupied[snake::cellIndexOf(snake::Position{0, 7})]  = 1;
  snake::advance(state, 220000);
  return state.phase == snake::Phase::playing && state.segments[state.headIndex].column == 27
         && occupiedCount(state) == 2;
}());

static_assert([] {
  snake::GameState state     = bitingState();
  const int32_t    headIndex = state.headIndex;
  snake::advance(state, 220000);
  snake::advance(state, 10 * 220000);
  return state.phase == snake::Phase::gameOver && state.headIndex == headIndex && state.moveElapsedMicroseconds == 0
         && occupiedCount(state) == 4;
}());

namespace {

// Ручное состояние еды: тело длиной 3, голова (7, 7), курс вправо, еда прямо по курсу.
constexpr snake::GameState eatingState() noexcept {
  snake::GameState state{};
  state.direction = snake::Direction::right;
  state.phase     = snake::Phase::playing;
  state.speedTier = 1;
  state.length    = 3;
  state.headIndex = 2;
  state.seed      = 42;
  for (int32_t index = 0; index < state.length; ++index) {
    const snake::Position cell{static_cast<int8_t>(5 + index), 7};
    state.segments[index]                    = cell;
    state.occupied[snake::cellIndexOf(cell)] = 1;
  }
  state.food = snake::Position{8, 7};
  return state;
}

} // namespace

static_assert([] {
  snake::GameState state = eatingState();
  snake::advance(state, 220000);
  return state.length == 4 && state.growthRemaining == 0 && occupiedCount(state) == 4
         && state.occupied[snake::cellIndexOf(snake::Position{5, 7})] == 1 && state.foodsEatenTotal == 1;
}());

static_assert([] {
  snake::GameState state = eatingState();
  snake::advance(state, 220000);
  snake::advance(state, 220000);
  return state.length == 4 && state.growthRemaining == 0 && occupiedCount(state) == 4
         && state.occupied[snake::cellIndexOf(snake::Position{5, 7})] == 0
         && state.segments[state.headIndex].column == 9 && state.foodsEatenTotal == 1;
}());

static_assert([] {
  snake::GameState first = eatingState();
  snake::advance(first, 220000);
  snake::GameState second = eatingState();
  snake::advance(second, 220000);
  return first.food.column == second.food.column && first.food.row == second.food.row
         && (first.food.column != 8 || first.food.row != 7) && first.occupied[snake::cellIndexOf(first.food)] == 0;
}());

static_assert(snake::speedTierOf(0) == 1, "старт с первого тира");
static_assert(snake::speedTierOf(4) == 1, "пятёрка ещё не набрана");
static_assert(snake::speedTierOf(5) == 2, "пять съеденных — второй тир");
static_assert(snake::speedTierOf(39) == 8, "граница перед максимумом");
static_assert(snake::speedTierOf(40) == 9, "сорок съеденных — девятый тир");
static_assert(snake::speedTierOf(1000) == 9, "выше девятого нет");

static_assert([] {
  snake::GameState state = eatingState();
  state.speedTier        = 3;
  state.foodsEatenTotal  = 10;
  snake::advance(state, 220000);
  return state.score == 3 && state.speedTier == 3 && state.foodsEatenTotal == 11;
}());

static_assert([] {
  snake::GameState state = eatingState();
  state.foodsEatenTotal  = 4;
  snake::advance(state, 220000);
  if (state.score != 1 || state.speedTier != 2)
    return false;
  snake::advance(state, 200000);
  return state.segments[state.headIndex].column == 9;
}());

static_assert(snake::isOpposite(snake::Direction::up, snake::Direction::down), "вертикальная пара");
static_assert(snake::isOpposite(snake::Direction::left, snake::Direction::right), "горизонтальная пара");
static_assert(!snake::isOpposite(snake::Direction::up, snake::Direction::up), "повтор — не разворот");
static_assert(!snake::isOpposite(snake::Direction::up, snake::Direction::left), "соседние — не разворот");

static_assert([] {
  snake::GameState state = movingState();
  snake::setDirection(state, snake::Direction::left);
  if (state.pendingCount != 0)
    return false;
  snake::setDirection(state, snake::Direction::up);
  snake::setDirection(state, snake::Direction::left);
  if (state.pendingCount != 2)
    return false;
  snake::setDirection(state, snake::Direction::down);
  if (state.pendingCount != 2)
    return false;
  snake::advance(state, 220000);
  const bool firstTurn = state.segments[state.headIndex].column == 7 && state.segments[state.headIndex].row == 6;
  snake::advance(state, 220000);
  return firstTurn && state.segments[state.headIndex].column == 6 && state.segments[state.headIndex].row == 6
         && state.pendingCount == 0;
}());

static_assert([] {
  snake::GameState state = movingState();
  state.direction        = snake::Direction::up;
  snake::setDirection(state, snake::Direction::up);
  return state.pendingCount == 0;
}());

static_assert(snake::bonusPoints(3, 10000000) == 15, "полный таймер — пять тиров");
static_assert(snake::bonusPoints(3, 2500000) == 6, "четверть таймера — два тира");
static_assert(snake::bonusPoints(3, 0) == 3, "истёкший — один тир");

static_assert([] {
  snake::GameState state = eatingState();
  state.foodsEatenTotal  = 4;
  state.foodsSinceBonus  = 4;
  snake::advance(state, 220000);
  return state.bonusRemainingMicroseconds == snake::c_bonusLifetimeMicroseconds && state.foodsSinceBonus == 0
         && state.score == 1 && state.occupied[snake::cellIndexOf(state.bonusFood)] == 0
         && snake::cellIndexOf(state.bonusFood) != snake::cellIndexOf(state.food);
}());

static_assert([] {
  snake::GameState state           = eatingState();
  state.foodsEatenTotal            = 9;
  state.foodsSinceBonus            = 4;
  state.speedTier                  = 2;
  state.bonusRemainingMicroseconds = 1000000;
  state.bonusFood                  = snake::Position{20, 3};
  snake::advance(state, 220000);
  return state.bonusRemainingMicroseconds == snake::c_bonusLifetimeMicroseconds
         && snake::cellIndexOf(state.bonusFood) != snake::cellIndexOf(snake::Position{20, 3});
}());

static_assert([] {
  snake::GameState state           = eatingState();
  state.bonusRemainingMicroseconds = 2500000;
  state.bonusFood                  = snake::Position{8, 7};
  state.food                       = snake::Position{20, 3};
  snake::advance(state, 220000);
  // Таймер тает до шага: поедание видит остаток после таяния интервала подхода.
  if (state.growthRemaining != 1 || state.score != snake::bonusPoints(1, 2500000 - 220000)
      || state.bonusRemainingMicroseconds != 0 || state.length != 4 || state.foodsEatenTotal != 0)
    return false;
  snake::advance(state, 220000);
  return state.length == 5 && state.growthRemaining == 0;
}());

static_assert([] {
  snake::GameState state           = eatingState();
  state.bonusRemainingMicroseconds = 5000000;
  state.phase                      = snake::Phase::paused;
  snake::advance(state, 1000000);
  return state.bonusRemainingMicroseconds == 5000000;
}());

static_assert([] {
  snake::GameState state{};
  state.phase = snake::Phase::playing;
  snake::togglePause(state);
  if (state.phase != snake::Phase::paused)
    return false;
  snake::togglePause(state);
  if (state.phase != snake::Phase::playing)
    return false;
  state.phase = snake::Phase::gameOver;
  snake::togglePause(state);
  return state.phase == snake::Phase::gameOver;
}());

static_assert([] {
  // Поле занято целиком, кроме клетки перед головой, и еда на ней: съев её при полном поле, партия кончена —
  // новой еде некуда появиться, клетка новой головы занята телом, а не остаётся свободной под неё.
  snake::GameState state{};
  state.phase     = snake::Phase::playing;
  state.speedTier = 1;
  state.direction = snake::Direction::right;
  state.length    = snake::c_maxSegments - 1;
  state.headIndex = snake::c_maxSegments - 2;
  state.food      = snake::Position{27, 13};
  for (int32_t index = 0; index < snake::c_maxSegments - 1; ++index) {
    const snake::Position cell{static_cast<int8_t>(index % snake::c_fieldColumns),
                               static_cast<int8_t>(index / snake::c_fieldColumns)};
    state.segments[index]                    = cell;
    state.occupied[snake::cellIndexOf(cell)] = 1;
  }
  snake::advance(state, 220000);
  return state.phase == snake::Phase::gameOver;
}());
