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
  \file   assertion_stub.cpp
  \brief  Implementations of \ref toy::assertion for targets with no reporting backend of their own.

  Formats the failure into a fixed 4096-byte buffer and hands it to the registered
  \ref toy::assertion::AssertionCallback, then answers what that handler decided. An unregistered handler answers
  \ref toy::assertion::Action::Break, and a description that overruns the buffer ends in \c "...[TRUNCATED]". A failure
  raised while another is still being reported answers \ref toy::assertion::Action::Ignore without a second report.
  Stack walking is absent, so the \ref toy::assertion::StackWalkCallback passed to toy::assertion::setCallbacks() is
  ignored.

  \note Selected by the platform CMake list of every target that carries no assertion backend of its own.
*/

#include "core.hpp"

namespace toy::assertion {

namespace {

#ifdef TOYGINE_ASSERTIONS_ENABLED

/// Capacity of the buffer a failure description is formatted into, terminator included.
constexpr size_t stringBufferSize = 4096;

/// Handler last given to setCallbacks(), or \c nullptr while a failed check reports nothing.
AssertionCallback _assertionCallback{nullptr};

#endif // TOYGINE_ASSERTIONS_ENABLED

} // namespace

void initialize() noexcept {
#ifdef TOYGINE_ASSERTIONS_ENABLED
  _assertionCallback = nullptr;
#endif // TOYGINE_ASSERTIONS_ENABLED
}

void deInitialize() noexcept {
#ifdef TOYGINE_ASSERTIONS_ENABLED
  _assertionCallback = nullptr;
#endif // TOYGINE_ASSERTIONS_ENABLED
}

void setCallbacks([[maybe_unused]] AssertionCallback assertionCallback,
                  [[maybe_unused]] StackWalkCallback stackWalkCallback) noexcept {
#ifdef TOYGINE_ASSERTIONS_ENABLED
  _assertionCallback = assertionCallback;
#endif // TOYGINE_ASSERTIONS_ENABLED
}

#ifdef TOYGINE_ASSERTIONS_ENABLED

Action assertion(const char * code, const char * message, std::source_location location,
                 const char * functionName) noexcept {
  static bool reEnter = false;
  if (reEnter)
    return Action::Ignore;

  reEnter = true;

#ifndef __MEGA_DRIVE__
  char assertionString[stringBufferSize];
  int  written;

  const char * const reportedFunctionName = functionName != nullptr ? functionName : location.function_name();

  if (message == nullptr)
    written = snprintf(assertionString, stringBufferSize, "%s @ %s (%u):\r\n\r\n%s", reportedFunctionName,
                       location.file_name(), static_cast<unsigned int>(location.line()), code);
  else
    written = snprintf(assertionString, stringBufferSize, "%s @ %s (%u):\r\n\r\n%s: %s", reportedFunctionName,
                       location.file_name(), static_cast<unsigned int>(location.line()), message, code);

  if (written >= static_cast<int>(stringBufferSize)) {
    constexpr const char * truncationMessage = "...[TRUNCATED]";
    constexpr auto         truncationLength  = std::char_traits<char>::length(truncationMessage) + 1;
    std::memcpy(&assertionString[stringBufferSize - truncationLength], truncationMessage, truncationLength);
  }
#else
  const char * assertionString = message != nullptr ? message : code;
#endif // __MEGA_DRIVE__

  // With no handler registered, the failure goes unreported, so the caller must still stop at it.
  const Action action = _assertionCallback != nullptr ? _assertionCallback(assertionString) : Action::Break;

  reEnter = false;

  if (action == Action::Abort)
    std::abort();

  return action;
}

#endif // TOYGINE_ASSERTIONS_ENABLED

} // namespace toy::assertion
