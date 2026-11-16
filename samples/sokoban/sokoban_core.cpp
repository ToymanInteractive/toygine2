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

#include "sokoban_core.hpp"

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#####\n#@$.#\n#####"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 2);

    int32_t occupied = 0;
    for (const uint8_t cell : state.boxAt)
      occupied += cell != 0 ? 1 : 0;

    return parsed.error == sokoban::ParseError::none && state.levelIndex == 0 && state.levelTotal == 2
           && state.player.column == 1 && state.player.row == 1 && state.boxCount == 1 && state.boxes[0].column == 2
           && state.boxes[0].row == 1 && state.boxAt[sokoban::cellIndexOf({2, 1})] == 1 && occupied == 1
           && state.phase == sokoban::Phase::playing && state.moves == 0 && state.pushes == 0 && state.undoHead == 0
           && state.undoCount == 0;
  }(),
  "старт уровня берёт игрока и ящики из уровня и строит сетку занятости"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#####\n#@$.#\n#####"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 2);
    state.setMoves  = 5;
    state.setPushes = 7;

    sokoban::startLevel(state, parsed.set.levels[0], 1, 2);
    if (state.setMoves != 5 || state.setPushes != 7)
      return false;

    sokoban::startLevel(state, parsed.set.levels[0], 0, 2);
    return state.setMoves == 0 && state.setPushes == 0;
  }(),
  "следующий уровень копит итоги набора, рестарт набора обнуляет их"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"######\n#@ $.#\n######"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::left);
    if (state.moves != 0 || state.undoCount != 0 || state.player.column != 1 || state.player.row != 1)
      return false;

    sokoban::step(state, sokoban::Direction::right);
    return state.moves == 1 && state.pushes == 0 && state.player.column == 2 && state.player.row == 1
           && state.undoCount == 1 && state.undoHead == 1 && state.undoLog[0].direction == sokoban::Direction::right
           && !state.undoLog[0].pushed;
  }(),
  "шаг в стену — не ход, шаг на свободный пол — ход без толчка"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"######\n#@$ .#\n######"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::right);
    return state.moves == 1 && state.pushes == 1 && state.player.column == 2 && state.boxes[0].column == 3
           && state.boxes[0].row == 1 && state.boxAt[sokoban::cellIndexOf({3, 1})] == 1
           && state.boxAt[sokoban::cellIndexOf({2, 1})] == 0 && state.undoLog[0].pushed;
  }(),
  "толчок переносит ящик и помечает запись журнала"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#######\n#@$$..#\n#######"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::right);
    return state.moves == 0 && state.pushes == 0 && state.undoCount == 0 && state.player.column == 1
           && state.boxes[0].column == 2 && state.boxes[1].column == 3;
  }(),
  "ящик в ящик — не ход"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#####\n#@$##\n##.##\n#####"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::right);
    return state.moves == 0 && state.pushes == 0 && state.undoCount == 0 && state.boxes[0].column == 2;
  }(),
  "ящик, упёртый в стену — не ход"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#@$##\n#.###"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::up);
    return state.moves == 0 && state.player.row == 0 && state.boxes[0].column == 2;
  }(),
  "клетка за пределами карты ведёт себя как стена"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"######\n#@ $.#\n######"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);
    state.phase = sokoban::Phase::levelComplete;

    sokoban::step(state, sokoban::Direction::right);
    return state.moves == 0 && state.player.column == 1;
  }(),
  "вне фазы playing шаг не меняет состояние"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#####\n#@$.#\n#####"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::right);
    return parsed.error == sokoban::ParseError::none && sokoban::boxesOnGoals(state) == 1
           && state.phase == sokoban::Phase::levelComplete;
  }(),
  "последний ящик на цели завершает уровень"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"########\n#@$..$.#\n########"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::right);
    return parsed.error == sokoban::ParseError::none && state.pushes == 1 && sokoban::boxesOnGoals(state) == 1
           && state.boxCount == 2 && state.phase == sokoban::Phase::playing;
  }(),
  "один из двух ящиков на цели — уровень ещё играется"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"######\n#@*$.#\n######"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    return parsed.error == sokoban::ParseError::none && state.boxCount == 2 && state.phase == sokoban::Phase::playing;
  }(),
  "ящик на цели в стартовой карте считается, но уровень не завершает"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#######\n#@$  .#\n#     #\n#######"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::right);
    sokoban::step(state, sokoban::Direction::down);
    if (parsed.error != sokoban::ParseError::none || state.moves != 2 || state.pushes != 1 || state.undoCount != 2)
      return false;
    if (!sokoban::undo(state) || !sokoban::undo(state))
      return false;

    return state.player.column == 1 && state.player.row == 1 && state.boxes[0].column == 2 && state.boxes[0].row == 1
           && state.boxAt[sokoban::cellIndexOf({2, 1})] == 1 && state.boxAt[sokoban::cellIndexOf({3, 1})] == 0
           && state.moves == 0 && state.pushes == 0 && state.setMoves == 0 && state.setPushes == 0
           && state.undoCount == 0 && state.undoHead == 0 && state.phase == sokoban::Phase::playing;
  }(),
  "два отката возвращают игрока и ящик на стартовые клетки и обнуляют счётчики"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#####\n#@$.#\n#####"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    sokoban::step(state, sokoban::Direction::right);
    if (parsed.error != sokoban::ParseError::none || state.phase != sokoban::Phase::levelComplete)
      return false;

    return sokoban::undo(state) && state.phase == sokoban::Phase::playing && sokoban::boxesOnGoals(state) == 0
           && state.player.column == 1 && state.boxes[0].column == 2;
  }(),
  "откат выводит из победы уровня: финальный толчок не запирает партию"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#####\n#@$.#\n#####"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);

    if (sokoban::undo(state))
      return false;

    sokoban::step(state, sokoban::Direction::right);
    state.phase = sokoban::Phase::setComplete;
    if (sokoban::undo(state))
      return false;

    return state.player.column == 2 && state.boxes[0].column == 3 && state.moves == 1;
  }(),
  "пустой журнал и фаза setComplete не откатываются"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#######\n#@$  .#\n#     #\n#######"});
    sokoban::GameState         state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 1);
    if (parsed.error != sokoban::ParseError::none)
      return false;

    state.undoLog[0] = sokoban::MoveRecord{sokoban::Direction::right, true};
    state.undoHead   = 0;
    state.undoCount  = sokoban::c_maxUndoDepth;
    state.moves      = sokoban::c_maxUndoDepth;
    sokoban::step(state, sokoban::Direction::down);

    if (state.undoCount != sokoban::c_maxUndoDepth || state.undoHead != 1)
      return false;

    const bool forgotten = state.undoLog[0].direction == sokoban::Direction::down && !state.undoLog[0].pushed;
    sokoban::undo(state);
    return forgotten && state.undoCount == sokoban::c_maxUndoDepth - 1 && state.moves == sokoban::c_maxUndoDepth;
  }(),
  "полное кольцо забывает старейший ход, откат до старта уровня не доходит"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevels(
      toy::StringView{"#####\n#@$.#\n#####\n\n#######\n#@ $ .#\n#######\n"}
    );
    if (parsed.error != sokoban::ParseError::none || parsed.set.count != 2)
      return false;

    sokoban::GameState state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, parsed.set.count);
    sokoban::step(state, sokoban::Direction::right);
    if (state.phase != sokoban::Phase::levelComplete)
      return false;

    sokoban::openNextLevel(state, parsed.set);
    return state.levelIndex == 1 && state.levelTotal == 2 && state.phase == sokoban::Phase::playing && state.moves == 0
           && state.pushes == 0 && state.undoCount == 0 && state.undoHead == 0 && state.setMoves == 1
           && state.setPushes == 1 && state.player.column == 1 && state.boxes[0].column == 3;
  }(),
  "следующий уровень грузится, итоги набора остаются"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevels(
      toy::StringView{"#####\n#@$.#\n#####\n\n#######\n#@ $ .#\n#######\n"}
    );
    if (parsed.error != sokoban::ParseError::none)
      return false;

    sokoban::GameState state{};
    sokoban::startLevel(state, parsed.set.levels[1], 1, parsed.set.count);
    state.phase = sokoban::Phase::levelComplete;

    sokoban::openNextLevel(state, parsed.set);
    return state.phase == sokoban::Phase::setComplete && state.levelIndex == 1 && state.boxCount == 1;
  }(),
  "после последнего уровня — setComplete, уровень не меняется"
);

static_assert(
  [] {
    const sokoban::ParseResult parsed = sokoban::parseLevel(toy::StringView{"#####\n#@$.#\n#####"});
    if (parsed.error != sokoban::ParseError::none)
      return false;

    sokoban::GameState state{};
    sokoban::startLevel(state, parsed.set.levels[0], 0, 3);
    sokoban::step(state, sokoban::Direction::right);
    if (state.phase != sokoban::Phase::levelComplete)
      return false;

    sokoban::restartLevel(state);
    return state.phase == sokoban::Phase::playing && state.moves == 0 && state.pushes == 0 && state.undoCount == 0
           && state.undoHead == 0 && state.setMoves == 1 && state.setPushes == 1 && state.levelIndex == 0
           && state.levelTotal == 3 && state.player.column == 1 && state.boxes[0].column == 2
           && state.boxAt[sokoban::cellIndexOf({2, 1})] == 1 && state.boxAt[sokoban::cellIndexOf({3, 1})] == 0;
  }(),
  "рестарт уровня чистит журнал и счётчики уровня, итоги набора сохраняет"
);
