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

#ifndef SAMPLES_SOKOBAN_SOKOBAN_VIEW_HPP_
#define SAMPLES_SOKOBAN_SOKOBAN_VIEW_HPP_

#include <cstdint>

#include "sokoban_core.hpp"
#include "sokoban_level.hpp"
#include "terminal_screen.hpp"

namespace sokoban::view {

// Размер раскладки под уровень: поле в рамке, зазор и панель с обвязкой вокруг него. Служит порогом
// terminal::enter и границей кадра-сообщения о тесном терминале.
struct LayoutMetrics {
  int32_t columns;
  int32_t rows;
};

constexpr LayoutMetrics layoutMetrics(const Level & level) noexcept {
  return LayoutMetrics{level.columns + c_layoutExtraColumns, level.rows + c_layoutExtraRows};
}

// Рамки поля и панели и строка подсказок под полем. Панель пустая: счётчики рисует drawPanel.
void drawLayout(terminal::Screen & screen, const Level & level) noexcept;

// Клетки уровня со сдвигом (2, 2): стены, цели, затем ящики и игрок поверх.
void drawField(terminal::Screen & screen, const GameState & state) noexcept;

// Номер уровня, заголовок и счётчики внутри рамки панели.
void drawPanel(terminal::Screen & screen, const GameState & state) noexcept;

// Плашка поверх раскладки в фазах levelComplete и setComplete; в playing — ничего.
void drawOverlay(terminal::Screen & screen, const GameState & state) noexcept;

// Кадр-сообщение о терминале меньше раскладки: состояние партии не трогает.
void drawTooSmall(terminal::Screen & screen, const GameState & state) noexcept;

} // namespace sokoban::view

#endif // SAMPLES_SOKOBAN_SOKOBAN_VIEW_HPP_
