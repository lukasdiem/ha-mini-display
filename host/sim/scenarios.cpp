#include "scenarios.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <string_view>

namespace hamd::sim {

LocalTime g_time{};
SimWifi g_wifi;

namespace {

// Wed 9 Dec 2026, 21:14:32: the time used in the UI spec mockups.
constexpr LocalTime kSpecTime{2026, 11, 9, 3, 21, 14, 32};

void base(StateStore& s) {
    g_time = kSpecTime;
    s.set(StateKey::TimeValid, 1);
    s.set(StateKey::TimeFormat, 0);
    s.set(StateKey::ClockFace, 0);
    s.set(StateKey::DefaultApp, 0);
    s.set(StateKey::AlertActive, 0);
    s.set(StateKey::WasherRemaining, kIdle);
    s.set(StateKey::DryerRemaining, kIdle);
    s.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Connected));
    s.set(StateKey::WifiSetup, static_cast<int32_t>(WifiSetup::Off));
    g_wifi.info = SetupInfo{};
}

template <std::size_t N>
void put(std::array<char, N>& dst, std::string_view src) {
    dst = {};
    std::memcpy(dst.data(), src.data(), std::min(src.size(), N - 1));
}

void setup(StateStore& s, WifiSetup step, std::string_view joining = "Home") {
    base(s);
    s.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Unconfigured));
    s.set(StateKey::WifiSetup, static_cast<int32_t>(step));
    put(g_wifi.info.hotspot, "HA-Display-7F3A");
    put(g_wifi.info.password, "k7m2-x9qa");
    put(g_wifi.info.qr, "WIFI:T:WPA;S:HA-Display-7F3A;P:k7m2-x9qa;;");
    put(g_wifi.info.joining, joining);
    g_wifi.info.secondsLeft = 298;
}

void clockStack(StateStore& s, int variant) {
    base(s);
    if (variant > 0) {
        // Every weekday x month combination, on the widest day number.
        const int v = variant - 1;
        g_time.weekday = v % 7;
        g_time.month = v / 7;
        g_time.day = 28;
    }
}

void clock12h(StateStore& s, int /*variant*/) {
    base(s);
    s.set(StateKey::TimeFormat, 1);
}

void clockWaiting(StateStore& s, int /*variant*/) {
    base(s);
    s.set(StateKey::TimeValid, 0);
}

void clockSetupHint(StateStore& s, int /*variant*/) {
    base(s);
    s.set(StateKey::TimeValid, 0);
    s.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Unconfigured));
}

void wifiOpen(StateStore& s, int /*variant*/) {
    setup(s, WifiSetup::Open);
}

void wifiFailed(StateStore& s, int /*variant*/) {
    setup(s, WifiSetup::Failed);
}

void wifiJoining(StateStore& s, int variant) {
    // Variant 1: the longest possible network name (32 bytes) without spaces.
    setup(s, WifiSetup::Joining, variant == 0 ? "Home" : "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW");
}

void wifiJoined(StateStore& s, int /*variant*/) {
    setup(s, WifiSetup::Joined);
}

constexpr std::array kScenarios{
    Scenario{"clock_stack", "clock", 1 + (7 * 12), clockStack},
    Scenario{"clock_stack_12h", "clock", 1, clock12h},
    Scenario{"clock_waiting", "clock", 1, clockWaiting},
    Scenario{"clock_setup_hint", "clock", 1, clockSetupHint},
    Scenario{"wifi_setup", "wifi", 1, wifiOpen},
    Scenario{"wifi_setup_failed", "wifi", 1, wifiFailed},
    Scenario{"wifi_joining", "wifi", 2, wifiJoining},
    Scenario{"wifi_joined", "wifi", 1, wifiJoined},
};

}  // namespace

std::span<const Scenario> scenarios() {
    return kScenarios;
}

}  // namespace hamd::sim
