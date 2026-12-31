# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.20)
project(layouts LANGUAGES CXX)
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Use website/native/build.sh")
endif()
get_filename_component(ROOT "../.." ABSOLUTE)
set(KIT "${ROOT}/.deps/hui")
set(ASSETS "${KIT}/assets")
set(UI "${ROOT}/ps5/ui")
include(${CMAKE_BINARY_DIR}/catalogue.cmake)

file(GLOB_RECURSE runtime CONFIGURE_DEPENDS
  ${KIT}/src/ui/*.cpp ${KIT}/src/demo/*.cpp ${KIT}/src/concepts/*.cpp)
list(FILTER runtime EXCLUDE REGEX "/concepts/registry[.]cpp$")
file(GLOB graphics CONFIGURE_DEPENDS ${KIT}/src/gfx/*.cpp)
add_executable(layouts browser.cpp ${design_sources} ${runtime} ${graphics}
  ${KIT}/src/app/shell.cpp ${KIT}/src/app/shell_render.cpp ${KIT}/src/app/tour.cpp
  ${KIT}/src/core/input.cpp ${KIT}/src/core/settings.cpp ${KIT}/src/core/save_file.cpp
  ${KIT}/src/audio/cues.cpp ${KIT}/src/audio/mixer.cpp ${KIT}/src/audio/wav.cpp)
target_include_directories(layouts PRIVATE . ${CMAKE_BINARY_DIR} ${KIT}/src ${UI})
target_compile_features(layouts PRIVATE cxx_std_20)
target_compile_options(layouts PRIVATE -O2)
target_link_options(layouts PRIVATE -O2 --no-entry -sMODULARIZE -sENVIRONMENT=web
  -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sGL_EXPLICIT_UNIFORM_LOCATION=1
  -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=1048576 -sEXPORTED_RUNTIME_METHODS=HEAP16,FS
  "SHELL:--preload-file '${ASSETS}/fonts@/fonts'"
  "SHELL:--preload-file '${ASSETS}/audio/sfx@/sfx'")
set_target_properties(layouts PROPERTIES SUFFIX ".mjs" LINK_DEPENDS "${KIT}/.revision")
