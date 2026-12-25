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
  \file   log_isink.hpp
  \brief  Interface a log destination implements to receive streamed log records.

  Defines \ref toy::log::ISink, the abstract base a sink derives from to receive log records; the
  derived class decides what reaches its destination.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_LOG_ISINK_HPP_
#define INCLUDE_CORE_LOG_ISINK_HPP_

#include "log_metadata.hpp"
#include "no_copy_move.hpp"

namespace toy::log {

/*!
  \class  ISink
  \brief  Abstract destination of streamed log records.

  One record at a time: begin() opens it, write() delivers the message pieces, end() closes it.
  The interface holds no state, so the cost of a call and every guarantee beyond it belong to the
  derived sink.

  \section sink_features Key Features

  * **Runtime polymorphism**: a caller writes through a \ref toy::log::ISink reference, so the
    destination changes without recompiling the caller.
  * **Fixed address**: copy and move are deleted, so a sink stays where its callers reference it.
  * **No failure path**: every operation is \c noexcept and returns nothing, so a call site
    handles no error.

  \section sink_usage Usage Example

  \code
  #include "core.hpp"

  class RecordCounterSink final : public toy::log::ISink {
  public:
    ~RecordCounterSink() noexcept = default;

    void begin(const toy::log::Metadata &, toy::chrono::TimeStamp) noexcept override {
      ++_records;
    }

    void write(toy::span<const char> text) noexcept override {
      _bytes += text.size();
    }

    void end() noexcept override { }

  private:
    size_t _records = 0;
    size_t _bytes   = 0;
  };

  static constexpr toy::log::Metadata  metadata{"asset {} loaded", __FILE__, __LINE__, toy::log::Level::Info};
  static constexpr toy::StringView message{"asset player loaded"};

  RecordCounterSink sink;
  toy::log::ISink & target = sink;
  target.begin(metadata, toy::chrono::TimeStamp{});
  target.write({message.data(), message.size()});
  target.end();
  \endcode

  \section sink_performance Performance Characteristics

  * **begin(), write(), end()**: one virtual call each, plus whatever the derived sink does.
  * **Memory usage**: one pointer to the virtual table on common ABIs; a derived sink adds its
    own fields.

  \section sink_safety Safety Guarantees

  * **Lifetime**: \a meta has to outlive the record it opens, and \a text the call it is passed
    to; a sink that keeps either copies it.
  * **Contracts**: the interface checks nothing; each derived sink states what it requires.
  * **Memory safety**: the interface allocates nothing.
  * **Thread safety**: nothing synchronizes a call. Whether one record may run on several threads
    at once is a property of the derived sink.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \sa \ref toy::log::Metadata
  \sa \ref toy::chrono::TimeStamp
*/
class ISink {
public:
  /// Constructs the interface part of a derived sink.
  ISink() noexcept = default;

  TOYGINE_NO_COPY_MOVE(ISink);

  /*!
    \brief  Opens one record on the sink.

    The derived sink decides what of the call it renders up front: the format string, the source
    location, the severity, the time stamp, or none of them.

    \param  meta       Metadata of the call the record streams from.
    \param  timeStamp  Time of the call.

    \post   The sink is inside the record: write() delivers the message pieces until end() closes
            the record.

    \note   Borrows \a meta until end(); a sink that keeps it copies it.

    \sa write()
    \sa end()
  */
  virtual void begin(const Metadata & meta, chrono::TimeStamp timeStamp) noexcept = 0;

  /*!
    \brief  Streams one piece of the message text.

    Pieces arrive in pattern order, a literal run or one rendered argument each, and join
    directly, with no separator and no intermediate buffer.

    \param  text  Characters to write; several pieces arrive per record.

    \post   The open record holds \a text appended after the pieces written before it; the record
            stays open until end().
    \note   Borrows \a text for the call only; a sink that keeps the message copies it.

    \sa begin()
    \sa end()
  */
  virtual void write(span<const char> text) noexcept = 0;

  /*!
    \brief  Closes the record begin() opened.

    \post   The sink is outside the record; the destination holds whatever the derived sink wrote
            while the record was open.

    \sa begin()
  */
  virtual void end() noexcept = 0;

protected:
  /// Destroys the sink; protected and non-virtual, so only the derived type destroys it and no deleting destructor
  /// reaches a heapless target.
  ~ISink() noexcept;
};

} // namespace toy::log

#endif // INCLUDE_CORE_LOG_ISINK_HPP_
