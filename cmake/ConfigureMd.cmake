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

# LTO hides symbols defined in hand-written assembly from the linker and splits the short branches between the
# assembly and its C helpers, so the overlay sources stay out of LTO while the SDK's Release build enables it.
set_source_files_properties(${PLATFORM_SRC_EXTERN_LIST} PROPERTIES COMPILE_OPTIONS "-fno-lto")

list(APPEND SRC_LIST ${PLATFORM_SRC_EXTERN_LIST})
list(APPEND HDR_LIST ${PLATFORM_HDR_EXTERN_LIST})

function(_md_strip_save_temps directory)
  get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
  foreach (target IN LISTS targets)
    get_target_property(link_options ${target} LINK_OPTIONS)
    if (link_options)
      list(REMOVE_ITEM link_options "-save-temps=obj")
      set_target_properties(${target} PROPERTIES LINK_OPTIONS "${link_options}")
    endif ()
  endforeach ()
  get_property(subdirectories DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
  foreach (subdirectory IN LISTS subdirectories)
    _md_strip_save_temps("${subdirectory}")
  endforeach ()
endfunction()

# ClownMDSDK adds -save-temps=obj to every executable link. Under LTO, parallel links of targets sharing
# libtoygine.a race on the archive's deterministic temporary files, so strip the flag once all targets exist.
cmake_language(DEFER CALL _md_strip_save_temps "${CMAKE_CURRENT_SOURCE_DIR}")
