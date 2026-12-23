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
#include "log_record.hpp"

namespace toy::log {

/*!
  \class Sink
  \brief Writes log records to the debug output channel of the active target.

  One class serves every target: the constructor and fields live in this header, and each target supplies the method
  bodies in its own translation unit. Linux and macOS write record prefixes and messages to \c stderr. Windows Desktop
  and targets without a dedicated implementation link the stub, whose operations do nothing.

  \section log_sink_features Key Features

  * **Piecewise input**: the format engine hands each literal run and rendered argument to write(), while begin() and
    end() frame the record.
  * **Optional ANSI color**: on Linux and macOS the prefix takes a color for the level when the output is a terminal;
    the message text stays uncolored.
  * **No allocation**: the sink keeps its state inline and allocates nothing.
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
    and macOS; O(1) on the stub.
  * **write()**: O(n) in the length of the piece on Linux and macOS; O(1) on the stub.
  * **end()**: O(1); Linux and macOS write one newline and the stub writes nothing.
  * **Memory usage**: one virtual-table pointer; 8 bytes where pointers are 8 bytes, 4 where they are 4.

  \section log_sink_safety Safety Guarantees

  * **Lifetime**: begin() and write() borrow their arguments for the call only; the sink keeps no pointer into them.
  * **Contracts**: the sink checks neither pointer in \ref toy::log::Metadata; a call site passes strings that outlive
    the call, as the \c LOG_* macros do.
  * **Memory safety**: nothing allocates; the sink keeps its state inline.
  * **Thread safety**: the sink synchronizes nothing; one caller feeds it one record at a time.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \note The Linux and macOS implementation leaves buffering to the C library; it never flushes explicitly.

  \sa \ref toy::log::ISink
  \sa \ref toy::log::Backend
*/
class Sink final : public ISink {
public:
  /*!
    \brief  Opens a record and writes its prefix.

    Linux and macOS write the time stamp, severity letter, and source location of \a meta to \c stderr, adding ANSI
    color around the prefix when the output is a terminal. The stub writes nothing.

    \param  meta       Metadata of the call the record streams from.
    \param  timeStamp  Time of the call.

    \post   The record is open: write() delivers the message pieces until end() closes it.

    \sa write()
    \sa end()
  */
  void begin(const Metadata & meta, chrono::TimeStamp timeStamp) noexcept override;

  /*!
    \brief  Writes one piece of the message text.

    \param  text Characters to write; the sink borrows \a text for the call only.
    \post   The piece reaches the platform channel, or is dropped when the target links the stub.

    \sa begin()
    \sa end()
  */
  void write(span<const char> text) noexcept override;

  /*!
    \brief  Closes the record and ends the output line.

    Linux and macOS write the trailing newline; the stub writes nothing.

    \post   The record is closed and all of its write() output is complete.

    \sa begin()
  */
  void end() noexcept override;
};

} // namespace toy::log

#endif // INCLUDE_CORE_LOG_SINK_HPP_
