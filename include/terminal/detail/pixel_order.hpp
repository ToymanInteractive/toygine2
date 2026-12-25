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
  \file   pixel_order.hpp
  \brief  The nibble order of the 4bpp tile packing.

  Defines \ref toy::terminal::detail::PixelOrder, the enum that selects which nibble of a 4bpp pair carries the left
  pixel. Used by the packing functions of font_tiles.hpp and by the platform screen backends that name the order their
  hardware reads.

  \note Internal header of the terminal module: font_tiles.hpp includes it, consumers do not.
*/

#ifndef INCLUDE_TERMINAL_DETAIL_PIXEL_ORDER_HPP_
#define INCLUDE_TERMINAL_DETAIL_PIXEL_ORDER_HPP_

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

} // namespace toy::terminal::detail

#endif // INCLUDE_TERMINAL_DETAIL_PIXEL_ORDER_HPP_
