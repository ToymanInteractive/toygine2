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
  \file   terminal.hpp
  \brief  Umbrella header for the engine terminal module.

  Single public entry point for the terminal module: aggregates its public headers into namespace
  \ref toy::terminal.

  \note Include this header only; do not include internal headers directly.
*/

#ifndef INCLUDE_TERMINAL_HPP_
#define INCLUDE_TERMINAL_HPP_

#include "application.hpp"
#include "core.hpp"

/*!
  \namespace toy::terminal

  \brief Terminal module: the TTY terminal core and the platform screen backends that draw its output.
*/

/*!
  \namespace toy::terminal::detail

  \brief Implementation helpers the terminal module shares across its screen backends: the 4bpp tile packing that turns
         the 1bpp font rows into the tiles the Sega Mega Drive, the Nintendo Game Boy Advance, and the Nintendo DS store
         in VRAM.

  Every function allocates nothing, and the packing functions are runtime ones defined in font_tiles.cpp.
  \ref toy::terminal::detail::PixelOrder selects the nibble layout: the Sega Mega Drive keeps the left pixel of a pair
  in the high nibble, the Nintendo Game Boy Advance and Nintendo DS in the low nibble.
*/

//--------------------------------------------------------------------------------------------------------------------

#include "terminal/application.hpp"
#include "terminal/color.hpp"
#include "terminal/text_style.hpp"
#include "terminal/tty.hpp"

//----------------------------------------------------------------------------------------------------------------------

#include "terminal/application.inl"

//----------------------------------------------------------------------------------------------------------------------

#if !defined(IMPLEMENT_TERMINAL_APP)

/*!
  \brief Fails the build on a target that has no terminal application entry point.

  Takes effect only where the platform_config.hpp of the active target leaves the macro undefined.

  \param appClassName Application class derived from \ref toy::terminal::Application.
*/
#define IMPLEMENT_TERMINAL_APP(appClassName)                                                                           \
  static_assert(false, "the target platform has no terminal application entry point");

#endif

#endif // INCLUDE_TERMINAL_HPP_
