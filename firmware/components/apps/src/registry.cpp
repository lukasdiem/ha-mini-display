#include "hamd/apps/registry.hpp"

#include "alert/alert_app.hpp"
#include "clock/clock_app.hpp"
#include "laundry/laundry_app.hpp"
#include "wifi/wifi_setup_app.hpp"

namespace hamd::apps {

void registerAll(AppManager& manager, StateStore& state, WifiControl& wifi) {
    static ClockApp clock(state);
    static WifiSetupApp wifiSetup(state, wifi);
    static AlertApp alert(state);
    static LaundryApp laundry(state);
    manager.add(clock);      // AppIndex::Clock
    manager.add(wifiSetup);  // AppIndex::WifiSetup
    manager.add(alert);      // AppIndex::Alert
    manager.add(laundry);    // AppIndex::Laundry
}

}  // namespace hamd::apps
