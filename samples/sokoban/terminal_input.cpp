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

#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <span>
#include <utility>

#include <poll.h>
#include <unistd.h>

#include "terminal_input.hpp"

namespace terminal {

static_assert(std::to_underlying(Key::none) == 0, "none должен быть нулём: пустые слоты читаются как none");
static_assert(c_maxEventsPerFrame == 64, "ёмкость очереди событий фиксирована спекой");

namespace {

constexpr uint8_t c_escapeByte = 0x1B;
constexpr size_t  c_readChunk  = 256;
constexpr size_t  c_maxPending = 8;

std::array<uint8_t, c_maxPending> pending{};
size_t                            pendingLength{};

Key arrowKey(uint8_t terminator) noexcept {
  switch (terminator) {
    case 'A':
      return Key::up;
    case 'B':
      return Key::down;
    case 'C':
      return Key::right;
    case 'D':
      return Key::left;
    default:
      return Key::none;
  }
}

// Разбирает эскейп-последовательность, начинающуюся с run[0] == ESC. Возвращает число съеденных
// байт либо 0, если последовательность в run ещё не завершена, и тогда её конец переносится.
// Съедается вся последовательность целиком: F1 присылает ESC O P, и разбор по байтам выдал бы
// из P нажатие pause — фантом, которого в таблице привязок нет.
size_t scanEscape(std::span<const uint8_t> run, Key & key) noexcept {
  key = Key::none;

  if (run.size() < 2)
    return 0;
  // Всё, кроме CSI и SS3, двухбайтовое: ESC 7, ESC =, функциональные клавиши других кодов.
  if (run[1] != '[' && run[1] != 'O')
    return 2;

  for (size_t offset = 2; offset < run.size(); ++offset) {
    if (run[offset] < 0x40 || run[offset] > 0x7E)
      continue;
    if (offset == 2 && run[offset] >= 'A' && run[offset] <= 'D')
      key = arrowKey(run[offset]);
    return offset + 1;
  }
  return 0;
}

Key plainKey(uint8_t byte) noexcept {
  switch (byte) {
    case 0x03:
      return Key::quit;
    case 0x7F:
      return Key::undo;
    case 'u':
    case 'U':
      return Key::undo;
    case 'r':
    case 'R':
      return Key::restart;
    case 'q':
    case 'Q':
      return Key::quit;
    default:
      return Key::none;
  }
}

} // namespace

bool waitForInput(uint32_t timeoutMicroseconds) noexcept {
  if (timeoutMicroseconds == c_indefiniteTimeout) {
    pollfd    descriptor{STDIN_FILENO, POLLIN, 0};
    const int ready = poll(&descriptor, 1, -1);
    // false и при EINTR: сигнал будит цикл, чтобы тот посмотрел флаг ресайза.
    return ready > 0 && (descriptor.revents & POLLIN) != 0;
  }

  uint32_t remainingMilliseconds = (timeoutMicroseconds + 999) / 1000;

  timespec start{};
  clock_gettime(CLOCK_MONOTONIC, &start);

  for (;;) {
    pollfd    descriptor{STDIN_FILENO, POLLIN, 0};
    const int ready = poll(&descriptor, 1, static_cast<int>(remainingMilliseconds));

    if (ready > 0)
      return (descriptor.revents & POLLIN) != 0;
    if (ready == 0)
      return false;
    if (errno != EINTR)
      return false;

    // Прерывание сигналом не съедает таймаут: остаток пересчитывается по монотонным часам.
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    const int64_t elapsedMilliseconds = static_cast<int64_t>(now.tv_sec - start.tv_sec) * 1000
                                        + (now.tv_nsec - start.tv_nsec) / 1000000;
    if (elapsedMilliseconds >= static_cast<int64_t>(remainingMilliseconds))
      return false;
    remainingMilliseconds = static_cast<uint32_t>(static_cast<int64_t>(remainingMilliseconds) - elapsedMilliseconds);
    start                 = now;
  }
}

size_t readKeys(std::span<Key> out) noexcept {
  std::array<uint8_t, c_readChunk> chunk{};
  std::memcpy(chunk.data(), pending.data(), pendingLength);

  size_t total            = pendingLength;
  pendingLength           = 0;
  const ssize_t bytesRead = read(STDIN_FILENO, chunk.data() + total, chunk.size() - total);
  if (bytesRead > 0)
    total += static_cast<size_t>(bytesRead);

  size_t emitted = 0;
  size_t index   = 0;

  while (index < total && emitted < out.size()) {
    if (chunk[index] != c_escapeByte) {
      if (const Key key = plainKey(chunk[index]); key != Key::none)
        out[emitted++] = key;
      ++index;
      continue;
    }

    Key          key   = Key::none;
    const size_t eaten = scanEscape(std::span<const uint8_t>{chunk.data() + index, total - index}, key);

    if (eaten == 0) {
      const size_t tail = total - index;
      // Незавершённую последовательность переносим в начало следующего чтения; длиннее
      // переносимого хвоста она быть не может — это мусор, который не соберётся в клавишу.
      if (tail <= c_maxPending) {
        pendingLength = tail;
        std::memcpy(pending.data(), chunk.data() + index, tail);
      }
      break;
    }

    if (key != Key::none)
      out[emitted++] = key;
    index += eaten;
  }

  return emitted;
}

bool hasPartialInput() noexcept {
  return pendingLength != 0;
}

} // namespace terminal
