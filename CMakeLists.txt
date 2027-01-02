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

project(ToyGine2
  VERSION 26.26.0
  HOMEPAGE_URL https://github.com/ToymanInteractive/toygine2
  LANGUAGES C CXX)

set(TOYGINE_LIBRARY_NAME toygine)
set(TOYGINE_SOURCE_PATH ${CMAKE_CURRENT_SOURCE_DIR})

set(CMAKE_DEBUG_POSTFIX "-d")
set(CMAKE_RELWITHDEBINFO_POSTFIX "-rd")

# Disable automatic re-run of CMake when project files change (drops the ZERO_CHECK target on all generators)
set(CMAKE_SUPPRESS_REGENERATION TRUE)

# Enable projects folders
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Setup configuration types
set(CMAKE_CONFIGURATION_TYPES "Debug;RelWithDebInfo;Release" CACHE STRING "")

# Make default 'RelWithDebInfo' build
if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "RelWithDebInfo")
endif ()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty")

#-----------------------------------------------------------------------------------------------------------------------
# User-provided options
#-----------------------------------------------------------------------------------------------------------------------

include(ConfigureEngine)

if (PROJECT_IS_TOP_LEVEL)
  include(CMakeDependentOption)

  option(TOYGINE_BUILD_BENCHMARKS "Set when you want to build engine benchmarks" ON)
  option(TOYGINE_BUILD_DOCS "Set when you want to build engine documentation" OFF)
  cmake_dependent_option(TOYGINE_BUILD_EDITOR "Set when you want to build engine editor (desktop only)" ON
                         "TOYGINE_TARGET_PLATFORM_IS_DESKTOP" OFF)
  option(TOYGINE_BUILD_SAMPLES "Set when you want to build engine samples" ON)
  option(TOYGINE_BUILD_TESTS "Set when you want to build engine unit tests" ON)
  cmake_dependent_option(TOYGINE_TESTS_ENABLE_COVERAGE "Enable code coverage instrumentation for tests" OFF "TOYGINE_BUILD_TESTS" OFF)
endif ()

#-----------------------------------------------------------------------------------------------------------------------
# Compile and linking options
#-----------------------------------------------------------------------------------------------------------------------

include(ConfigureCompiler)

# The target's directory name under include/core/platforms/; tests/runner/platforms/ names the console runners the same way.
if (TOYGINE_TARGET_PLATFORM STREQUAL "Windows Desktop")
  set(TOYGINE_TARGET_PLATFORM_SLUG windows)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Linux Desktop")
  set(TOYGINE_TARGET_PLATFORM_SLUG linux)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "macOS Desktop")
  set(TOYGINE_TARGET_PLATFORM_SLUG macos)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Sega MD")
  set(TOYGINE_TARGET_PLATFORM_SLUG md)
  include(ConfigureMd)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo GBA")
  set(TOYGINE_TARGET_PLATFORM_SLUG gba)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo DS")
  set(TOYGINE_TARGET_PLATFORM_SLUG nds)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo 3DS")
  set(TOYGINE_TARGET_PLATFORM_SLUG 3ds)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Switch")
  set(TOYGINE_TARGET_PLATFORM_SLUG switch)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo 64")
  set(TOYGINE_TARGET_PLATFORM_SLUG n64)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo GameCube")
  set(TOYGINE_TARGET_PLATFORM_SLUG gamecube)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Wii")
  set(TOYGINE_TARGET_PLATFORM_SLUG wii)
elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Wii U")
  set(TOYGINE_TARGET_PLATFORM_SLUG wii_u)
else ()
  message(FATAL_ERROR "Unsupported TOYGINE_TARGET_PLATFORM: ${TOYGINE_TARGET_PLATFORM}")
endif ()

