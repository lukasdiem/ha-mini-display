#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "hamd/state_store.hpp"
#include "hamd/time_source.hpp"
#include "hamd/wifi_control.hpp"

namespace hamd::sim {

// The simulator's pinned wall clock (scenarios set it).
extern LocalTime g_time;

// Stand-in for the device's Wi-Fi: returns what the scenario put in `info`.
class SimWifi final : public WifiControl {
public:
    void openSetup() override {}
    void closeSetup() override {}
    [[nodiscard]] SetupInfo setupInfo() const override { return info; }
    SetupInfo info{};
};
extern SimWifi g_wifi;

// One screen in one state. The simulator renders every scenario in every
// language; variants are extra states that are only fit-checked (e.g. every
// weekday and month name) while variant 0 is also saved as a screenshot.
struct Scenario {
    std::string_view name;
    std::string_view app;  // App::id() to show
    int variants;
    void (*setup)(StateStore& state, int variant);
    uint32_t runMs = 0;  // let this much time pass after setup (timers counting down)
};

std::span<const Scenario> scenarios();

// Every state value back to what the scenarios start from.
void reset(StateStore& state);

}  // namespace hamd::sim
