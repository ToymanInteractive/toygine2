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
  \file   terminal.test.cpp
  \brief  Unit tests for toy::terminal::Terminal.
*/

#include "../../../include/terminal.hpp"
#include "../../../include/terminal/detail/terminal.hpp"
#include "toy_test.hpp"

namespace toy::terminal {

namespace {

// Width 16 leaves room for a tab stop: at width 8 every tab clamps to the last column.
struct FakeBackend final {
  using Cell = uint16_t;

  static constexpr size_t capacityColumns = 16;
  static constexpr size_t capacityRows    = 6;
  static inline size_t    columns         = 16;
  static inline size_t    rows            = 4;
  static inline size_t    pendingColumns  = 16;
  static inline size_t    pendingRows     = 4;

  // The backend fixes the active geometry during initialize().
  static void initialize() noexcept {
    ++initializeCount;
    columns = pendingColumns;
    rows    = pendingRows;
  }

  static Cell blankCell() noexcept {
    return 0;
  }

  static Cell encodeCharacter(char character) noexcept {
    return static_cast<Cell>(static_cast<unsigned char>(character));
  }

  // Error cells carry bit 15 so the cases can tell the two encodings apart.
  static Cell encodeErrorCharacter(char character) noexcept {
    return static_cast<Cell>(static_cast<unsigned char>(character) | 0x8000);
  }

  static void upload(span<const Cell> cells) noexcept {
    ++uploadCount;
    lastUploadSize = cells.size();
    std::ranges::copy(cells.first(std::min(cells.size(), lastUpload.size())), lastUpload.begin());
  }

  static inline size_t                                      initializeCount = 0;
  static inline size_t                                      uploadCount     = 0;
  static inline size_t                                      lastUploadSize  = 0;
  static inline array<Cell, capacityRows * capacityColumns> lastUpload{};

  static void reset() noexcept {
    initializeCount = 0;
    uploadCount     = 0;
    lastUploadSize  = 0;
    columns         = 16;
    rows            = 4;
    pendingColumns  = 16;
    pendingRows     = 4;
    lastUpload.fill(0);
  }
};

using TestTerminal = toy::terminal::Terminal<FakeBackend>;

static_assert(toy::terminal::TerminalBackend<FakeBackend>, "FakeBackend must satisfy the backend contract");

// The padding makes the type exactly eight bytes, so MSVC does not warn about implicit tail padding.
struct alignas(8) OverAlignedCell {
  uint16_t value;
  uint16_t padding[3];
};

struct AlignedBackend final {
  using Cell = OverAlignedCell;

  [[maybe_unused]] static constexpr size_t capacityColumns = 4;
  [[maybe_unused]] static constexpr size_t capacityRows    = 2;
  static constexpr size_t                  columns         = 4;
  static constexpr size_t                  rows            = 2;

  static void initialize() noexcept {}

  static Cell blankCell() noexcept {
    return Cell{0, {}};
  }

  static Cell encodeCharacter(char character) noexcept {
    return Cell{static_cast<uint16_t>(character), {}};
  }

  static Cell encodeErrorCharacter(char character) noexcept {
    return Cell{static_cast<uint16_t>(character), {}};
  }

  static void upload(span<const Cell> cells) noexcept {
    static_cast<void>(cells);
  }
};

static_assert(alignof(toy::terminal::Terminal<AlignedBackend>) >= alignof(OverAlignedCell),
              "the buffer must keep the alignment the cell requires");

struct NonTrivialCell {
  uint16_t value;

  NonTrivialCell & operator=(const NonTrivialCell & other) noexcept {
    value = other.value;
    return *this;
  }
};

struct NonTrivialBackend final {
  using Cell = NonTrivialCell;

  [[maybe_unused]] static constexpr size_t capacityColumns = 4;
  [[maybe_unused]] static constexpr size_t capacityRows    = 2;
  [[maybe_unused]] static constexpr size_t columns         = 4;
  [[maybe_unused]] static constexpr size_t rows            = 2;

  static void initialize() noexcept {}

  static Cell blankCell() noexcept {
    return Cell{0};
  }

  static Cell encodeCharacter(char character) noexcept {
    return Cell{static_cast<uint16_t>(character)};
  }

  static Cell encodeErrorCharacter(char character) noexcept {
    return Cell{static_cast<uint16_t>(character)};
  }

  static void upload(span<const Cell> cells) noexcept {
    static_cast<void>(cells);
  }
};

static_assert(!toy::terminal::TerminalBackend<NonTrivialBackend>,
              "the scroll moves cells bytewise, so non-trivially-copyable cells must not satisfy the contract");

struct IntGeometryBackend final {
  using Cell = uint16_t;

  [[maybe_unused]] static constexpr int capacityColumns = 8;
  [[maybe_unused]] static constexpr int capacityRows    = 2;
  static constexpr int                  columns         = 8;
  static constexpr int                  rows            = 2;

  static void initialize() noexcept {}

  static Cell blankCell() noexcept {
    return 0;
  }

