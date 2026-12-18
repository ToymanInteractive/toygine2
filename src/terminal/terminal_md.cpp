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
  \file   terminal_md.cpp
  \brief  Implementations of the terminal free functions over the Mega Drive plane B screen backend.
*/

#include <font8x8_basic.h>

#include "platforms/platform_config.hpp"
#include "terminal.hpp"
#include "terminal/detail/font_tiles.hpp"
#include "terminal/detail/terminal.hpp"

namespace toy::terminal {

namespace {

namespace vdp = ClownMDSDK::MainCPU::VDP;

/// Plane B name table: 64x32 words at VRAM 0xE000 through 0xEFFF.
constexpr unsigned int planeBAddress = 0xE000;

/// Bytes per plane row: 64 entries of 2 bytes, wider than the visible 40 columns.
constexpr unsigned int planeStrideBytes = 64 * 2;

/// First font tile: index 0x300 at VRAM 0x6000, below the name table.
constexpr unsigned int fontTileBase = 0x300;

/// Byte address of the first font tile in VRAM.
constexpr unsigned int fontAddress = fontTileBase * vdp::VRAM::TILE_SIZE_IN_BYTES_NORMAL;

/// Printable glyphs the font carries, U+0020..U+007E.
constexpr size_t glyphCount = 0x7E - 0x20 + 1;

/*!
  \brief Screen backend that draws the terminal buffer into VDP plane B.
*/
struct MdBackend final {
  /// Name-table word plane B reads.
  using Cell = uint16_t;

  /// Buffer columns: the H40 maximum.
  static constexpr size_t capacityColumns = platform::detail::terminalColumns;
  /// Buffer rows: the maximum region height, so one buffer serves both regions.
  static constexpr size_t capacityRows    = max(platform::detail::terminalNtscRows, platform::detail::terminalPalRows);
  /// Active columns: H40 on both regions.
  static size_t           columns;
  /// Active rows: NTSC until initialize() reads the console region.
  static size_t           rows;

  /*!
    \brief Returns the cell the buffer clears to.

    \return Name-table word for the space glyph.
  */
  static Cell blankCell() noexcept {
    return encodeCharacter(' ');
  }

  /*!
    \brief Encodes a printable byte as a name-table word in palette 0.

    \param character Byte in \c 0x20..\c 0x7E.

    \return Name-table word pointing at the glyph's tile.
  */
  static Cell encodeCharacter(char character) noexcept {
    return encode(character, 0);
  }

  /*!
    \brief Encodes a printable byte as a name-table word in palette 1, the red error palette.

    \param character Byte in \c 0x20..\c 0x7E.

    \return Name-table word pointing at the glyph's tile.
  */
  static Cell encodeErrorCharacter(char character) noexcept {
    return encode(character, 1);
  }

  /*!
    \brief Prepares the VDP, uploads the font, and fixes the active rows by console region.

    \post The VDP runs in Mode 5 with the display enabled and plane B showing the font.
  */
  static void initialize() noexcept;

