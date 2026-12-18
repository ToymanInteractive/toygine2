#!/bin/bash

#-----------------------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Toyman Interactive
#
# Permission is hereby granted, free of charge, to any person obtaining a copy of this
# software and associated documentation files (the "Software"), to deal in the Software
# without restriction, including without limitation the rights to use, copy, modify, merge,
# publish, distribute, sublicense, and / or sell copies of the Software, and to permit
# persons to whom the Software is furnished to do so, subject to the following conditions :
#
# The above copyright notice and this permission notice shall be included in all copies or
# substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
# PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
# FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
# OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
# DEALINGS IN THE SOFTWARE.
#-----------------------------------------------------------------------------------------------------------------------

# Script to run the rules of .clang-tidy over every translation unit in the compile database.
# Exits with a non-zero exit code when a rule reports a diagnostic.
#
# Usage: check_code_tidy.sh [compile db directory]
#
# The directory defaults to $TOYGINE_COMPILE_DB_DIR, then to out/build. It must hold compile_commands.json, which the
# build exports; checking a header needs a database the build configured.
# It is assumed that this script is called from the project root directory.

set -e -o pipefail

COMPILE_DB_DIR="${1:-${TOYGINE_COMPILE_DB_DIR:-out/build}}"

if [ ! -f "${COMPILE_DB_DIR}/compile_commands.json" ]; then
  echo "No compile_commands.json in '${COMPILE_DB_DIR}'. Configure the build first, e.g. cmake --preset linux-debug." >&2
  exit 2
fi

command -v clang-tidy >/dev/null || { echo "clang-tidy not found." >&2; exit 2; }

# Every translation unit the database holds, vendored code left out.
FILES_TO_CHECK=$(grep -oE '"file"[[:space:]]*:[[:space:]]*"[^"]+"' "${COMPILE_DB_DIR}/compile_commands.json" \
                 | sed -E 's/.*"file"[[:space:]]*:[[:space:]]*"(.*)"/\1/' \
                 | (grep -v "/thirdparty/" || true) \
                 | sort -u)

if [[ -z "$FILES_TO_CHECK" ]]; then
  echo "The compile database lists no translation unit to check."
  exit 0
fi

JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"

echo "Checking $(wc -l <<< "$FILES_TO_CHECK" | tr -d ' ') translation unit(s) with clang-tidy, ${JOBS} in parallel..."

if ! printf '%s\n' "$FILES_TO_CHECK" | xargs -P "$JOBS" -n 1 clang-tidy -p "$COMPILE_DB_DIR" --quiet; then
  echo "clang-tidy reported diagnostics. Fix them, or add '// NOLINTNEXTLINE(check)' with a reason to suppress one." >&2
  exit 1
fi

echo "clang-tidy reports no diagnostics."
