#pragma once

#include <span>
#include <string_view>

#include "hamd/state_store.hpp"
#include "hamd/time_source.hpp"

namespace hamd::sim {

// The simulator's pinned wall clock (scenarios set it).
extern LocalTime g_time;

// One screen in one state. The simulator renders every scenario in every
// language; variants are extra states that are only fit-checked (e.g. every
// weekday and month name) while variant 0 is also saved as a screenshot.
struct Scenario {
    std::string_view name;
    std::string_view app;  // App::id() to show
    int variants;
    void (*setup)(StateStore& state, int variant);
};

std::span<const Scenario> scenarios();

}  // namespace hamd::sim
