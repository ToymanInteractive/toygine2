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
  \file   terminal_gba.cpp
  \brief  Implementations of the terminal free functions over the Game Boy Advance tile screen backend.
*/

#include <font8x8_basic.h>
#include <gba_base.h>
#include <gba_interrupt.h>
#include <gba_video.h>

#include "platforms/platform_config.hpp"
#include "terminal.hpp"
#include "terminal/detail/font_tiles.hpp"
#include "terminal/detail/terminal.hpp"

namespace toy::terminal {

namespace {

/// Byte address of the background palette RAM.
constexpr uint32_t paletteAddress = 0x05000000;

/// Offset of the screen map in VRAM: screen base block 16 in units of 2 KBytes.
constexpr uint32_t mapOffset = 16 << 11;

/// Offset of the font in VRAM: character base block 0 in units of 16 KBytes.
constexpr uint32_t fontOffset = 0;

/// Printable glyphs the font carries, U+0020..U+007E.
constexpr size_t glyphCount = 0x7E - 0x20 + 1;

/// Bytes of one 4bpp tile.
constexpr size_t tileBytes = 32;

/// Columns in the 32x32 screen map.
constexpr size_t mapColumns = 32;

/// Palette number of the ordinary text.
constexpr uint16_t normalPalette = 0;

/// Palette number of the error text.
constexpr uint16_t errorPalette = 1;

/// Forced blank: the display shows white lines, and VRAM, palette RAM and OAM are freely accessible.
constexpr uint16_t forcedBlank = 1U << 7;

/// Display flag of background 0.
constexpr uint16_t displayEnableBg0 = 1U << 8;

/// Screen base block 16 of background 0, in units of 2 KBytes.
constexpr uint16_t screenBaseBlock16 = 16U << 8;

/*!
  \brief Screen backend that draws the terminal buffer into the background 0 tile map.
*/
struct GbaBackend final {
  /// Map entry the backend draws.
  using Cell = uint16_t;

  /// Buffer columns: the screen width over 8-pixel cells.
  static constexpr size_t capacityColumns = platform::detail::terminalColumns;
  /// Buffer rows: the screen height over 8-pixel cells.
  static constexpr size_t capacityRows    = platform::detail::terminalRows;
  /// Active columns: the whole screen width.
  static constexpr size_t columns         = platform::detail::terminalColumns;
  /// Active rows: the whole screen height.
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
    \brief Prepares the display, uploads the font, and fills the palette.

    \post The display runs with background 0 enabled and no blend effect active.
  */
  static void initialize() noexcept;

  /*!
    \brief Draws the active rows into the background 0 tile map.

    \param cells Row-major buffer of rows * columns cells.

    \post The tile map holds the cells of \a cells.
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
  \brief Converts the 1bpp font to 4bpp tiles and uploads them to VRAM, one glyph at a time.
*/
void uploadFontTiles() noexcept {
  for (size_t glyph = 0; glyph < glyphCount; ++glyph) {
    // The Game Boy Advance reads the left pixel of a pair from the low nibble.
    const auto tile = detail::packTile(font8x8_basic[glyph], detail::PixelOrder::leftLow);

    auto * const destination = reinterpret_cast<volatile uint16_t *>(VRAM + fontOffset + glyph * tileBytes);

    // VRAM accepts 16-bit writes only, so each pair of tile bytes becomes one little-endian halfword.
    for (size_t half = 0; half < tile.size() / 2; ++half)
      destination[half] = static_cast<uint16_t>(tile[half * 2] | tile[half * 2 + 1] << 8);
  }
}

/*!
  \brief Fills the whole screen map with blank cells.
*/
void fillScreenMap() noexcept {
  auto * const map = reinterpret_cast<volatile uint16_t *>(VRAM + mapOffset);

  for (size_t entry = 0; entry < mapColumns * mapColumns; ++entry)
    map[entry] = GbaBackend::blankCell();
}

void GbaBackend::initialize() noexcept {
  // Clear any blend setup left by a previous program or a soft reset.
  REG_BLDCNT = 0;
  REG_BLDY   = 0;

  // Forced blank makes VRAM and palette RAM accessible while the font and the map are uploaded.
  REG_DISPCNT = forcedBlank | displayEnableBg0;

  // Background 0: character base block 0, screen base block 16, 4bpp with 16 palettes, 256x256 pixels.
  REG_BG0CNT = screenBaseBlock16;

  // The map is written in screen coordinates, so pin the background scroll to the origin.
  REG_BG0HOFS = 0;
  REG_BG0VOFS = 0;

  uploadFontTiles();
  fillScreenMap();

  // Palette 0 carries the ordinary text, palette 1 the error text; color 0 of a palette is transparent.
  auto * const palette = reinterpret_cast<volatile uint16_t *>(paletteAddress);

  palette[0]  = 0x0000;
  palette[1]  = 0x7FFF;
  palette[16] = 0x0000;
  palette[17] = 0x001F;

  REG_DISPCNT = displayEnableBg0;
}

void GbaBackend::upload(span<const Cell> cells) noexcept {
  auto * const map = reinterpret_cast<volatile uint16_t *>(VRAM + mapOffset);

  for (size_t row = 0; row < rows; ++row) {
    auto * const mapRow = map + row * mapColumns;

    for (size_t column = 0; column < columns; ++column)
      mapRow[column] = cells[row * columns + column];
  }
}

/// Shared terminal instance the public functions forward to.
Terminal<GbaBackend> terminal;

} // namespace

void initialize() noexcept {
  terminal.initialize();

  ::irqEnable(IRQ_VBLANK);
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
