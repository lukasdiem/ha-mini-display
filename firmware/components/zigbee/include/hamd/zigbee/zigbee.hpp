#pragma once

// Zigbee router towards Home Assistant (ZHA). Joins the network, mirrors
// attribute writes from HA into StateStore (see attributes.hpp), and sets the
// clock from the coordinator's Time cluster.

#include "esp_err.h"
#include "hamd/state_store.hpp"
#include "hamd/zigbee_status.hpp"

namespace hamd::zigbee {

class Zigbee {
public:
    using Callback = void (*)(void* ctx);

    explicit Zigbee(StateStore& state) : state_(state) {}

    // Called after every successful time sync, and once when no sync has
    // worked for kStaleAfter (e.g. to fall back to Wi-Fi time).
    void setTimeCallbacks(Callback synced, Callback stale, void* ctx) {
        onTimeSynced_ = synced;
        onTimeStale_ = stale;
        timeCtx_ = ctx;
    }

    // Once, after nvs_flash_init(). Starts the Zigbee task and returns.
    esp_err_t start();

private:
    StateStore& state_;
    Callback onTimeSynced_ = nullptr;
    Callback onTimeStale_ = nullptr;
    void* timeCtx_ = nullptr;

    friend struct Stack;
};

}  // namespace hamd::zigbee
