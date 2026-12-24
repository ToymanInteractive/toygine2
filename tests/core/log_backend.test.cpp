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
  \file   log_backend.test.cpp
  \brief  Unit tests for \ref toy::log::Backend.
*/

#include "core.hpp"
#include "toy_test.hpp"

namespace {

class RecordingSink final : public toy::log::ISink {
public:
  void begin(const toy::log::Metadata & meta, toy::chrono::TimeStamp) noexcept override {
    _meta  = &meta;
    _begun = true;
    if (_nextSink != nullptr)
      toy::log::Backend::setSink(_nextSink);
  }

  void replaceSinkOnBegin(toy::log::ISink * nextSink) noexcept {
    _nextSink = nextSink;
  }

  void write(toy::span<const char> text) noexcept override {
    for (const char character : text)
      if (_length + 1 < sizeof(_buffer))
        _buffer[_length++] = character;
    _buffer[_length] = '\0';
  }

  void end() noexcept override {
    _ended = true;
  }

  [[nodiscard]] toy::StringView text() const noexcept {
    return toy::StringView{_buffer};
  }

  [[nodiscard]] const toy::log::Metadata * meta() const noexcept {
    return _meta;
  }

  [[nodiscard]] bool begun() const noexcept {
    return _begun;
  }

  [[nodiscard]] bool ended() const noexcept {
    return _ended;
  }

  [[nodiscard]] size_t length() const noexcept {
    return _length;
  }

private:
  char                       _buffer[512]{};
  size_t                     _length{0};
  const toy::log::Metadata * _meta{nullptr};
  toy::log::ISink *          _nextSink{nullptr};
  bool                       _begun{false};
  bool                       _ended{false};
};

} // namespace

namespace nested {

// A formatter that logs while the outer record is open; the inner call must be dropped.
struct InnerLogger {};

size_t formatCustom(toy::detail::FormatContext sink, const InnerLogger &) noexcept {
  static constexpr toy::log::Metadata innerMeta{"inner", "log_backend.test.cpp", 1, toy::log::Level::Info};

  toy::log::Backend::push(innerMeta, "inner");
  sink.write(toy::span<const char>{"outer", 5});

  return 5;
}

} // namespace nested

TEST_CASE("log/backend/stream_pieces_to_sink") {
  toy::chrono::initialize();

  RecordingSink sink;
  toy::log::Backend::setSink(&sink);

  constexpr toy::log::Metadata meta{"x={} y={}", "log_backend.test.cpp", 1, toy::log::Level::Info};

  toy::log::Backend::push(meta, "x={} y={}", 21, 2);

  CHECK(sink.text() == toy::StringView{"x=21 y=2"});
  CHECK(sink.meta() == &meta);
  CHECK(sink.begun());
  CHECK(sink.ended());

  toy::log::Backend::setSink(nullptr);
}

TEST_CASE("log/backend/sink_swap_keeps_record") {
  toy::chrono::initialize();

  RecordingSink replacement;
  RecordingSink sink;
  sink.replaceSinkOnBegin(&replacement);
  toy::log::Backend::setSink(&sink);

  constexpr toy::log::Metadata meta{"value={}", "log_backend.test.cpp", 1, toy::log::Level::Info};

  toy::log::Backend::push(meta, "value={}", 7);

  CHECK(sink.text() == toy::StringView{"value=7"});
  CHECK(sink.begun());
  CHECK(sink.ended());
  CHECK_FALSE(replacement.begun());
  CHECK_FALSE(replacement.ended());
  CHECK(replacement.length() == 0);
  CHECK(toy::log::Backend::sink() == &replacement);

  toy::log::Backend::setSink(nullptr);
}

TEST_CASE("log/backend/no_sink_no_op") {
  toy::chrono::initialize();

  RecordingSink sink;
  toy::log::Backend::setSink(&sink);
  toy::log::Backend::setSink(nullptr);

  constexpr toy::log::Metadata meta{"dropped {}", "log_backend.test.cpp", 1, toy::log::Level::Info};

  toy::log::Backend::push(meta, "dropped {}", 1);

  CHECK(toy::log::Backend::sink() == nullptr);
  CHECK_FALSE(sink.begun());
  CHECK_FALSE(sink.ended());
  CHECK(sink.length() == 0);

  toy::log::Backend::setSink(nullptr);
}

// A log call made inside a custom formatter is dropped and leaves only the outer message.
TEST_CASE("log/backend/nested_call_discarded") {
  toy::chrono::initialize();

  RecordingSink sink;
  toy::log::Backend::setSink(&sink);

  constexpr toy::log::Metadata meta{"{}", "log_backend.test.cpp", 1, toy::log::Level::Info};
  const nested::InnerLogger    label{};

  toy::log::Backend::push(meta, "{}", label);

  CHECK(sink.text() == toy::StringView{"outer"});

  toy::log::Backend::setSink(nullptr);
}

// Doubled braces in a log pattern reach the sink as single braces.
TEST_CASE("log/backend/escaped_braces_stream_to_sink") {
  toy::chrono::initialize();

  RecordingSink sink;
  toy::log::Backend::setSink(&sink);

  constexpr toy::log::Metadata meta{"a{{b}}c", "log_backend.test.cpp", 1, toy::log::Level::Info};

  toy::log::Backend::push(meta, "a{{b}}c");

  CHECK(sink.text() == toy::StringView{"a{b}c"});

  toy::log::Backend::setSink(nullptr);
}

// A message longer than LOG_MESSAGE_CAPACITY reaches the sink whole.
TEST_CASE("log/backend/long_message_streams_whole") {
  toy::chrono::initialize();

  RecordingSink sink;
  toy::log::Backend::setSink(&sink);

  static constexpr const char * longPattern
    = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
      "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
      "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";
  static constexpr toy::log::Metadata meta{longPattern, "log_backend.test.cpp", 1, toy::log::Level::Info};

  toy::log::Backend::push(meta, longPattern);

  CHECK(sink.length() == std::char_traits<char>::length(longPattern));

  toy::log::Backend::setSink(nullptr);
}
