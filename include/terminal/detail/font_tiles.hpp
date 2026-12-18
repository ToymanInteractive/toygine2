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
  \file   font_tiles.hpp
  \brief  The 4bpp tile packing shared by the terminal backends.

  Defines PixelOrder and the packing functions that turn the 1bpp font rows into the 4bpp tiles the Sega Mega Drive,
  the Nintendo Game Boy Advance, and the Nintendo DS store in VRAM. The Mega Drive orders the pixels of a pair
  differently from the two Nintendo targets, so the order is a parameter of the packing.

  \note Internal header of the terminal module: the platform backends include it, consumers do not.
*/

#ifndef INCLUDE_TERMINAL_DETAIL_FONT_TILES_HPP_
#define INCLUDE_TERMINAL_DETAIL_FONT_TILES_HPP_

namespace toy::terminal::detail {

/*!
  \enum  PixelOrder
  \brief Nibble that holds the left pixel of a 4bpp pair.

  A 4bpp tile byte carries two pixels. The Sega Mega Drive reads the left pixel from the high nibble,
  the Nintendo Game Boy Advance and the Nintendo DS from the low nibble.
*/
enum class PixelOrder {
  leftHigh, ///< Left pixel in the high nibble: the Sega Mega Drive layout.
  leftLow,  ///< Left pixel in the low nibble: the Nintendo Game Boy Advance and Nintendo DS layout.
};

/*!
  \brief Packs one row of eight 1bpp pixels into four 4bpp bytes.

  \param row   Row of the 1bpp font: bit n carries pixel n, pixel 0 leftmost.
  \param order Nibble that receives the left pixel of a pair.

  \return Four bytes, one per pair, left to right.
*/
constexpr array<uint8_t, 4> packRow(uint8_t row, PixelOrder order) noexcept {
  array<uint8_t, 4> packed{};

  for (size_t pair = 0; pair < packed.size(); ++pair) {
    const auto left  = static_cast<uint8_t>((row >> (pair * 2)) & 1);
    const auto right = static_cast<uint8_t>((row >> (pair * 2 + 1)) & 1);

    packed[pair] = order == PixelOrder::leftHigh ? static_cast<uint8_t>(left << 4 | right)
                                                 : static_cast<uint8_t>(left | right << 4);
  }

  return packed;
}

/*!
  \brief Packs eight 1bpp rows into one 4bpp tile.

  \param rows  Eight rows of the 1bpp font: bit n carries pixel n, pixel 0 leftmost.
  \param order Nibble that receives the left pixel of a pair.

  \return Thirty-two bytes: the rows in order, four bytes each.
*/
constexpr array<uint8_t, 32> packTile(span<const uint8_t, 8> rows, PixelOrder order) noexcept {
  array<uint8_t, 32> tile{};

  for (size_t row = 0; row < rows.size(); ++row) {
    const auto packed = packRow(rows[row], order);

    for (size_t byte = 0; byte < packed.size(); ++byte)
      tile[row * packed.size() + byte] = packed[byte];
  }

  return tile;
}

} // namespace toy::terminal::detail

#endif // INCLUDE_TERMINAL_DETAIL_FONT_TILES_HPP_
