#pragma once

#include <cstdint>

namespace hamd::apps {

// The kitchen timer's clock, without any UI: a duration that counts down,
// can pause, and rings when it reaches zero. Times are millisecond ticks passed
// in by the caller (lv_tick_get() on the device), so it is unit tested.
class KitchenTimer {
public:
    enum class Phase : uint8_t { Setting, Running, Paused, Ringing };

    static constexpr int32_t kMaxSeconds = (99 * 60) + 59;  // fits "99:59"
    static constexpr uint32_t kRingMs = 10U * 60U * 1000U;  // stops ringing by itself after this

    // While setting: the duration; while running or paused: time left.
    [[nodiscard]] Phase phase(uint32_t now) const;
    [[nodiscard]] int32_t secondsLeft(uint32_t now) const;
    // Fraction of the run still left, 0..1000, for the ring.
    [[nodiscard]] int32_t permilleLeft(uint32_t now) const;
    // How long it has been ringing.
    [[nodiscard]] uint32_t ringingMs(uint32_t now) const;
    [[nodiscard]] int32_t duration() const { return duration_; }

    // Adds time: to the duration while setting, to the time left while running.
    void add(int32_t seconds, uint32_t now);
    void start(uint32_t now);                   // no-op without a duration
    void start(int32_t seconds, uint32_t now);  // set and start in one go (from HA)
    void pause(uint32_t now);
    void resume(uint32_t now);
    // Back to setting. Keeps the last duration, so the same timer is one tap away.
    void reset();
    // Setting with no duration.
    void clear();

private:
    static int32_t clamp(int32_t seconds);

    Phase phase_ = Phase::Setting;
    int32_t duration_ = 0;     // seconds, as started (or as being set)
    uint32_t endTick_ = 0;     // running: when it reaches zero
    int32_t leftMs_ = 0;       // paused: time left
    uint32_t runTotalMs_ = 0;  // for the ring: total of this run, including additions
};

}  // namespace hamd::apps