set(TOYGINE_TARGET_PLATFORM_CONFIG_HEADER
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core/platforms/platform_config_${TOYGINE_TARGET_PLATFORM_SLUG}.hpp)
if (NOT EXISTS ${TOYGINE_TARGET_PLATFORM_CONFIG_HEADER})
  message(FATAL_ERROR "Missing platform_config.hpp for ${TOYGINE_TARGET_PLATFORM}: ${TOYGINE_TARGET_PLATFORM_CONFIG_HEADER}")
endif ()

# Enable and copy compile commands file in fixed space for static analysis tools. The copy runs at build time
# because CMake writes compile_commands.json during the generate phase, after this script is processed.
# Only Makefile and Ninja generators export compile_commands.json; Xcode and Visual Studio ignore the variable.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if (CMAKE_GENERATOR MATCHES "Makefiles|Ninja")
  add_custom_target(copy_compile_commands ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${CMAKE_BINARY_DIR}/compile_commands.json
      ${CMAKE_BINARY_DIR}/../compile_commands.json
    VERBATIM)
endif ()

#-----------------------------------------------------------------------------------------------------------------------

set(SRC_APPLICATION_LIST )
set(HDR_APPLICATION_LIST
    include/application.hpp
    include/application/base_application.hpp
    include/application/version.hpp)
set(INL_APPLICATION_LIST
    include/application/base_application.inl
    include/application/version.inl)

#-----------------------------------------------------------------------------------------------------------------------

set(SRC_AUDIO_LIST )
set(HDR_AUDIO_LIST
    include/audio.hpp
    include/audio/volume_type.hpp)
set(INL_AUDIO_LIST )

#-----------------------------------------------------------------------------------------------------------------------

set(SRC_CORE_LIST
    src/core/detail/string_utils.cpp
    src/core/hashes.cpp
    src/core/log_isink.cpp)
set(HDR_CORE_LIST
    include/core.hpp
    include/core/aliases.hpp
    include/core/assertion.hpp
    include/core/bitwise_enum.hpp
    include/core/chrono_calendar_time.hpp
    include/core/chrono_duration.hpp
    include/core/chrono_steady_clock.hpp
    include/core/chrono_stopwatch.hpp
    include/core/chrono_system_clock.hpp
    include/core/chrono_time_stamp.hpp
    include/core/debug.hpp
    include/core/debug_stack_frame.hpp
    include/core/debug_stack_symbol.hpp
    include/core/detail/debug_utils.hpp
    include/core/detail/fixed_string_storage.hpp
    include/core/detail/format_arg.hpp
    include/core/detail/format_arg_type.hpp
    include/core/detail/format_context.hpp
    include/core/detail/format_fixed_sink.hpp
    include/core/detail/format_pattern.hpp
    include/core/detail/format_pattern_validation_error.hpp
    include/core/detail/format_placeholder_mode.hpp
    include/core/detail/format_string.hpp
    include/core/detail/format_to.hpp
    include/core/detail/log_sink_adapter.hpp
    include/core/detail/string_storage.hpp
    include/core/detail/string_utils.hpp
    include/core/detail/tracer_pid_parser.hpp
    include/core/detail/tracer_pid_status.hpp
    include/core/format.hpp
    include/core/format_custom.hpp
    include/core/log_backend.hpp
    include/core/log_isink.hpp
    include/core/log_level.hpp
    include/core/log_macros.hpp
    include/core/log_metadata.hpp
    include/core/log_record.hpp
    include/core/log_backend.hpp
    include/core/log_sink.hpp
    include/core/memory.hpp
    include/core/no_copy_move.hpp
    include/core/platform.hpp
    include/core/string_like.hpp
    include/core/string_view.hpp
    include/core/string.hpp)
