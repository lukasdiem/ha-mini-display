# apps: the product's screens. Built on ui/ and core/ only.
set(HAMD_APPS_SRCS
    src/registry.cpp
    src/clock/clock_app.cpp
    src/clock/stack_face.cpp
    src/wifi/wifi_setup_app.cpp
    src/alert/alert_app.cpp
    src/laundry/laundry_app.cpp
    src/timer/kitchen_timer.cpp
    src/timer/timer_app.cpp
    src/window/window_app.cpp
    src/window/window_watch.cpp
    src/common/layout.cpp
    src/common/icons.cpp
    src/common/time_text.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${HAMD_APPS_SRCS} INCLUDE_DIRS include PRIV_INCLUDE_DIRS src REQUIRES ui core)
else()
  add_library(hamd_apps STATIC ${HAMD_APPS_SRCS})
  target_include_directories(hamd_apps PUBLIC include PRIVATE src)
  target_link_libraries(hamd_apps PUBLIC hamd_ui PRIVATE hamd_warnings)
endif()
