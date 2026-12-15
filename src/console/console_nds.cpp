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
  \file   console_nds.cpp
  \brief  Implementations of the console free functions over the Nintendo DS sub-screen tile background backend.
*/

#include <font8x8_basic.h>
#include <nds.h>

#include "console.hpp"
#include "console/detail/font_tiles.hpp"
#include "platforms/platform_config.hpp"

namespace toy::console {

namespace {

/// Offset of the screen map in sub-engine VRAM: screen base block 16 in units of 2 KBytes.
constexpr size_t mapHalfwordOffset = (16U << 11) / sizeof(uint16_t);

/// Offset of the font in sub-engine VRAM: character base block 0 in units of 16 KBytes.
constexpr size_t fontHalfwordOffset = 0;

/// Printable glyphs the font carries, U+0020..U+007E.
constexpr size_t glyphCount = 0x7E - 0x20 + 1;

/// Halfwords of one 4bpp tile.
constexpr size_t tileHalfwords = 32 / sizeof(uint16_t);

/// Columns in the 32x32 screen map.
constexpr size_t mapColumns = 32;

/// Palette number of the ordinary text.
constexpr uint16_t normalPalette = 0;

/// Palette number of the error text.
constexpr uint16_t errorPalette = 1;

/// Forced blank: the display shows white lines, and VRAM, palette RAM and OAM are freely accessible.
constexpr uint32_t forcedBlank = 1U << 7;

/// Display flag of background 0.
constexpr uint32_t displayEnableBg0 = 1U << 8;

/// Background mode 0: four text backgrounds.
constexpr uint32_t mode0 = 1U << 16;

/// Screen base block 16 of background 0, in units of 2 KBytes.
constexpr uint16_t screenBaseBlock16 = 16U << 8;

/*!
  \brief Screen backend that draws the terminal buffer into the sub-screen background 0 tile map.
*/
struct NdsBackend final {
  /// Map entry the backend draws.
  using Cell = uint16_t;

  /// Buffer columns: the screen width over 8-pixel cells.
  static constexpr size_t capacityColumns = platform::detail::consoleColumns;
  /// Buffer rows: the screen height over 8-pixel cells.
  static constexpr size_t capacityRows    = platform::detail::consoleRows;
  /// Active columns: the whole screen width.
  static constexpr size_t columns         = platform::detail::consoleColumns;
  /// Active rows: the whole screen height.
  static constexpr size_t rows            = platform::detail::consoleRows;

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
    \brief Prepares the sub-screen display, uploads the font, and fills the palette.
  */
  static void initialize() noexcept;

  /*!
    \brief Draws the active rows into the sub-screen background 0 tile map.

    \param cells Row-major buffer of rows * columns cells.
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
    // The Nintendo DS reads the left pixel of a pair from the low nibble, as the Game Boy Advance does.
    const auto tile = detail::packTile(font8x8_basic[glyph], detail::PixelOrder::leftLow);

    auto * const destination = reinterpret_cast<volatile uint16_t *>(BG_GFX_SUB + fontHalfwordOffset
                                                                     + glyph * tileHalfwords);

    // VRAM accepts 16-bit writes only, so each pair of tile bytes becomes one little-endian halfword.
    for (size_t half = 0; half < tile.size() / 2; ++half)
      destination[half] = static_cast<uint16_t>(tile[half * 2] | tile[half * 2 + 1] << 8);
  }
}

/*!
  \brief Fills the whole screen map with blank cells.
*/
void fillScreenMap() noexcept {
  auto * const map = reinterpret_cast<volatile uint16_t *>(BG_GFX_SUB + mapHalfwordOffset);

  for (size_t entry = 0; entry < mapColumns * mapColumns; ++entry)
    map[entry] = NdsBackend::blankCell();
}

void NdsBackend::initialize() noexcept {
  // Forced blank makes VRAM and palette RAM accessible while the font and the map are uploaded.
  ::videoSetModeSub(forcedBlank | mode0 | displayEnableBg0);

  // The sub engine reads its backgrounds from VRAM bank C.
  ::vramSetBankC(VRAM_C_SUB_BG);

  // Background 0: character base block 0, screen base block 16, 4bpp with 16 palettes, 256x256 pixels.
  REG_BG0CNT_SUB = screenBaseBlock16;

  // The map is written in screen coordinates, so pin the background scroll to the origin.
  REG_BG0HOFS_SUB = 0;
  REG_BG0VOFS_SUB = 0;

  uploadFontTiles();
  fillScreenMap();

  // Palette 0 carries the ordinary text, palette 1 the error text; color 0 of a palette is transparent.
  auto * const palette = reinterpret_cast<volatile uint16_t *>(BG_PALETTE_SUB);

  palette[0]  = 0x0000;
  palette[1]  = 0x7FFF;
  palette[16] = 0x0000;
  palette[17] = 0x001F;

  ::videoSetModeSub(mode0 | displayEnableBg0);
}

void NdsBackend::upload(span<const Cell> cells) noexcept {
  auto * const map = reinterpret_cast<volatile uint16_t *>(BG_GFX_SUB + mapHalfwordOffset);

  for (size_t row = 0; row < rows; ++row) {
    auto * const mapRow = map + row * mapColumns;

    for (size_t column = 0; column < columns; ++column)
      mapRow[column] = cells[row * columns + column];
  }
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

void writeLine(StringView text, bool isError) noexcept {
  terminal.writeLine(text, isError);
}

void setTabSize(size_t tabSize) noexcept {
  terminal.setTabSize(tabSize);
}

} // namespace toy::console
