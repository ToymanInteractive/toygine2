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
  \file   log_macros.hpp
  \brief  Call-site logging macros with a preprocessor level gate.

  Defines LOG_ERROR, LOG_WARN, LOG_INFO, LOG_DEBUG, and LOG_TRACE, which stream a formatted message through
  toy::log::Backend at a fixed severity, and TOY_LOG_FILE, the file name they pass in the call metadata.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_LOG_MACROS_HPP_
#define INCLUDE_CORE_LOG_MACROS_HPP_

#include "log_backend.hpp"

/*!
  \def    TOY_LOG_FILE
  \brief  Source file name the \c LOG_* macros record in \ref toy::log::Metadata.

  Expands to \c __FILE_NAME__, where the compiler provides it, and to \c __FILE__ otherwise, so the metadata carries
  just the file name instead of the path the compiler was given.

  \note Internal to the logging macros; call sites do not spell it.
*/
#ifdef __FILE_NAME__
#define TOY_LOG_FILE __FILE_NAME__
#else
#define TOY_LOG_FILE __FILE__
#endif

/*!
  \def    LOG_ERROR
  \brief  Logs a message at \ref toy::log::Level::Error through toy::log::Backend::push().

  Expands to a toy::log::Backend::push() call whose metadata holds \a pattern, the call site's file and line, and
  \ref toy::log::Level::Error. When LOG_MAX_LEVEL is below \c 10, the invocation expands to \c static_cast<void>(0),
  so neither the pattern nor the arguments reach the binary.

  \param pattern Format pattern checked against the arguments at the call site.
  \param ...     Arguments the placeholders in \a pattern name; empty when \a pattern has none.

  \pre toy::chrono::initialize() has run, as toy::log::Backend::push() requires.

  \sa toy::log::Backend::push()
*/
#if LOG_MAX_LEVEL >= 10
#define LOG_ERROR(pattern, ...)                                                                                        \
  do {                                                                                                                 \
    static constexpr toy::log::Metadata c_logMeta{pattern, TOY_LOG_FILE, __LINE__, toy::log::Level::Error};            \
    toy::log::Backend::push(c_logMeta, pattern __VA_OPT__(, ) __VA_ARGS__);                                            \
  } while (false)
#else
#define LOG_ERROR(pattern, ...) static_cast<void>(0)
#endif

/*!
  \def    LOG_WARN
  \brief  Logs a message at \ref toy::log::Level::Warn through toy::log::Backend::push().

  Expands to a toy::log::Backend::push() call whose metadata holds \a pattern, the call site's file and line, and
  \ref toy::log::Level::Warn. When LOG_MAX_LEVEL is below \c 20, the invocation expands to \c static_cast<void>(0),
  so neither the pattern nor the arguments reach the binary.

  \param pattern Format pattern checked against the arguments at the call site.
  \param ...     Arguments the placeholders in \a pattern name; empty when \a pattern has none.

  \pre toy::chrono::initialize() has run, as toy::log::Backend::push() requires.

  \sa toy::log::Backend::push()
*/
#if LOG_MAX_LEVEL >= 20
#define LOG_WARN(pattern, ...)                                                                                         \
  do {                                                                                                                 \
    static constexpr toy::log::Metadata c_logMeta{pattern, TOY_LOG_FILE, __LINE__, toy::log::Level::Warn};             \
    toy::log::Backend::push(c_logMeta, pattern __VA_OPT__(, ) __VA_ARGS__);                                            \
  } while (false)
#else
#define LOG_WARN(pattern, ...) static_cast<void>(0)
#endif

/*!
  \def    LOG_INFO
  \brief  Logs a message at \ref toy::log::Level::Info through toy::log::Backend::push().

  Expands to a toy::log::Backend::push() call whose metadata holds \a pattern, the call site's file and line, and
  \ref toy::log::Level::Info. When LOG_MAX_LEVEL is below \c 30, the invocation expands to \c static_cast<void>(0),
  so neither the pattern nor the arguments reach the binary.

  \param pattern Format pattern checked against the arguments at the call site.
  \param ...     Arguments the placeholders in \a pattern name; empty when \a pattern has none.

  \pre toy::chrono::initialize() has run, as toy::log::Backend::push() requires.

  \sa toy::log::Backend::push()
*/
#if LOG_MAX_LEVEL >= 30
#define LOG_INFO(pattern, ...)                                                                                         \
  do {                                                                                                                 \
    static constexpr toy::log::Metadata c_logMeta{pattern, TOY_LOG_FILE, __LINE__, toy::log::Level::Info};             \
    toy::log::Backend::push(c_logMeta, pattern __VA_OPT__(, ) __VA_ARGS__);                                            \
  } while (false)
#else
#define LOG_INFO(pattern, ...) static_cast<void>(0)
#endif

/*!
  \def    LOG_DEBUG
  \brief  Logs a message at \ref toy::log::Level::Debug through toy::log::Backend::push().

  Expands to a toy::log::Backend::push() call whose metadata holds \a pattern, the call site's file and line, and
  \ref toy::log::Level::Debug. When LOG_MAX_LEVEL is below \c 40, the invocation expands to \c static_cast<void>(0),
  so neither the pattern nor the arguments reach the binary.

  \param pattern Format pattern checked against the arguments at the call site.
  \param ...     Arguments the placeholders in \a pattern name; empty when \a pattern has none.

  \pre toy::chrono::initialize() has run, as toy::log::Backend::push() requires.

  \sa toy::log::Backend::push()
*/
#if LOG_MAX_LEVEL >= 40
#define LOG_DEBUG(pattern, ...)                                                                                        \
  do {                                                                                                                 \
    static constexpr toy::log::Metadata c_logMeta{pattern, TOY_LOG_FILE, __LINE__, toy::log::Level::Debug};            \
    toy::log::Backend::push(c_logMeta, pattern __VA_OPT__(, ) __VA_ARGS__);                                            \
  } while (false)
#else
#define LOG_DEBUG(pattern, ...) static_cast<void>(0)
#endif

/*!
  \def    LOG_TRACE
  \brief  Logs a message at \ref toy::log::Level::Trace through toy::log::Backend::push().

  Expands to a toy::log::Backend::push() call whose metadata holds \a pattern, the call site's file and line, and
  \ref toy::log::Level::Trace. When LOG_MAX_LEVEL is below \c 50, the invocation expands to \c static_cast<void>(0),
  so neither the pattern nor the arguments reach the binary.

  \param pattern Format pattern checked against the arguments at the call site.
  \param ...     Arguments the placeholders in \a pattern name; empty when \a pattern has none.

  \pre toy::chrono::initialize() has run, as toy::log::Backend::push() requires.

  \sa toy::log::Backend::push()
*/
#if LOG_MAX_LEVEL >= 50
#define LOG_TRACE(pattern, ...)                                                                                        \
  do {                                                                                                                 \
    static constexpr toy::log::Metadata c_logMeta{pattern, TOY_LOG_FILE, __LINE__, toy::log::Level::Trace};            \
    toy::log::Backend::push(c_logMeta, pattern __VA_OPT__(, ) __VA_ARGS__);                                            \
  } while (false)
#else
#define LOG_TRACE(pattern, ...) static_cast<void>(0)
#endif

#endif // INCLUDE_CORE_LOG_MACROS_HPP_