  static Cell encodeCharacter(char character) noexcept {
    return static_cast<Cell>(character);
  }

  static Cell encodeErrorCharacter(char character) noexcept {
    return static_cast<Cell>(character);
  }

  static void upload(span<const Cell> cells) noexcept {
    std::ranges::copy(cells.first(std::min(cells.size(), lastUpload.size())), lastUpload.begin());
  }

  static inline array<Cell, capacityRows * capacityColumns> lastUpload{};
};

} // namespace

// Printable bytes reach the buffer through encodeCharacter.
TEST_CASE("terminal/terminal/writes_printable_characters") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AB");

  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[1] == 'B');
  CHECK(FakeBackend::lastUpload[2] == 0);
}

// A full row leaves the cursor past the last column, so the wrap waits for the next character.
TEST_CASE("terminal/terminal/wraps_at_last_column_then_continues") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("ABCDEFGHIJKLMNOP");
  terminal.write("Q");

  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[16] == 'Q');
}

// A newline after a full row advances once, so no blank row appears and nothing scrolls.
TEST_CASE("terminal/terminal/trailing_newline_after_full_line_does_not_blank_a_row") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("ABCDEFGHIJKLMNOP\n");
  terminal.write("R");

  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[15] == 'P');
  CHECK(FakeBackend::lastUpload[16] == 'R');
  CHECK(FakeBackend::lastUpload[48] == 0);
}

// Five rows into a four-row buffer scroll once in a single write: the first row drops and the last stays intact.
TEST_CASE("terminal/terminal/scrolls_when_last_row_fills") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AAAAAAAAAAAAAAAA\nBBBBBBBBBBBBBBBB\nCCCCCCCCCCCCCCCC\nDDDDDDDDDDDDDDDD\nEEEEEEEEEEEEEEEE");

  CHECK(FakeBackend::lastUpload[0] == 'B');
  CHECK(FakeBackend::lastUpload[16] == 'C');
  CHECK(FakeBackend::lastUpload[32] == 'D');
  CHECK(FakeBackend::lastUpload[48] == 'E');
  CHECK(FakeBackend::lastUpload[63] == 'E');
}

// Backspace moves the cursor left, so the next character overwrites the previous one.
TEST_CASE("terminal/terminal/backspace_moves_cursor_left") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AB\bC");

  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[1] == 'C');
}

// A backspace at column zero leaves the cursor at column zero.
TEST_CASE("terminal/terminal/backspace_at_column_zero_is_ignored") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("\bA");

  CHECK(FakeBackend::lastUpload[0] == 'A');
}

// Carriage return restarts the line without advancing the row.
TEST_CASE("terminal/terminal/carriage_return_restarts_line") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AB\rCD");

  CHECK(FakeBackend::lastUpload[0] == 'C');
  CHECK(FakeBackend::lastUpload[1] == 'D');
}

// A tab jumps to the next multiple of the tab size (2 by default).
TEST_CASE("terminal/terminal/tab_advances_to_next_multiple_of_tab_size") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AB\tC");

  CHECK(FakeBackend::lastUpload[4] == 'C');
}

// At the last column the tab clamps instead of wrapping.
TEST_CASE("terminal/terminal/tab_clamps_at_last_column") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("ABCDEFGHIJKLMNO\tX");

  CHECK(FakeBackend::lastUpload[14] == 'O');
  CHECK(FakeBackend::lastUpload[15] == 'X');
}

// setTabSize changes the stop interval for subsequent writes.
TEST_CASE("terminal/terminal/tab_size_is_configurable") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();
  terminal.setTabSize(8);

  terminal.write("AB\tC");

  CHECK(FakeBackend::lastUpload[8] == 'C');

  FakeBackend::reset();
  TestTerminal threeTerminal;
  threeTerminal.initialize();
  threeTerminal.setTabSize(3);

  threeTerminal.write("A\tB");

  CHECK(FakeBackend::lastUpload[3] == 'B');
}

// A huge tab size clamps to the last column instead of overflowing the cursor arithmetic.
TEST_CASE("terminal/terminal/tab_size_overflow_clamps_to_last_column") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();
  terminal.setTabSize(SIZE_MAX);

  terminal.write("A\tB");

  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[15] == 'B');
}

// A backend may declare its geometry as int; the terminal handles the mixed types.
TEST_CASE("terminal/terminal/int_geometry_backend_writes") {
  toy::terminal::Terminal<IntGeometryBackend> terminal;
  terminal.initialize();

  terminal.write("A\tB");

  CHECK(terminal.columns() == 8);
  CHECK(terminal.rows() == 2);
  CHECK(IntGeometryBackend::lastUpload[0] == 'A');
  CHECK(IntGeometryBackend::lastUpload[2] == 'B');
}

// Vertical tab advances the row and keeps the column.
TEST_CASE("terminal/terminal/vertical_tab_advances_row_only") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AB\vC");

  CHECK(FakeBackend::lastUpload[18] == 'C');
}

