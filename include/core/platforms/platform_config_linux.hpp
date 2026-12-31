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
  \file   platform_config_linux.hpp
  \brief  Values of the platform constants for the Linux target.

  Supplies what \ref toy::platform reads on this target; the dispatcher core/platforms/platform_config.hpp selects this
  file by the target toolchain's macro.

  \note Included by core/platforms/platform_config.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_PLATFORMS_PLATFORM_CONFIG_LINUX_HPP_
#define INCLUDE_PLATFORMS_PLATFORM_CONFIG_LINUX_HPP_

#include <cstdio>

#include <cxxabi.h>
#include <dlfcn.h>
#include <errno.h>
#include <execinfo.h>
#include <fcntl.h>
#include <unistd.h>

namespace toy::platform::detail {

// Assumed equal to the macOS value; not yet measured with GCC on x86.
inline constexpr size_t inlineCopyMaxBytes = 128;

// Memory is plentiful, so assert_message keeps a per-call-site flag for Action::IgnoreAlways.
inline constexpr bool assertIgnoreAlways = true;

// The steady clock counts in nanoseconds: clock_gettime reports seconds and nanoseconds.
inline constexpr int64_t steadyClockPeriodDenominator = 1'000'000'000;

// The write calls emit UTF-8 bytes, and desktop terminals render them as written.
inline constexpr bool terminalSupportsUtf8 = true;

} // namespace toy::platform::detail

#ifdef TOYGINE_DEBUG

#include <csignal>

/*!
  \brief Stops execution at the call site: at a breakpoint under an attached debugger, otherwise at the trap.

  On this target the raised signal stops under gdb and resumes on continue; without gdb, SIGTRAP ends the process.
  GDB may stop inside the library code that raises the signal, so select the caller's stack frame to reach the call
  site.

  \warning The trap stops the run without unwinding: no destructor runs.
*/
#define TOYGINE_DEBUG_BREAK() std::raise(SIGTRAP)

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

#endif // INCLUDE_PLATFORMS_PLATFORM_CONFIG_LINUX_HPP_