set(INL_CORE_LIST
    include/core/bitwise_enum.inl
    include/core/chrono_calendar_time.inl
    include/core/chrono_stopwatch.inl
    include/core/chrono_time_stamp.inl
    include/core/log_backend.inl
    include/core/detail/debug_utils.inl
    include/core/detail/fixed_string_storage.inl
    include/core/detail/format_arg.inl
    include/core/detail/format_context.inl
    include/core/detail/format_fixed_sink.inl
    include/core/detail/format_pattern.inl
    include/core/detail/format_string.inl
    include/core/detail/format_to.inl
    include/core/detail/log_sink_adapter.inl
    include/core/detail/string_utils.inl
    include/core/detail/tracer_pid_parser.inl
    include/core/format.inl
    include/core/string_view.inl
    include/core/string.inl)

#-----------------------------------------------------------------------------------------------------------------------

set(SRC_NETWORK_LIST )
set(HDR_NETWORK_LIST
    include/network.hpp
    include/network/socket_flags.hpp
    include/network/socket_type.hpp)
set(INL_NETWORK_LIST )

#-----------------------------------------------------------------------------------------------------------------------

set(SRC_VIDEO_LIST )
set(HDR_VIDEO_LIST
    include/video.hpp
    include/video/color_32.hpp)
set(INL_VIDEO_LIST )

set(SRC_TERMINAL_LIST
    src/terminal/application.cpp
    src/terminal/font_tiles.cpp)
set(HDR_TERMINAL_LIST
    include/terminal.hpp
    include/terminal/application.hpp
    include/terminal/color.hpp
    include/terminal/detail/font_tiles.hpp
    include/terminal/detail/terminal.hpp
    include/terminal/detail/terminal_backend.hpp
    include/terminal/text_style.hpp
    include/terminal/tty.hpp)
set(INL_TERMINAL_LIST
    include/terminal/application.inl
    include/terminal/detail/terminal.inl)

#-----------------------------------------------------------------------------------------------------------------------

if (TOYGINE_TARGET_PLATFORM STREQUAL "Windows Desktop")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_windows.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_windows.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_windows.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Linux Desktop")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_posix.cpp
                            src/core/debug_linux.cpp
                            src/core/log_sink_posix.cpp)

  list(APPEND LIB_LIST ${CMAKE_DL_LIBS})

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_posix.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_posix.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "macOS Desktop")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_posix.cpp
                            src/core/debug_macos.cpp
                            src/core/log_sink_posix.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_posix.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_posix.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Sega MD")

  include(font8x8)

  list(APPEND PRIVATE_LIB_LIST font8x8::font8x8)

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_md.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_md.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_md.cpp
                                src/terminal/application_tty.cpp
                                src/terminal/terminal_md.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_md.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo GBA")

  include(agbabi)
  include(font8x8)

  list(APPEND PRIVATE_LIB_LIST agbabi::agbabi
                               font8x8::font8x8)

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_gba.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_gba.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_gba.cpp
                                src/terminal/application_tty.cpp
                                src/terminal/terminal_gba.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_gba.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo DS")

  include(font8x8)

  list(APPEND PRIVATE_LIB_LIST font8x8::font8x8)

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_nds.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_nds.cpp
                                src/terminal/application_tty.cpp
                                src/terminal/terminal_nds.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_stub.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo 3DS")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_3ds.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_3ds.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_3ds.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Switch")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_switch.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_switch.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_switch.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo 64")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_n64.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_stub.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_n64.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo GameCube")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_ogc.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_stub.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_ogc.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Wii")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_ogc.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_stub.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_ogc.cpp)

elseif (TOYGINE_TARGET_PLATFORM STREQUAL "Nintendo Wii U")

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_wii_u.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_wii_u.cpp)

  list(APPEND SRC_TERMINAL_LIST src/terminal/application_wii_u.cpp)

else ()

  list(APPEND SRC_CORE_LIST src/core/assertion_stub.cpp
                            src/core/chrono_stub.cpp
                            src/core/debug_stub.cpp
                            src/core/log_sink_stub.cpp)

  list(APPEND SRC_APPLICATION_LIST src/application/base_application_stub.cpp)

endif ()

#-----------------------------------------------------------------------------------------------------------------------