// A vertical tab after a full row advances once: no extra scroll, the next write lands on the following row.
TEST_CASE("terminal/terminal/vertical_tab_after_full_line_advances_once") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("ABCDEFGHIJKLMNOP\vR");

  CHECK(FakeBackend::lastUpload[15] == 'P');
  CHECK(FakeBackend::lastUpload[31] == 'R');
  CHECK(FakeBackend::lastUpload[47] == 0);
}

// Bytes at or above 0x80 render as '?'.
TEST_CASE("terminal/terminal/high_bytes_render_as_question_marks") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("\x{C3}\x{A9}");

  CHECK(FakeBackend::lastUpload[0] == '?');
  CHECK(FakeBackend::lastUpload[1] == '?');
}

// Unhandled control bytes are dropped; the explicit count keeps the embedded NUL and DEL in the text.
TEST_CASE("terminal/terminal/unhandled_control_bytes_are_ignored") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write(toy::FixedString<8>{"A\x{01}\x{00}\x{7F}B", 5});

  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[1] == 'B');
}

// A second initialize clears the buffer, resets the cursor, and runs the backend setup again.
TEST_CASE("terminal/terminal/reinitialization_clears_buffer_and_resets_cursor") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AB");
  terminal.initialize();
  terminal.write("C");

  CHECK(FakeBackend::lastUpload[0] == 'C');
  CHECK(FakeBackend::lastUpload[1] == 0);
  CHECK(FakeBackend::lastUpload[63] == 0);
  CHECK(FakeBackend::initializeCount == 2);
}

// Every write uploads the whole buffer, an empty one included.
TEST_CASE("terminal/terminal/upload_follows_every_write") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("A");
  CHECK(FakeBackend::uploadCount == 1);
  terminal.write("");
  CHECK(FakeBackend::uploadCount == 2);
  terminal.write("B");
  CHECK(FakeBackend::uploadCount == 3);
  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[1] == 'B');
}

// Scroll and upload use the active rows, below the capacity.
TEST_CASE("terminal/terminal/scrolls_at_active_rows_not_capacity") {
  FakeBackend::reset();
  FakeBackend::pendingRows = 3;
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("AAAAAAAAAAAAAAAA\nBBBBBBBBBBBBBBBB\nCCCCCCCCCCCCCCCC\nDDDDDDDDDDDDDDDD");

  CHECK(terminal.rows() == 3);
  CHECK(FakeBackend::lastUploadSize == 48);
  CHECK(FakeBackend::lastUpload[0] == 'B');
  CHECK(FakeBackend::lastUpload[16] == 'C');
  CHECK(FakeBackend::lastUpload[32] == 'D');
}

// Wrap and upload use the active columns, below the capacity.
TEST_CASE("terminal/terminal/wraps_at_active_columns_not_capacity") {
  FakeBackend::reset();
  FakeBackend::pendingColumns = 8;
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("ABCDEFGHI");

  CHECK(terminal.columns() == 8);
  CHECK(FakeBackend::lastUploadSize == 32);
  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[7] == 'H');
  CHECK(FakeBackend::lastUpload[8] == 'I');
}

// The terminal takes its geometry from backend.initialize(), not from the static values before it.
TEST_CASE("terminal/terminal/geometry_comes_from_backend_initialize") {
  FakeBackend::reset();
  FakeBackend::pendingRows    = 5;
  FakeBackend::pendingColumns = 10;
  TestTerminal terminal;
  terminal.initialize();

  CHECK(terminal.rows() == 5);
  CHECK(terminal.columns() == 10);

  terminal.write("A");

  CHECK(FakeBackend::lastUploadSize == 50);
}

// Error text uses the backend's error encoding; normal text keeps the regular one.
TEST_CASE("terminal/terminal/write_error_uses_error_encoding") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.write("A");
  terminal.writeError("B\x{C3}");

  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[1] == ('B' | 0x8000));
  CHECK(FakeBackend::lastUpload[2] == ('?' | 0x8000));
}

// The text and its newline reach the backend in one upload.
TEST_CASE("terminal/terminal/write_line_uploads_once") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.writeLine("AB", TextStyle::Normal);

  CHECK(FakeBackend::uploadCount == 1);
  CHECK(FakeBackend::lastUpload[0] == 'A');
  CHECK(FakeBackend::lastUpload[1] == 'B');

  terminal.write("C");

  CHECK(FakeBackend::lastUpload[16] == 'C');
  CHECK(FakeBackend::uploadCount == 2);
}

// The error style flags every cell of the line in the backend's error encoding, in one upload.
TEST_CASE("terminal/terminal/write_line_error_style_uses_error_encoding") {
  FakeBackend::reset();
  TestTerminal terminal;
  terminal.initialize();

  terminal.writeLine("AB", TextStyle::Error);

  CHECK(FakeBackend::uploadCount == 1);
  CHECK(FakeBackend::lastUpload[0] == ('A' | 0x8000));
  CHECK(FakeBackend::lastUpload[1] == ('B' | 0x8000));
}

} // namespace toy::terminal
