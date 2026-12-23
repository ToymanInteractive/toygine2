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
  \file   log_sink_posix.cpp
  \brief  Definitions for \ref toy::log::Sink over \c stderr, shared by macOS and Linux.
*/

#include "core.hpp"
#include "core/detail/format_to.hpp"

namespace toy::log {

namespace {

/*!
  \brief  Writes the null-terminated string \a text to \c stderr.

  \param  text  Null-terminated string to write.
*/
void writeText(const char * text) noexcept {
  fwrite(text, 1, std::strlen(text), stderr);
}

/*!
  \brief  Returns the severity letter for \a level.

  \param  level  Severity of the record.
  \return Letter for \a level, or \c '?' for \ref toy::log::Level::Off.
*/
[[nodiscard]] char levelLetter(Level level) noexcept {
  switch (level) {
    using enum Level;
    case Off:
      return '?';
    case Error:
      return 'E';
    case Warn:
      return 'W';
    case Info:
      return 'I';
    case Debug:
      return 'D';
    case Trace:
      return 'T';
  }

  return '?';
}

/*!
  \brief  Maps \a level to its ANSI color escape.

  \param  level  Severity of the record.
  \return Escape sequence for \a level, or \c nullptr when the level has no color.
*/
[[nodiscard]] const char * levelColor(Level level) noexcept {
  switch (level) {
    using enum Level;
    case Off:
      return nullptr;
    case Error:
      return "\x{1b}[31m";
    case Warn:
      return "\x{1b}[33m";
    case Info:
      return nullptr;
    case Debug:
      return "\x{1b}[36m";
    case Trace:
      return "\x{1b}[90m";
  }

  return nullptr;
}

} // namespace

void Sink::begin(const Metadata & meta, chrono::TimeStamp timeStamp) noexcept {
  const char * color = isatty(fileno(stderr)) != 0 ? levelColor(meta.level) : nullptr;
  if (color != nullptr)
    writeText(color);

  writeText("[");
  static_cast<void>(detail::formatTimeStampTo(*this, timeStamp.milliseconds()));
  writeText("] [");
  const char letter = levelLetter(meta.level);
  fwrite(&letter, 1, 1, stderr);
  writeText("] ");
  writeText(meta.file);
  writeText(":");
  static_cast<void>(detail::formatUIntTo(*this, meta.line));
  writeText(": ");

  if (color != nullptr)
    writeText("\x{1b}[0m");
}

void Sink::write(span<const char> text) noexcept {
  if (!text.empty())
    fwrite(text.data(), 1, text.size(), stderr);
}

void Sink::end() noexcept {
  fwrite("\n", 1, 1, stderr);
}

} // namespace toy::log
