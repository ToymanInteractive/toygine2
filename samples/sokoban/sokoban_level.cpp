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

#include "sokoban_level.hpp"

static_assert(sokoban::cellIndexOf({3, 2}) == 99, "row * 48 + column");

static_assert([] {
  const sokoban::ParseResult result = sokoban::parseLevel(toy::StringView{"#####\n#@$.#\n#####\n"});
  const sokoban::Level &     level  = result.set.levels[0];
  return result.error == sokoban::ParseError::none && result.set.count == 1 && level.columns == 5 && level.rows == 3
         && level.player.column == 1 && level.player.row == 1 && level.boxCount == 1 && level.boxes[0].column == 2
         && level.boxes[0].row == 1 && level.cells[sokoban::cellIndexOf({0, 0})] == sokoban::Cell::wall
         && level.cells[sokoban::cellIndexOf({3, 1})] == sokoban::Cell::goal
         && sokoban::cellAt(level, {9, 9}) == sokoban::Cell::wall
         && sokoban::cellAt(level, {0, 0}) == sokoban::Cell::wall
         && sokoban::cellAt(level, {1, 1}) == sokoban::Cell::floor;
}());

// '+' — игрок на цели, '*' — ящик на цели: карта брифа "#@*+#" сама держала двух игроков и невалидна.
static_assert([] {
  const sokoban::ParseResult result = sokoban::parseLevel(toy::StringView{"#+*.#"});
  const sokoban::Level &     level  = result.set.levels[0];
  return result.error == sokoban::ParseError::none && level.boxCount == 1 && level.boxes[0].column == 2
         && level.boxes[0].row == 0 && level.cells[sokoban::cellIndexOf({1, 0})] == sokoban::Cell::goal
         && level.cells[sokoban::cellIndexOf({2, 0})] == sokoban::Cell::goal && level.player.column == 1
         && level.player.row == 0 && level.columns == 5;
}());

static_assert([] {
  const sokoban::ParseResult result = sokoban::parseLevel(toy::StringView{"####\n#@$.#"});
  const sokoban::Level &     level  = result.set.levels[0];
  return result.error == sokoban::ParseError::none && level.columns == 5 && level.rows == 2
         && level.cells[sokoban::cellIndexOf({4, 0})] == sokoban::Cell::floor; // короткий ряд дополнен полом
}());

static_assert(sokoban::parseLevel(toy::StringView{"#####"}).error == sokoban::ParseError::noPlayer);
static_assert(sokoban::parseLevel(toy::StringView{"#@ .#"}).error == sokoban::ParseError::noBoxes);
static_assert(sokoban::parseLevel(toy::StringView{"#@$$.#"}).error == sokoban::ParseError::tooFewGoals);

static_assert([] {
  char map[54]{};
  map[0] = '@';
  map[1] = '\n';
  for (int32_t column = 0; column < 49; ++column)
    map[2 + column] = '#';
  map[51] = '\n';
  return sokoban::parseLevel(toy::StringView{map}).error == sokoban::ParseError::tooWide;
}());

static_assert([] {
  char rows[31 * 3 + 1]{};
  for (int32_t row = 0; row < 31; ++row) {
    rows[row * 3 + 0] = '#';
    rows[row * 3 + 1] = row == 0 ? '@' : ' ';
    rows[row * 3 + 2] = '\n';
  }
  rows[2 * 3 + 1] = '$';
  return sokoban::parseLevel(toy::StringView{rows}).error == sokoban::ParseError::tooTall;
}());

static_assert(sokoban::parseLevel(toy::StringView{"#@x$#"}).error == sokoban::ParseError::unknownGlyph);

static_assert(
  [] {
    char    map[80]{};
    int32_t offset = 0;
    map[offset++]  = '#';
    map[offset++]  = '@';
    for (int32_t box = 0; box < 32; ++box)
      map[offset++] = '$';
    map[offset++] = '#';
    map[offset++] = '\n';
    map[offset++] = '#';
    for (int32_t box = 0; box < 33; ++box)
      map[offset++] = '$';
    map[offset++] = '#';
    return sokoban::parseLevel(toy::StringView{map}).error == sokoban::ParseError::tooManyBoxes;
  }(),
  "ящиков больше, чем вмещает уровень"
);

