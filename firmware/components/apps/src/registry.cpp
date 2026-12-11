#include "hamd/apps/registry.hpp"

#include "clock/clock_app.hpp"

namespace hamd::apps {

void registerAll(AppManager& manager, StateStore& state) {
    static ClockApp clock(state);
    manager.add(clock);  // AppIndex::Clock
}

}  // namespace hamd::apps
