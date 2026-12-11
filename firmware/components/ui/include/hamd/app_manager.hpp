#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

#include "hamd/app.hpp"
#include "hamd/state_store.hpp"
#include "lvgl.h"

namespace hamd {

// Pure focus rules, kept free of LVGL so they are easy to test.
namespace focus {

inline constexpr int kNone = -1;

// Which app to show after a state change.
//  1. An app that wants Alert wins (the current one if it is alerting).
//  2. Otherwise the current app stays if it still has something to show:
//     new Info never yanks the user away; it is shown on wake or swipe.
//  3. Otherwise the default app, if it can be shown, else the first app that can.
int choose(std::span<const Priority> wants, int current, int defaultIndex);

// Next app when swiping (dir +1 = left swipe, -1 = right swipe). Skips apps
// that want None. Wraps around. Returns current if nothing else can be shown.
int step(std::span<const Priority> wants, int current, int dir);

}  // namespace focus

// Owns one LVGL screen per app, decides which one is shown, and turns touch
// gestures into navigation:
//   tap         -> onTap callback (wakes the display; power manager hooks in here)
//   swipe L/R   -> next / previous app that has something to show
//   long press  -> onLongPress callback (opens settings)
// It also draws the page dots, so apps do not have to.
//
// All methods must be called from the UI task (with the LVGL lock held).
class AppManager {
public:
    static constexpr std::size_t kMaxApps = 8;
    using Callback = void (*)(void* ctx);

    explicit AppManager(StateStore& state);

    // Register at startup, before start(). Returns false when full.
    bool add(App& app);

    // Builds every app's screen and shows the default app.
    void start();

    void setOnTap(Callback cb, void* ctx);
    void setOnLongPress(Callback cb, void* ctx);

    // Navigation, also used by the simulator.
    void swipe(int dir);
    bool show(std::string_view id, bool animate = false);

    [[nodiscard]] App* current() const;
    [[nodiscard]] std::size_t count() const { return count_; }
    [[nodiscard]] lv_obj_t* screenOf(std::size_t index) const;

private:
    struct Slot {
        App* app = nullptr;
        lv_obj_t* screen = nullptr;
        lv_obj_t* dots = nullptr;  // container
        std::array<lv_obj_t*, kMaxApps> dot{};
    };

    static void onStateThunk(void* ctx, StateKey key);
    static void onEvent(lv_event_t* e);

    void onState(StateKey key);
    void reevaluate();  // pick the app to show from every app's wantsFocus()
    void collectWants(std::array<Priority, kMaxApps>& wants) const;
    void showIndex(int index, int dir, bool animate);
    void updateDots(Slot& slot, int shownIndex) const;
    [[nodiscard]] int defaultIndex() const;

    StateStore& state_;
    std::array<Slot, kMaxApps> slots_{};
    std::size_t count_ = 0;
    int current_ = focus::kNone;
    bool started_ = false;
    Callback onTap_ = nullptr;
    void* onTapCtx_ = nullptr;
    Callback onLongPress_ = nullptr;
    void* onLongPressCtx_ = nullptr;
    bool longPressed_ = false;
};

}  // namespace hamd
