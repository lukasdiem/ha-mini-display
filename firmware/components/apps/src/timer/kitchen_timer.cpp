#include "timer/kitchen_timer.hpp"

#include <algorithm>

namespace hamd::apps {

namespace {
constexpr uint32_t kMsPerSecond = 1000;

// Tick differences that survive the 32-bit wrap.
int32_t since(uint32_t now, uint32_t then) {
    return static_cast<int32_t>(now - then);
}
}  // namespace

int32_t KitchenTimer::clamp(int32_t seconds) {
    return std::clamp<int32_t>(seconds, 0, kMaxSeconds);
}

KitchenTimer::Phase KitchenTimer::phase(uint32_t now) const {
    if (phase_ == Phase::Running && since(now, endTick_) >= 0) {
        return since(now, endTick_) < static_cast<int32_t>(kRingMs) ? Phase::Ringing : Phase::Setting;
    }
    return phase_;
}

int32_t KitchenTimer::secondsLeft(uint32_t now) const {
    switch (phase(now)) {
        case Phase::Running: {
            const int32_t ms = since(endTick_, now);
            return (ms + static_cast<int32_t>(kMsPerSecond) - 1) / static_cast<int32_t>(kMsPerSecond);
        }
        case Phase::Paused:
            return (leftMs_ + static_cast<int32_t>(kMsPerSecond) - 1) / static_cast<int32_t>(kMsPerSecond);
        case Phase::Ringing:
            return 0;
        case Phase::Setting:
            break;
    }
    return duration_;
}

int32_t KitchenTimer::permilleLeft(uint32_t now) const {
    if (runTotalMs_ == 0) {
        return 1000;
    }
    int32_t leftMs = 0;
    switch (phase(now)) {
        case Phase::Running:
            leftMs = since(endTick_, now);
            break;
        case Phase::Paused:
            leftMs = leftMs_;
            break;
        case Phase::Ringing:
            return 0;
        case Phase::Setting:
            return 1000;
    }
    return static_cast<int32_t>((static_cast<int64_t>(leftMs) * 1000) / runTotalMs_);
}

uint32_t KitchenTimer::ringingMs(uint32_t now) const {
    return phase(now) == Phase::Ringing ? static_cast<uint32_t>(since(now, endTick_)) : 0;
}

void KitchenTimer::add(int32_t seconds, uint32_t now) {
    switch (phase(now)) {
        case Phase::Setting:
            phase_ = Phase::Setting;
            duration_ = clamp(duration_ + seconds);
            break;
        case Phase::Running: {
            const int32_t leftMs = since(endTick_, now);
            const int32_t newLeftMs = std::min<int32_t>(leftMs + (seconds * 1000), kMaxSeconds * 1000);
            endTick_ = now + static_cast<uint32_t>(newLeftMs);
            runTotalMs_ += static_cast<uint32_t>(std::max<int32_t>(newLeftMs - leftMs, 0));
            break;
        }
        case Phase::Paused: {
            const int32_t newLeftMs = std::min<int32_t>(leftMs_ + (seconds * 1000), kMaxSeconds * 1000);
            runTotalMs_ += static_cast<uint32_t>(std::max<int32_t>(newLeftMs - leftMs_, 0));
            leftMs_ = newLeftMs;
            break;
        }
        case Phase::Ringing:
            break;  // stop it first
    }
}

void KitchenTimer::start(uint32_t now) {
    if (phase(now) != Phase::Setting || duration_ <= 0) {
        return;
    }
    runTotalMs_ = static_cast<uint32_t>(duration_) * kMsPerSecond;
    endTick_ = now + runTotalMs_;
    phase_ = Phase::Running;
}

void KitchenTimer::start(int32_t seconds, uint32_t now) {
    phase_ = Phase::Setting;
    duration_ = clamp(seconds);
    start(now);
}

void KitchenTimer::pause(uint32_t now) {
    if (phase(now) == Phase::Running) {
        leftMs_ = since(endTick_, now);
        phase_ = Phase::Paused;
    }
}

void KitchenTimer::resume(uint32_t now) {
    if (phase_ == Phase::Paused) {
        endTick_ = now + static_cast<uint32_t>(leftMs_);
        phase_ = Phase::Running;
    }
}

void KitchenTimer::reset() {
    phase_ = Phase::Setting;
    runTotalMs_ = 0;
}

void KitchenTimer::clear() {
    reset();
    duration_ = 0;
}

}  // namespace hamd::apps
