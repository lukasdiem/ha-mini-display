#include "hamd/apps/registry.hpp"

#include "clock/clock_app.hpp"
#include "wifi/wifi_setup_app.hpp"

namespace hamd::apps {

void registerAll(AppManager& manager, StateStore& state, WifiControl& wifi) {
    static ClockApp clock(state);
    static WifiSetupApp wifiSetup(state, wifi);
    manager.add(clock);      // AppIndex::Clock
    manager.add(wifiSetup);  // AppIndex::WifiSetup
}

}  // namespace hamd::apps
