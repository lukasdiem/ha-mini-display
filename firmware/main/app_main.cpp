// Firmware entry point: brings up the board, the UI, Wi-Fi and Zigbee, and
// wires them together. Power management and OTA plug in here in later steps.

#include "esp_log.h"
#include "hamd/app_manager.hpp"
#include "hamd/apps/registry.hpp"
#include "hamd/board.hpp"
#include "hamd/net/wifi.hpp"
#include "hamd/state_store.hpp"
#include "hamd/zigbee/zigbee.hpp"
#include "nvs_flash.h"

namespace {

constexpr const char* kTag = "main";
constexpr uint32_t kDispatchMs = 50;  // how often state changes reach the UI

hamd::StateStore g_state;
hamd::AppManager g_apps(g_state);
hamd::net::Wifi g_wifi(g_state);
hamd::zigbee::Zigbee g_zigbee(g_state);

void initNvs() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void dispatchState(lv_timer_t* /*timer*/) {
    g_state.dispatch();
}

// Settings that act on hardware rather than on a screen.
void onState(void* /*ctx*/, hamd::StateKey key) {
    if (key == hamd::StateKey::Brightness) {
        hamd::board::setBacklight(static_cast<uint8_t>(g_state.get(hamd::StateKey::Brightness)));
    }
}

// Wi-Fi and Zigbee share the radio: Wi-Fi stays off while Zigbee has the time,
// and comes back as the time source if Zigbee goes quiet.
void onZigbeeTime(void* /*ctx*/) {
    g_wifi.suspend();
}
void onZigbeeTimeStale(void* /*ctx*/) {
    g_wifi.resume();
}

// Long-press anywhere: Wi-Fi setup by phone (becomes the settings menu later).
void onLongPress(void* /*ctx*/) {
    g_wifi.openSetup();
}

}  // namespace

extern "C" void app_main() {
    initNvs();
    ESP_ERROR_CHECK(hamd::board::init());

    {
        const hamd::board::LvglLock lock;
        hamd::apps::registerAll(g_apps, g_state, g_wifi);
        g_apps.setOnLongPress(onLongPress, nullptr);
        g_state.subscribe(onState, nullptr);
        g_apps.start();
        lv_timer_create(dispatchState, kDispatchMs, nullptr);
    }

    hamd::board::setBacklight(static_cast<uint8_t>(g_state.get(hamd::StateKey::Brightness)));
    ESP_ERROR_CHECK(g_wifi.start());
    g_zigbee.setTimeCallbacks(onZigbeeTime, onZigbeeTimeStale, nullptr);
    ESP_ERROR_CHECK(g_zigbee.start());
    ESP_LOGI(kTag, "ha-mini-display running");
}
