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
  \file   log_sink_gba.cpp
  \brief  Definitions for \ref toy::log::Sink over the mGBA debug channel.
*/

#include "core.hpp"

namespace toy::log {

namespace {

/// Lifecycle of the one-shot mGBA debug-channel probe
enum class MgbaProbe : uint8_t {
  NotProbed, ///< begin() has not probed the debug interface yet.
  Active,    ///< The probe found the interface; every record streams to its channel.
  Inactive,  ///< The probe found no interface, as on real hardware; the sink stays silent.
};

/// Debug-protocol level word for errors
constexpr uint16_t debugLevelError = 1;

/// Debug-protocol level word for warnings
constexpr uint16_t debugLevelWarn = 2;

/// Debug-protocol level word for info
constexpr uint16_t debugLevelInfo = 3;

/// Debug-protocol level word for debug; the most verbose level the channel offers
constexpr uint16_t debugLevelDebug = 4;

/// Send bit of the debug protocol; set alongside the level word to flush the string buffer
constexpr uint16_t debugSend = 0x100;

/// Capacity of the debug string buffer in bytes, terminator included
constexpr size_t debugStringCapacity = 256;

/// State of the one-shot channel probe; begin() advances it once
MgbaProbe mgbaProbeState = MgbaProbe::NotProbed;

/// Filled length of the debug string buffer in characters
size_t lineLength = 0;

/// Level word of the open record, taken by begin() and sent by end()
uint16_t recordLevel = debugLevelInfo;

/*!
  \brief  Maps \a level to the debug-protocol level word.

  \param  level  Severity of the record.
  \return Level word for \a level: \c 1 error, \c 2 warning, \c 3 info, \c 4 debug; \ref toy::log::Level::Trace takes
          the debug word and \ref toy::log::Level::Off, which no macro emits, falls back to info.
*/
[[nodiscard]] uint16_t mgbaLevel(Level level) noexcept {
  switch (level) {
    using enum Level;
    case Off:
      return debugLevelInfo;
    case Error:
      return debugLevelError;
    case Warn:
      return debugLevelWarn;
    case Info:
      return debugLevelInfo;
    case Debug:
    case Trace:
      return debugLevelDebug;
  }

  return debugLevelInfo;
}

/*!
  \brief  Reports whether the mGBA debug interface is present.

  Writes the handshake word to the interface register and reads it back: the emulator answers with its own marker,
  while the address is open bus on real hardware.

  \return \c true when the interface answered, \c false otherwise.
*/
[[nodiscard]] bool mgbaProbe() noexcept {
  auto & enable = *reinterpret_cast<volatile uint16_t *>(0x04FFF780);

  enable = 0xC0DE;

  return enable == 0x1DEA;
}

} // namespace

void Sink::begin(const Metadata & meta, chrono::TimeStamp) noexcept {
  using enum toy::log::MgbaProbe;
  if (mgbaProbeState == NotProbed)
    mgbaProbeState = mgbaProbe() ? Active : Inactive;

  recordLevel = mgbaLevel(meta.level);
  lineLength  = 0;
}

void Sink::write(span<const char> text) noexcept {
  if (mgbaProbeState != MgbaProbe::Active)
    return;

  auto * const out = reinterpret_cast<volatile char *>(0x04FFF600);

  const size_t count = min(text.size(), debugStringCapacity - 1 - lineLength);

  for (size_t index = 0; index < count; ++index)
    out[lineLength + index] = text[index];

  lineLength += count;
}

void Sink::end() noexcept {
  if (mgbaProbeState != MgbaProbe::Active || lineLength == 0)
    return;

  auto * const out = reinterpret_cast<volatile char *>(0x04FFF600);

  out[lineLength] = '\0';

  *reinterpret_cast<volatile uint16_t *>(0x04FFF700) = recordLevel | debugSend;

  lineLength = 0;
}

} // namespace toy::log
