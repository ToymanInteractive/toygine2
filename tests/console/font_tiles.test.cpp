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
  \brief  Unit tests for the 4bpp tile packing of \ref toy::console::detail.
*/

#include "console.hpp"
#include "console/detail/font_tiles.hpp"
#include "toy_test.hpp"

namespace toy::console::detail {

// The pair order is what mirrors the whole font: a wrong order still reads as text at a glance.
TEST_CASE("console/detail/pixel_order/places_the_left_pixel_in_the_chosen_nibble") {
  static_assert(packRow(0b00000001, PixelOrder::leftLow) == array<uint8_t, 4>{0x01, 0x00, 0x00, 0x00},
                "the left pixel of a 4bpp pair belongs to the low nibble");
  static_assert(packRow(0b00000001, PixelOrder::leftHigh) == array<uint8_t, 4>{0x10, 0x00, 0x00, 0x00},
                "the left pixel of a 4bpp pair belongs to the high nibble");
}

// The row bit order keeps pixel 0 leftmost under either nibble order.
TEST_CASE("console/detail/pixel_order/keeps_the_row_bit_order_leftmost") {
  static_assert(packRow(0b10000000, PixelOrder::leftLow) == array<uint8_t, 4>{0x00, 0x00, 0x00, 0x10},
                "the row bit order keeps pixel 0 leftmost");
  static_assert(packRow(0b10000000, PixelOrder::leftHigh) == array<uint8_t, 4>{0x00, 0x00, 0x00, 0x01},
                "the row bit order keeps pixel 0 leftmost");
}

} // namespace toy::console::detail
