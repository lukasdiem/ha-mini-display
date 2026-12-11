# zigbee: router towards Home Assistant (ZHA). The attribute table and time
# conversions are platform-independent and unit tested on the host; the stack
# glue (zigbee.cpp) only builds for the device.
set(HAMD_ZIGBEE_PURE_SRCS
    src/attributes.cpp
    src/zcl_time.cpp)

if(ESP_PLATFORM)
  idf_component_register(
    SRCS ${HAMD_ZIGBEE_PURE_SRCS} src/zigbee.cpp
    INCLUDE_DIRS include
    REQUIRES core esp_timer
    PRIV_REQUIRES espressif__esp-zigbee-lib freertos)
else()
  add_library(hamd_zigbee STATIC ${HAMD_ZIGBEE_PURE_SRCS})
  target_include_directories(hamd_zigbee PUBLIC include)
  target_link_libraries(hamd_zigbee PUBLIC hamd_core PRIVATE hamd_warnings)
endif()
