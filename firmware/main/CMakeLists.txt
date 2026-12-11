idf_component_register(SRCS app_main.cpp dev_wifi_time.cpp
                       REQUIRES core ui apps board nvs_flash esp_timer
                       PRIV_REQUIRES esp_wifi esp_netif esp_event lwip)
