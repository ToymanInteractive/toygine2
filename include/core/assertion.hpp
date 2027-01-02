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
  \file   assertion.hpp
  \brief  Assertion failure reporting and the assert macros built on it.

  Defines \ref toy::assertion, the interface an application registers its failure handlers through, and the assert and
  assert_message macros, which check engine invariants and report a failure through that interface. The checks compile
  in only where \c TOYGINE_ASSERTIONS_ENABLED is defined.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_ASSERTION_HPP_
#define INCLUDE_CORE_ASSERTION_HPP_

#include "platform.hpp"

#if defined(assert)
#undef assert
#endif

#if defined(TOYGINE_DEBUG) && !defined(TOYGINE_ASSERTIONS_DISABLE)
/*!
  \def TOYGINE_ASSERTIONS_ENABLED
  \brief Defined when assert and assert_message check their expressions and report failures.

  Requires \c TOYGINE_DEBUG and no \c TOYGINE_ASSERTIONS_DISABLE. Defining \c TOYGINE_ASSERTIONS_DISABLE compiles the
  checks out of a Debug or RelWithDebInfo build and keeps the rest of \c TOYGINE_DEBUG.

  \note CMake has no option for it: pass \c -DTOYGINE_ASSERTIONS_DISABLE through the \c CXXFLAGS environment variable,
        which adds to the toolchain flags. Only the first configure of a build tree reads \c CXXFLAGS; an existing
        tree takes the definition through \c -DCMAKE_CXX_FLAGS appended to its cached flags, since replacing the cache
        loses the toolchain flags.
  \warning Define \c TOYGINE_ASSERTIONS_DISABLE for the engine and every target that includes core.hpp, or for none: a
           consumer that keeps the checks calls toy::assertion::assertion(), which an engine built without them lacks,
           and the link fails.
*/
#define TOYGINE_ASSERTIONS_ENABLED
#endif

