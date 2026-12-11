#pragma once

#include <array>

#include "clock/clock_face.hpp"
#include "clock/stack_face.hpp"
#include "hamd/app.hpp"
#include "hamd/state_store.hpp"

namespace hamd::apps {

// Shows the time with the face picked in settings. Always available (Idle),
// so it is the fallback when no other app has something to show.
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
    static void onTick(lv_timer_t* timer);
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
};

}  // namespace hamd::apps
