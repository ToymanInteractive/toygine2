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
  \file   platform_config_macos.hpp
  \brief  Values of the platform constants for the macOS target.

  Supplies what \ref toy::platform reads on this target; the dispatcher core/platforms/platform_config.hpp selects this
  file by the target toolchain's macro.

  \note Included by core/platforms/platform_config.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_PLATFORMS_PLATFORM_CONFIG_MACOS_HPP_
#define INCLUDE_PLATFORMS_PLATFORM_CONFIG_MACOS_HPP_

#include <cstdio>

#include <dlfcn.h>
#include <errno.h>
#include <execinfo.h>
#include <sys/sysctl.h>
#include <unistd.h>

namespace toy::platform::detail {

// Measured on Apple silicon: whole copies win up to 104 bytes and lose from 168.
inline constexpr size_t inlineCopyMaxBytes = 128;

// Memory is plentiful, so assert_message keeps a flag per call site for Action::IgnoreAlways.
inline constexpr bool assertIgnoreAlways = true;

// The steady clock counts in nanoseconds: clock_gettime reports seconds and nanoseconds.
inline constexpr int64_t steadyClockPeriodDenominator = 1'000'000'000;

// The write calls emit UTF-8 bytes, and desktop terminals render them as written.
inline constexpr bool terminalSupportsUtf8 = true;

} // namespace toy::platform::detail

#ifdef TOYGINE_DEBUG

/*!
  \brief Stops execution at the call site: at a breakpoint under an attached debugger, otherwise at the trap.

  Every platform config defines the macro where \c TOYGINE_DEBUG is defined, so Debug and RelWithDebInfo builds expand
  it; anywhere else the expansion fails the build.

  On this target the trap stops under lldb and resumes on continue; without a debugger, SIGTRAP ends the process.

  \warning The trap stops the run without unwinding: no destructor runs.
*/
#define TOYGINE_DEBUG_BREAK() __builtin_debugtrap()

#endif // TOYGINE_DEBUG

/*!
  \brief Defines main() that builds a terminal application and runs it with the command-line arguments.

  The application takes its version from APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_PATCH, and
  APP_VERSION_REVISION. The process exits with \c EXIT_SUCCESS when run() returns \c true, \c EXIT_FAILURE otherwise.

  \param appClassName Application class derived from \ref toy::terminal::Application and constructible from a
                      \ref toy::application::Version.
*/
#define IMPLEMENT_TERMINAL_APP(appClassName)                                                                           \
                                                                                                                       \
  int main(int argc, char * argv[]) {                                                                                  \
    appClassName app(toy::application::Version{.major    = APP_VERSION_MAJOR,                                          \
                                               .minor    = APP_VERSION_MINOR,                                          \
                                               .patch    = APP_VERSION_PATCH,                                          \
                                               .revision = APP_VERSION_REVISION});                                     \
                                                                                                                       \
    return app.run(static_cast<size_t>(toy::max(0, argc)), argv) ? EXIT_SUCCESS : EXIT_FAILURE;                        \
  }

#endif // INCLUDE_PLATFORMS_PLATFORM_CONFIG_MACOS_HPP_
