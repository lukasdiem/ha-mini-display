# net: Wi-Fi (saved network, SNTP time, setup hotspot with captive portal).
# The text and DNS handling is platform-independent and unit tested on the host;
# the rest talks to ESP-IDF and only builds for the device.
set(HAMD_NET_PURE_SRCS
    src/portal_codec.cpp
    src/dns_reply.cpp)

if(ESP_PLATFORM)
  idf_component_register(
    SRCS ${HAMD_NET_PURE_SRCS} src/wifi.cpp src/portal_server.cpp
    INCLUDE_DIRS include
    PRIV_INCLUDE_DIRS src
    EMBED_TXTFILES web/portal.html
    REQUIRES core esp_wifi esp_netif esp_event esp_timer
    PRIV_REQUIRES esp_http_server nvs_flash lwip esp_hw_support)
else()
  add_library(hamd_net STATIC ${HAMD_NET_PURE_SRCS})
  target_include_directories(hamd_net PUBLIC include)
  target_link_libraries(hamd_net PRIVATE hamd_warnings)
endif()
