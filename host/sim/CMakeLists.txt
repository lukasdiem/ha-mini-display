# Rendering and checking helpers, shared with the tests.
add_library(hamd_simlib STATIC fit_check.cpp png.cpp)
target_include_directories(hamd_simlib PUBLIC .)
target_link_libraries(hamd_simlib PUBLIC hamd_ui PRIVATE hamd_warnings)

add_executable(hamd-sim main.cpp scenarios.cpp)
target_link_libraries(hamd-sim PRIVATE hamd_simlib hamd_apps hamd_ui hamd_core hamd_warnings)

if(HAMD_SIM_SDL)
  find_package(SDL2 REQUIRED)
  target_compile_definitions(lvgl PUBLIC HAMD_SIM_SDL)
  target_link_libraries(lvgl PUBLIC SDL2::SDL2)
  target_compile_definitions(hamd-sim PRIVATE HAMD_SIM_SDL)
endif()
