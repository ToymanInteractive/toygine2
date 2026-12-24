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
/*!
  \file   terminal_nds.cpp
  \brief  Implementations of the terminal free functions over the Nintendo DS two-screen tile background backend.
*/

#include <font8x8_basic.h>
#include <nds.h>

#include "core/platforms/platform_config.hpp"
#include "terminal.hpp"
#include "terminal/detail/font_tiles.hpp"
#include "terminal/detail/terminal.hpp"

namespace toy::terminal {

namespace {

/// Offset of the screen map in each engine's VRAM: screen base block 16 in units of 2 KBytes.
constexpr size_t mapHalfwordOffset = (16U << 11) / sizeof(uint16_t);

/// Offset of the font in each engine's VRAM: character base block 0 in units of 16 KBytes.
constexpr size_t fontHalfwordOffset = 0;

/// Printable glyphs the font carries, U+0020..U+007E.
constexpr size_t glyphCount = 0x7E - 0x20 + 1;

/// Halfwords of one 4bpp tile.
constexpr size_t tileHalfwords = 32 / sizeof(uint16_t);

/// Columns in the 32x32 screen map.
constexpr size_t mapColumns = 32;

/// Rows one screen shows; the buffer stacks the two screens, the top one first.
constexpr size_t screenRows = platform::detail::terminalRows / 2;

static_assert(platform::detail::terminalRows % 2 == 0, "terminalRows must split evenly between the two screens");

/// Palette number of the ordinary text.
constexpr uint16_t normalPalette = 0;

/// Palette number of the error text.
constexpr uint16_t errorPalette = 1;

/// Forced blank: the display shows white lines, and VRAM, palette RAM and OAM are freely accessible.
constexpr uint32_t forcedBlank = 1U << 7;

/// Display control bit that enables background 0 on either engine.
constexpr uint32_t displayEnableBg0 = 1U << 8;

/// Background mode 0: four text backgrounds.
constexpr uint32_t mode0 = 1U << 16;

/// Screen base block 16 of background 0, in units of 2 KBytes.
constexpr uint16_t screenBaseBlock16 = 16U << 8;

/*!
  \brief Screen backend that draws the terminal buffer into the background 0 tile maps of both screens.

  The main engine drives the top screen and the sub engine the bottom one, so the buffer rows run top to bottom.
*/
struct NdsBackend final {
  /// Map entry the backend draws.
  using Cell = uint16_t;

  /// Buffer columns: the screen width over 8-pixel cells.
  static constexpr size_t capacityColumns = platform::detail::terminalColumns;
  /// Buffer rows: both screens' height over 8-pixel cells.
  static constexpr size_t capacityRows    = platform::detail::terminalRows;
  /// Active columns: the whole screen width.
  static constexpr size_t columns         = platform::detail::terminalColumns;
  /// Active rows: both screens.
  static constexpr size_t rows            = platform::detail::terminalRows;

  /*!
    \brief Returns the cell the buffer clears to.

    \return Map entry for the space glyph in the ordinary palette.
  */
  static Cell blankCell() noexcept {
    return encode(' ', normalPalette);
  }

  /*!
    \brief Encodes a printable byte as a map entry in the ordinary palette.

    \param character Byte in \c 0x20..\c 0x7E.

    \return Map entry pointing at the glyph's tile.
  */
  static Cell encodeCharacter(char character) noexcept {
    return encode(character, normalPalette);
  }

  /*!
    \brief Encodes a printable byte as a map entry in the error palette.

    \param character Byte in \c 0x20..\c 0x7E.

    \return Map entry pointing at the glyph's tile.
  */
  static Cell encodeErrorCharacter(char character) noexcept {
    return encode(character, errorPalette);
  }

  /*!
    \brief Prepares both displays, uploads the font to both engines, and fills both palettes.

    \post Both engines display background 0: each map holds blank cells, and each engine's VRAM carries
          the font tiles and the text palette.
  */
  static void initialize() noexcept;