/*!
  \namespace toy::assertion

  \brief Assertion failure reporting and the handlers that receive it.

  The application decides what a failed check does. setCallbacks() registers a handler that receives the failure
  description and answers with the \ref toy::assertion::Action the check takes, plus a second handler that receives
  stack frames. Registration is valid between initialize() and deInitialize(). With no handler registered, a failed
  check reports nothing and stops at the check.

  Typical wiring, from the composition root:

  \code
  #include <cstdio>

  #include "core.hpp"

  namespace {

  toy::assertion::Action reportAssertion(const char * assertionString) noexcept {
    std::fputs(assertionString, stderr);

    return toy::assertion::Action::Break;
  }

  } // namespace

  int main() {
    toy::assertion::initialize();
    toy::assertion::setCallbacks(reportAssertion, nullptr);

    // Run the application; in a debug build a failed check reaches reportAssertion() and then breaks.

    toy::assertion::deInitialize();

    return 0;
  }
  \endcode

  \note A check that must fail the build uses \c static_assert.
*/
namespace toy::assertion {

/*!
  \enum Action
  \brief What a failed check does once its failure is reported.

  Returned by the registered \ref toy::assertion::AssertionCallback and carried out by the \c assert and
  \c assert_message macros at the failing call site.
*/
enum class Action : uint8_t {
  Break,        ///< Stops at the failed check: a debugger breaks there, and without one the process ends.
  Ignore,       ///< Continues past the failed check.
  IgnoreAlways, ///< Continues and reports no later failure at the same call site; acts as Ignore on consoles.
  Abort,        ///< Ends the process before toy::assertion::assertion() returns.
};

/*!
  \brief Handler invoked on a failed check; receives one preformatted failure description.

  \param assertionString Description built from the failed expression, its message, and the source location. Valid only
                         for the duration of the call.

  \return What the failed check does next.

  \note Registered with setCallbacks(); a null pointer disables reporting.
  \note Declared \c noexcept: the handler runs while a failure is already being reported.

  \sa \ref toy::assertion::StackWalkCallback
*/
using AssertionCallback = Action (*)(const char * assertionString) noexcept;

/*!
  \brief Handler invoked once per stack frame while a trace is walked.

  \param stackFrameString One formatted frame. Valid only for the duration of the call.

  \note Declared \c noexcept: frames are delivered while a failure is already being reported.

  \sa \ref toy::assertion::AssertionCallback
*/
using StackWalkCallback = void (*)(const char * stackFrameString) noexcept;

/*!
  \brief Prepares assertion reporting; call from the composition root before any check can fail.

  \post No handler is registered; setCallbacks() and, in a debug build, assertion() may be called.

  \sa deInitialize(), setCallbacks()
*/
void initialize() noexcept;

/*!
  \brief Releases assertion reporting and clears both registered handlers.

  \pre initialize() must have been called.
  \post No handler is registered; a failed check reports nothing until initialize() runs again.

  \sa initialize()
*/
void deInitialize() noexcept;

/*!
  \brief Registers the failure handler and the stack-frame handler.

  Replaces both registrations at once; \c nullptr clears the corresponding handler.

  \param assertionCallback Invoked on a failed check, or \c nullptr to report nothing.
  \param stackWalkCallback Invoked per stack frame while a trace is walked, or \c nullptr to skip the trace.

  \pre initialize() must have been called.
  \post Subsequent assertion() calls route through \a assertionCallback.

  \sa \ref toy::assertion::AssertionCallback, \ref toy::assertion::StackWalkCallback
*/
void setCallbacks(AssertionCallback assertionCallback, StackWalkCallback stackWalkCallback) noexcept;

#ifdef TOYGINE_ASSERTIONS_ENABLED

/*!
  \brief Reports a failed check through the registered \ref toy::assertion::AssertionCallback.

  Called by the \c assert and \c assert_message macros with the context they capture at the failing call site, never
  directly.

  \param code          Failed expression as written at the call site (e.g. \c "pointer != nullptr").
  \param message       Reason the condition must hold, in human-readable form, or \c nullptr when the call site supplies
                       none.
  \param location      Source location of the failed check, captured at the call site.
  \param functionName  Enclosing function of the failed check, spelled by the active compiler, or \c nullptr to take
                       \a location.function_name().

  \return What the failed check does next: the answer of the registered handler, \ref toy::assertion::Action::Break
          with no handler registered, and \ref toy::assertion::Action::Ignore for a failure raised while another is
          still being reported. Never \ref toy::assertion::Action::Abort, which ends the process inside the call.

  \pre initialize() must have been called.
  \pre \a code is non-null and outlives the call.

  \note Declared only when \c TOYGINE_ASSERTIONS_ENABLED is defined. Every other build has no assertion() to call: the
        assert and assert_message macros keep their arguments in unevaluated \c sizeof operands, so a failed check
        costs nothing there.

  \sa setCallbacks()
*/
Action assertion(const char * code, const char * message,
                 std::source_location location     = std::source_location::current(),
                 const char *         functionName = nullptr) noexcept;

#endif // TOYGINE_ASSERTIONS_ENABLED

/*!
  \brief Fails the build when reached during constant evaluation; does nothing at runtime.

  Not \c constexpr, so a call inside a constant expression makes that expression non-constant, and the compiler reports
  the enclosing \c constexpr or \c consteval evaluation as the error. Place it in a branch that must be unreachable at
  compile time, beside the assertion() call covering the same case at runtime.

  \note Only constant evaluation is affected. The same call in ordinary runtime code compiles and does nothing.

  \sa assertion()
*/
inline void assertCompileTimeError() noexcept {
  // Empty by design: calling a non-constexpr function fails constant evaluation.
}

} // namespace toy::assertion

#ifdef TOYGINE_ASSERTIONS_ENABLED

/*!
  \def __FUNC_SIGNATURE__
  \brief Name of the enclosing function, as the active compiler spells it.

  Expands to \c __FUNCSIG__ on MSVC, to \c __PRETTY_FUNCTION__ on GCC and Clang, and to \c __func__ elsewhere, so a
  failure report carries the full signature where the compiler offers one.

  \note Exists only when \c TOYGINE_ASSERTIONS_ENABLED is defined. Only assert and assert_message expand it, never a
        call site.
*/
#if defined(_MSC_VER)
#define __FUNC_SIGNATURE__ __FUNCSIG__
#elif defined(__GNUC__) || defined(__clang__)
#define __FUNC_SIGNATURE__ __PRETTY_FUNCTION__
#else
#define __FUNC_SIGNATURE__ __func__
#endif

