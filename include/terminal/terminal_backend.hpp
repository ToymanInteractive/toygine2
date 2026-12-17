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
  \file   terminal_backend.hpp
  \brief  Screen backend contract of the terminal module.

  Defines \ref toy::terminal::TerminalBackend, the contract a screen backend satisfies. Used by the terminal core and
  the platform screen backends.

  \note Included by terminal.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_TERMINAL_TERMINAL_BACKEND_HPP_
#define INCLUDE_TERMINAL_TERMINAL_BACKEND_HPP_

namespace toy::terminal {

/*!
  \concept TerminalBackend
  \brief Concept satisfied when \a Backend describes a screen the terminal can draw on.

  Constrains the \ref toy::terminal::Terminal template parameter. The backend owns the geometry, the cell encoding, and
  the upload, so the terminal core stays platform-independent.

  \section terminal_backend_requirements Requirements

  \a Backend satisfies TerminalBackend if and only if:
  * \a Backend::Cell names the screen cell type; it is trivially copyable, default-constructible, and copy-assignable,
    because the scroll moves rows bytewise and initialize() fills the buffer.
  * \a Backend::columns and \a Backend::rows are integral, convert to \c const \c size_t, and give the active geometry,
    fixed before the first write().
  * \a Backend::capacityColumns and \a Backend::capacityRows are integral constant expressions convertible to \c const
    \c size_t, at least the active columns and rows; they bound the cell buffer.
  * \a Backend::columns and \a Backend::rows are positive and fit the capacities; initialize() checks this with
    assert_message in debug builds.
  * \a Backend::initialize() returns \c void and prepares the screen.
  * \a Backend::blankCell() returns the empty \a Backend::Cell.
  * \a Backend::encodeCharacter(char) returns the \a Backend::Cell for a byte in \c 0x20..\c 0x7E.
  * \a Backend::encodeErrorCharacter(char) returns the error \a Backend::Cell for a byte in \c 0x20..\c 0x7E; the
    backend decides how errors look.
  * \a Backend::upload(span<const Backend::Cell>) returns \c void and draws a row-major buffer of rows * columns cells.

  All calls are static and take their arguments by value; the concept checks them with prvalues, so a callback taking a
  reference fails the contract.

  \sa \ref toy::terminal::Terminal
*/
template <typename Backend>
concept TerminalBackend = requires {
  typename Backend::Cell;
  requires std::is_trivially_copyable_v<typename Backend::Cell>;
  requires std::is_default_constructible_v<typename Backend::Cell>;
  requires std::is_copy_assignable_v<typename Backend::Cell>;
  requires std::integral<decltype(Backend::columns)>;
  requires std::integral<decltype(Backend::rows)>;
  requires std::integral<decltype(Backend::capacityColumns)>;
  requires std::integral<decltype(Backend::capacityRows)>;
  { Backend::columns } -> std::convertible_to<const size_t>;
  { Backend::rows } -> std::convertible_to<const size_t>;
  { Backend::capacityColumns } -> std::convertible_to<const size_t>;
  { Backend::capacityRows } -> std::convertible_to<const size_t>;
} && requires {
  { Backend::initialize() } -> std::same_as<void>;
  { Backend::blankCell() } -> std::same_as<typename Backend::Cell>;
  { Backend::encodeCharacter(char{}) } -> std::same_as<typename Backend::Cell>;
  { Backend::encodeErrorCharacter(char{}) } -> std::same_as<typename Backend::Cell>;
  { Backend::upload(std::span<const typename Backend::Cell>{}) } -> std::same_as<void>;
};

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_TERMINAL_BACKEND_HPP_
