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
  \file   log_macros.test.cpp
  \brief  Unit tests for the \c LOG_* logging macros.
*/

#include "core.hpp"
#include "toy_test.hpp"

namespace {

class RecordingSink final : public toy::log::ISink {
public:
  void begin(const toy::log::Metadata & meta, toy::chrono::TimeStamp) noexcept override {
    _meta = &meta;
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

template <typename... Args>
void logFromTemplate() {
  LOG_INFO("value={}", 7);
}

} // namespace

TEST_CASE("log/macros/emits_formatted_record") {
  toy::chrono::initialize();

  RecordingSink sink;
  SinkGuard     guard{&sink};

  LOG_INFO("value={}", 7);

#if LOG_MAX_LEVEL < 30
  CHECK(sink.length() == 0);
#else
  CHECK(sink.text() == toy::StringView{"value=7"});
  REQUIRE(sink.meta() != nullptr);
  CHECK(sink.meta()->level == toy::log::Level::Info);
  CHECK(toy::StringView{sink.meta()->file} == toy::StringView{TOYGINE_LOG_FILE});
#endif
}

TEST_CASE("log/macros/no_arguments") {
  toy::chrono::initialize();

  RecordingSink sink;
  SinkGuard     guard{&sink};

  LOG_WARN("plain");

#if LOG_MAX_LEVEL < 20
  CHECK(sink.length() == 0);
#else
  CHECK(sink.text() == toy::StringView{"plain"});
  REQUIRE(sink.meta() != nullptr);
  CHECK(sink.meta()->level == toy::log::Level::Warn);
#endif
}

TEST_CASE("log/macros/level_gate_follows_log_max_level") {
  toy::chrono::initialize();

  RecordingSink sink;
  SinkGuard     guard{&sink};

#if LOG_MAX_LEVEL < 40
  LOG_DEBUG("hidden {}", 1);
  CHECK(sink.length() == 0);
#else
  LOG_DEBUG("visible {}", 1);
  CHECK(sink.text() == toy::StringView{"visible 1"});
#endif
}

TEST_CASE("log/macros/usable_in_template_function") {
  toy::chrono::initialize();

  RecordingSink sink;
  SinkGuard     guard{&sink};

  logFromTemplate<int>();

#if LOG_MAX_LEVEL < 30
  CHECK(sink.length() == 0);
#else
  CHECK(sink.text() == toy::StringView{"value=7"});
#endif
}
