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

if (APPLE)
  # CAMetalLayer / MoltenVK need a modern deployment target; bump if you raise the Vulkan floor.
  if (NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
  endif ()
endif ()

include(ckdl)
include(InstallApplication)

if (APPLE)
  # Declares the Vulkan::Headers target over the vendored headers in thirdparty/vulkan.
  include(vulkan)

  # Declares the volk target and the volk::volk alias over the vendored sources in thirdparty/volk, built against the
  # Vulkan::Headers above, so no Vulkan SDK on the build machine is needed or used.
  include(volk)

  # volk and every consumer must agree on the platform surface so vkCreateMetalSurfaceEXT is loaded.
  target_compile_definitions(volk PUBLIC VK_USE_PLATFORM_METAL_EXT)

  add_executable(editor MACOSX_BUNDLE
    src/main.cpp
    src/main_menu.mm
    src/window.mm
    src/vulkan_context.cpp
  )

  # CMake ignores <CONFIG>_POSTFIX on app bundles, so the per-configuration output names carry the libraries' postfix
  set_target_properties(editor PROPERTIES OUTPUT_NAME_DEBUG "editor${CMAKE_DEBUG_POSTFIX}"
                                          OUTPUT_NAME_RELWITHDEBINFO "editor${CMAKE_RELWITHDEBINFO_POSTFIX}")

  # The window and menu backends are Objective-C++; ARC keeps the Cocoa object lifetimes correct.
  set_source_files_properties(src/main_menu.mm src/window.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")

  target_link_libraries(editor PRIVATE
    toygine::compile::defines
    toygine::compile::warnings
    toygine::compile::abi-optimizations
    toygine::compile::applications
    volk::volk
    Vulkan::Headers
    "-framework Cocoa"
    "-framework QuartzCore"
    "-framework Metal"
  )

  # The bundle is the whole artifact: everything the editor needs is inside it. Its component joins the runtime
  # group in the root CMakeLists, so it ships in the same archive as the library and the samples.
  install_application(editor COMPONENT editor)
endif ()

#-----------------------------------------------------------------------------------------------------------------------
# Unit tests
#-----------------------------------------------------------------------------------------------------------------------

if (TOYGINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif ()