source_group("Application" FILES ${SRC_APPLICATION_LIST} ${HDR_APPLICATION_LIST} ${INL_APPLICATION_LIST})
source_group("Audio"       FILES ${SRC_AUDIO_LIST}       ${HDR_AUDIO_LIST}       ${INL_AUDIO_LIST})
source_group("Core"        FILES ${SRC_CORE_LIST}        ${HDR_CORE_LIST}        ${INL_CORE_LIST})
source_group("Network"     FILES ${SRC_NETWORK_LIST}     ${HDR_NETWORK_LIST}     ${INL_NETWORK_LIST})
source_group("Terminal"    FILES ${SRC_TERMINAL_LIST}    ${HDR_TERMINAL_LIST}    ${INL_TERMINAL_LIST})
source_group("Video"       FILES ${SRC_VIDEO_LIST}       ${HDR_VIDEO_LIST}       ${INL_VIDEO_LIST})

#-----------------------------------------------------------------------------------------------------------------------

list(APPEND SRC_LIST ${SRC_CORE_LIST} ${SRC_APPLICATION_LIST} ${SRC_AUDIO_LIST} ${SRC_NETWORK_LIST} ${SRC_TERMINAL_LIST} ${SRC_VIDEO_LIST})
list(APPEND HDR_LIST ${HDR_CORE_LIST} ${HDR_APPLICATION_LIST} ${HDR_AUDIO_LIST} ${HDR_NETWORK_LIST} ${HDR_TERMINAL_LIST} ${HDR_VIDEO_LIST} include/toygine.hpp include/core/platforms/platform_config.hpp ${TOYGINE_TARGET_PLATFORM_CONFIG_HEADER})
list(APPEND INL_LIST ${INL_CORE_LIST} ${INL_APPLICATION_LIST} ${INL_AUDIO_LIST} ${INL_NETWORK_LIST} ${INL_TERMINAL_LIST} ${INL_VIDEO_LIST})

set(LIB_LIST ${LIB_LIST})

add_library(${TOYGINE_LIBRARY_NAME} STATIC ${SRC_LIST} ${HDR_LIST} ${INL_LIST})

