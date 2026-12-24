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
  \file   log_sink.hpp
  \brief  Platform-channel sink for streamed log records.

  Defines \ref toy::log::Sink, the sink that writes records to the debug output of the active target.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_LOG_SINK_HPP_
#define INCLUDE_CORE_LOG_SINK_HPP_

#include "log_isink.hpp"

namespace toy::log {

/*!
  \class Sink
  \brief Writes log records to the debug output channel of the active target.

  One class serves every target, and each target supplies the method bodies in its own translation unit. Linux and macOS
  write record prefixes and message pieces to \c stderr; when \c stderr is a terminal the prefix takes ANSI color.
  GBA probes the mGBA debug interface on the first begin(), streams message pieces into the channel buffer, and sends
  the record at end() at the level of its metadata. Pieces are cut at the channel buffer capacity; without mGBA the
  sink stays silent. Sega MD prints each character to the debug port, maps a newline to a NUL byte, and ends the record
  with a NUL byte. Windows Desktop and targets without a dedicated implementation link the stub, whose operations do
  nothing.

  \section log_sink_features Key Features

  * **Piecewise input**: the format engine hands each literal run and rendered argument to write(), while begin() and
    end() frame the record.
  * **Automatic ANSI color**: on Linux and macOS the prefix takes a color for the level when \c stderr is a terminal;
    the message text stays uncolored.
  * **Per-target channel**: CMake links one implementation for the target; the stub covers targets without a debug
    sink.
  * **Fixed address**: \ref toy::log::ISink deletes copy and move, so a sink stays where it was installed.

  \section log_sink_usage Usage Example

  \code
  #include "core.hpp"

  toy::chrono::initialize();

  toy::log::Sink sink{};
  toy::log::Backend::setSink(&sink);

  LOG_ERROR("log marker");

  toy::log::Backend::setSink(nullptr);
  \endcode

  \section log_sink_performance Performance Characteristics

  * **begin()**: O(n) in the length of the source file name and the decimal digits of the time stamp and line on Linux
    and macOS; O(1) on GBA, Sega MD, and the stub.
  * **write()**: O(n) in the length of the piece on Linux and macOS; O(min(n, remaining capacity)) on GBA; O(n)
    byte-by-byte port writes on Sega MD; O(1) on the stub.
  * **end()**: O(1); Linux and macOS write one newline, GBA sends a non-empty channel buffer, Sega MD writes a
    terminating NUL, and the stub writes nothing.
  * **Memory usage**: one virtual-table pointer, 8 bytes on 64-bit targets and 4 on 32-bit. GBA keeps its probe, level,
    and buffer state in its translation unit.

  \section log_sink_safety Safety Guarantees

  * **Lifetime**: begin() and write() borrow their arguments for the call only; the sink keeps no pointer into them.
  * **Contracts**: the sink checks neither pointer in \ref toy::log::Metadata; a call site passes strings that outlive
    the call, as the \c LOG_* macros do.
  * **Memory safety**: nothing allocates; the sink class holds no state besides its virtual-table pointer.
  * **Thread safety**: the sink synchronizes nothing; one caller feeds it one record at a time.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \note The Linux and macOS implementation leaves buffering to the C library; it never flushes explicitly.
  \note Windows Desktop links the stub, so its records reach nothing in this version.
  \note GBA keeps its probe state, open-record level, and buffer length at translation-unit scope; one record runs at
    a time, and one sink instance is expected per process.

  \sa \ref toy::log::ISink
  \sa \ref toy::log::Backend
*/
class Sink final : public ISink {
public:
  /*!
    \brief  Opens a record and writes its prefix.

    Linux and macOS write the time stamp, severity letter, and source location of \a meta to \c stderr, adding ANSI
    color around the prefix when \c stderr is a terminal. GBA probes the mGBA debug interface on the first call,
    records the debug level word for \a meta, and starts a new channel buffer; without mGBA it stays silent. Sega MD
    writes no prefix; the stub writes nothing.

    \param  meta       Metadata of the call the record streams from.
    \param  timeStamp  Time of the call.

    \post   The record is open: write() delivers message pieces until end() closes it.

    \sa write()
    \sa end()
  */
  void begin(const Metadata & meta, chrono::TimeStamp timeStamp) noexcept override;

  /*!
    \brief  Writes one piece of the message text.

    Linux and macOS write \a text to \c stderr unchanged. GBA copies \a text into the channel buffer and stops at its
    capacity; without mGBA it drops the piece. Sega MD prints each character to the debug port and replaces a newline
    with a NUL byte; the stub drops the piece.

    \param  text Characters to write; the sink borrows \a text for the call only.
    \post   The piece reaches the target channel, is cut to the capacity of a bounded channel, or is dropped when no
            channel is available.

    \sa begin()
    \sa end()
  */
  void write(span<const char> text) noexcept override;

  /*!
    \brief  Closes the record and ends the output line.

    Linux and macOS write the trailing newline. GBA writes a NUL terminator into the channel buffer and sends the
    record when mGBA is present and the record is not empty. Sega MD prints a NUL byte; the stub writes nothing.

    \post   The record is closed and any buffered channel output has been sent within the channel capacity.

    \note   On Linux and macOS the trailing newline is unconditional; a pattern that already ends in a newline
            character produces an empty line before it.

    \sa begin()
  */
  void end() noexcept override;
};

} // namespace toy::log

#endif // INCLUDE_CORE_LOG_SINK_HPP_
