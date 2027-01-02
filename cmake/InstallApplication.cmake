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

cmake_minimum_required(VERSION 3.27.0 FATAL_ERROR)

#[=======================================================================[.rst:
InstallApplication
------------------

Install an application in the form the target platform runs.

.. command:: install_application

  Add install rules for an executable target. Desktop platforms install the target itself; console platforms install
  the packaged file the platform toolchain produces next to it (``.gba``, ``.nds``, ``.dol`` and so on), under a name
  that ends with the build configuration's postfix.

  .. code-block:: cmake

    install_application(<target>
                        [DESTINATION <dir>]
                        [COMPONENT <component>])

  ``<target>``
    Executable target to install. Required, given positionally as the first argument.

  The options are:

  ``DESTINATION <dir>``
    Install directory relative to the install prefix (default ``bin``).

  ``COMPONENT <component>``
    Install component the rules belong to. Without it the rules fall into CMake's default component.

  ``TOYGINE_TARGET_PLATFORM`` selects the installed file. On console platforms it is
  ``<BINARY_DIR>/<OUTPUT_NAME><suffix>``, with ``OUTPUT_NAME`` falling back to the target name; the devkitPro
  packaging commands write to the same path. The caller still runs the packaging command (``gba_create_rom()`` and
  the like). The installed name is ``<OUTPUT_NAME>`` followed by ``CMAKE_DEBUG_POSTFIX`` in Debug and
  ``CMAKE_RELWITHDEBINFO_POSTFIX`` in RelWithDebInfo, with nothing added in Release, so a RelWithDebInfo ROM ships
  beside the Release one as ``<OUTPUT_NAME>-rd<suffix>``. A desktop target installs under its own file name, which
  already carries the postfix (see ``terminal_application()``).

  On Linux and macOS desktop platforms, a Release install also strips the installed executable and writes its debug
  info beside it in the same component: a ``.debug`` companion with a ``.gnu_debuglink`` section on Linux, or a
  ``.dSYM`` bundle on macOS, where the stripped executable is re-signed ad hoc. Static libraries keep their DWARF.
