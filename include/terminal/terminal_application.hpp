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
  \file   terminal_application.hpp
  \brief  Application object that writes text to the output and error streams of the system terminal.

  Defines \ref toy::terminal::TerminalApplication, the application type for a program that reports to the user
  through terminal text. Adds static write calls for the output and error streams to
  \ref toy::application::BaseApplication.

  \note Included by application.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_TERMINAL_TERMINAL_APPLICATION_HPP_
#define INCLUDE_TERMINAL_TERMINAL_APPLICATION_HPP_

#include <application.hpp>

namespace toy::terminal {

/*!
  \class TerminalApplication
  \brief Abstract application object for a program that reports through the system terminal.

  Extends \ref toy::application::BaseApplication with two pairs of write calls: one pair for the output stream, one for
  the error stream. In each pair, one call writes the text as is and the other ends the line after it. A program
  derives from it, implements runInternal(), and expands IMPLEMENT_TERMINAL_APP to get main().

  \section terminal_application_features Key Features

  * **Derived-only construction**: the constructor is protected and runInternal() stays pure virtual, so only a
    derived application can exist.
  * **Constexpr support**: construction evaluates in a constant expression, so a derived application can be a
    \c constexpr object.
  * **Separate streams**: writeOutput() and writeError() keep regular output apart from diagnostics.
  * **Line variants**: writeOutputLine() and writeErrorLine() end the line after the text.
  * **Text input**: each write call takes any \ref toy::StringLike text, \ref toy::String and \ref toy::StringView
    included.
  * **Static output**: no write call needs an instance, so code without access to the application object can write.
  * **Base services**: version(), run(), the argument accessors, pid(), sleep(), and yield() come from
    \ref toy::application::BaseApplication.
  * **Non-ASCII capability**: supportsUtf8() reports whether the terminal displays text beyond ASCII, so a program can
    skip the lines its terminal would garble.

  \section terminal_application_usage Usage Example

  \code
  #include "application.hpp"

  class TerminalSampleApp final : public toy::terminal::TerminalApplication {
  public:
    explicit TerminalSampleApp(const toy::application::Version & version) noexcept
      : TerminalApplication(version) {}

  private:
    bool runInternal() noexcept override {
      writeOutputLine(toy::StringView{"Hello world from Terminal sample app"});

      if (argsCount() < 2) {
        writeError(toy::StringView{"Missing config: "});
        writeErrorLine(toy::StringView{"settings.cfg"});
        return false;
      }

      return true;
    }
  };

  IMPLEMENT_TERMINAL_APP(TerminalSampleApp)
  \endcode

  \section terminal_application_performance Performance Characteristics

  * **Construction**: O(1); copies the version, as \ref toy::application::BaseApplication does.
  * **Output**: O(1) to wrap the text in a \ref toy::StringView; the platform terminal does the rest.
  * **Memory usage**: the size of \ref toy::application::BaseApplication; the class adds no data members.

  \section terminal_application_safety Safety Guarantees

  * **Contracts**: the header checks none; the constructor accepts any version.
  * **Thread safety**: the write calls may run on several threads at once. Each call holds a lock while it writes the
    text and the line end, so two calls on the same stream never interleave their output.
  * **Real-time use**: a write call waits for the lock and for the terminal, so it does not belong in the frame loop
    or the audio callback.
  * **Exception safety**: no operation throws; exceptions are off in the build.

  \section terminal_application_compatibility Compatibility

  * **Terminal output**: the write calls forward to a per-target terminal implementation; a call on a target without one
    fails to link.
  * **Entry point**: IMPLEMENT_TERMINAL_APP is defined by the platform layer, and expanding it on a target without the
    macro fails the build.
  * **Non-ASCII capability**: supportsUtf8() answers \c true when the target's terminal displays text beyond ASCII, and
    \c false when its font stays within ASCII.

  \sa \ref toy::application::BaseApplication, \ref toy::StringLike
*/
class TerminalApplication : public application::BaseApplication {
public:
  /*!
    \brief Writes \a text to the terminal output stream without ending the line.

    \param text Text to write, of any \ref toy::StringLike type.

    \sa writeOutputLine(), writeError()
  */
  static void writeOutput(const StringLike auto & text) noexcept;

  /*!
    \brief Writes \a text to the terminal output stream and ends the line.

    \param text Text to write, of any \ref toy::StringLike type.

    \sa writeOutput(), writeErrorLine()
  */
  static void writeOutputLine(const StringLike auto & text) noexcept;

  /*!
    \brief Writes \a text to the terminal error stream without ending the line.

    \param text Text to write, of any \ref toy::StringLike type.

    \sa writeErrorLine(), writeOutput()
  */
  static void writeError(const StringLike auto & text) noexcept;

  /*!
    \brief Writes \a text to the terminal error stream and ends the line.

    \param text Text to write, of any \ref toy::StringLike type.

    \sa writeError(), writeOutputLine()
  */
  static void writeErrorLine(const StringLike auto & text) noexcept;

  /*!
    \brief Reports whether the system terminal displays text beyond ASCII written through the write calls.

    \return \c true when non-ASCII UTF-8 text written through the write calls reaches the terminal intact,
            \c false when the terminal cannot carry it.

    \note The guarantee covers delivery of the text; the terminal's font and encoding decide which characters render.
    \note The value is a per-platform constant, known at compile time.

    \sa writeOutput(), writeOutputLine()
  */
  [[nodiscard]] static constexpr bool supportsUtf8() noexcept;

  /*!
    \brief Idles the terminal application after run() returns.

    The entry point macro calls it on a terminal target, whose screen the write calls drew on; desktop targets define
    no body for it, so a direct call there fails to link.

    \warning Never returns.

    \sa initializeSystemTerminal()
  */
  [[noreturn]] static void idleSystemTerminal() noexcept;

protected:
  /*!
    \brief Creates a terminal application that reports \a version.

    \param version Version of the build to report.

    \post version() compares equal to \a version.

    \sa version()
  */
  explicit constexpr TerminalApplication(const application::Version & version) noexcept;

  /*!
    \brief Destroys the terminal application.

    Only a derived application can destroy it: deleting an application through a pointer to this class does not
    compile, as with the base class.

    \sa \ref toy::application::BaseApplication
  */
  ~TerminalApplication() = default;

private:
  /*!
    \brief Prepares the engine services and the system terminal before the application body starts.

    The engine services come up first, then the terminal, so runInternal() may write from its first line.

    \return \c true when the engine services and the terminal are both ready, \c false when either fails.

    \sa toy::application::BaseApplication::initialize(), initializeSystemTerminal()
  */
  bool initialize() noexcept final;

  /*!
    \brief Makes the system terminal ready for the write calls.

    On a terminal target the call sets up the screen the text lands on, and a second call clears what was printed
    there. On desktop the two streams already exist and the call changes nothing.

    \return \c true when the terminal is ready for the write calls, \c false when the platform reports it is not.

    \sa initialize(), writeToSystemTerminal()
  */
  static bool initializeSystemTerminal() noexcept;

  /*!
    \brief Passes \a text to the platform terminal; all four public write calls forward here.

    \param text    Text to write.
    \param isError \c true for the error stream, \c false for the output stream.
    \param newLine \c true to end the line after the text.
  */
  static void writeToSystemTerminal(StringView text, bool isError, bool newLine) noexcept;
};

} // namespace toy::terminal

#endif // INCLUDE_TERMINAL_TERMINAL_APPLICATION_HPP_
