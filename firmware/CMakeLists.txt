cmake_minimum_required(VERSION 3.22)

# C++20 for all our components (ESP-IDF's default is newer; we pin the standard).
set(HAMD_CXX_STD "-std=gnu++20")

# Firmware version: version.txt (set by the release workflow from the tag),
# else `git describe`, which ESP-IDF does by default.
if(EXISTS ${CMAKE_CURRENT_LIST_DIR}/version.txt)
  file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/version.txt PROJECT_VER LIMIT_COUNT 1)
endif()

# Optional, git-ignored developer settings (e.g. Wi-Fi for testing the clock):
# copy sdkconfig.dev.example to sdkconfig.dev. Never used when the caller passes
# its own SDKCONFIG_DEFAULTS, as the release build does.
if(NOT DEFINED SDKCONFIG_DEFAULTS AND EXISTS ${CMAKE_CURRENT_LIST_DIR}/sdkconfig.dev)
  set(SDKCONFIG_DEFAULTS "sdkconfig.defaults;sdkconfig.dev")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(CXX_COMPILE_OPTIONS "${HAMD_CXX_STD}" APPEND)
project(ha-mini-display)
