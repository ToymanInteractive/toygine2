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
  \file   core.hpp
  \brief  Umbrella header for the engine core module.

  Single public entry point for the core module: aggregates its public headers into namespace \ref toy and re-exports
  the standard-library names the engine builds on.

  \note Include this header only; do not include internal headers directly.
*/

#ifndef INCLUDE_CORE_HPP_
#define INCLUDE_CORE_HPP_

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

//----------------------------------------------------------------------------------------------------------------------

/*!
  \namespace toy

  \brief Root namespace for every engine module.
*/

/*!
  \namespace toy::log

  \brief Logging: the severity scale, call metadata, the streaming backend, and the sinks the \c LOG_* macros write
         through.
*/

/*!
  \namespace toy::platform

  \brief Constants whose values the active target platform supplies.
*/

/*!
  \namespace toy::chrono

  \brief Time measurement: duration and time-point aliases, the steady and system clocks, the stopwatch, and the
         monotonic timestamp.
*/

/*!
  \namespace toy::debug

  \brief Debugger integration: debugger detection, a line to the debug channel, and stack frames with function names.

  A debug backend implements every function over the target's system facilities; a target without one builds the stub,
  which reports no debugger, writes nothing, returns no frames, and names no frame. All functions are \c noexcept, and
  demangle() is the one that allocates, through the C++ runtime. The breakpoint is \c TOYGINE_DEBUG_BREAK(), the macro
  each platform config defines.
*/

/*!
  \namespace toy::debug::detail

  \brief The seam each debug backend implements for toy::debug::demangle().
*/

/*!
  \namespace toy::detail

  \brief Implementation helpers the core module shares across its types: the format context, format argument packing,
         format pattern parsing and validation, the string storage concept, the fixed-string storage, character search
         and comparison, plus UTF-8 and UTF-16 conversion, counting, and validation.

  A search or comparison function reads only the characters inside the toy::span it is given: it needs no terminator
  after them, and a \c '\\0' inside counts as an ordinary character. Counting and validation also take a null-terminated
  string and walk it to its terminator. Characters compare as bytes with no locale, so a result is identical across runs
  and targets. No function allocates. Search, comparison, and toy::detail::utf8Size() work in a constant expression;
  every other function is a runtime one, defined in a translation unit. A sequence or set search takes O(n * m)
  comparisons in the worst case, in the length of the range and of the pattern or set; the rest take O(n).
*/

/*!
  \namespace toy::hash

  \brief Checksums over a byte range: the CRC-8, CRC-16 and CRC-32 cyclic redundancy checks.

  A checksum carries a running value, so one sum spans data arriving in pieces: one call's result continues as the next
  call's input, and the chained result equals the sum over the whole range. Every result is identical across runs and
  targets, and no function allocates.
*/

//--------------------------------------------------------------------------------------------------------------------

#include "core/aliases.hpp"
#include "core/assertion.hpp"
#include "core/bitwise_enum.hpp"
#include "core/chrono_calendar_time.hpp"
#include "core/chrono_duration.hpp"
#include "core/chrono_steady_clock.hpp"
#include "core/chrono_stopwatch.hpp"
#include "core/chrono_system_clock.hpp"
#include "core/chrono_time_stamp.hpp"
#include "core/debug.hpp"
#include "core/debug_stack_frame.hpp"
#include "core/format.hpp"
#include "core/format_custom.hpp"
#include "core/hashes.hpp"
#include "core/log_backend.hpp"
#include "core/log_isink.hpp"
#include "core/log_level.hpp"
#include "core/log_macros.hpp"
#include "core/log_metadata.hpp"
#include "core/log_record.hpp"
#include "core/log_sink.hpp"
#include "core/memory.hpp"
#include "core/no_copy_move.hpp"
#include "core/platform.hpp"
#include "core/platforms/platform_config.hpp"
#include "core/string.hpp"
#include "core/string_like.hpp"
#include "core/string_view.hpp"

//--------------------------------------------------------------------------------------------------------------------

#include "core/bitwise_enum.inl"
#include "core/chrono_calendar_time.inl"
#include "core/chrono_stopwatch.inl"
#include "core/chrono_time_stamp.inl"
#include "core/debug.inl"
#include "core/format.inl"
#include "core/log_backend.inl"
#include "core/string.inl"
#include "core/string_view.inl"

#endif // INCLUDE_CORE_HPP_
