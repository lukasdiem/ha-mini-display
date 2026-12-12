#include "scenarios.hpp"

#include "hamd/alerts.hpp"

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
    s.set(StateKey::AlertKind, static_cast<int32_t>(AlertKind::Generic));
    s.set(StateKey::AlertPower, kIdle);
    s.set(StateKey::AlertSnoozed, 0);
    s.set(StateKey::TimerStart, 0);
    s.set(StateKey::WindowsOpen, 0);
    s.set(StateKey::WindowRemindMin, 10);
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

void hood(StateStore& s, int32_t watts) {
    base(s);
    s.set(StateKey::AlertKind, static_cast<int32_t>(AlertKind::Hood));
    s.set(StateKey::AlertPower, watts);
    s.set(StateKey::AlertActive, 1);
}

void alertHood(StateStore& s, int variant) {
    hood(s, variant == 0 ? 412 : kIdle);  // variant 1: no power reading
}

void alertGeneric(StateStore& s, int /*variant*/) {
    base(s);
    s.set(StateKey::AlertActive, 1);
}

void alertBanner(StateStore& s, int /*variant*/) {
    hood(s, 412);
    s.dispatch();
    s.set(StateKey::AlertSnoozed, 1);
}

void alertCleared(StateStore& s, int /*variant*/) {
    hood(s, 412);
    s.dispatch();
    s.set(StateKey::AlertActive, 0);
}

void laundryBoth(StateStore& s, int variant) {
    base(s);
    // Start long runs first so the progress bars show progress.
    s.set(StateKey::WasherRemaining, 120);
    s.set(StateKey::DryerRemaining, 150);
    s.dispatch();
    // Variant 0 as in the spec; 1: widest numbers.
    s.set(StateKey::WasherRemaining, variant == 0 ? 42 : 59);
    s.set(StateKey::DryerRemaining, variant == 0 ? 75 : 1439);
}

void laundryWasher(StateStore& s, int /*variant*/) {
    base(s);
    s.set(StateKey::WasherRemaining, 42);
}

void laundryDone(StateStore& s, int variant) {
    base(s);
    const StateKey key = variant == 0 ? StateKey::WasherRemaining : StateKey::DryerRemaining;
    s.set(key, 3);
    s.dispatch();
    s.set(key, 0);
}

void clockStatus(StateStore& s, int variant) {
    base(s);
    s.set(StateKey::WasherRemaining, 42);
    s.set(StateKey::TimerStart, 12 * 60);
    if (variant == 1) {  // everything at once, widest values: wraps to two rows
        s.set(StateKey::DryerRemaining, 1439);
        s.set(StateKey::WindowsOpen, 12);
    }
}

void timerIdle(StateStore& s, int /*variant*/) {
    base(s);
}

void timerRunning(StateStore& s, int variant) {
    base(s);
    // Variant 1: the widest time.
    s.set(StateKey::TimerStart, variant == 0 ? 5 * 60 : (99 * 60) + 59);
}

void timerRinging(StateStore& s, int /*variant*/) {
    base(s);
    s.set(StateKey::TimerStart, 5 * 60);
}

void windowOpen(StateStore& s, int variant) {
    base(s);
    s.set(StateKey::WindowsOpen, variant == 0 ? 2 : 1);
}

constexpr uint32_t kMin = 60U * 1000U;

constexpr std::array kScenarios{
    Scenario{"clock_stack", "clock", 1 + (7 * 12), clockStack},
    Scenario{"clock_stack_12h", "clock", 1, clock12h},
    Scenario{"clock_waiting", "clock", 1, clockWaiting},
    Scenario{"clock_setup_hint", "clock", 1, clockSetupHint},
    Scenario{"wifi_setup", "wifi", 1, wifiOpen},
    Scenario{"wifi_setup_failed", "wifi", 1, wifiFailed},
    Scenario{"wifi_joining", "wifi", 2, wifiJoining},
    Scenario{"wifi_joined", "wifi", 1, wifiJoined},
    Scenario{"alert_hood", "alert", 2, alertHood},
    Scenario{"alert_generic", "alert", 1, alertGeneric},
    Scenario{"alert_banner", "clock", 1, alertBanner},
    Scenario{"alert_cleared", "clock", 1, alertCleared},
    Scenario{"laundry_both", "laundry", 2, laundryBoth},
    Scenario{"laundry_washer", "laundry", 1, laundryWasher},
    Scenario{"laundry_done", "laundry", 2, laundryDone},
    Scenario{"clock_status", "clock", 2, clockStatus, 13U * 1000U},
    Scenario{"timer_idle", "timer", 1, timerIdle},
    Scenario{"timer_running", "timer", 2, timerRunning, 72U * 1000U},
    Scenario{"timer_ringing", "timer", 1, timerRinging, (5 * kMin) + (42U * 1000U)},
    Scenario{"window_open", "window", 2, windowOpen, 4 * kMin},
    Scenario{"window_reminder", "window", 2, windowOpen, 12 * kMin},
};

}  // namespace

std::span<const Scenario> scenarios() {
    return kScenarios;
}

void reset(StateStore& state) {
    base(state);
}

}  // namespace hamd::sim