/*!
  \def assert_message
  \brief Checks \a expression in a debug build and reports a failure with \a message and its source location.

  Passes the expression as written, \a message, the file, the enclosing function, and the line to
  toy::assertion::assertion(), which reports the failure through the registered
  \ref toy::assertion::AssertionCallback. A failure during constant evaluation calls
  toy::assertion::assertCompileTimeError() instead, which makes the enclosing constant expression non-constant and fails
  the build.

  \param expression Condition that must hold. Evaluated once, and only where checks are compiled in.
  \param message    Reason the condition must hold, in human-readable form, or \c nullptr for none. Read during the call
                    only.

  \pre toy::assertion::initialize() has been called; without it a failure reports nothing.

  \note Carries out the \ref toy::assertion::Action the handler answers at the call site;
        \ref toy::assertion::Action::Break stops through \c TOYGINE_DEBUG_BREAK(), defined in each platform_config.hpp.
  \note \ref toy::assertion::Action::IgnoreAlways silences the call site, per template instantiation, through a
        \c static flag where \ref toy::platform::assertIgnoreAlways is \c true; elsewhere it acts as
        \ref toy::assertion::Action::Ignore. Either way \a expression is still evaluated.
  \note Compiled in only when \c TOYGINE_ASSERTIONS_ENABLED is defined. Every other build places both arguments in
        unevaluated \c sizeof operands. They must still compile, but neither is evaluated: a side effect written inside
        them is lost, and a failed check during constant evaluation continues into the code that follows it.
  \note A comma outside parentheses in \a expression splits the macro arguments and fails the build; wrap such an
        expression in parentheses.

  \sa assert
*/
#define assert_message(expression, message)                                                                            \
  do {                                                                                                                 \
    if (!(expression)) {                                                                                               \
      if consteval {                                                                                                   \
        toy::assertion::assertCompileTimeError();                                                                      \
      } else {                                                                                                         \
        if constexpr (toy::platform::assertIgnoreAlways) {                                                             \
          static bool toyAssertIgnoredAlways = false;                                                                  \
          if (!toyAssertIgnoredAlways) {                                                                               \
            const auto toyAssertAction = toy::assertion::assertion(#expression, message,                               \
                                                                   std::source_location::current(),                    \
                                                                   __FUNC_SIGNATURE__);                                \
            if (toyAssertAction == toy::assertion::Action::Break) {                                                    \
              TOYGINE_DEBUG_BREAK();                                                                                   \
            } else if (toyAssertAction == toy::assertion::Action::IgnoreAlways) {                                      \
              toyAssertIgnoredAlways = true;                                                                           \
            }                                                                                                          \
          }                                                                                                            \
        } else if (toy::assertion::assertion(#expression, message, std::source_location::current(),                    \
                                             __FUNC_SIGNATURE__)                                                       \
                   == toy::assertion::Action::Break) {                                                                 \
          TOYGINE_DEBUG_BREAK();                                                                                       \
        }                                                                                                              \
      }                                                                                                                \
    }                                                                                                                  \
  } while (0)

#else // TOYGINE_ASSERTIONS_ENABLED

#define assert_message(expression, message) ((void)sizeof(!(expression)), (void)sizeof(message))

#endif // TOYGINE_ASSERTIONS_ENABLED

/*!
  \def assert
  \brief Checks \a expression in a debug build and reports a failure with its source location.

  Expands to assert_message with \c nullptr as the message and behaves exactly as assert_message does.

  \param expression Condition that must hold. Evaluated once, and only where checks are compiled in.

  \note Replaces the \c assert macro of \c \<cassert\>, which this header undefines first.

  \sa assert_message
*/
#define assert(expression) assert_message(expression, nullptr)

#endif // INCLUDE_CORE_ASSERTION_HPP_
