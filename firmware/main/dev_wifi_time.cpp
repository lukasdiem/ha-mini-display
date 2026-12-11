#include "dev_wifi_time.hpp"

#include "sdkconfig.h"

#if CONFIG_HAMD_DEV_WIFI_TIME

#include <cstdlib>
#include <cstring>
#include <ctime>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_wifi.h"

namespace hamd::dev {

namespace {

constexpr const char* kTag = "dev-wifi-time";
StateStore* g_state = nullptr;

void onWifiEvent(void* /*arg*/, esp_event_base_t /*base*/, int32_t id, void* /*data*/) {
    if (id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(kTag, "Wi-Fi disconnected, retrying");
        esp_wifi_connect();
    }
}

void onIpEvent(void* /*arg*/, esp_event_base_t /*base*/, int32_t /*id*/, void* /*data*/) {
    ESP_LOGI(kTag, "Wi-Fi connected, waiting for NTP");
}

void onTimeSync(struct timeval* /*tv*/) {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    ESP_LOGI(kTag, "time synced: %04d-%02d-%02d %02d:%02d", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
             local.tm_hour, local.tm_min);
    if (g_state != nullptr) {
        g_state->set(StateKey::TimeValid, 1);
    }
}

}  // namespace

void startWifiTime(StateStore& state) {
    g_state = &state;
    setenv("TZ", CONFIG_HAMD_DEV_TZ, 1);
    tzset();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, onWifiEvent, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onIpEvent, nullptr));

    wifi_config_t cfg{};
    std::strncpy(reinterpret_cast<char*>(cfg.sta.ssid), CONFIG_HAMD_DEV_WIFI_SSID, sizeof(cfg.sta.ssid) - 1);
    std::strncpy(reinterpret_cast<char*>(cfg.sta.password), CONFIG_HAMD_DEV_WIFI_PASSWORD,
                 sizeof(cfg.sta.password) - 1);
    cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_connect();

    esp_sntp_config_t sntp = ESP_NETIF_SNTP_DEFAULT_CONFIG(CONFIG_HAMD_DEV_NTP_SERVER);
    sntp.sync_cb = onTimeSync;
    ESP_ERROR_CHECK(esp_netif_sntp_init(&sntp));
    ESP_LOGW(kTag, "developer Wi-Fi time enabled (SSID \"%s\")", CONFIG_HAMD_DEV_WIFI_SSID);
}

}  // namespace hamd::dev

#else

namespace hamd::dev {
void startWifiTime(StateStore& /*state*/) {}
}  // namespace hamd::dev

#endif
