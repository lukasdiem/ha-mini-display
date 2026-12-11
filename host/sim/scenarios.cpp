#include "scenarios.hpp"

#include <array>

namespace hamd::sim {

LocalTime g_time{};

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

constexpr std::array kScenarios{
    Scenario{"clock_stack", "clock", 1 + (7 * 12), clockStack},
    Scenario{"clock_stack_12h", "clock", 1, clock12h},
    Scenario{"clock_waiting", "clock", 1, clockWaiting},
};

}  // namespace

std::span<const Scenario> scenarios() {
    return kScenarios;
}

}  // namespace hamd::sim
