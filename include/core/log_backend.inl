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
  \file   log_backend.inl
  \brief  Inline implementations for \ref toy::log::Backend and \ref toy::detail::LogSinkAdapter.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_LOG_BACKEND_INL_
#define INCLUDE_CORE_LOG_BACKEND_INL_

namespace toy::log {

inline void Backend::setSink(ISink * sink) noexcept {
  _sink = sink;
}

inline ISink * Backend::sink() noexcept {
  return _sink;
}

template <typename... Args>
void Backend::push(const Metadata & meta, std::type_identity_t<detail::FormatString<Args...>>,
                   const Args &... args) noexcept {
  if (_sink == nullptr || _inRecord)
    return;

  ISink * const activeSink = _sink;
  _inRecord                = true;
  activeSink->begin(meta, chrono::TimeStamp::now());

  detail::LogSinkAdapter adapter{activeSink};
  if constexpr (sizeof...(Args) == 0)
    static_cast<void>(detail::walk(adapter, StringView{meta.format}, span<const detail::FormatArg>{}));
  else {
    const detail::FormatArg storage[sizeof...(Args)] = {detail::packArg(args)...};
    static_cast<void>(detail::walk(adapter, StringView{meta.format}, span<const detail::FormatArg>{storage}));
  }

  activeSink->end();
  _inRecord = false;
}

} // namespace toy::log

namespace toy::detail {

inline void LogSinkAdapter::write(span<const char> data) noexcept {
  sink->write(data);
}

inline void LogSinkAdapter::put(char character) noexcept {
  sink->write(span<const char>{&character, 1});
}

} // namespace toy::detail

#endif // INCLUDE_CORE_LOG_BACKEND_INL_
