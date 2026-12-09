# core: platform-independent state and time. No ESP-IDF or LVGL headers here,
# so the same code builds for the device and for host tests/simulator.
set(HAMD_CORE_SRCS
    src/state_store.cpp
    src/time_source.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${HAMD_CORE_SRCS} INCLUDE_DIRS include)
else()
  add_library(hamd_core STATIC ${HAMD_CORE_SRCS})
  target_include_directories(hamd_core PUBLIC include)
  target_link_libraries(hamd_core PRIVATE hamd_warnings)
endif()
