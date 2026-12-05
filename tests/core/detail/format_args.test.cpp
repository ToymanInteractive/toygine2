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
  \file   format_args.test.cpp
  \brief  Unit tests for \ref toy::detail::FormatArg and the toy::detail::packArg() packers.
*/

#include "core.hpp"
#include "toy_test.hpp"

namespace toy {

namespace {

// A type no packer serves; the negative probes must reject it at the concept.
struct Unpackable {
  int payload;
};

// A type that converts to bool without being one.
struct Truthy {
  constexpr operator bool() const noexcept {
    return true;
  }
};

// An enumeration whose underlying type packs, so packing it directly would be a silent conversion.
enum class Level : int {
  low,
};

// A custom-formattable test type; ADL finds its formatter in this unnamed namespace.
struct Label {
  const char * text;
};

constexpr size_t formatCustom(detail::FormatContext sink, const Label & value) noexcept {
  size_t       count  = 0;
  const char * cursor = value.text;
  while (*cursor != '\0') {
    sink.put(*cursor);
    ++cursor;
    ++count;
  }
  return count;
}

// Satisfies StringLike only; packs to the string slot.
struct OnlyStringLike {
  constexpr const char * c_str() const noexcept {
    return "ab";
  }

  constexpr size_t size() const noexcept {
    return 2;
  }
};

// Satisfies both StringLike and CustomFormattable; packing it must stay ambiguous.
struct Ambiguous {
  constexpr const char * c_str() const noexcept {
    return "ab";
  }

