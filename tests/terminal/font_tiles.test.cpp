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
  \file   font_tiles.test.cpp
  \brief  Unit tests for the 4bpp tile packing in toy::terminal::detail.
*/

#include "terminal.hpp"
#include "terminal/detail/font_tiles.hpp"
#include "toy_test.hpp"

namespace toy::terminal::detail {

// A wrong pair order still looks like text at a glance, so the nibble placement is pinned here.
TEST_CASE("terminal/detail/pixel_order/places_the_left_pixel_in_the_chosen_nibble") {
  CHECK(packRow(0b00000001, PixelOrder::leftLow) == array<uint8_t, 4>{0x01, 0x00, 0x00, 0x00});
  CHECK(packRow(0b00000001, PixelOrder::leftHigh) == array<uint8_t, 4>{0x10, 0x00, 0x00, 0x00});
}

TEST_CASE("terminal/detail/pixel_order/keeps_the_row_bit_order_leftmost") {
  CHECK(packRow(0b10000000, PixelOrder::leftLow) == array<uint8_t, 4>{0x00, 0x00, 0x00, 0x10});
  CHECK(packRow(0b10000000, PixelOrder::leftHigh) == array<uint8_t, 4>{0x00, 0x00, 0x00, 0x01});
}

// A wrong row stride scrambles the glyph even with the pair order right.
TEST_CASE("terminal/detail/tile_layout/keeps_each_row_in_its_four_bytes") {
  const array<uint8_t, 8> rows{0b00000001, 0b10000000, 0, 0, 0, 0, 0, 0b00000001};

  const auto tileLow  = packTile(rows, PixelOrder::leftLow);
  const auto tileHigh = packTile(rows, PixelOrder::leftHigh);

  CHECK(tileLow.size() == 32);
  CHECK(tileLow[0] == 0x01);
  CHECK(tileLow[1] == 0);
  CHECK(tileLow[2] == 0);
  CHECK(tileLow[3] == 0);
  CHECK(tileLow[4] == 0);
  CHECK(tileLow[5] == 0);
  CHECK(tileLow[6] == 0);
  CHECK(tileLow[7] == 0x10);
  CHECK(tileLow[28] == 0x01);
  CHECK(tileLow[29] == 0);
  CHECK(tileLow[30] == 0);
  CHECK(tileLow[31] == 0);
  CHECK(tileHigh[0] == 0x10);
  CHECK(tileHigh[7] == 0x01);
}

} // namespace toy::terminal::detail
