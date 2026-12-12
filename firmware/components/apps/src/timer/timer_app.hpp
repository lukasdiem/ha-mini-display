#pragma once

#include <array>

#include "common/time_text.hpp"
#include "hamd/app.hpp"
#include "hamd/state_store.hpp"
#include "timer/kitchen_timer.hpp"

namespace hamd::apps {

// Kitchen timer. Set it with +1 / +5 min and start it on the display, or start
// it from Home Assistant. A running timer is worth a look on swipe; when it
// ends it takes over the screen until stopped (or for KitchenTimer::kRingMs).
class TimerApp final : public App {
public:
    explicit TimerApp(StateStore& state) : state_(state) {}
    ~TimerApp() override;
    TimerApp(const TimerApp&) = delete;
    TimerApp& operator=(const TimerApp&) = delete;
    TimerApp(TimerApp&&) = delete;
    TimerApp& operator=(TimerApp&&) = delete;

    [[nodiscard]] std::string_view id() const override { return "timer"; }
    void build(lv_obj_t* screen) override;
    void onShow() override;
    void onHide() override { shown_ = false; }
    void onState(StateKey key) override;
    void onLanguageChanged() override { refresh(); }
    [[nodiscard]] Priority wantsFocus() const override;

private:
    static void onPlus1(lv_event_t* e);
    static void onPlus5(lv_event_t* e);
    static void onClear(lv_event_t* e);
    static void onPrimary(lv_event_t* e);
    static void onStop(lv_event_t* e);
    static void onTick(lv_timer_t* timer);

    void buildSetter(lv_obj_t* screen);
    void buildRinging(lv_obj_t* screen);
    // After any change: keep the tick running while the timer is, and let the
    // app manager know when the phase changed.
    void changed();
    void refresh();

    StateStore& state_;
    KitchenTimer timer_;
    KitchenTimer::Phase lastPhase_ = KitchenTimer::Phase::Setting;
    lv_timer_t* tick_ = nullptr;
    bool shown_ = false;

    lv_obj_t* screen_ = nullptr;
    lv_obj_t* setter_ = nullptr;
    lv_obj_t* clock_ = nullptr;
    lv_obj_t* title_ = nullptr;
    lv_obj_t* arc_ = nullptr;
    lv_obj_t* digits_ = nullptr;
    lv_obj_t* sub_ = nullptr;
    lv_obj_t* plus1Label_ = nullptr;
    lv_obj_t* plus5Label_ = nullptr;
    lv_obj_t* primary_ = nullptr;
    lv_obj_t* primaryLabel_ = nullptr;

    lv_obj_t* ringing_ = nullptr;
    lv_obj_t* ringTitle_ = nullptr;
    lv_obj_t* ringDetail_ = nullptr;
    lv_obj_t* overdue_ = nullptr;
    lv_obj_t* stopLabel_ = nullptr;

    std::array<char, 24> clockText_{};
    std::array<char, 16> digitsText_{};
    std::array<char, 40> subText_{};
    std::array<char, 24> plus1Text_{};
    std::array<char, 24> plus5Text_{};
    std::array<char, 40> ringDetailText_{};
    std::array<char, 24> overdueText_{};
};

}  // namespace hamd::apps