static_assert(
  [] {
    const sokoban::ParseResult result = sokoban::parseLevels(
      toy::StringView{"#####\n#@$.#\n#####\n\n#####\n#####\n#@$.#\n#####\n"}
    );
    return result.error == sokoban::ParseError::none && result.set.count == 2 && result.failedLevel == 0
           && result.set.levels[0].rows == 3 && result.set.levels[0].player.row == 1 && result.set.levels[1].rows == 4
           && result.set.levels[1].player.row == 2;
  }(),
  "пустая строка закрывает карту, карты идут в порядке файла"
);

static_assert(
  [] {
    constexpr char             expected[] = "Первый склад";
    const sokoban::ParseResult result     = sokoban::parseLevels(
      toy::StringView{"; лишний комментарий\n; Первый склад\n#####\n#@$.#\n#####\n"}
    );
    if (result.error != sokoban::ParseError::none)
      return false;

    const sokoban::Level & level = result.set.levels[0];
    if (level.titleLength != static_cast<int32_t>(sizeof(expected) - 1))
      return false;
    for (size_t index = 0; index < sizeof(expected) - 1; ++index)
      if (level.title[index] != expected[index])
        return false;
    return true;
  }(),
  "последний комментарий перед картой — её заголовок, прочее игнорируется"
);

static_assert(sokoban::parseLevels(toy::StringView{""}).error == sokoban::ParseError::emptyFile,
              "в пустом файле нет карт");
static_assert(
  [] {
    const sokoban::ParseResult result = sokoban::parseLevels(toy::StringView{"; только комментарии\n; без карт\n"});
    return result.error == sokoban::ParseError::emptyFile && result.failedLevel == 0;
  }(),
  "файл из одних комментариев не содержит карт"
);

static_assert(
  [] {
    char file[65 * 7 + 1]{};
    for (int32_t map = 0; map < 65; ++map) {
      const int32_t offset = map * 7;
      file[offset]         = '#';
      file[offset + 1]     = '@';
      file[offset + 2]     = '$';
      file[offset + 3]     = ' ';
      file[offset + 4]     = '.';
      file[offset + 5]     = '\n';
      file[offset + 6]     = '\n';
    }
    const sokoban::ParseResult result = sokoban::parseLevels(toy::StringView{file});
    return result.error == sokoban::ParseError::tooManyLevels && result.failedLevel == 65;
  }(),
  "шестьдесят пятая карта не влезает в набор"
);

static_assert(
  [] {
    char    file[80]{"#####\n#@$.#\n#####\n\n"};
    int32_t offset = 0;
    while (file[offset] != '\0')
      ++offset;
    for (int32_t column = 0; column < 49; ++column)
      file[offset++] = '#';
    file[offset]                      = '\n';
    const sokoban::ParseResult result = sokoban::parseLevels(toy::StringView{file});
    return result.error == sokoban::ParseError::tooWide && result.failedLevel == 2;
  }(),
  "широкий ряд называет свою карту"
);

static_assert(
  [] {
    const sokoban::ParseResult result = sokoban::parseLevels(toy::StringView{"#####\n#@$.#\n#####\n\n#####\n#####\n"});
    return result.error == sokoban::ParseError::noPlayer && result.failedLevel == 2;
  }(),
  "ошибка карты пробрасывается с её номером"
);

static_assert(
  [] {
    const sokoban::ParseResult result = sokoban::parseLevels(
      toy::StringView{"; Первый склад\r\n#####\r\n#@$.#\r\n#####\r\n\r\n#####\r\n#@$.#\r\n#####\r\n"}
    );
    return result.error == sokoban::ParseError::none && result.set.count == 2 && result.set.levels[0].rows == 3
           && result.set.levels[0].titleLength == 23 && result.set.levels[1].titleLength == 0;
  }(),
  "файл с CRLF разбирается так же, перевод строки не клетка"
);