  constexpr size_t size() const noexcept {
    return 2;
  }
};

[[maybe_unused]] constexpr size_t formatCustom(detail::FormatContext, const Ambiguous &) noexcept {
  return 2;
}

// Its formatter misses noexcept, so the concept rejects the type.
struct NoexceptViolation {
  int payload;
};

[[maybe_unused]] constexpr size_t formatCustom(detail::FormatContext, const NoexceptViolation &) {
  return 0;
}

// Satisfies CustomFormattable and deletes operator&; the packer must take the address without invoking it.
struct DeletedAddressOf {
  int payload;
};

constexpr size_t formatCustom(detail::FormatContext, const DeletedAddressOf &) noexcept {
  return 0;
}

[[maybe_unused]] void operator&(const DeletedAddressOf &) = delete;

// Its formatter accepts a volatile reference; the volatile exclusion is what keeps the concept false.
struct VolatileFriendly {
  int payload;
};

[[maybe_unused]] constexpr size_t formatCustom(detail::FormatContext, const volatile VolatileFriendly &) noexcept {
  return 0;
}

} // namespace

// The probe must fail for every type the packers do not serve.
template <typename T>
concept CanPackArg = requires(T value) { detail::packArg(value); };

// One packed argument stays small and trivially copyable, so a pack of arguments stays cheap to build and pass.
TEST_CASE("detail/format_arg/trivially_copyable") {
  static_assert(sizeof(detail::FormatArg) <= 24 && std::is_trivially_copyable_v<detail::FormatArg>,
                "detail::FormatArg must stay a trivial value of at most twenty-four bytes");
}

TEST_CASE("detail/format_arg/char_slots") {
  CHECK(detail::packArg('x').type == detail::FormatArgType::charValue);
  CHECK(detail::packArg('x').character == 'x');

  static_assert(detail::packArg('x').type == detail::FormatArgType::charValue && detail::packArg('x').character == 'x',
                "char keeps its own slot");
}

TEST_CASE("detail/format_arg/boolean_slots") {
  CHECK(detail::packArg(true).type == detail::FormatArgType::boolValue);
  CHECK(detail::packArg(true).boolean == true);
  CHECK(detail::packArg(false).type == detail::FormatArgType::boolValue);
  CHECK(detail::packArg(false).boolean == false);

  static_assert(detail::packArg(true).type == detail::FormatArgType::boolValue && detail::packArg(true).boolean,
                "bool keeps its own slot");
  static_assert(detail::packArg(false).type == detail::FormatArgType::boolValue && !detail::packArg(false).boolean,
                "a false value packs unchanged");
}

// A custom-formattable object packs to its own slot through the concept-constrained overload; the catch-all and the
// StringLike slot stay intact. Packing evaluates in a constant expression; the erased render is a runtime path in
// C++23: constant evaluation rejects the void pointer cast inside customThunk().
TEST_CASE("detail/format_arg/custom_slot") {
  static_assert(CustomFormattable<Label>, "a type with a conforming formatCustom satisfies the concept");
  static_assert(!CustomFormattable<Unpackable>, "a type without formatCustom does not satisfy the concept");
  static_assert(!CustomFormattable<NoexceptViolation>, "the concept requires a noexcept formatter");
  static_assert(!CanPackArg<Ambiguous>, "a type that is both StringLike and CustomFormattable is ambiguous");
  static_assert(!CanPackArg<Unpackable>, "the deleted catch-all still rejects unpackable types");
  static_assert(detail::packArg(OnlyStringLike{}).type == detail::FormatArgType::stringValue,
                "a string-like type keeps the string slot");
  static_assert(CanPackArg<DeletedAddressOf>, "a deleted operator& does not opt a type out of packing");
  static_assert(!CustomFormattable<volatile VolatileFriendly>, "the concept excludes volatile-qualified types");

  static constexpr DeletedAddressOf deletedAddress{7};
  constexpr auto                    deletedPacked = detail::packArg(deletedAddress);
  static_assert(deletedPacked.type == detail::FormatArgType::customValue,
                "a type with a deleted operator& packs to the custom slot");
  static_assert(deletedPacked.custom.object == std::addressof(deletedAddress),
                "the packer stores the object's address without invoking operator&");

  static constexpr Label label{"ok"};
  constexpr auto         packed = detail::packArg(label);
  static_assert(packed.type == detail::FormatArgType::customValue, "a custom-formattable object packs to its own slot");
  static_assert(packed.custom.object == &label, "the packer borrows the object's address");
  static_assert(packed.custom.write == &detail::customThunk<Label>,
                "the packer stores the erased entry for the packed type");

  CHECK(detail::packArg(label).type == detail::FormatArgType::customValue);
  CHECK(detail::packArg(label).custom.object == static_cast<const void *>(&label));
}

// Integers pack to the slot of their own width, tag and payload included; constexpr and runtime agree.
TEST_CASE("detail/format_arg/integer_slots") {
  CHECK(detail::packArg(std::numeric_limits<int8_t>::min()).type == detail::FormatArgType::int8Value);
  CHECK(detail::packArg(std::numeric_limits<int8_t>::min()).int8 == int8_t{-128});
  CHECK(detail::packArg(std::numeric_limits<int16_t>::min()).type == detail::FormatArgType::int16Value);
  CHECK(detail::packArg(std::numeric_limits<int16_t>::min()).int16 == int16_t{-32'768});
  CHECK(detail::packArg(std::numeric_limits<int32_t>::min()).type == detail::FormatArgType::int32Value);
  CHECK(detail::packArg(std::numeric_limits<int32_t>::min()).int32 == int32_t{-2'147'483'648});
  CHECK(detail::packArg(std::numeric_limits<int64_t>::min()).type == detail::FormatArgType::int64Value);
  CHECK(detail::packArg(std::numeric_limits<int64_t>::min()).int64 == std::numeric_limits<int64_t>::min());

  CHECK(detail::packArg(std::numeric_limits<signed char>::min()).type == detail::FormatArgType::int8Value);
  CHECK(detail::packArg(std::numeric_limits<signed char>::min()).int8 == int8_t{-128});
  CHECK(detail::packArg(std::numeric_limits<short>::min()).type == detail::FormatArgType::int16Value);
  CHECK(detail::packArg(std::numeric_limits<short>::min()).int16 == int16_t{-32'768});
  CHECK(detail::packArg(std::numeric_limits<long long>::min()).type == detail::FormatArgType::int64Value);
  CHECK(detail::packArg(std::numeric_limits<long long>::min()).int64 == std::numeric_limits<long long>::min());

  const auto packedLong = detail::packArg(std::numeric_limits<long>::min());
  CHECK(packedLong.type
        == (sizeof(long) == sizeof(int32_t) ? detail::FormatArgType::int32Value : detail::FormatArgType::int64Value));
  if constexpr (sizeof(long) == sizeof(int32_t))
    CHECK(packedLong.int32 == std::numeric_limits<long>::min());
  else
    CHECK(packedLong.int64 == std::numeric_limits<long>::min());

  CHECK(detail::packArg(std::numeric_limits<uint8_t>::max()).type == detail::FormatArgType::uint8Value);
  CHECK(detail::packArg(std::numeric_limits<uint8_t>::max()).uint8 == uint8_t{255});
  CHECK(detail::packArg(std::numeric_limits<uint16_t>::max()).type == detail::FormatArgType::uint16Value);
  CHECK(detail::packArg(std::numeric_limits<uint16_t>::max()).uint16 == uint16_t{65'535});
  CHECK(detail::packArg(std::numeric_limits<uint32_t>::max()).type == detail::FormatArgType::uint32Value);
  CHECK(detail::packArg(std::numeric_limits<uint32_t>::max()).uint32 == uint32_t{4'294'967'295});
  CHECK(detail::packArg(std::numeric_limits<uint64_t>::max()).type == detail::FormatArgType::uint64Value);
  CHECK(detail::packArg(std::numeric_limits<uint64_t>::max()).uint64 == uint64_t{18'446'744'073'709'551'615ULL});

  CHECK(detail::packArg(std::numeric_limits<unsigned char>::max()).type == detail::FormatArgType::uint8Value);
  CHECK(detail::packArg(std::numeric_limits<unsigned char>::max()).uint8 == uint8_t{255});
  CHECK(detail::packArg(std::numeric_limits<unsigned short>::max()).type == detail::FormatArgType::uint16Value);
  CHECK(detail::packArg(std::numeric_limits<unsigned short>::max()).uint16 == uint16_t{65'535});
  CHECK(detail::packArg(std::numeric_limits<unsigned long long>::max()).type == detail::FormatArgType::uint64Value);
  CHECK(detail::packArg(std::numeric_limits<unsigned long long>::max()).uint64
        == uint64_t{18'446'744'073'709'551'615ULL});

  const auto packedUnsignedLong = detail::packArg(std::numeric_limits<unsigned long>::max());
  CHECK(packedUnsignedLong.type
        == (sizeof(unsigned long) == sizeof(uint32_t) ? detail::FormatArgType::uint32Value
                                                      : detail::FormatArgType::uint64Value));
  if constexpr (sizeof(unsigned long) == sizeof(uint32_t))
    CHECK(packedUnsignedLong.uint32 == std::numeric_limits<unsigned long>::max());
  else
    CHECK(packedUnsignedLong.uint64 == std::numeric_limits<unsigned long>::max());

  static_assert(detail::packArg(std::numeric_limits<int8_t>::min()).type == detail::FormatArgType::int8Value
                  && detail::packArg(std::numeric_limits<int8_t>::min()).int8 == std::numeric_limits<int8_t>::min(),
                "int8_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<int16_t>::min()).type == detail::FormatArgType::int16Value
                  && detail::packArg(std::numeric_limits<int16_t>::min()).int16 == std::numeric_limits<int16_t>::min(),
                "int16_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<int32_t>::min()).type == detail::FormatArgType::int32Value
                  && detail::packArg(std::numeric_limits<int32_t>::min()).int32 == std::numeric_limits<int32_t>::min(),
                "int32_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<int64_t>::min()).type == detail::FormatArgType::int64Value
                  && detail::packArg(std::numeric_limits<int64_t>::min()).int64 == std::numeric_limits<int64_t>::min(),
                "int64_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<signed char>::min()).type == detail::FormatArgType::int8Value
                  && detail::packArg(std::numeric_limits<signed char>::min()).int8 == int8_t{-128},
                "signed char keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<short>::min()).type == detail::FormatArgType::int16Value
                  && detail::packArg(std::numeric_limits<short>::min()).int16 == int16_t{-32'768},
                "short keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<long long>::min()).type == detail::FormatArgType::int64Value
                  && detail::packArg(std::numeric_limits<long long>::min()).int64
                       == std::numeric_limits<long long>::min(),
                "long long keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<uint8_t>::max()).type == detail::FormatArgType::uint8Value
                  && detail::packArg(std::numeric_limits<uint8_t>::max()).uint8 == std::numeric_limits<uint8_t>::max(),
                "uint8_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<uint16_t>::max()).type == detail::FormatArgType::uint16Value
                  && detail::packArg(std::numeric_limits<uint16_t>::max()).uint16
                       == std::numeric_limits<uint16_t>::max(),
                "uint16_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<uint32_t>::max()).type == detail::FormatArgType::uint32Value
                  && detail::packArg(std::numeric_limits<uint32_t>::max()).uint32
                       == std::numeric_limits<uint32_t>::max(),
                "uint32_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<uint64_t>::max()).type == detail::FormatArgType::uint64Value
                  && detail::packArg(std::numeric_limits<uint64_t>::max()).uint64
                       == std::numeric_limits<uint64_t>::max(),
                "uint64_t keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<unsigned char>::max()).type == detail::FormatArgType::uint8Value
                  && detail::packArg(std::numeric_limits<unsigned char>::max()).uint8 == uint8_t{255},
                "unsigned char keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<unsigned short>::max()).type == detail::FormatArgType::uint16Value
                  && detail::packArg(std::numeric_limits<unsigned short>::max()).uint16 == uint16_t{65'535},
                "unsigned short keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<unsigned long long>::max()).type
                    == detail::FormatArgType::uint64Value
                  && detail::packArg(std::numeric_limits<unsigned long long>::max()).uint64
                       == uint64_t{18'446'744'073'709'551'615ULL},
                "unsigned long long keeps its own slot");
  static_assert(detail::packArg(std::numeric_limits<long>::min()).type
                  == (sizeof(long) == sizeof(int32_t) ? detail::FormatArgType::int32Value
                                                      : detail::FormatArgType::int64Value),
                "long packs to the slot matching its width");
  static_assert(sizeof(long) == sizeof(int32_t)
                  ? detail::packArg(std::numeric_limits<long>::min()).int32 == std::numeric_limits<long>::min()
                  : detail::packArg(std::numeric_limits<long>::min()).int64 == std::numeric_limits<long>::min(),
                "long keeps its payload");
  static_assert(detail::packArg(std::numeric_limits<unsigned long>::max()).type
                  == (sizeof(unsigned long) == sizeof(uint32_t) ? detail::FormatArgType::uint32Value
                                                                : detail::FormatArgType::uint64Value),
                "unsigned long packs to the slot matching its width");
  static_assert(sizeof(unsigned long) == sizeof(uint32_t)
                  ? detail::packArg(std::numeric_limits<unsigned long>::max()).uint32
                      == std::numeric_limits<unsigned long>::max()
                  : detail::packArg(std::numeric_limits<unsigned long>::max()).uint64
                      == std::numeric_limits<unsigned long>::max(),
                "unsigned long keeps its payload");
}

// Floats pack to their own slots without widening: a float stays a float, a double stays a double.
TEST_CASE("detail/format_arg/floating_point_slots") {
  CHECK(detail::packArg(1.5F).type == detail::FormatArgType::floatValue);
  CHECK(detail::packArg(1.5F).floatValue == 1.5F);
  CHECK(detail::packArg(-2.5F).floatValue == -2.5F);
  CHECK(detail::packArg(0.25).type == detail::FormatArgType::doubleValue);
  CHECK(detail::packArg(0.25).doubleValue == 0.25);
  CHECK(detail::packArg(-7.5).doubleValue == -7.5);

  static_assert(detail::packArg(1.5F).type == detail::FormatArgType::floatValue
                  && detail::packArg(1.5F).floatValue == 1.5F,
                "a float packs to its own slot without widening");
  static_assert(detail::packArg(-2.5F).floatValue == -2.5F, "a negative float keeps its sign");
  static_assert(detail::packArg(0.25).type == detail::FormatArgType::doubleValue
                  && detail::packArg(0.25).doubleValue == 0.25,
                "a double packs to its own slot");
  static_assert(detail::packArg(-7.5).doubleValue == -7.5, "a negative double keeps its sign");
  static_assert(CanPackArg<float>, "a float packs to its own slot");
  static_assert(CanPackArg<double>, "a double packs to its own slot");
}

// Standard integer aliases pack to the slot matching their signedness and width.
TEST_CASE("detail/format_arg/standard_integer_aliases") {
  static_assert(sizeof(std::intmax_t) == sizeof(int64_t), "intmax_t must match the 64-bit slot");
  static_assert(sizeof(std::uintmax_t) == sizeof(uint64_t), "uintmax_t must match the 64-bit slot");

  constexpr std::size_t sizeMaximum = std::numeric_limits<std::size_t>::max();
  const auto            packedSize  = detail::packArg(sizeMaximum);
  CHECK(packedSize.type
        == (sizeof(std::size_t) == sizeof(uint32_t) ? detail::FormatArgType::uint32Value
                                                    : detail::FormatArgType::uint64Value));
  if constexpr (sizeof(std::size_t) == sizeof(uint32_t))
    CHECK(packedSize.uint32 == sizeMaximum);
  else
    CHECK(packedSize.uint64 == sizeMaximum);

  constexpr std::ptrdiff_t ptrdiffMinimum = std::numeric_limits<std::ptrdiff_t>::min();
  const auto               packedPtrdiff  = detail::packArg(ptrdiffMinimum);
  CHECK(packedPtrdiff.type
        == (sizeof(std::ptrdiff_t) == sizeof(int32_t) ? detail::FormatArgType::int32Value
                                                      : detail::FormatArgType::int64Value));
  if constexpr (sizeof(std::ptrdiff_t) == sizeof(int32_t))
    CHECK(packedPtrdiff.int32 == ptrdiffMinimum);
  else
    CHECK(packedPtrdiff.int64 == ptrdiffMinimum);

  constexpr std::intmax_t intmaxMinimum = std::numeric_limits<std::intmax_t>::min();
  CHECK(detail::packArg(intmaxMinimum).type == detail::FormatArgType::int64Value);
  CHECK(detail::packArg(intmaxMinimum).int64 == intmaxMinimum);

  constexpr std::uintmax_t uintmaxMaximum = std::numeric_limits<std::uintmax_t>::max();
  CHECK(detail::packArg(uintmaxMaximum).type == detail::FormatArgType::uint64Value);
  CHECK(detail::packArg(uintmaxMaximum).uint64 == uintmaxMaximum);

  static_assert(detail::packArg(sizeMaximum).type
                  == (sizeof(std::size_t) == sizeof(uint32_t) ? detail::FormatArgType::uint32Value
                                                              : detail::FormatArgType::uint64Value),
                "size_t packs to the unsigned slot matching its width");
  static_assert(sizeof(std::size_t) == sizeof(uint32_t) ? detail::packArg(sizeMaximum).uint32 == sizeMaximum
                                                        : detail::packArg(sizeMaximum).uint64 == sizeMaximum,
                "size_t keeps its payload");
  static_assert(detail::packArg(ptrdiffMinimum).type
                  == (sizeof(std::ptrdiff_t) == sizeof(int32_t) ? detail::FormatArgType::int32Value
                                                                : detail::FormatArgType::int64Value),
                "ptrdiff_t packs to the signed slot matching its width");
  static_assert(sizeof(std::ptrdiff_t) == sizeof(int32_t) ? detail::packArg(ptrdiffMinimum).int32 == ptrdiffMinimum
                                                          : detail::packArg(ptrdiffMinimum).int64 == ptrdiffMinimum,
                "ptrdiff_t keeps its payload");
  static_assert(detail::packArg(intmaxMinimum).type == detail::FormatArgType::int64Value
                  && detail::packArg(intmaxMinimum).int64 == intmaxMinimum,
                "intmax_t keeps the signed 64-bit slot");
  static_assert(detail::packArg(uintmaxMaximum).type == detail::FormatArgType::uint64Value
                  && detail::packArg(uintmaxMaximum).uint64 == uintmaxMaximum,
                "uintmax_t keeps the unsigned 64-bit slot");
}

// Strings pack to the string slot with their characters and length; constexpr and runtime agree.
TEST_CASE("detail/format_arg/string_slots") {
  CHECK(detail::packArg("lit").type == detail::FormatArgType::stringValue);
  CHECK(detail::packArg("lit").string == StringView{"lit"});
  CHECK(detail::packArg(StringView{"view"}).type == detail::FormatArgType::stringValue);
  CHECK(detail::packArg(StringView{"view"}).string == StringView{"view"});

  static_assert(detail::packArg("lit").type == detail::FormatArgType::stringValue
                  && detail::packArg("lit").string == StringView{"lit"},
                "a literal packs with its characters and length");
  static_assert(detail::packArg(StringView{"view"}).type == detail::FormatArgType::stringValue
                  && detail::packArg(StringView{"view"}).string == StringView{"view"},
                "a view packs with its characters and length");
  static_assert(CanPackArg<const char *>, "a C string packs to the string slot");
  static_assert(CanPackArg<StringView>, "a view packs to the string slot");
}

TEST_CASE("detail/format_arg/pointer_slots") {
  int          value       = 42;
  int *        pointer     = &value;
  const auto   packed      = detail::packArg(pointer);
  char         text[]      = "text";
  char *       mutableText = text;
  const char * constText   = text;

  CHECK(packed.type == detail::FormatArgType::pointerValue);
  CHECK(packed.address == reinterpret_cast<uintptr_t>(pointer));
  CHECK(detail::packArg(mutableText).type == detail::FormatArgType::pointerValue);
  CHECK(detail::packArg(mutableText).address == reinterpret_cast<uintptr_t>(mutableText));
  CHECK(detail::packArg(constText).type == detail::FormatArgType::stringValue);
  CHECK(detail::packArg(constText).string == StringView{"text"});

  static_assert(CanPackArg<int *>, "an object pointer packs to the pointer slot");
  static_assert(CanPackArg<const void *>, "a const object pointer packs to the pointer slot");
}

TEST_CASE("detail/format_arg/nullptr_slots") {
  CHECK(detail::packArg(nullptr).type == detail::FormatArgType::nullptrValue);

  constexpr int * nullPointer        = nullptr;
  constexpr auto  packedNullPointer  = detail::packArg(nullPointer);
  const auto      runtimeNullPointer = detail::packArg(nullPointer);
  constexpr auto  packedNullptr      = detail::packArg(nullptr);

  CHECK(runtimeNullPointer.type == detail::FormatArgType::pointerValue);
  CHECK(runtimeNullPointer.address == 0);
  CHECK(packedNullPointer.type == detail::FormatArgType::pointerValue);
  CHECK(packedNullPointer.address == 0);

  static_assert(packedNullPointer.type == detail::FormatArgType::pointerValue && packedNullPointer.address == 0,
                "a typed null pointer packs as a zero address");
  static_assert(packedNullptr.type == detail::FormatArgType::nullptrValue, "nullptr keeps its own tag");
  static_assert(CanPackArg<std::nullptr_t>, "nullptr packs to its own slot");
}

// Every type outside the pack surface fails to pack.
TEST_CASE("detail/format_arg/negative_probes") {
  static_assert(!CanPackArg<Unpackable>, "a type no packer serves must fail the concept");
  static_assert(!CanPackArg<long double>, "long double packs nowhere");
  static_assert(!CanPackArg<Level>, "an enumeration packs through std::to_underlying at the call site");
  static_assert(!CanPackArg<void (*)()>, "a function pointer must not pack");
  static_assert(!CanPackArg<int Unpackable::*>, "a pointer to member data must not pack as its implicit bool");
  static_assert(!CanPackArg<void (Unpackable::*)()>, "a pointer to member function must not pack as its implicit bool");
  static_assert(!CanPackArg<Truthy>, "a class converting to bool must not pack");
  // The chrono neighbors of the two packed types stay out: they are no format arguments.
  static_assert(!CanPackArg<chrono::Duration<int64_t, std::milli>>, "a duration must not pack");
  static_assert(!CanPackArg<chrono::SteadyClock::time_point>, "a time point must not pack");
  static_assert(!CanPackArg<chrono::Stopwatch>, "a stopwatch must not pack");
}

// A calendar reading packs every field into its own union slot under a dedicated tag; constexpr and runtime agree.
TEST_CASE("detail/format_arg/calendar_time_slot") {
  constexpr chrono::CalendarTime calendar{.year            = 2026,
                                          .month           = 12,
                                          .day             = 4,
                                          .hour            = 13,
                                          .minute          = 45,
                                          .second          = 7,
                                          .millisecond     = 123,
                                          .tzOffsetMinutes = 180};
  const auto                     packed = detail::packArg(calendar);

  CHECK(packed.type == detail::FormatArgType::calendarTimeValue);
  CHECK(packed.calendarTime == calendar);

  static_assert(detail::packArg(calendar).type == detail::FormatArgType::calendarTimeValue
                  && detail::packArg(calendar).calendarTime == calendar,
                "a calendar reading packs every field into its own slot");
  static_assert(CanPackArg<chrono::CalendarTime>, "a calendar reading packs");
}

// A stamp packs its millisecond count into the signed 64-bit slot under its own tag; constexpr and runtime agree.
TEST_CASE("detail/format_arg/timestamp_slot") {
  CHECK(detail::packArg(chrono::Timestamp{}).type == detail::FormatArgType::timestampValue);
  CHECK(detail::packArg(chrono::Timestamp{}).int64 == 0);

  static_assert(detail::packArg(chrono::Timestamp{}).type == detail::FormatArgType::timestampValue
                  && detail::packArg(chrono::Timestamp{}).int64 == 0,
                "a stamp packs its millisecond count into the signed 64-bit slot");
  static_assert(CanPackArg<chrono::Timestamp>, "a stamp packs");
}

} // namespace toy
