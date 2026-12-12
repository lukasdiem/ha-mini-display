#include "hamd/state_store.hpp"

namespace hamd {

namespace {
constexpr std::array<int32_t, kStateKeyCount> kDefaults = {
    0,      // TimeValid
    0,      // Language: en
    0,      // TimeFormat: 24 h
    0,      // ClockFace: Stack
    0,      // DefaultApp: clock
    70,     // Brightness
    0,      // AlertActive
    0,      // AlertKind
    kIdle,  // WasherRemaining
    kIdle,  // DryerRemaining
    1,      // WifiStatus: Connecting until the saved settings are read
    0,      // WifiSetup: Off
    kIdle,  // AlertPower: unknown
    0,      // AlertSnoozed
    0,      // ZigbeeStatus: Starting
    kIdle,  // TimerStart: nothing requested
    0,      // WindowsOpen
    10,     // WindowRemindMin
    kIdle,  // TimerLeft: no timer
};
}  // namespace

StateStore::StateStore() {
    for (std::size_t i = 0; i < kStateKeyCount; ++i) {
        values_[i].store(kDefaults[i], std::memory_order_relaxed);
    }
}

void StateStore::set(StateKey key, int32_t value) {
    const auto idx = static_cast<std::size_t>(key);
    if (idx >= kStateKeyCount) {
        return;
    }
    const int32_t old = values_[idx].exchange(value, std::memory_order_acq_rel);
    if (old != value) {
        dirty_.fetch_or(1U << idx, std::memory_order_acq_rel);
    }
}

int32_t StateStore::get(StateKey key) const {
    const auto idx = static_cast<std::size_t>(key);
    if (idx >= kStateKeyCount) {
        return 0;
    }
    return values_[idx].load(std::memory_order_acquire);
}

bool StateStore::subscribe(Listener listener, void* ctx) {
    if (listener == nullptr || listenerCount_ >= kMaxListeners) {
        return false;
    }
    listeners_[listenerCount_++] = {listener, ctx};
    return true;
}

std::size_t StateStore::dispatch() {
    const uint32_t changed = dirty_.exchange(0, std::memory_order_acq_rel);
    std::size_t count = 0;
    for (std::size_t i = 0; i < kStateKeyCount; ++i) {
        if ((changed & (1U << i)) == 0) {
            continue;
        }
        ++count;
        for (std::size_t l = 0; l < listenerCount_; ++l) {
            listeners_[l].fn(listeners_[l].ctx, static_cast<StateKey>(i));
        }
    }
    return count;
}

}  // namespace hamd
