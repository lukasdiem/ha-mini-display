# Host build: simulator and unit tests for the platform-independent firmware
# code (core, ui, apps, and the pure parts of net and zigbee). Uses the same sources as the device build.
cmake_minimum_required(VERSION 3.22)
project(hamd_host LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(HAMD_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
option(HAMD_SIM_SDL "Build the interactive SDL2 window (needs libsdl2-dev)" OFF)

# Same language rules as the device: no exceptions, no RTTI.
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions> $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)
if(HAMD_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

# Warnings for our own C++ only (not LVGL or generated fonts).
add_library(hamd_warnings INTERFACE)
target_compile_options(hamd_warnings INTERFACE
  $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion
  -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Wnull-dereference -Wformat=2 -Werror>)

# ---- Third-party, pinned by commit (tag noted)
include(FetchContent)
set(FETCHCONTENT_QUIET ON)

FetchContent_Declare(lvgl
  GIT_REPOSITORY https://github.com/lvgl/lvgl.git
  GIT_TAG c016f72d4c125098287be5e83c0f1abed4706ee5  # v9.4.0, keep in sync with firmware/main/idf_component.yml
  GIT_SHALLOW FALSE)
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/sim/lv_conf.h CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(lvgl)
# LVGL warnings are not ours to fix.
target_compile_options(lvgl PRIVATE -w)
target_compile_definitions(lvgl PUBLIC LV_LVGL_H_INCLUDE_SIMPLE)

FetchContent_Declare(doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG 1da23a3e8119ec5cce4f9388e91b065e20bf06f5  # v2.4.12
  GIT_SHALLOW FALSE)
FetchContent_MakeAvailable(doctest)

# ---- Firmware components (host flavour of their CMakeLists)
set(HAMD_FW ${CMAKE_CURRENT_SOURCE_DIR}/../firmware/components)
add_subdirectory(${HAMD_FW}/core ${CMAKE_BINARY_DIR}/fw/core)
add_subdirectory(${HAMD_FW}/ui ${CMAKE_BINARY_DIR}/fw/ui)
add_subdirectory(${HAMD_FW}/apps ${CMAKE_BINARY_DIR}/fw/apps)
add_subdirectory(${HAMD_FW}/net ${CMAKE_BINARY_DIR}/fw/net)
add_subdirectory(${HAMD_FW}/zigbee ${CMAKE_BINARY_DIR}/fw/zigbee)

add_subdirectory(sim)

enable_testing()
add_subdirectory(tests)
