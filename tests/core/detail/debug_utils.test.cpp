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
  \file   debug_utils.test.cpp
  \brief  Unit tests for toy::detail::copyTruncated() and toy::detail::imageFileName().
*/

#include "core.hpp"
#include "core/detail/debug_utils.hpp"
#include "toy_test.hpp"

namespace toy::detail {

namespace {

// Longer than the 255-byte capacity of the destination, so copying it has to cut the tail.
constexpr const char *
  longText = "debug-app symbol names longer than the destination capacity are truncated at capacity."
             "debug-app symbol names longer than the destination capacity are truncated at capacity."
             "debug-app symbol names longer than the destination capacity are truncated at capacity."
             "debug-app symbol names longer than the destination capacity are truncated at capacity.";

} // namespace

TEST_CASE("detail/debug_utils/copies_text_that_fits") {
  FixedString<256>       destination;
  constexpr const char * text = "debug-app";

  copyTruncated(destination, StringView{text});

  CHECK(destination.size() == std::char_traits<char>::length(text));
  CHECK(destination == text);
}

TEST_CASE("detail/debug_utils/truncates_text_at_capacity") {
  FixedString<256> destination;

  copyTruncated(destination, StringView{longText});

  const StringView source{longText};
  REQUIRE(source.size() > destination.capacity());

  CHECK(destination.size() == destination.capacity());
  CHECK(source.compare(0, destination.capacity(), destination.subview()) == 0);
}

TEST_CASE("detail/debug_utils/replaces_existing_content") {
  FixedString<256>       destination{"previous content"};
  constexpr const char * text = "next";

  copyTruncated(destination, StringView{text});

  CHECK(destination.size() == std::char_traits<char>::length(text));
  CHECK(destination == text);
}

TEST_CASE("detail/debug_utils/clears_destination_for_empty_text") {
  FixedString<256> destination{"previous content"};

  copyTruncated(destination, StringView{});

  CHECK(destination.empty());
}

TEST_CASE("detail/debug_utils/image_file_name_takes_text_after_last_slash") {
  constexpr const char * path = "/usr/local/lib/libdebug-app.dylib";

  const StringView name = imageFileName(StringView{path});

  CHECK(name == StringView{"libdebug-app.dylib"});
}

TEST_CASE("detail/debug_utils/image_file_name_keeps_path_without_slash") {
  constexpr const char * path = "libdebug-app.dylib";

  const StringView name = imageFileName(StringView{path});

  CHECK(name == StringView{path});
}

TEST_CASE("detail/debug_utils/image_file_name_is_empty_after_trailing_slash") {
  CHECK(imageFileName(StringView{"/usr/local/lib/"}).empty());
  CHECK(imageFileName(StringView{"/"}).empty());
  CHECK(imageFileName(StringView{}).empty());
}

TEST_CASE("detail/debug_utils/image_file_name_views_the_source_path") {
  constexpr const char * path = "/usr/local/lib/libdebug-app.dylib";
  const StringView       fullPath{path};

  const StringView name = imageFileName(fullPath);

  REQUIRE(name.data() != nullptr);
  CHECK(name.data() == fullPath.data() + (fullPath.size() - name.size()));
}

} // namespace toy::detail
