#pragma once

#include "hamd/app_manager.hpp"
#include "hamd/state_store.hpp"
#include "hamd/wifi_control.hpp"

namespace hamd::apps {

// Order of registration = swipe order and the value of the DefaultApp setting.
// Append new apps at the end so stored settings keep their meaning.
enum class AppIndex : uint8_t { Clock = 0, WifiSetup = 1, Alert = 2, Laundry = 3, Timer = 4, Window = 5 };

// Creates every app (static storage) and adds it to the manager. Call once.
void registerAll(AppManager& manager, StateStore& state, WifiControl& wifi);

}  // namespace hamd::apps
