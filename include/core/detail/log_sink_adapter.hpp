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
  \file   log_sink_adapter.hpp
  \brief  Bridge from a format walk to the installed log sink.

  Defines \ref toy::detail::LogSinkAdapter, which toy::log::Backend::push() constructs over the installed sink and
  passes to the walk. Internal to the logging backend.
*/

#ifndef INCLUDE_CORE_DETAIL_LOG_SINK_ADAPTER_HPP_
#define INCLUDE_CORE_DETAIL_LOG_SINK_ADAPTER_HPP_

#include "core/log_isink.hpp"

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

#include "log_sink_adapter.inl"

#endif // INCLUDE_CORE_DETAIL_LOG_SINK_ADAPTER_HPP_
