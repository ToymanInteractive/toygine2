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
  \file   log_isink.test.cpp
  \brief  Unit tests for \ref toy::log::ISink.
*/

#include <array>
#include <type_traits>

#include "core.hpp"
#include "toy_test.hpp"

namespace {

class SequenceSink final : public toy::log::ISink {
public:
  enum class event : uint8_t {
    begin,
    write,
    end,
  };

  void begin(const toy::log::Metadata &, toy::chrono::TimeStamp) noexcept override {
    _events[_count++] = event::begin;
  }

  void write(toy::span<const char>) noexcept override {
    _events[_count++] = event::write;
  }

  void end() noexcept override {
    _events[_count++] = event::end;
  }

  [[nodiscard]] event at(size_t index) const noexcept {
    return _events[index];
  }

private:
  std::array<event, 8> _events{};
  size_t               _count{0};
};

class BeginWriteSink : public toy::log::ISink {
public:
  void begin(const toy::log::Metadata &, toy::chrono::TimeStamp) noexcept override {}

  void write(toy::span<const char>) noexcept override {}
};

class BeginEndSink : public toy::log::ISink {
public:
  void begin(const toy::log::Metadata &, toy::chrono::TimeStamp) noexcept override {}

  void end() noexcept override {}
};

class WriteEndSink : public toy::log::ISink {
public:
  void write(toy::span<const char>) noexcept override {}

  void end() noexcept override {}
};

} // namespace

TEST_CASE("log/isink/all_operations_pure") {
  static_assert(std::is_abstract_v<toy::log::ISink>, "ISink stays an interface: begin, write and end are all pure");
  static_assert(std::is_abstract_v<BeginWriteSink>, "a sink without end() stays abstract: end() is pure");
  static_assert(std::is_abstract_v<BeginEndSink>, "a sink without write() stays abstract: write() is pure");
  static_assert(std::is_abstract_v<WriteEndSink>, "a sink without begin() stays abstract: begin() is pure");
  static_assert(!std::is_destructible_v<toy::log::ISink>,
                "a sink is destroyed only through its own type: the interface destructor is protected");
}

TEST_CASE("log/isink/call_sequence") {
  SequenceSink                 sink;
  toy::log::ISink &            target = sink;
  constexpr toy::log::Metadata meta{"m", "log_isink.test.cpp", 1, toy::log::Level::Info};
  constexpr toy::StringView    text{"abc"};

  target.begin(meta, toy::chrono::TimeStamp{});
  target.write({text.data(), text.size()});
  target.end();

  CHECK(sink.at(0) == SequenceSink::event::begin);
  CHECK(sink.at(1) == SequenceSink::event::write);
  CHECK(sink.at(2) == SequenceSink::event::end);
}
