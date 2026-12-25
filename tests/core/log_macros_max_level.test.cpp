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
  \file   log_macros_max_level.test.cpp
  \brief  Unit tests for the \c LOG_* macros of the levels a low \c LOG_MAX_LEVEL compiles out.
*/

// Pins this translation unit's ceiling below LOG_INFO, so the verbose half of the macro set exercises the compiled-out
// expansion. Must precede the first inclusion of core.hpp and replace any command-line definition.
#undef LOG_MAX_LEVEL
#define LOG_MAX_LEVEL 20

#include "core.hpp"
#include "toy_test.hpp"

namespace {

class RecordingSink final : public toy::log::ISink {
public:
  void begin(const toy::log::Metadata & meta, toy::chrono::TimeStamp) noexcept override {
    _length    = 0;
    _buffer[0] = '\0';
    _meta      = &meta;
  }

  void write(toy::span<const char> text) noexcept override {
    for (const char character : text)
      if (_length + 1 < sizeof(_buffer))
        _buffer[_length++] = character;
    _buffer[_length] = '\0';
  }

  void end() noexcept override {}

  [[nodiscard]] toy::StringView text() const noexcept {
    return toy::StringView{_buffer};
  }

  [[nodiscard]] const toy::log::Metadata * meta() const noexcept {
    return _meta;
  }

  [[nodiscard]] size_t length() const noexcept {
    return _length;
  }

private:
  char                       _buffer[512]{};
  size_t                     _length{0};
  const toy::log::Metadata * _meta{nullptr};
};

class SinkGuard final {
public:
  explicit SinkGuard(toy::log::ISink * sink) noexcept {
    toy::log::Backend::setSink(sink);
  }

  ~SinkGuard() noexcept {
    toy::log::Backend::setSink(nullptr);
  }

  TOYGINE_NO_COPY_MOVE(SinkGuard);
};

} // namespace

// Fixture precondition: the ceiling this file defines below is what the cases rely on.
static_assert(LOG_MAX_LEVEL == 20, "this translation unit pins LOG_MAX_LEVEL between LOG_WARN and LOG_INFO");

// The preprocessor drops the whole invocation of a level above the ceiling, so nothing reaches the sink and even the
// arguments stay unexamined.
TEST_CASE("log/macros/levels_above_gate_compile_out") {
  toy::chrono::initialize();

  RecordingSink sink;
  SinkGuard     guard{&sink};

  LOG_INFO("info {}", 1);
  LOG_DEBUG("debug {}", 1);
  LOG_TRACE("trace {}", 1);
  LOG_INFO("dropped {}", ThatTypeDoesNotExist{});

  CHECK(sink.length() == 0);
  CHECK(sink.meta() == nullptr);
}

// A level at or below the ceiling still reaches the sink, the boundary inclusive.
TEST_CASE("log/macros/levels_within_gate_still_log") {
  toy::chrono::initialize();

  RecordingSink sink;
  SinkGuard     guard{&sink};

  LOG_ERROR("error {}", 1);

  CHECK(sink.text() == toy::StringView{"error 1"});
  REQUIRE(sink.meta() != nullptr);
  CHECK(sink.meta()->level == toy::log::Level::Error);

  LOG_WARN("warn {}", 1);

  CHECK(sink.text() == toy::StringView{"warn 1"});
  CHECK(sink.meta()->level == toy::log::Level::Warn);
}
