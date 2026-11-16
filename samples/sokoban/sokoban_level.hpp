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

#ifndef SAMPLES_SOKOBAN_SOKOBAN_LEVEL_HPP_
#define SAMPLES_SOKOBAN_SOKOBAN_LEVEL_HPP_

#include <array>
#include <cstdint>

#include <core.hpp>

namespace sokoban {

enum class Cell : uint8_t {
  wall,
  floor,
  goal,
};

inline constexpr int32_t c_maxLevels      = 64;
inline constexpr int32_t c_maxColumns     = 48;
inline constexpr int32_t c_maxRows        = 30;
inline constexpr int32_t c_maxBoxes       = 64;
inline constexpr int32_t c_maxTitleLength = 32;

// Обвязка раскладки сверх размера уровня: рамки поля, панель, отступы, зазор, подсказка.
inline constexpr int32_t c_layoutExtraColumns = 25;
inline constexpr int32_t c_layoutExtraRows    = 5;

struct Position {
  int8_t column;
  int8_t row;
};

struct Level {
  std::array<char, c_maxTitleLength>         title; // не обязательно с завершающим нулём
  int32_t                                    titleLength;
  int32_t                                    columns;
  int32_t                                    rows;
  std::array<Cell, c_maxColumns * c_maxRows> cells; // row-major с шагом c_maxColumns
  std::array<Position, c_maxBoxes>           boxes;
  int32_t                                    boxCount;
  Position                                   player;
};

struct LevelSet {
  std::array<Level, c_maxLevels> levels;
  int32_t                        count;
};

enum class ParseError : uint8_t {
  none,
  emptyFile,
  noPlayer,
  noBoxes,
  tooFewGoals,
  tooWide,
  tooTall,
  tooManyBoxes,
  tooManyLevels,
  exceedsScreen,
  unknownGlyph,
};

// `set` осмыслен только при `error == none`; `failedLevel` — номер битого уровня с 1, при успехе 0.
struct ParseResult {
  LevelSet   set;
  ParseError error;
  int32_t    failedLevel;
};

// Одна карта без заголовка: объявлена здесь, чтобы closeMap ниже мог позвать её до определения.
constexpr ParseResult parseLevel(toy::StringView mapBytes) noexcept;

constexpr int32_t cellIndexOf(Position position) noexcept {
  return position.row * c_maxColumns + position.column;
}

// За пределами карты клетка ведёт себя как стена: карты без полной рамки playable, а не опасны.
constexpr Cell cellAt(const Level & level, Position position) noexcept {
  if (position.column < 0 || position.column >= level.columns || position.row < 0 || position.row >= level.rows)
    return Cell::wall;
  return level.cells[cellIndexOf(position)];
}

namespace detail {

constexpr ParseResult failed(ParseError error) noexcept {
  ParseResult result{};
  result.error       = error;
  result.failedLevel = 1;
  return result;
}

constexpr ParseResult numbered(ParseError error, int32_t failedLevel) noexcept {
  ParseResult result{};
  result.error       = error;
  result.failedLevel = failedLevel;
  return result;
}

// Комментарий «;» превращается в заголовок: сама точка с запятой и ведущие пробелы срезаются, хвост обрезается до
// c_maxTitleLength - 1 байтов.
constexpr int32_t commentTitle(std::array<char, c_maxTitleLength> & title, toy::StringView bytes, size_t lineStart,
                               int32_t lineLength) noexcept {
  const size_t lineEnd = lineStart + static_cast<size_t>(lineLength);
  size_t       body    = lineStart + 1;
  while (body < lineEnd && (bytes[body] == ' ' || bytes[body] == '\t'))
    ++body;

  int32_t length = 0;
  for (; body < lineEnd && length < c_maxTitleLength - 1; ++body)
    title[static_cast<size_t>(length++)] = bytes[body];
  return length;
}

// Карта по мере накопления: ряды клеток, склеенные \n, и заголовок, зафиксированный на первом ряду.
struct MapAccumulator {
  std::array<char, c_maxColumns *(c_maxRows + 1) + 1> text;
  std::array<char, c_maxTitleLength>                  title;
  int32_t                                             titleLength;
  int32_t                                             length;
  int32_t                                             rows;
};

// Накопленную карту разбирает parseLevel, даёт ей заголовок и кладёт в набор; номер карты считается с единицы.
constexpr ParseResult closeMap(LevelSet & set, const MapAccumulator & map) noexcept {
  const int32_t mapNumber = set.count + 1;
  if (set.count >= c_maxLevels)
    return numbered(ParseError::tooManyLevels, mapNumber);

  ParseResult parsed = parseLevel(toy::StringView{map.text.data()});
  if (parsed.error != ParseError::none)
    return numbered(parsed.error, mapNumber);

  Level & level     = parsed.set.levels[0];
  level.titleLength = map.titleLength;
  for (int32_t index = 0; index < map.titleLength; ++index)
    level.title[static_cast<size_t>(index)] = map.title[static_cast<size_t>(index)];

  // Обвязка поля сверх буфера кадра 240 × 80: при ёмкостях 48 × 30 недостижимо, tooWide и tooTall жёстче.
  if (level.columns + c_layoutExtraColumns > 240 || level.rows + c_layoutExtraRows > 80)
    return numbered(ParseError::exceedsScreen, mapNumber);

  set.levels[static_cast<size_t>(set.count)] = level;
  ++set.count;
  return ParseResult{};
}

} // namespace detail

// Разбор файла на карты: ряды клеток — одна карта, пустая строка её закрывает, последний «;» перед картой — её
// заголовок. Ошибка любой карты пробрасывается с её номером, пустой набор — emptyFile.
constexpr ParseResult parseLevels(toy::StringView bytes) noexcept {
  LevelSet                           set{};
  detail::MapAccumulator             map{};
  std::array<char, c_maxTitleLength> pendingTitle{};
  int32_t                            pendingTitleLength = 0;

  size_t offset = 0;
  while (offset < bytes.size()) {
    const size_t lineStart = offset;
    while (offset < bytes.size() && bytes[offset] != '\n')
      ++offset;
    const int32_t lineLength = static_cast<int32_t>(offset - lineStart);
    if (offset < bytes.size())
      ++offset; // съесть \n

    // Файл с CRLF: перевод каретки в конце строки — ни клетка, ни заголовок, срезается до разбора строки.
    const int32_t contentLength = lineLength > 0 && bytes[lineStart + static_cast<size_t>(lineLength - 1)] == '\r'
                                    ? lineLength - 1
                                    : lineLength;

    if (contentLength > 0 && bytes[lineStart] == ';') {
      pendingTitleLength = detail::commentTitle(pendingTitle, bytes, lineStart, contentLength);
      continue;
    }

    if (contentLength == 0) {
      if (map.rows == 0)
        continue;
      const ParseResult closed = detail::closeMap(set, map);
      if (closed.error != ParseError::none)
        return closed;
      map = detail::MapAccumulator{};
      continue;
    }

    if (map.rows == 0) {
      map.title       = pendingTitle;
      map.titleLength = pendingTitleLength;
    }
    if (contentLength > c_maxColumns)
      return detail::numbered(ParseError::tooWide, set.count + 1);
    if (map.rows >= c_maxRows)
      return detail::numbered(ParseError::tooTall, set.count + 1);

    for (int32_t column = 0; column < contentLength; ++column)
      map.text[static_cast<size_t>(map.length + column)] = bytes[lineStart + static_cast<size_t>(column)];
    map.text[static_cast<size_t>(map.length + contentLength)]  = '\n';
    map.length                                                += contentLength + 1;
    ++map.rows;
    pendingTitleLength = 0;
  }

  if (map.rows > 0) {
    const ParseResult closed = detail::closeMap(set, map);
    if (closed.error != ParseError::none)
      return closed;
  }

  if (set.count == 0)
    return detail::numbered(ParseError::emptyFile, 0);

  ParseResult result{};
  result.set         = set;
  result.error       = ParseError::none;
  result.failedLevel = 0;
  return result;
}

// Одна карта без заголовка: ряды, разделённые \n; ширина карты — самый длинный ряд, короткие ряды
// дополняются полом.
constexpr ParseResult parseLevel(toy::StringView mapBytes) noexcept {
  Level   level{};
  int32_t playerCount = 0;
  int32_t goalCount   = 0;

  std::array<int32_t, c_maxRows> rowLengths{};

  int32_t row    = 0;
  size_t  offset = 0;
  while (offset < mapBytes.size()) {
    if (row >= c_maxRows)
      return detail::failed(ParseError::tooTall);

    const size_t rowStart = offset;
    while (offset < mapBytes.size() && mapBytes[offset] != '\n')
      ++offset;
    const int32_t rowLength = static_cast<int32_t>(offset - rowStart);

    if (rowLength > c_maxColumns)
      return detail::failed(ParseError::tooWide);

    for (int32_t column = 0; column < rowLength; ++column) {
      const char    glyph = mapBytes[rowStart + static_cast<size_t>(column)];
      const int32_t index = row * c_maxColumns + column;

      switch (glyph) {
        case '#':
          level.cells[index] = Cell::wall;
          break;
        case ' ':
          level.cells[index] = Cell::floor;
          break;
        case '.':
          level.cells[index] = Cell::goal;
          ++goalCount;
          break;
        case '$':
          level.cells[index] = Cell::floor;
          if (level.boxCount >= c_maxBoxes)
            return detail::failed(ParseError::tooManyBoxes);
          level.boxes[level.boxCount] = Position{static_cast<int8_t>(column), static_cast<int8_t>(row)};
          ++level.boxCount;
          break;
        case '*':
          level.cells[index] = Cell::goal;
          ++goalCount;
          if (level.boxCount >= c_maxBoxes)
            return detail::failed(ParseError::tooManyBoxes);
          level.boxes[level.boxCount] = Position{static_cast<int8_t>(column), static_cast<int8_t>(row)};
          ++level.boxCount;
          break;
        case '@':
          level.cells[index] = Cell::floor;
          level.player       = Position{static_cast<int8_t>(column), static_cast<int8_t>(row)};
          ++playerCount;
          break;
        case '+':
          level.cells[index] = Cell::goal;
          level.player       = Position{static_cast<int8_t>(column), static_cast<int8_t>(row)};
          ++playerCount;
          ++goalCount;
          break;
        default:
          return detail::failed(ParseError::unknownGlyph);
      }
    }

    rowLengths[row] = rowLength;
    level.columns   = level.columns > rowLength ? level.columns : rowLength;
    ++row;
    ++offset; // съесть \n
  }

  // Короткие ряды дополняются полом: value-инициализация клетки даёт wall, а не floor.
  for (int32_t paddedRow = 0; paddedRow < row; ++paddedRow)
    for (int32_t column = rowLengths[paddedRow]; column < level.columns; ++column)
      level.cells[paddedRow * c_maxColumns + column] = Cell::floor;

  level.rows = row;

  if (playerCount != 1)
    return detail::failed(ParseError::noPlayer);
  if (level.boxCount == 0)
    return detail::failed(ParseError::noBoxes);
  if (goalCount < level.boxCount)
    return detail::failed(ParseError::tooFewGoals);

  ParseResult result{};
  result.set.levels[0] = level;
  result.set.count     = 1;
  result.error         = ParseError::none;
  result.failedLevel   = 0;
  return result;
}

} // namespace sokoban

#endif // SAMPLES_SOKOBAN_SOKOBAN_LEVEL_HPP_
