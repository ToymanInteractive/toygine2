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
  \file   font_tiles.cpp
  \brief  Definitions for the \ref toy::terminal::detail::packRow() and \ref toy::terminal::detail::packTile() tile
          packing.
*/

#include "terminal.hpp"
#include "terminal/detail/font_tiles.hpp"

namespace toy::terminal::detail {

array<uint8_t, 4> packRow(uint8_t row, PixelOrder order, uint8_t colorIndex) noexcept {
  array<uint8_t, 4> packed{};

  for (size_t pair = 0; pair < packed.size(); ++pair) {
    const auto left  = (row >> (pair * 2)) & 1 ? colorIndex : uint8_t{0};
    const auto right = (row >> (pair * 2 + 1)) & 1 ? colorIndex : uint8_t{0};

    packed[pair] = order == PixelOrder::leftHigh ? static_cast<uint8_t>(left << 4 | right)
                                                 : static_cast<uint8_t>(left | right << 4);
  }

  return packed;
}

array<uint8_t, 32> packTile(span<const uint8_t, 8> rows, PixelOrder order, uint8_t colorIndex) noexcept {
  array<uint8_t, 32> tile{};

  for (size_t row = 0; row < rows.size(); ++row) {
    const auto packed = packRow(rows[row], order, colorIndex);

    for (size_t byte = 0; byte < packed.size(); ++byte)
      tile[row * packed.size() + byte] = packed[byte];
  }

  return tile;
}

} // namespace toy::terminal::detail