#]=======================================================================]
function(install_application target)
  cmake_parse_arguments(PARSE_ARGV 1 ARG
    "" "DESTINATION;COMPONENT" "")

  if (NOT TARGET ${target})
    message(FATAL_ERROR "install_application: '${target}' is not a target")
  endif ()
  if (ARG_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "install_application: unexpected arguments: ${ARG_UNPARSED_ARGUMENTS}")
  endif ()

  if (NOT DEFINED ARG_DESTINATION)
    set(ARG_DESTINATION bin)
  endif ()
  set(component_args )
  if (DEFINED ARG_COMPONENT)
    set(component_args COMPONENT ${ARG_COMPONENT})
  endif ()

  if (TOYGINE_TARGET_PLATFORM STREQUAL "Windows Desktop"
      OR TOYGINE_TARGET_PLATFORM STREQUAL "Linux Desktop"
      OR TOYGINE_TARGET_PLATFORM STREQUAL "macOS Desktop")
    if (TOYGINE_TARGET_PLATFORM STREQUAL "Linux Desktop")
      if (NOT CMAKE_OBJCOPY OR CMAKE_OBJCOPY MATCHES "-NOTFOUND$" OR NOT CMAKE_STRIP OR CMAKE_STRIP MATCHES "-NOTFOUND$")
        message(FATAL_ERROR "install_application: objcopy and strip are required to install debug symbols for '${target}'")
      endif ()

      set(debug_symbols_executable "${ARG_DESTINATION}/$<TARGET_FILE_NAME:${target}>")
      set(debug_symbols_file "${debug_symbols_executable}.debug")
    elseif (TOYGINE_TARGET_PLATFORM STREQUAL "macOS Desktop")
      find_program(TOYGINE_DEBUG_SYMBOLS_DSYMUTIL dsymutil REQUIRED)
      find_program(TOYGINE_DEBUG_SYMBOLS_CODESIGN codesign REQUIRED)
      if (NOT CMAKE_STRIP OR CMAKE_STRIP MATCHES "-NOTFOUND$")
        message(FATAL_ERROR "install_application: strip is required to install debug symbols for '${target}'")
      endif ()

      get_target_property(is_bundle ${target} MACOSX_BUNDLE)
      if (is_bundle)
        set(debug_symbols_executable "${ARG_DESTINATION}/$<TARGET_BUNDLE_DIR_NAME:${target}>/Contents/MacOS/$<TARGET_FILE_NAME:${target}>")
        set(debug_symbols_file "${ARG_DESTINATION}/$<TARGET_BUNDLE_DIR_NAME:${target}>.dSYM")
        set(debug_symbols_sign_target "${ARG_DESTINATION}/$<TARGET_BUNDLE_DIR_NAME:${target}>")
      else ()
        set(debug_symbols_executable "${ARG_DESTINATION}/$<TARGET_FILE_NAME:${target}>")
        set(debug_symbols_file "${debug_symbols_executable}.dSYM")
        set(debug_symbols_sign_target "${debug_symbols_executable}")
      endif ()
    endif ()

    # A stripped executable is newer than its build-tree source, so a repeated install would otherwise skip it
    # and extract its debug info from an already stripped binary. Removing it first makes install copy the fresh build.
    if (TOYGINE_TARGET_PLATFORM STREQUAL "Linux Desktop" OR TOYGINE_TARGET_PLATFORM STREQUAL "macOS Desktop")
      install(CODE "
  if (CMAKE_INSTALL_CONFIG_NAME STREQUAL \"Release\")
    set(root \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\")
    cmake_path(APPEND root \"${debug_symbols_executable}\" OUTPUT_VARIABLE executable_path)
    file(REMOVE \"\${executable_path}\")
  endif ()
" ${component_args})
    endif ()

    install(TARGETS ${target}
            RUNTIME DESTINATION ${ARG_DESTINATION} ${component_args}
            BUNDLE DESTINATION ${ARG_DESTINATION} ${component_args})

    if (TOYGINE_TARGET_PLATFORM STREQUAL "Linux Desktop")
      install(CODE "
  if (CMAKE_INSTALL_CONFIG_NAME STREQUAL \"Release\")
    set(TOYGINE_DEBUG_SYMBOLS_PLATFORM \"Linux\")
    set(TOYGINE_DEBUG_SYMBOLS_EXECUTABLE \"${debug_symbols_executable}\")
    set(TOYGINE_DEBUG_SYMBOLS_FILE \"${debug_symbols_file}\")
    set(TOYGINE_DEBUG_SYMBOLS_OBJCOPY \"${CMAKE_OBJCOPY}\")
    set(TOYGINE_DEBUG_SYMBOLS_STRIP \"${CMAKE_STRIP}\")
    include(\"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/InstallDebugSymbols.cmake\")
  endif ()
" ${component_args})
    elseif (TOYGINE_TARGET_PLATFORM STREQUAL "macOS Desktop")
      install(CODE "
  if (CMAKE_INSTALL_CONFIG_NAME STREQUAL \"Release\")
    set(TOYGINE_DEBUG_SYMBOLS_PLATFORM \"macOS\")
    set(TOYGINE_DEBUG_SYMBOLS_EXECUTABLE \"${debug_symbols_executable}\")
    set(TOYGINE_DEBUG_SYMBOLS_FILE \"${debug_symbols_file}\")
    set(TOYGINE_DEBUG_SYMBOLS_SIGN_TARGET \"${debug_symbols_sign_target}\")
    set(TOYGINE_DEBUG_SYMBOLS_DSYMUTIL \"${TOYGINE_DEBUG_SYMBOLS_DSYMUTIL}\")
    set(TOYGINE_DEBUG_SYMBOLS_STRIP \"${CMAKE_STRIP}\")
    set(TOYGINE_DEBUG_SYMBOLS_CODESIGN \"${TOYGINE_DEBUG_SYMBOLS_CODESIGN}\")
    include(\"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/InstallDebugSymbols.cmake\")
  endif ()
" ${component_args})
    endif ()

    return ()
  endif ()

  if (TOYGINE_TARGET_PLATFORM STREQUAL "Sega MD")
    set(suffix .bin)
  elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo GBA")
    set(suffix .gba)
  elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo DS")
    set(suffix .nds)
  elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo 3DS")
    set(suffix .3dsx)
  elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Switch")
    set(suffix .nro)
  elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo 64")
    set(suffix .z64)
  elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo GameCube" OR TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Wii")
    set(suffix .dol)
  elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Wii U")
    set(suffix .rpx)
  else ()
    message(FATAL_ERROR "install_application: no install rule for platform '${TOYGINE_TARGET_PLATFORM}'")
  endif ()

  get_target_property(binary_dir ${target} BINARY_DIR)
  get_target_property(output_name ${target} OUTPUT_NAME)
  if (NOT output_name OR output_name MATCHES "-NOTFOUND$")
    get_target_property(runtime_output_name ${target} RUNTIME_OUTPUT_NAME)
    if (runtime_output_name AND NOT runtime_output_name MATCHES "-NOTFOUND$")
      set(output_name ${runtime_output_name})
    else ()
      set(output_name ${target})
    endif ()
  endif ()

  # The toolchains name a console ROM after the target, so the configuration postfix joins the name at install time.
  set(config_postfix "$<$<CONFIG:Debug>:${CMAKE_DEBUG_POSTFIX}>")
  string(APPEND config_postfix "$<$<CONFIG:RelWithDebInfo>:${CMAKE_RELWITHDEBINFO_POSTFIX}>")

  install(FILES "${binary_dir}/${output_name}${suffix}"
          DESTINATION ${ARG_DESTINATION}
          RENAME "${output_name}${config_postfix}${suffix}"
          ${component_args})
endfunction()
