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
#include <cstring>

#include <fcntl.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#include "sokoban_view.hpp"
#include "terminal_input.hpp"
#include "terminal_screen.hpp"

namespace {

terminal::Screen screen{};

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

// Границы пишутся из аргументов и констант: порог у сокобана зависит от раскладки уровня.
void reportTooSmall(int32_t minColumns, int32_t minRows) noexcept {
  const terminal::Size size = terminal::querySize();

  char   message[128]  = "Terminal must fit between ";
  size_t length        = std::strlen(message);
  length              += terminal::writeDecimal(message + length, static_cast<uint32_t>(minColumns));
  message[length++]    = 'x';
  length              += terminal::writeDecimal(message + length, static_cast<uint32_t>(minRows));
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

  toy::application::ConsoleApplication::writeErrorLine(toy::StringView{message});
}

void reportEnterFailure(terminal::EnterResult enterResult) noexcept {
  switch (enterResult) {
    case terminal::EnterResult::ok:
      break;
    case terminal::EnterResult::notATerminal:
      toy::application::ConsoleApplication::writeErrorLine(
        toy::StringView{"Sokoban sample needs an interactive terminal"}
      );
      break;
    case terminal::EnterResult::tooSmall:
      break;
    case terminal::EnterResult::setupFailed:
      toy::application::ConsoleApplication::writeErrorLine(
        toy::StringView{"Failed to switch the terminal to raw mode"}
      );
      break;
  }
}

// Байты файла уровней: ёмкость по спеке — 131 072, последний байт остаётся под terminator.
std::array<char, 131072> levelBytes{};

// Добавляет текст в diagnostic-буфер, обрезая по его ёмкости; возвращает новую длину.
size_t append(char (&message)[128], size_t length, toy::StringView text) noexcept {
  for (size_t index = 0; index < text.size() && length + 1 < sizeof(message); ++index)
    message[length++] = text[index];
  message[length] = '\0';
  return length;
}

// Причина отказа разбора по значению ParseError; none сюда не доходит.
toy::StringView parseReason(sokoban::ParseError error) noexcept {
  switch (error) {
    case sokoban::ParseError::none:
      return toy::StringView{"no error"};
    case sokoban::ParseError::emptyFile:
      return toy::StringView{"file has no maps"};
    case sokoban::ParseError::noPlayer:
      return toy::StringView{"map must have exactly one player"};
    case sokoban::ParseError::noBoxes:
      return toy::StringView{"map has no boxes"};
    case sokoban::ParseError::tooFewGoals:
      return toy::StringView{"fewer goals than boxes"};
    case sokoban::ParseError::tooWide:
      return toy::StringView{"map is wider than 48 cells"};
    case sokoban::ParseError::tooTall:
      return toy::StringView{"map is taller than 30 rows"};
    case sokoban::ParseError::tooManyBoxes:
      return toy::StringView{"more than 64 boxes"};
    case sokoban::ParseError::tooManyLevels:
      return toy::StringView{"more than 64 levels"};
    case sokoban::ParseError::exceedsScreen:
      return toy::StringView{"map does not fit the screen layout"};
    case sokoban::ParseError::unknownGlyph:
      return toy::StringView{"unknown map character"};
  }

  // Switch полон: default спрятал бы новый enumerator, а хвост требует GCC под -Werror=return-type.
  return toy::StringView{"unrecognized error"};
}

// Путь файла рядом с исполняемым: каталог executable плюс имя. false — путь не собран.
bool levelsPath(char (&path)[4096]) noexcept {
  constexpr toy::StringView fileName{"/sokoban_levels.txt"};

#if defined(__APPLE__)
  uint32_t size = 4096;
  if (_NSGetExecutablePath(path, &size) != 0)
    return false;
#else
  const ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
  if (length <= 0)
    return false;
  path[length] = '\0';
#endif

  const char * slash = std::strrchr(path, '/');
  if (slash == nullptr)
    return false;

  const size_t directory = static_cast<size_t>(slash - path);
  if (directory + fileName.size() + 1 > sizeof(path))
    return false;

  for (size_t index = 0; index < fileName.size(); ++index)
    path[directory + index] = fileName[index];
  path[directory + fileName.size()] = '\0';
  return true;
}

// Поиск и чтение файла уровней; false — диагноз уже напечатан в stderr.
bool loadLevels(sokoban::LevelSet & set) noexcept {
  char path[4096]{};
  if (!levelsPath(path)) {
    toy::application::ConsoleApplication::writeErrorLine(
      toy::StringView{"Failed to find the executable to locate the levels file"}
    );
    return false;
  }

  const int descriptor = ::open(path, O_RDONLY);
  if (descriptor < 0) {
    // Путь печатается отдельной строкой: в char[128] он не умещается вместе с текстом.
    toy::application::ConsoleApplication::writeErrorLine(
      toy::StringView{"Sokoban sample needs a levels file next to the executable"}
    );
    toy::application::ConsoleApplication::writeErrorLine(toy::StringView{path});
    return false;
  }

  size_t length   = 0;
  bool   failure  = false;
  bool   tooLarge = false;
  for (;;) {
    const ssize_t chunk = ::read(descriptor, levelBytes.data() + length, levelBytes.size() - 1 - length);
    if (chunk > 0) {
      length += static_cast<size_t>(chunk);
      continue;
    }
    failure = chunk < 0;
    break;
  }
  if (!failure && length == levelBytes.size() - 1) {
    char probe{};
    tooLarge = ::read(descriptor, &probe, 1) != 0;
    failure  = tooLarge;
  }
  ::close(descriptor);

  if (failure) {
    toy::application::ConsoleApplication::writeErrorLine(
      tooLarge ? toy::StringView{"Failed to read the levels file — it is larger than 131072 bytes"}
               : toy::StringView{"Failed to read the levels file"}
    );
    toy::application::ConsoleApplication::writeErrorLine(toy::StringView{path});
    return false;
  }

  levelBytes[length]                = '\0';
  const sokoban::ParseResult parsed = sokoban::parseLevels(toy::StringView{levelBytes.data()});
  if (parsed.error != sokoban::ParseError::none) {
    char   message[128]  = "Level ";
    size_t size          = std::strlen(message);
    size                += terminal::writeDecimal(message + size, static_cast<uint32_t>(parsed.failedLevel));
    message[size++]      = ':';
    message[size++]      = ' ';
    message[size]        = '\0';
    append(message, size, parseReason(parsed.error));
    toy::application::ConsoleApplication::writeErrorLine(toy::StringView{message});
    return false;
  }

  set = parsed.set;
  return true;
}

sokoban::LevelSet  levelSet{};
sokoban::GameState state{};

// Клавиша на экране победы — следующий уровень или набор заново; на playing стрелки шагают.
void advanceScreen(sokoban::GameState & gameState, const sokoban::LevelSet & set, bool & dirty) noexcept {
  if (gameState.phase == sokoban::Phase::levelComplete)
    sokoban::openNextLevel(gameState, set);
  else if (gameState.phase == sokoban::Phase::setComplete)
    sokoban::startLevel(gameState, set.levels[0], 0, set.count);
  else
    return;

  dirty = true;
}

// Ни одна клавиша не меняет смысла между фазами: quit, undo и restart значат одно на любом экране.
void dispatchKey(sokoban::GameState & gameState, const sokoban::LevelSet & set, terminal::Key key, bool & running,
                 bool & dirty) noexcept {
  switch (key) {
    case terminal::Key::none:
      return;
    case terminal::Key::quit:
      running = false;
      return;
    case terminal::Key::undo:
      if (sokoban::undo(gameState))
        dirty = true;
      return;
    case terminal::Key::restart:
      sokoban::restartLevel(gameState);
      dirty = true;
      return;
    case terminal::Key::left:
    case terminal::Key::right:
    case terminal::Key::up:
    case terminal::Key::down:
      break;
  }

  const sokoban::Direction direction = key == terminal::Key::left    ? sokoban::Direction::left
                                       : key == terminal::Key::right ? sokoban::Direction::right
                                       : key == terminal::Key::up    ? sokoban::Direction::up
                                                                     : sokoban::Direction::down;

  if (gameState.phase != sokoban::Phase::playing) {
    // Стрелка на экране победы — «любая прочая клавиша»: ведёт набор вперёд, шаг не делается.
    advanceScreen(gameState, set, dirty);
    return;
  }

  sokoban::step(gameState, direction);
  // Упёршийся толчок не меняет состояние, но перерисовка дешевле проверки: кадр соберётся тем же.
  dirty = true;
}

// Порог — раскладка текущего уровня, поэтому размер смотрим каждый проход: следующий уровень больше первого.
bool fitsLayout(const sokoban::GameState & gameState, const terminal::Size & size) noexcept {
  const sokoban::view::LayoutMetrics metrics = sokoban::view::layoutMetrics(gameState.level);
  return size.columns >= metrics.columns && size.rows >= metrics.rows;
}

} // namespace

