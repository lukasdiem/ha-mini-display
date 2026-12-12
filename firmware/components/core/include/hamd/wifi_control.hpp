#pragma once

#include <array>
#include <cstdint>

namespace hamd {

// StateKey::WifiStatus: the saved network.
enum class WifiStatus : uint8_t {
    Unconfigured,  // nothing saved yet
    Connecting,
    Connected,
    Offline,  // saved, but not reachable right now (retrying)
    Standby,  // saved, switched off while Zigbee provides the time
};

// StateKey::WifiSetup: the setup hotspot (captive portal).
enum class WifiSetup : uint8_t {
    Off,
    Open,     // hotspot up, waiting for the phone
    Joining,  // testing the network picked on the phone
    Joined,   // saved; the hotspot closes by itself shortly
    Failed,   // the network did not accept the password (or was not found)
};

// What the setup screen shows. Plain NUL-terminated strings.
struct SetupInfo {
    std::array<char, 33> hotspot{};   // "HA-Display-7F3A"
    std::array<char, 16> password{};  // "abcd-efgh"
    std::array<char, 33> joining{};   // network picked on the phone
    std::array<char, 96> qr{};        // Wi-Fi QR code text for joining the hotspot
    uint32_t secondsLeft = 0;         // until the hotspot closes
};

// The UI's handle on Wi-Fi. The device implementation lives in components/net;
// status changes arrive through StateStore like everything else.
class WifiControl {
public:
    WifiControl() = default;
    virtual ~WifiControl() = default;
    WifiControl(const WifiControl&) = delete;
    WifiControl& operator=(const WifiControl&) = delete;
    WifiControl(WifiControl&&) = delete;
    WifiControl& operator=(WifiControl&&) = delete;

    // Both return at once; the work happens on the Wi-Fi task.
    virtual void openSetup() = 0;
    virtual void closeSetup() = 0;
    [[nodiscard]] virtual SetupInfo setupInfo() const = 0;
};

}  // namespace hamd
