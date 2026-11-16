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

#ifndef SAMPLES_SNAKE_SNAKE_VIEW_HPP_
#define SAMPLES_SNAKE_SNAKE_VIEW_HPP_

#include <cstdint>

#include <core.hpp>

#include "snake_core.hpp"

namespace terminal {

class Screen;

} // namespace terminal

namespace snake::view {

inline constexpr int32_t c_fieldColumn = 1;  // левый столбец рамки поля
inline constexpr int32_t c_fieldRow    = 0;  // верхний ряд рамки поля
inline constexpr int32_t c_panelColumn = 61; // левый столбец панели
inline constexpr int32_t c_panelWidth  = 10; // ширина панели в колонках
inline constexpr int32_t c_cellColumns = 2;  // колонок терминала на игровую клетку

void drawLayout(terminal::Screen & screen) noexcept;
void drawField(terminal::Screen & screen, const GameState & state) noexcept;
void drawCounters(terminal::Screen & screen, const GameState & state) noexcept;
void drawOverlay(terminal::Screen & screen, const GameState & state, toy::StringView versionText) noexcept;

} // namespace snake::view

#endif // SAMPLES_SNAKE_SNAKE_VIEW_HPP_
