#pragma once

#include <cstdint>
#include <string_view>

#include "hamd/state_store.hpp"
#include "lvgl.h"

namespace hamd {

// What an app wants right now. The app manager shows the highest one.
enum class Priority : uint8_t {
    None,   // nothing to show; skipped when swiping
    Idle,   // can be shown (e.g. the clock)
    Info,   // has something worth seeing (e.g. laundry running); shown on wake or swipe
    Alert,  // takes over the screen immediately (e.g. range hood on)
};

// One full-screen app. Apps are static objects; they never allocate after
// build() and never talk to Zigbee: everything arrives through StateStore.
class App {
public:
    App() = default;
    virtual ~App() = default;
    App(const App&) = delete;
    App& operator=(const App&) = delete;
    App(App&&) = delete;
    App& operator=(App&&) = delete;

    [[nodiscard]] virtual std::string_view id() const = 0;  // "clock", "alert", ...
    virtual void build(lv_obj_t* screen) = 0;               // create widgets once
    virtual void onShow() {}                                // start timers, refresh
    virtual void onHide() {}                                // stop timers
    virtual void onState(StateKey /*key*/) {}               // a value changed
    virtual void onLanguageChanged() {}                     // re-set every translated text
    [[nodiscard]] virtual Priority wantsFocus() const = 0;  // asked after every change
    // false for full-screen tasks such as Wi-Fi setup: no page dots on its
    // screen, and it gets no dot on the others.
    [[nodiscard]] virtual bool isPage() const { return true; }

protected:
    // Call after a UI action changed what wantsFocus() returns (e.g. a button
    // that dismisses the app); state changes are picked up without it.
    void requestFocusCheck() const {
        if (focusCheck_ != nullptr) {
            focusCheck_(focusCheckCtx_);
        }
    }

    // Switches to another app by id (e.g. a shortcut on the clock).
    void requestShow(std::string_view appId) const {
        if (showApp_ != nullptr) {
            showApp_(focusCheckCtx_, appId);
        }
    }

private:
    friend class AppManager;
    void (*focusCheck_)(void* ctx) = nullptr;
    void (*showApp_)(void* ctx, std::string_view appId) = nullptr;
    void* focusCheckCtx_ = nullptr;
};

}  // namespace hamd