  /*!
    \brief Draws the active rows into the background 0 tile maps of both screens.

    \param cells Row-major buffer of rows * columns cells.

    \post The maps show \a cells: rows below screenRows on the top screen's map, the rest on the bottom
          screen's map.
  */
  static void upload(span<const Cell> cells) noexcept;

private:
  /*!
    \brief Encodes a printable byte with the given palette number.

    \param character Byte in \c 0x20..\c 0x7E.
    \param palette  Palette number the glyph reads its color from.

    \return Map entry pointing at the glyph's tile.
  */
  static Cell encode(char character, uint16_t palette) noexcept {
    const auto tile = static_cast<uint16_t>(static_cast<unsigned char>(character) - 0x20);

    return static_cast<Cell>(tile | static_cast<uint16_t>(palette << 12));
  }
};

/*!
  \brief Converts the 1bpp font to 4bpp tiles and uploads them to one engine's VRAM, one glyph at a time.

  \param graphics Tile graphics base of the engine, addressable by halfwords.
*/
void uploadFontTiles(volatile uint16_t * graphics) noexcept {
  for (size_t glyph = 0; glyph < glyphCount; ++glyph) {
    const auto tile = detail::packTile(font8x8_basic[glyph], detail::PixelOrder::leftLow);

    auto * const destination = graphics + fontHalfwordOffset + glyph * tileHalfwords;

    // VRAM accepts 16-bit writes only, so each pair of tile bytes becomes one little-endian halfword.
    for (size_t half = 0; half < tile.size() / 2; ++half)
      destination[half] = static_cast<uint16_t>(tile[half * 2] | tile[half * 2 + 1] << 8);
  }
}

/*!
  \brief Fills one engine's whole screen map with blank cells.

  \param map Screen map base of the engine, addressable by halfwords.
*/
void fillScreenMap(volatile uint16_t * map) noexcept {
  for (size_t entry = 0; entry < mapColumns * mapColumns; ++entry)
    map[entry] = NdsBackend::blankCell();
}

/*!
  \brief Fills one engine's background palette RAM for ordinary and error text.

  \param palette Background palette base of the engine, addressable by halfwords.
*/
void fillPalette(volatile uint16_t * palette) noexcept {
  // Palette 0 carries the ordinary text, palette 1 the error text; color 0 of a palette is transparent.
  palette[0]  = 0x0000;
  palette[1]  = 0x7FFF;
  palette[16] = 0x0000;
  palette[17] = 0x001F;
}

void NdsBackend::initialize() noexcept {
  // Forced blank makes VRAM and palette RAM accessible while the font and the maps are uploaded.
  ::videoSetMode(forcedBlank | mode0 | displayEnableBg0);
  ::videoSetModeSub(forcedBlank | mode0 | displayEnableBg0);

  // The top screen reads its backgrounds from VRAM bank A, the bottom one from VRAM bank C.
  ::vramSetBankA(VRAM_A_MAIN_BG);
  ::vramSetBankC(VRAM_C_SUB_BG);

  // Background 0 on each engine: character base block 0, screen base block 16, 4bpp with 16 palettes, 256x256 pixels.
  REG_BG0CNT     = screenBaseBlock16;
  REG_BG0CNT_SUB = screenBaseBlock16;

  // The maps are written in screen coordinates, so pin the background scroll to the origin.
  REG_BG0HOFS     = 0;
  REG_BG0VOFS     = 0;
  REG_BG0HOFS_SUB = 0;
  REG_BG0VOFS_SUB = 0;

  uploadFontTiles(BG_GFX);
  uploadFontTiles(BG_GFX_SUB);
  fillScreenMap(BG_GFX + mapHalfwordOffset);
  fillScreenMap(BG_GFX_SUB + mapHalfwordOffset);
  fillPalette(BG_PALETTE);
  fillPalette(BG_PALETTE_SUB);

  ::setBrightness(3, 0);

  ::videoSetMode(mode0 | displayEnableBg0);
  ::videoSetModeSub(mode0 | displayEnableBg0);
}

void NdsBackend::upload(span<const Cell> cells) noexcept {
  const auto copyRows = [cells](volatile uint16_t * map, size_t firstRow) noexcept {
    for (size_t row = 0; row < screenRows; ++row) {
      auto * const mapRow = map + row * mapColumns;

      for (size_t column = 0; column < columns; ++column)
        mapRow[column] = cells[(firstRow + row) * columns + column];
    }
  };

  copyRows(BG_GFX + mapHalfwordOffset, 0);
  copyRows(BG_GFX_SUB + mapHalfwordOffset, screenRows);
}

/// Shared terminal instance the public functions forward to.
Terminal<NdsBackend> terminal;

} // namespace

void initialize() noexcept {
  terminal.initialize();
}

void write(StringView text) noexcept {
  terminal.write(text);
}

void writeError(StringView text) noexcept {
  terminal.writeError(text);
}

void writeLine(StringView text, TextStyle style) noexcept {
  terminal.writeLine(text, style);
}

void setTabSize(size_t tabSize) noexcept {
  terminal.setTabSize(tabSize);
}

} // namespace toy::terminal
