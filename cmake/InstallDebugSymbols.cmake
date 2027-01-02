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

# Install-time script invoked by install(CODE) from install_application(), with the TOYGINE_DEBUG_SYMBOLS_* variables
# set for one installed target. It separates the executable's debug info into a companion beside it and strips the
# executable; static libraries keep their DWARF for the consumer's final link.

set(root "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}")
cmake_path(APPEND root "${TOYGINE_DEBUG_SYMBOLS_EXECUTABLE}" OUTPUT_VARIABLE executable_path)
cmake_path(APPEND root "${TOYGINE_DEBUG_SYMBOLS_FILE}" OUTPUT_VARIABLE symbols_path)

# A relative install prefix, as the CI repack passes one, resolves against the process working directory; anchor the
# paths so no command below depends on it.
get_filename_component(executable_path "${executable_path}" ABSOLUTE)
get_filename_component(symbols_path "${symbols_path}" ABSOLUTE)

if (NOT EXISTS "${executable_path}")
  message(FATAL_ERROR "InstallDebugSymbols: installed executable not found: ${executable_path}")
endif ()

if (TOYGINE_DEBUG_SYMBOLS_PLATFORM STREQUAL "Linux")
  file(REMOVE "${symbols_path}")
  execute_process(
    COMMAND "${TOYGINE_DEBUG_SYMBOLS_OBJCOPY}" --only-keep-debug "${executable_path}" "${symbols_path}"
    COMMAND_ERROR_IS_FATAL ANY)
  file(CHMOD "${symbols_path}" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
  execute_process(
    COMMAND "${TOYGINE_DEBUG_SYMBOLS_STRIP}" --strip-unneeded "${executable_path}"
    COMMAND_ERROR_IS_FATAL ANY)
  get_filename_component(executable_directory "${executable_path}" DIRECTORY)
  get_filename_component(symbols_name "${symbols_path}" NAME)
  execute_process(
    COMMAND "${TOYGINE_DEBUG_SYMBOLS_OBJCOPY}" "--add-gnu-debuglink=${symbols_name}" "${executable_path}"
    WORKING_DIRECTORY "${executable_directory}"
    COMMAND_ERROR_IS_FATAL ANY)
elseif (TOYGINE_DEBUG_SYMBOLS_PLATFORM STREQUAL "macOS")
  cmake_path(APPEND root "${TOYGINE_DEBUG_SYMBOLS_SIGN_TARGET}" OUTPUT_VARIABLE sign_path)
  get_filename_component(sign_path "${sign_path}" ABSOLUTE)
  file(REMOVE_RECURSE "${symbols_path}")
  execute_process(
    COMMAND "${TOYGINE_DEBUG_SYMBOLS_DSYMUTIL}" "${executable_path}" -o "${symbols_path}"
    COMMAND_ERROR_IS_FATAL ANY)
  execute_process(
    COMMAND "${TOYGINE_DEBUG_SYMBOLS_STRIP}" "${executable_path}"
    COMMAND_ERROR_IS_FATAL ANY)
  execute_process(
    COMMAND "${TOYGINE_DEBUG_SYMBOLS_CODESIGN}" --force --sign - "${sign_path}"
    COMMAND_ERROR_IS_FATAL ANY)
  execute_process(
    COMMAND "${TOYGINE_DEBUG_SYMBOLS_CODESIGN}" --verify --verbose=4 "${sign_path}"
    COMMAND_ERROR_IS_FATAL ANY)
else ()
  message(FATAL_ERROR "InstallDebugSymbols: unsupported platform '${TOYGINE_DEBUG_SYMBOLS_PLATFORM}'")
endif ()