# The dispatcher platforms/platform_config.hpp selects the active target's values by its toolchain macro.
target_include_directories(${TOYGINE_LIBRARY_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_compile_features(${TOYGINE_LIBRARY_NAME} PUBLIC cxx_std_23)

if (PREPROCESSOR_DEFINITIONS)
  target_compile_definitions(${TOYGINE_LIBRARY_NAME} PRIVATE ${PREPROCESSOR_DEFINITIONS})
endif ()

target_link_libraries(${TOYGINE_LIBRARY_NAME} PUBLIC ${LIB_LIST} toygine::compile::defines toygine::compile::abi-optimizations
                                              PRIVATE ${PRIVATE_LIB_LIST} toygine::compile::warnings)

#-----------------------------------------------------------------------------------------------------------------------
# Benchmarks
#-----------------------------------------------------------------------------------------------------------------------

if (TOYGINE_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif ()

#-----------------------------------------------------------------------------------------------------------------------
# Documentation
#-----------------------------------------------------------------------------------------------------------------------

if (TOYGINE_BUILD_DOCS)
  add_subdirectory(docs)
endif ()


#-----------------------------------------------------------------------------------------------------------------------
# Editor
#-----------------------------------------------------------------------------------------------------------------------

if (TOYGINE_BUILD_EDITOR)
  add_subdirectory(editor)
endif ()

#-----------------------------------------------------------------------------------------------------------------------
# Samples
#-----------------------------------------------------------------------------------------------------------------------

if (TOYGINE_BUILD_SAMPLES)
  add_subdirectory(samples)
endif ()

#-----------------------------------------------------------------------------------------------------------------------
# Unit tests
#-----------------------------------------------------------------------------------------------------------------------

if (TOYGINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif ()

#-----------------------------------------------------------------------------------------------------------------------
# Installation
#-----------------------------------------------------------------------------------------------------------------------

# Only a top-level build installs. The engine exports no CMake package yet, so these rules exist to feed CPack (see
# Packaging below); a parent project embedding toygine keeps its own install layout untouched.
if (PROJECT_IS_TOP_LEVEL)
  install(TARGETS ${TOYGINE_LIBRARY_NAME} ARCHIVE DESTINATION lib COMPONENT library)

  # The GBA engine links the cart-RTC driver privately, which does not merge the archives: a consumer of the
  # installed libtoygine.a links libagbabi.a alongside it, so both ship in the same component.
  if (TARGET agbabi)
    install(TARGETS agbabi ARCHIVE DESTINATION lib COMPONENT library)
  endif ()

  install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
    DESTINATION include
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.inl")

  install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
    DESTINATION .
    COMPONENT license)
endif ()

#-----------------------------------------------------------------------------------------------------------------------
# Packaging
#-----------------------------------------------------------------------------------------------------------------------

# Packs what the build installed, one archive per component group. Group 'runtime' is everything a consumer needs: the
# library, its headers, the license, the sample executables and, where it is built, the editor. include(CPack) must stay
# last, after every install() rule, otherwise the component list it captures is incomplete.
if (PROJECT_IS_TOP_LEVEL)
  set(CPACK_GENERATOR "ZIP")
  set(CPACK_PACKAGE_NAME "${PROJECT_NAME}${PACKAGE_NAME_SUFFIX}")
  set(CPACK_PACKAGE_VENDOR "Toyman Interactive")
  set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
  set(CPACK_PACKAGE_HOMEPAGE_URL ${PROJECT_HOMEPAGE_URL})
  set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "ToyGine 2 static library, headers and samples")
  set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
  # Component install mode is what filters the archive down to CPACK_COMPONENTS_ALL: without it CPack packs every
  # install() rule in the build.
  set(CPACK_COMPONENTS_ALL headers library license samples)

  if (TOYGINE_BUILD_EDITOR)
    list(APPEND CPACK_COMPONENTS_ALL editor)
  endif ()

  set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
  set(CPACK_COMPONENTS_GROUPING ONE_PER_GROUP)

  # One group today, so one archive. Debug info stays inside it: library members carry DWARF in every configuration,
  # and Release installs strip Linux and macOS desktop applications and place their debug symbols beside them.
  set(CPACK_COMPONENT_EDITOR_GROUP runtime)
  set(CPACK_COMPONENT_HEADERS_GROUP runtime)
  set(CPACK_COMPONENT_LIBRARY_GROUP runtime)
  set(CPACK_COMPONENT_LICENSE_GROUP runtime)
  set(CPACK_COMPONENT_SAMPLES_GROUP runtime)

  # Component mode reads this one instead of CPACK_INCLUDE_TOPLEVEL_DIRECTORY, and defaults it off: unpacking would
  # spill include/, lib/ and LICENSE into the current directory.
  set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY ON)
  set(CPACK_VERBATIM_VARIABLES ON)

  # PACKAGE_FILE_NAME arrives from CI through the preset ($env{BUILD_FILE_NAME}) and carries the configuration and the
  # commit, for example 'linux-x64-a131ded'. Project name and version are prepended here because CI cannot read them
  # out of project(). Local builds get a descriptive name instead.
  if (PACKAGE_FILE_NAME)
    set(_base_name "${CPACK_PACKAGE_NAME}-${PROJECT_VERSION}-${PACKAGE_FILE_NAME}")
  else ()
    set(_base_name "${CPACK_PACKAGE_NAME}-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
  endif ()

  set(CPACK_PACKAGE_FILE_NAME "${_base_name}")

  # In ONE_PER_GROUP mode the archive name comes from this per-group variable, not from CPACK_PACKAGE_FILE_NAME, which
  # only names the directory inside every archive.
  set(CPACK_ARCHIVE_RUNTIME_FILE_NAME "${_base_name}")

  include(CPack)
endif ()
