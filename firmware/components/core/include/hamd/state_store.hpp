#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace hamd {

// Every value the UI can react to. Values are plain int32 so the store is
// lock-free and easy to feed from the Zigbee task. Append new keys at the end.
enum class StateKey : uint8_t {
    TimeValid,        // 0/1: wall clock has been synced
    Language,         // i18n::Lang
    TimeFormat,       // 0 = 24 h, 1 = 12 h
    ClockFace,        // index into the clock app's faces
    DefaultApp,       // index into the app registry
    Brightness,       // backlight percent 0..100
    AlertActive,      // 0/1
    AlertKind,        // AlertKind enum (alerts.hpp)
    WasherRemaining,  // minutes, kIdle when off
    DryerRemaining,   // minutes, kIdle when off
    WifiStatus,       // WifiStatus enum (wifi_control.hpp)
    WifiSetup,        // WifiSetup enum (wifi_control.hpp)
    AlertPower,       // watts reported with the alert, kIdle when unknown
    AlertSnoozed,     // 0/1: alert hidden for a while (set by the alert app)
    ZigbeeStatus,     // ZigbeeStatus enum (zigbee_status.hpp)
    TimerStart,       // seconds: HA starts the kitchen timer (0 stops it); kIdle once taken
    WindowsOpen,      // number of open windows reported by HA
    WindowRemindMin,  // minutes a window may stay open before the reminder
    TimerLeft,        // seconds left on the kitchen timer, kIdle when not set (set by the timer app)
    Count
};

inline constexpr std::size_t kStateKeyCount = static_cast<std::size_t>(StateKey::Count);
inline constexpr int32_t kIdle = 0xFFFF;

// Typed key/value store with change notification.
//
// Threading: set() and get() may be called from any task. Listeners are only
// ever called from dispatch(), which the UI task calls periodically while it
// holds the LVGL lock. That keeps all LVGL calls on one task.
class StateStore {
public:
    using Listener = void (*)(void* ctx, StateKey key);
    static constexpr std::size_t kMaxListeners = 4;

    StateStore();

    // Stores the value and marks the key as changed if it differs.
    void set(StateKey key, int32_t value);
    [[nodiscard]] int32_t get(StateKey key) const;

    // Register at startup, before the first dispatch(). Returns false when full.
    bool subscribe(Listener listener, void* ctx);

    // Notifies listeners about every key changed since the last call.
    // Returns the number of changed keys.
    std::size_t dispatch();

private:
    struct Subscription {
        Listener fn = nullptr;
        void* ctx = nullptr;
    };

    std::array<std::atomic<int32_t>, kStateKeyCount> values_;
    std::atomic<uint32_t> dirty_{0};
    std::array<Subscription, kMaxListeners> listeners_{};
    std::size_t listenerCount_ = 0;

    static_assert(kStateKeyCount <= 32, "dirty_ bitmask holds 32 keys");
};

}  // namespace hamd
