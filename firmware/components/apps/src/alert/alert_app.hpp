#pragma once

#include <array>

#include "common/time_text.hpp"
#include "hamd/app.hpp"
#include "hamd/state_store.hpp"

namespace hamd::apps {

// Full-screen alert from Home Assistant (first kind: the range hood is on, so
// the fireplace must not be lit). Takes over the screen while active.
// "Hide for 5 min" turns it into a banner on top of every other app; when the
// alert ends, a short "cleared" note shows instead.
class AlertApp final : public App {
public:
    explicit AlertApp(StateStore& state) : state_(state) {}
    ~AlertApp() override;
    AlertApp(const AlertApp&) = delete;
    AlertApp& operator=(const AlertApp&) = delete;
    AlertApp(AlertApp&&) = delete;
    AlertApp& operator=(AlertApp&&) = delete;

    [[nodiscard]] std::string_view id() const override { return "alert"; }
    void build(lv_obj_t* screen) override;
    void onState(StateKey key) override;
    void onLanguageChanged() override { refresh(); }
    [[nodiscard]] Priority wantsFocus() const override;
    [[nodiscard]] bool isPage() const override { return false; }

    static constexpr uint32_t kSnoozeMs = 5U * 60U * 1000U;
    static constexpr uint32_t kClearedNoteMs = 8U * 1000U;

private:
    static void onHide(lv_event_t* e);
    static void onSnoozeOver(lv_timer_t* timer);
    static void onNoteOver(lv_timer_t* timer);

    void buildBanner();
    void buildClearedNote();
    void onActiveChanged(bool active);
    void refresh();

    [[nodiscard]] bool active() const { return state_.get(StateKey::AlertActive) != 0; }
    [[nodiscard]] bool snoozed() const { return state_.get(StateKey::AlertSnoozed) != 0; }

    StateStore& state_;
    bool wasActive_ = false;
    HourMinute since_{};
    lv_timer_t* snoozeTimer_ = nullptr;
    lv_timer_t* noteTimer_ = nullptr;

    lv_obj_t* screen_ = nullptr;
    lv_obj_t* header_ = nullptr;
    lv_obj_t* pulse_ = nullptr;
    lv_obj_t* title_ = nullptr;
    lv_obj_t* detail_ = nullptr;
    lv_obj_t* power_ = nullptr;
    lv_obj_t* hideLabel_ = nullptr;

    // On lv_layer_top(), above every app
    lv_obj_t* banner_ = nullptr;
    lv_obj_t* bannerText_ = nullptr;
    lv_obj_t* note_ = nullptr;
    lv_obj_t* noteTitle_ = nullptr;
    lv_obj_t* noteDetail_ = nullptr;

    std::array<char, 64> powerText_{};
};

}  // namespace hamd::apps
