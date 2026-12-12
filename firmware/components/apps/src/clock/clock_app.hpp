#pragma once

#include <array>

#include "clock/clock_face.hpp"
#include "clock/stack_face.hpp"
#include "hamd/app.hpp"
#include "hamd/state_store.hpp"

namespace hamd::apps {

// Shows the time with the face picked in settings. Always available (Idle),
// so it is the fallback when no other app has something to show. Below the
// face, a row of chips shows what else is going on (laundry, timer, open
// windows); tapping one opens that app.
class ClockApp final : public App {
public:
    explicit ClockApp(StateStore& state) : state_(state) {}

    [[nodiscard]] std::string_view id() const override { return "clock"; }
    void build(lv_obj_t* screen) override;
    void onShow() override;
    void onHide() override;
    void onState(StateKey key) override;
    void onLanguageChanged() override { refresh(true); }
    [[nodiscard]] Priority wantsFocus() const override { return Priority::Idle; }

private:
    struct Chip {
        StateKey key = StateKey::WasherRemaining;
        std::string_view app;
        lv_obj_t* obj = nullptr;
        lv_obj_t* label = nullptr;
        std::array<char, 16> text{};
    };

    static void onTick(lv_timer_t* timer);
    static void onChip(lv_event_t* e);
    void buildChips(lv_obj_t* screen);
    void refreshChips();
    void selectFace();
    void refresh(bool force);

    StateStore& state_;
    StackFace stack_;
    // Faces in settings order (StateKey::ClockFace). Line, Classic, Arc follow.
    std::array<ClockFace*, 1> faces_{&stack_};
    std::array<lv_obj_t*, 1> containers_{};
    std::size_t active_ = 0;
    lv_timer_t* timer_ = nullptr;
    int lastMinute_ = -1;
    lv_obj_t* chipRow_ = nullptr;
    std::array<Chip, 4> chips_{{
        {.key = StateKey::WasherRemaining, .app = "laundry"},
        {.key = StateKey::DryerRemaining, .app = "laundry"},
        {.key = StateKey::TimerLeft, .app = "timer"},
        {.key = StateKey::WindowsOpen, .app = "window"},
    }};
};

}  // namespace hamd::apps
