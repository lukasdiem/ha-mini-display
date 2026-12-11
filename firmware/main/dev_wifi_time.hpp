#pragma once

#include "hamd/state_store.hpp"

namespace hamd::dev {

// Developer-only: joins Wi-Fi and sets the clock via SNTP when
// CONFIG_HAMD_DEV_WIFI_TIME is enabled (see firmware/sdkconfig.dev.example).
// Does nothing otherwise. Sets StateKey::TimeValid once the time is synced.
void startWifiTime(StateStore& state);

}  // namespace hamd::dev
