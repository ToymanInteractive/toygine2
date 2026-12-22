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
  \file   log_backend.hpp
  \brief  The path a log call takes from the format engine to the installed sink.

  Defines \ref toy::log::Backend, the static entry point that streams a formatted call into the installed sink, and
  \ref toy::detail::LogSinkAdapter, the sink interface toy::detail::walk() writes through.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_LOG_BACKEND_HPP_
#define INCLUDE_CORE_LOG_BACKEND_HPP_

#include "log_isink.hpp"

namespace toy::log {

/*!
  \class Backend
  \brief Static entry point that streams a formatted log call into the installed sink.

  Holds the process-wide sink pointer and a recursion flag as static state. A call to push() opens a record on the
  installed sink, streams the rendered message into it, and closes the record.

  \section backend_features Key Features

  * **Single entry point**: push() packs the arguments and streams the message through the installed
    \ref toy::log::ISink.
  * **Streaming output**: literal runs and rendered arguments reach the sink as pieces, with no intermediate buffer and
    no message length cap.
  * **Recursion guard**: a log call issued while a record is open returns without touching the sink.
  * **No-op without a sink**: with no sink installed, push() returns before reading the clock or opening a record.

  \section backend_usage Usage Example

  \code
  #include "core.hpp"

  class CountingSink final : public toy::log::ISink {
  public:
    void begin(const toy::log::Metadata &, toy::chrono::TimeStamp) noexcept override {
      ++_records;
    }

    void write(toy::span<const char> text) noexcept override {
      _bytes += text.size();
    }

    void end() noexcept override {}

  private:
    size_t _records = 0;
    size_t _bytes   = 0;
  };

  toy::chrono::initialize();

  CountingSink sink;
  toy::log::Backend::setSink(&sink);

  static constexpr toy::log::Metadata metadata{"asset {} loaded", __FILE__, __LINE__, toy::log::Level::Info};
  toy::log::Backend::push(metadata, "asset {} loaded", 42);

  toy::log::Backend::setSink(nullptr);
  \endcode

  \section backend_performance Performance Characteristics

  * **push()**: linear in the pattern length plus the sink's own cost; one begin() and one end() call on the installed
    sink.
  * **Memory usage**: static state is one pointer and one flag; the argument pack occupies \c sizeof...(Args) slots of
    toy::detail::FormatArg on the stack.

  \section backend_safety Safety Guarantees

  * **Contracts**: push() states its preconditions; the backend checks none of them itself.
  * **Lifetime**: the installed sink is borrowed; the caller keeps it alive until setSink() installs another sink or
    \c nullptr. A sink replaced while push() is running still receives the rest of the open record and must stay alive
    until push() returns.
  * **Single record owner**: one caller feeds an installed sink, through push() or direct \ref toy::log::ISink calls;
    the recursion guard catches only push() called from inside push().
  * **Thread safety**: the backend synchronizes nothing; setSink() and push() are not safe to call concurrently.
  * **Determinism**: the message text depends only on the pattern and arguments; the time stamp comes from
    toy::chrono::TimeStamp::now().
  * **Memory safety**: nothing allocates.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \sa \ref toy::log::ISink
  \sa \ref toy::log::Metadata
  \sa toy::format()
*/
class Backend final {
public:
  /*!
    \brief Installs \a sink as the destination of subsequent log calls.

    \param sink Sink to receive records, or \c nullptr to disconnect; later calls then return without opening a record.

    \post sink() returns \a sink.

    \sa sink(), push()
  */
  static void setSink(ISink * sink) noexcept;

  /*!
    \brief Reports the installed sink.

    \return Sink passed to setSink(), or \c nullptr when none is installed.

    \sa setSink()
  */
  [[nodiscard]] static ISink * sink() noexcept;

  /*!
    \brief Streams one log call to the installed sink.

    Opens a record on the sink installed at entry with \a meta and the current time, walks \a meta.format with \a args
    through the format engine, and closes the record. The whole record stays on that sink even if setSink() installs
    another one during the call.

    \tparam Args Argument types; each one packs through toy::detail::packArg().

    \param meta    Metadata of the call; its format field is the pattern the walk reads.
    \param pattern Pattern checked against sizeof...(Args) at the call site; the walk reads \a meta.format.
    \param args    Arguments the placeholders name.

    \pre toy::chrono::initialize() has run.
    \pre \a pattern is valid for sizeof...(Args); toy::detail::FormatString rejects any other at the call site.
    \pre \a meta.format is valid for sizeof...(Args), checked by assert_message in debug builds when the walk starts.
    \pre The sink that receives the record stays alive until the call returns, even if setSink() replaces it during
         the call.

    \post With a sink installed and no record open, the sink installed at entry has opened and closed one record
          carrying the rendered message.

    \sa setSink()
    \sa sink()
  */
  template <typename... Args>
  static void push(const Metadata & meta, std::type_identity_t<detail::FormatString<Args...>> pattern,
                   const Args &... args) noexcept;

private:
  /// Installed sink, or \c nullptr when logging is disconnected
  inline static ISink * _sink{nullptr};

  /// Set while a record is open, so a nested call returns without opening another record
  inline static bool _inRecord{false};
};

} // namespace toy::log

namespace toy::detail {

/*!
  \struct LogSinkAdapter
  \brief Adapts a \ref toy::log::ISink to the sink interface toy::detail::walk() writes through.

  write() forwards to the sink unchanged and put() becomes a one-character write, so the walk streams straight into
  the sink without an intermediate buffer.

  \note Internal to the logging backend; only toy::log::Backend::push() constructs it.
*/
struct LogSinkAdapter {
  toy::log::ISink * sink; ///< Sink that receives every write

  /*!
    \brief Forwards \a data to the sink unchanged.

    \param data Characters to write.

    \post The sink has received \a data through its write().
  */
  void write(span<const char> data) noexcept;

  /*!
    \brief Writes \a character to the sink as a one-character view.

    \param character Character to write.

    \post The sink has received a one-character view of \a character through its write().
  */
  void put(char character) noexcept;
};

} // namespace toy::detail

#endif // INCLUDE_CORE_LOG_BACKEND_HPP_
