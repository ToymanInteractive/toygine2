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
  \file   debug_md.cpp
  \brief  Definitions for \ref toy::debug over the VDP \c $9E debug channel and the A6 frame chain.
*/

#include "core.hpp"

namespace toy::debug {

namespace {

/// Maximum number of frames one capture records.
constexpr size_t stackFrameCapacity = 128;

/// API-internal frames skipped by each capture: the public function reads the frame pointer itself.
constexpr size_t hiddenStackFrames = 1;

/// Bounds of the cartridge ROM window where code and constants live.
constexpr uintptr_t romAddressLow  = 0x000000;
constexpr uintptr_t romAddressHigh = 0x3FFFFF;

/// Bounds of the 64 KiB work RAM window where the stack lives.
constexpr uintptr_t ramAddressLow  = 0xFF0000;
constexpr uintptr_t ramAddressHigh = 0xFFFFFF;

/// The bus is 24-bit: a stack pointer that wrapped past zero carries upper bits the windows must ignore.
constexpr uintptr_t addressMask = 0x00FFFFFF;

/// Bytes one stack frame occupies: the saved frame pointer and the return address.
constexpr size_t stackFrameFootprint = 2 * sizeof(void *);

/// Highest frame pointer the walk may dereference: the whole frame stays inside work RAM.
constexpr uintptr_t lastFramePointerAddress = ramAddressHigh - stackFrameFootprint + 1;

/*!
  \brief Reports whether \a address lies within the inclusive window bounds once cut to the 24-bit bus.

  \param address  Address to classify, upper bits beyond the bus allowed.
  \param low      Lowest address of the window.
  \param high     Highest address of the window.

  \return \c true when the bus address of \a address falls inside \a low and \a high, both inclusive.
*/
bool addressInWindow(uintptr_t address, uintptr_t low, uintptr_t high) noexcept {
  const uintptr_t busAddress = address & addressMask;

  return busAddress >= low && busAddress <= high;
}

/*!
  \brief Reports whether \a framePointer is an even work RAM address whose whole frame the walk may read.

  \param framePointer  Candidate frame pointer from the A6 chain.

  \return \c true when dereferencing the two-pointer frame at \a framePointer cannot fault.
*/
bool framePointerIsUsable(uintptr_t framePointer) noexcept {
  return (framePointer & 1) == 0 && addressInWindow(framePointer, ramAddressLow, lastFramePointerAddress);
}

/*!
  \brief Walks the A6 chain from \a root up to depth \a index.

  \param root   Frame pointer of the public function that captured the chain.
  \param index  Depth to stop at; \c 0 names the caller of that public function.

  \return The frame at \a index, or \c std::nullopt once the chain leaves work RAM, carries an odd or
          out-of-window pointer, stops growing, or its return address falls outside ROM and work RAM.

  \note Every pointer is validated before it is dereferenced: a corrupted chain ends the walk instead of faulting.
*/
std::optional<StackFrame> walkTo(size_t index, uintptr_t root) noexcept {
  for (size_t step = 0; step <= index; ++step) {
    if (!framePointerIsUsable(root))
      return std::nullopt;

    const auto      frame         = bit_cast<const uintptr_t *>(root);
    const uintptr_t callerFrame   = frame[0];
    const uintptr_t returnAddress = frame[1];

    const bool returnAddressIsUsable = (returnAddress & 1) == 0
                                       && (addressInWindow(returnAddress, romAddressLow, romAddressHigh)
                                           || addressInWindow(returnAddress, ramAddressLow, ramAddressHigh));
    if (!returnAddressIsUsable)
      return std::nullopt;

    if (step == index)
      return StackFrame{.index = index, .returnAddress = bit_cast<const void *>(returnAddress)};

    // The stack grows down, so a caller's frame sits higher; anything else is a broken chain.
    if (callerFrame <= root)
      return std::nullopt;

    root = callerFrame;
  }

  return std::nullopt;
}

} // namespace

bool isDebuggerPresent() noexcept {
  return false;
}

void write(StringView text) noexcept {
  if (text.empty())
    return;

  for (const char character : text)
    ClownMDSDK::MainCPU::Debug::Print(character == '\n' ? '\0' : character);

  if (text.back() != '\n')
    ClownMDSDK::MainCPU::Debug::Print('\0');
}

[[gnu::noinline]] std::optional<StackFrame> topStackFrame(size_t skip) noexcept {
  if (skip >= stackFrameCapacity - hiddenStackFrames)
    return std::nullopt;

  uintptr_t root = 0;
  asm volatile("move.l %%a6, %0" : "=r"(root));

  return walkTo(skip, root);
}

[[gnu::noinline]] std::optional<StackFrame> nextStackFrame(const StackFrame & frame) noexcept {
  if (frame.index >= stackFrameCapacity)
    return std::nullopt;

  const size_t nextIndex = frame.index + 1;
  const size_t rawIndex  = nextIndex + hiddenStackFrames;
  if (rawIndex >= stackFrameCapacity)
    return std::nullopt;

  uintptr_t root = 0;
  asm volatile("move.l %%a6, %0" : "=r"(root));

  return walkTo(nextIndex, root);
}

std::optional<StackSymbol> resolve(const StackFrame &) noexcept {
  return std::nullopt;
}

} // namespace toy::debug