  /*!
    \brief Draws the active rows into the plane B name table.

    \param cells Row-major buffer of rows * columns cells.

    \post Plane B holds the cells of \a cells.
  */
  static void upload(span<const Cell> cells) noexcept;

private:
  /*!
    \brief Encodes a printable byte with the given palette line.

    \param character   Byte in \c 0x20..\c 0x7E.
    \param paletteLine CRAM palette the glyph reads its colors from.

    \return Name-table word pointing at the glyph's tile.
  */
  static Cell encode(char character, unsigned int paletteLine) noexcept {
    const vdp::VRAM::TileMetadata
      metadata{.priority     = false,
               .palette_line = paletteLine,
               .y_flip       = false,
               .x_flip       = false,
               .tile_index = fontTileBase + (static_cast<unsigned int>(static_cast<unsigned char>(character)) - 0x20)};

    return bit_cast<Cell>(metadata);
  }
};

size_t MdBackend::columns = platform::detail::terminalColumns;

size_t MdBackend::rows = platform::detail::terminalNtscRows;

/*!
  \brief Converts the 1bpp font to 4bpp tiles and uploads them to VRAM, one glyph at a time.
*/
void uploadFontTiles() noexcept {
  for (size_t glyph = 0; glyph < glyphCount; ++glyph) {
    // The SDK reads the source as longwords, so pack each row's four bytes big-endian into one unsigned long.
    array<unsigned long, vdp::VRAM::TILE_SIZE_IN_BYTES_NORMAL / 4> tile{};

    for (size_t row = 0; row < 8; ++row) {
      // The Mega Drive keeps the left pixel of a pair in the high nibble.
      const auto bytes = detail::packRow(static_cast<uint8_t>(font8x8_basic[glyph][row]), detail::PixelOrder::leftHigh);

      unsigned long word = 0;

      for (size_t pair = 0; pair < 4; ++pair)
        word |= static_cast<unsigned long>(bytes[pair]) << (24 - pair * 8);

      tile[row] = word;
    }

    vdp::CopyWordsWithoutDMA(vdp::RAM::VRAM, fontAddress + glyph * vdp::VRAM::TILE_SIZE_IN_BYTES_NORMAL, tile.data(),
                             vdp::VRAM::TILE_SIZE_IN_BYTES_NORMAL / 2);
  }
}

void MdBackend::initialize() noexcept {
  const bool isPAL = ClownMDSDK::MainCPU::Unsafe::IsPAL();
  rows             = isPAL ? platform::detail::terminalPalRows : platform::detail::terminalNtscRows;

  // Mode 5 first: the VDP ignores extended-register writes while it is in Mode 4.
  vdp::Write(vdp::Register01{.id                        = 0x81,
                             .bit7                      = false,
                             .enable_display            = false,
                             .enable_vertical_interrupt = false,
                             .enable_dma_transfer       = false,
                             .enable_v30_cell_mode      = false,
                             .enable_mega_drive_mode    = true,
                             .bit1                      = false,
                             .bit0                      = false});

  // Register values after boot are indeterminate, so every write lists all bitfields.
  vdp::Write(vdp::Register00{.id                          = 0x80,
                             .bit7                        = false,
                             .bit6                        = false,
                             .blank_leftmode_8_pixels     = false,
                             .enable_horizontal_interrupt = false,
                             .bit3                        = false,
                             .bit2                        = true,
                             .lock_hv_counter             = false,
                             .bit0                        = false});
  vdp::VRAM::SetPlaneALocation(0x0000);
  vdp::VRAM::SetPlaneBLocation(planeBAddress);
  vdp::VRAM::SetSpriteTableLocation(0x0000);
  vdp::VRAM::SetHorizontalScrollLocation(0x0000);
  vdp::Write(vdp::Register07{.id = 0x87, .bit7 = false, .bit6 = false, .palette_line = 0, .palette_index = 0});
  vdp::Write(vdp::Register0B{.id                                = 0x8B,
                             .bit7                              = false,
                             .bit6                              = false,
                             .bit5                              = false,
                             .bit4                              = false,
                             .enable_external_interrupt_level_2 = false,
                             .vertical_scroll_mode              = 0,
                             .horizontal_scroll_mode            = 0});
  vdp::Write(vdp::Register0C{.id                           = 0x8C,
                             .enable_h40_cell_mode_1       = true,
                             .bit6                         = false,
                             .bit5                         = false,
                             .bit4                         = false,
                             .enable_shadow_highlight_mode = false,
                             .interlace_mode               = 0,
                             .enable_h40_cell_mode_2       = true});
  vdp::Write(vdp::Register0F{.id = 0x8F, .increment = 2});
  vdp::Write(vdp::Register10{.id              = 0x90,
                             .bit7            = false,
                             .bit6            = false,
                             .vertical_size   = 0,
                             .bit3            = false,
                             .bit2            = false,
                             .horizontal_size = 1});
  vdp::Write(vdp::Register11{.id = 0x91, .window_align_right = false, .bit6 = false, .bit5 = false, .window_width = 0});
  vdp::Write(
    vdp::Register12{.id = 0x92, .window_align_bottom = false, .bit6 = false, .bit5 = false, .window_height = 0}
  );

  // Zeroing from VRAM 0x0000 clears plane A's name table and the scroll and sprite tables sharing the region.
  vdp::VRAM::FillWordsWithoutDMA(0x0000, 0x800, 0);
  vdp::VSRAM::FillWordsWithoutDMA(0, vdp::VSRAM::total_words, 0);

  uploadFontTiles();

  vdp::CRAM::Set(0, 0, vdp::CRAM::Colour(0, 0, 0));
  vdp::CRAM::Set(0, 1, vdp::CRAM::Colour(7, 7, 7));
  vdp::CRAM::Set(1, 1, vdp::CRAM::Colour(7, 0, 0));

  vdp::VRAM::FillWordsWithoutDMA(planeBAddress, 0x800, blankCell());

  vdp::Write(vdp::Register01{.id                        = 0x81,
                             .bit7                      = false,
                             .enable_display            = true,
                             .enable_vertical_interrupt = true,
                             .enable_dma_transfer       = false,
                             .enable_v30_cell_mode      = isPAL,
                             .enable_mega_drive_mode    = true,
                             .bit1                      = false,
                             .bit0                      = false});
  static_cast<void>(ClownMDSDK::MainCPU::M68k::SetInterruptMask(platform::detail::verticalInterruptMask));
}

void MdBackend::upload(span<const Cell> cells) noexcept {
  // The SDK reads the source as longwords, so pack each cell pair big-endian into one unsigned long.
  array<unsigned long, capacityColumns / 2> rowWords{};

  for (size_t row = 0; row < rows; ++row) {
    for (size_t pair = 0; pair < columns / 2; ++pair) {
      const size_t index = row * columns + pair * 2;
      rowWords[pair]     = static_cast<unsigned long>(cells[index]) << 16 | cells[index + 1];
    }

    vdp::CopyWordsWithoutDMA(vdp::RAM::VRAM, planeBAddress + row * planeStrideBytes, rowWords.data(),
                             static_cast<unsigned int>(columns));
  }
}

/// Shared terminal instance the public functions forward to.
Terminal<MdBackend> terminal;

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
