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
  \file   debug.test.cpp
  \brief  Unit tests for the \ref toy::debug function names, demangling, and the \c TOYGINE_DEBUG_BREAK() macro.
*/

#include <concepts>
#include <optional>

#include "core.hpp"
#include "toy_test.hpp"

using toy::debug::StackFrame;

// The name travels by value as a view, and a frame walk copies it without handling errors.
TEST_CASE("debug/function_name/signatures_are_contract") {
  const StackFrame frame{.index = 0, .returnAddress = nullptr};
  const auto       name = toy::debug::functionName(frame);

  static_assert(std::same_as<decltype(name), const std::optional<toy::StringView>>,
                "functionName must return std::optional<StringView> by value");
  static_assert(noexcept(toy::debug::functionName(frame)), "functionName must be noexcept");
}

// A stack variable's address and null lie in no loaded image, so neither resolves to a symbol.
TEST_CASE("debug/function_name/returns_nullopt_without_a_symbol") {
  int              stackByte{};
  const StackFrame onStack{.index = 0, .returnAddress = &stackByte};
  const StackFrame nullAddress{.index = 0, .returnAddress = nullptr};

  CHECK_FALSE(toy::debug::functionName(onStack).has_value());
  CHECK_FALSE(toy::debug::functionName(nullAddress).has_value());
}

// The result owns its bytes as a fixed string of the requested size, and no outcome is an error to handle.
TEST_CASE("debug/demangle/signatures_are_contract") {
  const auto result = toy::debug::demangle<64>(toy::StringView{"main"});

  static_assert(std::same_as<decltype(result), const toy::FixedString<64>>,
                "demangle must return FixedString<Capacity> by value");
  static_assert(noexcept(toy::debug::demangle<64>(toy::StringView{"main"})), "demangle must be noexcept");
}

// A name that was never mangled comes back unchanged.
TEST_CASE("debug/demangle/keeps_an_unmangled_name") {
  CHECK(toy::debug::demangle<64>("main") == "main");
}

// The demangled form takes 60 bytes, more than the 39 of a FixedString<40>, so the name stays whole.
TEST_CASE("debug/demangle/keeps_the_name_when_the_demangled_form_does_not_fit") {
  CHECK(toy::debug::demangle<40>("_ZNSt6vectorIiSaIiEE9push_backERKi") == "_ZNSt6vectorIiSaIiEE9push_backERKi");
}

// A name exactly as long as capacity() is kept whole: the cut starts one byte later.
TEST_CASE("debug/demangle/keeps_a_name_that_fills_the_capacity") {
  CHECK(toy::debug::demangle<35>("_ZNSt6vectorIiSaIiEE9push_backERKi") == "_ZNSt6vectorIiSaIiEE9push_backERKi");
}

// A name longer than capacity() is cut to it, byte by byte.
TEST_CASE("debug/demangle/cuts_the_name_to_the_capacity") {
  const auto result = toy::debug::demangle<8>("_ZN3toy4mainEv");

  CHECK(result.size() == 7);
  CHECK(result == "_ZN3toy");
}

// A default-constructed view names no string, and the result names none either.
TEST_CASE("debug/demangle/returns_an_empty_string_for_an_empty_name") {
  CHECK(toy::debug::demangle<64>(toy::StringView{}).empty());
}

// capacity() of a FixedString<1> is zero: nothing is written and nothing is asserted.
TEST_CASE("debug/demangle/returns_nothing_for_a_capacity_of_one") {
  CHECK(toy::debug::demangle<1>("main").empty());
}

#if defined(__APPLE__)

namespace {

using frame_slot_type = std::optional<StackFrame>;

// Called through a volatile function pointer below, so the call stays a frame of its own in optimized builds.
void captureTopFrame(frame_slot_type * slot) {
  *slot = toy::debug::topStackFrame();
}

} // namespace

// The top frame belongs to the function that called topStackFrame(), so the name is that function's symbol.
TEST_CASE("debug/function_name/names_the_frame_of_the_caller") {
  frame_slot_type frame;
  void            (* volatile capture)(frame_slot_type *) = &captureTopFrame;
  capture(&frame);

  REQUIRE(frame.has_value());
  const auto name = toy::debug::functionName(*frame);
  REQUIRE(name.has_value());
  CHECK(name->contains("captureTopFrame"));
}

// A return address equal to a function's first byte names the byte before it, which belongs to another symbol.
TEST_CASE("debug/function_name/reads_the_byte_before_the_return_address") {
  const StackFrame atFunctionStart{.index = 0, .returnAddress = reinterpret_cast<const void *>(&captureTopFrame)};

  const auto name             = toy::debug::functionName(atFunctionStart);
  const bool namesTheFunction = name.has_value() && name->contains("captureTopFrame");

  INFO("resolved: ", name.has_value());
  CHECK_FALSE(namesTheFunction);
}

// The expectation follows the Itanium rules by hand: _ZN3toy4mainEv is toy::main().
TEST_CASE("debug/demangle/demangles_a_mangled_name") {
  CHECK(toy::debug::demangle<64>("_ZN3toy4mainEv") == "toy::main()");
}

// The demangled name is exactly as long as capacity(): the limit is inclusive.
TEST_CASE("debug/demangle/demangles_a_name_that_fills_the_capacity") {
  CHECK(toy::debug::demangle<12>("_ZN3toy4mainEv") == "toy::main()");
}

// A cut-off mangled name is no C++ name to the runtime, so it stays as it is.
TEST_CASE("debug/demangle/keeps_a_name_the_runtime_rejects") {
  CHECK(toy::debug::demangle<64>("_ZN3toy") == "_ZN3toy");
}

// The name of a captured frame comes back in the function's source signature.
TEST_CASE("debug/demangle/demangles_the_name_of_a_frame") {
  frame_slot_type frame;
  void            (* volatile capture)(frame_slot_type *) = &captureTopFrame;
  capture(&frame);

  REQUIRE(frame.has_value());
  const auto name = toy::debug::functionName(*frame);
  REQUIRE(name.has_value());
  CHECK(toy::debug::demangle<256>(*name).contains("captureTopFrame("));
}

#endif // __APPLE__

#if defined(TOYGINE_DEBUG)

// assert_message expands the macro in every debug build, so a platform config without it fails the build here.
TEST_CASE("debug/break_macro/defined_in_debug_builds") {
  static_assert(requires { TOYGINE_DEBUG_BREAK(); }, "TOYGINE_DEBUG_BREAK() must be defined wherever TOYGINE_DEBUG is");
}

#endif // TOYGINE_DEBUG