class SokobanSampleApp final : public toy::application::ConsoleApplication {
public:
  constexpr explicit SokobanSampleApp(const toy::application::Version & version) noexcept
    : ConsoleApplication(version) {}

private:
  bool runInternal() noexcept override;
};

bool SokobanSampleApp::runInternal() noexcept {
  toy::assertion::initialize();
  toy::assertion::setCallbacks(reportAssertion, nullptr);

  // Файл уровней читается до alternate screen: отказ виден в обычном режиме терминала.
  if (!loadLevels(levelSet)) {
    toy::assertion::deInitialize();
    return false;
  }

  const sokoban::view::LayoutMetrics metrics     = sokoban::view::layoutMetrics(levelSet.levels[0]);
  const terminal::EnterResult        enterResult = terminal::enter(metrics.columns, metrics.rows);
  if (enterResult == terminal::EnterResult::tooSmall) {
    reportTooSmall(metrics.columns, metrics.rows);
    toy::assertion::deInitialize();
    return false;
  }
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

  const terminal::Size startSize = terminal::querySize();
  screen.resize(startSize.columns, startSize.rows);

  sokoban::startLevel(state, levelSet.levels[0], 0, levelSet.count);

  bool running = true;
  bool dirty   = true;
  // Партия стоит, пока терминал меньше раскладки текущего уровня: клавиши не применяются.
  bool frozen  = false;

  std::array<terminal::Key, terminal::c_maxEventsPerFrame> keys{};

  while (running) {
    const terminal::Size now  = terminal::querySize();
    const bool           fits = fitsLayout(state, now);

    if (terminal::consumeResizeFlag() || fits != !frozen)
      screen.resize(now.columns, now.rows);

    if (!fits) {
      sokoban::view::drawTooSmall(screen, state);
      screen.present();
      frozen = true;
      dirty  = false;
    } else {
      if (dirty || frozen) {
        screen.clear(U' ', 0);
        sokoban::view::drawLayout(screen, state.level);
        sokoban::view::drawField(screen, state);
        sokoban::view::drawPanel(screen, state);
        sokoban::view::drawOverlay(screen, state);
        screen.present();
        dirty = false;
      }
      frozen = false;
    }

    // Сон до байта; EINTR от SIGWINCH тоже будит — размер пересматривается каждый проход.
    if (!terminal::waitForInput(terminal::c_indefiniteTimeout))
      continue;

    const size_t count = terminal::readKeys(keys);
    // Партия стоит: ввод вычитывается и выбрасывается — иначе непродочитанные байты держат poll
    // готовым, и цикл крутится на пустом месте.
    if (frozen)
      continue;

    // Байты пришли, клавиши не собраны: на экране победы это «любая прочая клавиша». Незавершённый
    // эскейп — ещё не нажатие, он ждёт продолжения.
    if (count == 0 && !terminal::hasPartialInput())
      advanceScreen(state, levelSet, dirty);

    for (size_t index = 0; index < count; ++index)
      dispatchKey(state, levelSet, keys[index], running, dirty);
  }

  toy::assertion::deInitialize();
  return true;
}

IMPLEMENT_CONSOLE_APP(SokobanSampleApp)

#endif // defined(__linux__) || defined(__APPLE__)
