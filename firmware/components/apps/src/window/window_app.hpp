#pragma once

#include <array>

#include "common/time_text.hpp"
#include "hamd/app.hpp"
#include "hamd/state_store.hpp"
#include "window/window_watch.hpp"

namespace hamd::apps {

// Open-window reminder. Home Assistant sends how many windows are open (from
// your contact sensors); the display shows them on swipe, and takes over the
// screen once one has been open for the reminder time (a setting). "Remind me
// later" waits that long again; closing every window ends it.
class WindowApp final : public App {
public:
    explicit WindowApp(StateStore& state) : state_(state) {}
    ~WindowApp() override;
    WindowApp(const WindowApp&) = delete;
    WindowApp& operator=(const WindowApp&) = delete;
    WindowApp(WindowApp&&) = delete;
    WindowApp& operator=(WindowApp&&) = delete;

    [[nodiscard]] std::string_view id() const override { return "window"; }
    void build(lv_obj_t* screen) override;
    void onShow() override;
    void onHide() override { shown_ = false; }
    void onState(StateKey key) override;
    void onLanguageChanged() override { refresh(); }
    [[nodiscard]] Priority wantsFocus() const override;

private:
    static void onLater(lv_event_t* e);
    static void onTick(lv_timer_t* timer);

    [[nodiscard]] uint32_t remindMs() const;
    [[nodiscard]] bool due() const;
    void changed();
    void refresh();

    StateStore& state_;
    WindowWatch watch_;
    bool wasDue_ = false;
    bool shown_ = false;
    lv_timer_t* tick_ = nullptr;

    lv_obj_t* screen_ = nullptr;
    lv_obj_t* clock_ = nullptr;
    lv_obj_t* header_ = nullptr;
    lv_obj_t* ring_ = nullptr;
    lv_obj_t* disc_ = nullptr;
    lv_obj_t* iconCalm_ = nullptr;
    lv_obj_t* iconDue_ = nullptr;
    lv_obj_t* title_ = nullptr;
    lv_obj_t* detail_ = nullptr;
    lv_obj_t* hint_ = nullptr;
    lv_obj_t* later_ = nullptr;
    lv_obj_t* laterLabel_ = nullptr;

    std::array<char, 24> clockText_{};
    std::array<char, 40> titleText_{};
    std::array<char, 40> detailText_{};
    std::array<char, 40> hintText_{};
};

}  // namespace hamd::apps
