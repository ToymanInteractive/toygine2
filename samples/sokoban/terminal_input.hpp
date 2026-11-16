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

#ifndef SAMPLES_SOKOBAN_TERMINAL_INPUT_HPP_
#define SAMPLES_SOKOBAN_TERMINAL_INPUT_HPP_

#include <cstddef>
#include <cstdint>
#include <span>

namespace terminal {

// Клавиша, распознанная из байтов stdin. none ни откуда не приходит: readKeys заполняет
// события только настоящими нажатиями.
enum class Key : uint8_t {
  none,
  left,
  right,
  up,
  down,
  undo,
  restart,
  quit,
};

// Верх числа событий, разбираемых за один кадр: очередь фиксированная, излишек отбрасывается.
inline constexpr size_t c_maxEventsPerFrame = 64;

// Значение таймаута waitForInput, означающее сон без таймаута — poll с -1.
inline constexpr uint32_t c_indefiniteTimeout = 0xFFFFFFFFU;

// Ждёт готовность stdin через poll с таймаутом в микросекундах; флаги fcntl не трогает.
// true — есть POLLIN, false — таймаут, сигнал или ошибка опроса.
bool waitForInput(uint32_t timeoutMicroseconds) noexcept;

// Один read stdin, разбор в события; незавершённая последовательность в хвосте переносится
// в следующее чтение. Возвращает число разобранных клавиш, не больше out.size().
size_t readKeys(std::span<Key> out) noexcept;

// true — в хвосте чтения осталась незавершённая эскейп-последовательность: это ещё не нажатие.
bool hasPartialInput() noexcept;

} // namespace terminal

#endif // SAMPLES_SOKOBAN_TERMINAL_INPUT_HPP_
