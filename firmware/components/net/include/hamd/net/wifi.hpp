#pragma once

// Wi-Fi on the device: the saved network, time over SNTP, and the setup
// hotspot with its captive portal. All Wi-Fi state changes run on the default
// event loop task, so the logic below needs no locks except for the strings
// the setup screen reads.

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "hamd/state_store.hpp"
#include "hamd/wifi_control.hpp"

namespace hamd::net {

struct Credentials {
    std::array<char, 33> ssid{};
    std::array<char, 65> pass{};
    std::array<char, 64> tz{};
};

// Why the network picked on the phone did not work; shown on the setup page.
enum class JoinError : uint8_t { None, Password, NotFound, Timeout, Other };

class PortalServer;

class Wifi final : public WifiControl {
public:
    explicit Wifi(StateStore& state);

    // Once, after nvs_flash_init(): reads the saved network and connects.
    esp_err_t start();

    // Wi-Fi and Zigbee share one radio. While Zigbee delivers the time, Wi-Fi
    // stays off (suspend); resume() brings it back as the time source.
    // Both return at once. The setup hotspot works either way.
    void suspend();
    void resume();

    // WifiControl, called from the UI task.
    void openSetup() override;
    void closeSetup() override;
    [[nodiscard]] SetupInfo setupInfo() const override;

    // Setup page (HTTP server task).
    void requestJoin(const Credentials& creds);
    [[nodiscard]] WifiSetup setupState() const;
    [[nodiscard]] JoinError joinError() const { return joinError_.load(); }
    [[nodiscard]] esp_netif_t* hotspotNetif() const { return ap_; }

private:
    static void onEvent(void* self, esp_event_base_t base, int32_t id, void* data);
    void handleWifi(int32_t id, void* data);
    void handleCommand(int32_t id, void* data);

    void doSuspend();
    void doResume();
    void doOpenSetup();
    void doCloseSetup();
    void doJoin(const Credentials& creds);
    void onConnected();
    void onDisconnected(uint8_t reason);
    void failJoin(JoinError error);
    void useNetwork(const Credentials& creds);
    void scheduleReconnect();
    void startSntp();
    void setSetup(WifiSetup s);
    void extendSetup(int64_t atLeastUs);

    bool load();
    void save() const;

    StateStore& state_;
    esp_netif_t* sta_ = nullptr;
    esp_netif_t* ap_ = nullptr;
    PortalServer* portal_ = nullptr;
    std::array<esp_timer_handle_t, 3> timers_{};  // setup deadline, join timeout, reconnect

    Credentials saved_{};
    bool haveSaved_ = false;
    Credentials pending_{};
    int joinTries_ = 0;
    int retries_ = 0;
    bool running_ = false;
    bool suspended_ = false;
    bool setupOpen_ = false;
    bool sntpStarted_ = false;

    std::atomic<JoinError> joinError_{JoinError::None};
    std::atomic<int64_t> setupDeadlineUs_{0};
    mutable std::mutex infoMutex_;
    SetupInfo info_{};
};

}  // namespace hamd::net
