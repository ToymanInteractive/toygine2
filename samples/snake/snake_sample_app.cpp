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

#include <application.hpp>

#if defined(__linux__) || defined(__APPLE__)

#include <array>
#include <bit>
#include <cstring>
#include <ctime>

#include <unistd.h>

#include "snake_view.hpp"
#include "terminal_input.hpp"
#include "terminal_screen.hpp"

namespace {

terminal::Screen screen{};

// Рендер не чаще 60 Гц: кадр на 16 667 мкс, ожидание ввода делает сам poll.
constexpr uint64_t c_frameMicroseconds = 16667;

constexpr uint8_t c_colorMessage = 252;

uint64_t nowMicroseconds() noexcept {
  timespec now{};
  clock_gettime(CLOCK_MONOTONIC, &now);
  return static_cast<uint64_t>(now.tv_sec) * 1000000ULL + static_cast<uint64_t>(now.tv_nsec) / 1000ULL;
}

// Сид из наносекунд монотонных часов, смешанных с pid и адресом стековой переменной: std::random_device
// не используется — он может бросить исключение, а исключения выключены.
uint64_t makeSeed() noexcept {
  timespec now{};
  clock_gettime(CLOCK_MONOTONIC, &now);

  uint64_t state  = static_cast<uint64_t>(now.tv_sec) * 1000000000ULL + static_cast<uint64_t>(now.tv_nsec);
  state          ^= static_cast<uint64_t>(toy::application::ConsoleApplication::pid()) << 32;
  const char probe{};
  state ^= std::bit_cast<uint64_t>(&probe);
  return snake::splitmix64(state);
}

toy::assertion::Action reportAssertion(const char * assertionString) noexcept {
  terminal::leave();

  const ssize_t written = write(STDERR_FILENO, assertionString, std::strlen(assertionString));
  static_cast<void>(written);

  return toy::assertion::Action::Break;
}

class TerminalGuard final {
public:
  TerminalGuard() noexcept = default;

  TerminalGuard(const TerminalGuard &)             = delete;
  TerminalGuard & operator=(const TerminalGuard &) = delete;
  TerminalGuard(TerminalGuard &&)                  = delete;
  TerminalGuard & operator=(TerminalGuard &&)      = delete;

  ~TerminalGuard() noexcept {
    terminal::leave();
  }
};

// Сообщение о недопустимом размере: границы окна из констант и текущий размер. Границы пишутся из констант:
// ёмкость кадрового буфера уже поднималась, и литерал устарел бы молча.
void formatSizeLimits(char * message, const terminal::Size & size) noexcept {
  size_t length      = std::strlen(message);
  length            += terminal::writeDecimal(message + length, static_cast<uint32_t>(terminal::c_minColumns));
  message[length++]  = 'x';
  length            += terminal::writeDecimal(message + length, static_cast<uint32_t>(terminal::c_minRows));
  std::memcpy(message + length, " and ", 5);
  length            += 5;
  length            += terminal::writeDecimal(message + length, static_cast<uint32_t>(terminal::c_maxColumns));
  message[length++]  = 'x';
  length            += terminal::writeDecimal(message + length, static_cast<uint32_t>(terminal::c_maxRows));
  std::memcpy(message + length, "; current size ", 15);
  length            += 15;
  length            += terminal::writeDecimal(message + length, static_cast<uint32_t>(size.columns));
  message[length++]  = 'x';
  length            += terminal::writeDecimal(message + length, static_cast<uint32_t>(size.rows));
  message[length]    = '\0';
}

void reportTooSmall() noexcept {
  char message[128] = "Terminal must fit between ";
  formatSizeLimits(message, terminal::querySize());
  toy::application::ConsoleApplication::writeErrorLine(toy::StringView{message});
}

// Кадр с сообщением вместо партии: терминал за пределами окна размеров, время партии стоит.
void drawSizeMessage(const terminal::Size & size) noexcept {
  char message[128] = "Terminal must fit between ";
  formatSizeLimits(message, size);

  screen.clear(U' ', 0);
  screen.putText(screen.columns() / 2 - 30, screen.rows() / 2, toy::StringView{message}, c_colorMessage);
  screen.present();
}

void reportEnterFailure(terminal::EnterResult enterResult) noexcept {
  switch (enterResult) {
    case terminal::EnterResult::ok:
      break;
    case terminal::EnterResult::notATerminal:
      toy::application::ConsoleApplication::writeErrorLine(
        toy::StringView{"Snake sample needs an interactive terminal"}
      );
      break;
    case terminal::EnterResult::tooSmall:
      reportTooSmall();
      break;
    case terminal::EnterResult::setupFailed:
      toy::application::ConsoleApplication::writeErrorLine(
        toy::StringView{"Failed to switch the terminal to raw mode"}
      );
      break;
  }
}

snake::Direction keyDirection(terminal::Key key) noexcept {
  switch (key) {
    case terminal::Key::left:
      return snake::Direction::left;
    case terminal::Key::right:
      return snake::Direction::right;
    case terminal::Key::up:
      return snake::Direction::up;
    default:
      return snake::Direction::down;
  }
}

void dispatchKey(snake::GameState & state, terminal::Key key, bool & running) noexcept {
  switch (key) {
    case terminal::Key::none:
      break;
    case terminal::Key::left:
    case terminal::Key::right:
    case terminal::Key::up:
    case terminal::Key::down:
      snake::setDirection(state, keyDirection(key));
      break;
    case terminal::Key::pause:
      snake::togglePause(state);
      break;
    case terminal::Key::restart:
      // Новая партия — только с экрана итогов; в игре R игнорируется.
      if (state.phase == snake::Phase::gameOver)
        snake::startGame(state, makeSeed());
      break;
    case terminal::Key::quit:
      running = false;
      break;
  }
}

} // namespace

