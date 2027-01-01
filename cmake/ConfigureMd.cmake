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

# Overlay over the installed ClownMDSDK: a file under thirdparty/clownmdsdk wins over the SDK's own copy. The
# include directory goes ahead of every toolchain include path, so <string.h> and <cstring> resolve here,
# and each source is compiled into the engine, so its definitions are linked before libc.a is searched.
# Both lists are globbed, so dropping a file into the overlay needs no change to this file.
set(CLOWNMDSDK_OVERLAY_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/clownmdsdk)

file(GLOB_RECURSE PLATFORM_SRC_EXTERN_LIST CONFIGURE_DEPENDS
    ${CLOWNMDSDK_OVERLAY_DIR}/src/*.c
    ${CLOWNMDSDK_OVERLAY_DIR}/src/*.cpp)
file(GLOB_RECURSE PLATFORM_HDR_EXTERN_LIST CONFIGURE_DEPENDS
    ${CLOWNMDSDK_OVERLAY_DIR}/include/*)

source_group("Platform\\Extern"      FILES ${PLATFORM_SRC_EXTERN_LIST}      ${PLATFORM_HDR_EXTERN_LIST})

include_directories(BEFORE ${CLOWNMDSDK_OVERLAY_DIR}/include)

list(APPEND SRC_LIST ${PLATFORM_SRC_EXTERN_LIST})
list(APPEND HDR_LIST ${PLATFORM_HDR_EXTERN_LIST})

#[=======================================================================[.rst:
md_create_rom
-------------

Separate a Sega MD build into a raw ROM and an ELF companion.

.. command:: md_create_rom

  Link the target as an ELF, then convert that ELF to the raw cartridge image over ``.bin``, leaving the ELF beside
  it as ``.elf`` for offline symbolization.

  .. code-block:: cmake

    md_create_rom(<target>)
#]=======================================================================]
function(md_create_rom target)
  find_program(TOYGINE_M68K_OBJCOPY m68k-elf-objcopy PATHS ${CLOWNMDSDK_ROOT}/bin NO_DEFAULT_PATH REQUIRED)

  # The upstream cartridge.ld discards the sections crtbegin.o references, which an ELF link must resolve, so the
  # SDK's script is swapped for the overlay one, which keeps them out of the raw image while resolving the links.
  set(sdkScript "-T${CLOWNMDSDK_ROOT}/cartridge.ld")
  get_target_property(linkOptions ${target} LINK_OPTIONS)
  list(FIND linkOptions "${sdkScript}" sdkScriptIndex)
  if (sdkScriptIndex EQUAL -1)
    message(FATAL_ERROR "md_create_rom: ${target} carries no ${sdkScript}; check the ClownMDSDK add_executable()")
  endif ()
  list(REMOVE_AT linkOptions ${sdkScriptIndex})
  list(APPEND linkOptions "-T${CLOWNMDSDK_OVERLAY_DIR}/cartridge.ld")
  set_property(TARGET ${target} PROPERTY LINK_OPTIONS "${linkOptions}")

  # The script pins OUTPUT_FORMAT(binary); this flips the same link to ELF so symtab and DWARF survive into .elf.
  # The ELF segment permissions are metadata: a cartridge ROM is inherently RWX, so the new link warning is noise.
  target_link_options(${target} PRIVATE "LINKER:--oformat=elf32-m68k" "LINKER:--no-warn-rwx-segments")

  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${target}>"
                                     "$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_BASE_NAME:${target}>.elf"
    COMMAND ${TOYGINE_M68K_OBJCOPY} -O binary "$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_BASE_NAME:${target}>.elf"
            "$<TARGET_FILE:${target}>"
    COMMENT "Converting $<TARGET_FILE_BASE_NAME:${target}> to a raw ROM beside its ELF companion"
    VERBATIM
  )
endfunction()