class SnakeSampleApp final : public toy::application::ConsoleApplication {
public:
  constexpr explicit SnakeSampleApp(const toy::application::Version & version) noexcept
    : ConsoleApplication(version) {}

private:
  bool runInternal() noexcept override;
};

bool SnakeSampleApp::runInternal() noexcept {
  toy::assertion::initialize();
  toy::assertion::setCallbacks(reportAssertion, nullptr);

  const terminal::EnterResult enterResult = terminal::enter();
  if (enterResult != terminal::EnterResult::ok) {
    reportEnterFailure(enterResult);
    toy::assertion::deInitialize();
    return false;
  }

  const TerminalGuard terminalGuard{};

  if (!terminal::installResizeHandler()) {
    toy::application::ConsoleApplication::writeErrorLine(toy::StringView{"Failed to install the resize handler"});
    toy::assertion::deInitialize();
    return false;
  }

  const terminal::Size size = terminal::querySize();
  screen.resize(size.columns, size.rows);

  snake::GameState game{};
  snake::startGame(game, makeSeed());

  std::array<char, 34> versionText{'v'};
  static_assert(versionText.size() >= 1 + 3 * 10 + 2 + 1,
                "буфер версии держит худший случай: v, три компонента по 10 цифр, две точки, терминатор");
  size_t versionLength          = 1;
  versionLength                += terminal::writeDecimal(versionText.data() + versionLength, version().major);
  versionText[versionLength++]  = '.';
  versionLength                += terminal::writeDecimal(versionText.data() + versionLength, version().minor);
  versionText[versionLength++]  = '.';
  versionLength                += terminal::writeDecimal(versionText.data() + versionLength, version().patch);
  versionText[versionLength]    = '\0';

  bool     running = true;
  uint64_t last    = nowMicroseconds();
  uint64_t accumulator{};

  while (running) {
    const uint64_t sinceLastFrame = nowMicroseconds() - last;
    const uint32_t frameTimeout   = sinceLastFrame < c_frameMicroseconds
                                      ? static_cast<uint32_t>(c_frameMicroseconds - sinceLastFrame)
                                      : 0U;

    const bool inputReady = terminal::waitForInput(frameTimeout);

    // Обе границы обязательны: буферы экрана статические, ёмкостью c_maxColumns × c_maxRows, и resize за
    // пределы ёмкости — запись вне массива. Phase не меняется, чтобы тесный терминал не снял паузу.
    bool sizeValid = true;
    if (terminal::consumeResizeFlag()) {
      const terminal::Size current = terminal::querySize();
      if (current.columns < terminal::c_minColumns || current.rows < terminal::c_minRows
          || current.columns > terminal::c_maxColumns || current.rows > terminal::c_maxRows) {
        drawSizeMessage(current);
        sizeValid = false;
      } else {
        screen.resize(current.columns, current.rows);
      }
    }

    if (!sizeValid) {
      // Время партии стоит: кадровая база пересчитывается без переноса в симуляцию, иначе цикл закрутится вхолостую.
      last        = nowMicroseconds();
      accumulator = 0;
      continue;
    }

    if (inputReady) {
      std::array<terminal::Key, terminal::c_maxEventsPerFrame> keys{};
      const size_t                                             keyCount = terminal::readKeys(keys);
      for (size_t index = 0; index < keyCount; ++index)
        dispatchKey(game, keys[index], running);
    }

    const uint64_t now   = nowMicroseconds();
    uint64_t       delta = now - last;
    last                 = now;
    if (delta > snake::c_maxFrameMicroseconds)
      delta = snake::c_maxFrameMicroseconds;

    accumulator    += delta;
    uint32_t steps  = 0;
    while (accumulator >= snake::c_simulationStepMicroseconds && steps < snake::c_maxStepsPerFrame) {
      accumulator -= snake::c_simulationStepMicroseconds;
      ++steps;
      snake::advance(game, snake::c_simulationStepMicroseconds);
    }

    screen.clear(U' ', 0);
    snake::view::drawLayout(screen);
    snake::view::drawField(screen, game);
    snake::view::drawCounters(screen, game);
    snake::view::drawOverlay(screen, game, toy::StringView{versionText.data()});
    screen.present();
  }

  toy::assertion::deInitialize();
  return true;
}

IMPLEMENT_CONSOLE_APP(SnakeSampleApp)

#endif // defined(__linux__) || defined(__APPLE__)
