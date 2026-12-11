#include "clock/clock_app.hpp"

#include "hamd/wifi_control.hpp"

namespace hamd::apps {

namespace {
constexpr uint32_t kTickMs = 1000;
}

void ClockApp::build(lv_obj_t* screen) {
    for (std::size_t i = 0; i < faces_.size(); ++i) {
        lv_obj_t* box = lv_obj_create(screen);
        lv_obj_remove_style_all(box);
        lv_obj_set_size(box, LV_PCT(100), LV_PCT(100));
        lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(box, LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_add_flag(box, LV_OBJ_FLAG_GESTURE_BUBBLE);
        faces_[i]->build(box);
        containers_[i] = box;
    }
    selectFace();
    refresh(true);
}

void ClockApp::onShow() {
    refresh(true);
    if (timer_ == nullptr) {
        timer_ = lv_timer_create(onTick, kTickMs, this);
    }
}

void ClockApp::onHide() {
    if (timer_ != nullptr) {
        lv_timer_delete(timer_);
        timer_ = nullptr;
    }
}

void ClockApp::onState(StateKey key) {
    switch (key) {
        case StateKey::ClockFace:
            selectFace();
            refresh(true);
            break;
        case StateKey::TimeValid:
        case StateKey::TimeFormat:
        case StateKey::WifiStatus:
            refresh(true);
            break;
        default:
            break;
    }
}

void ClockApp::onTick(lv_timer_t* timer) {
    static_cast<ClockApp*>(lv_timer_get_user_data(timer))->refresh(false);
}

void ClockApp::selectFace() {
    const int32_t wanted = state_.get(StateKey::ClockFace);
    active_ = wanted >= 0 && static_cast<std::size_t>(wanted) < faces_.size() ? static_cast<std::size_t>(wanted) : 0;
    for (std::size_t i = 0; i < containers_.size(); ++i) {
        if (i == active_) {
            lv_obj_remove_flag(containers_[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(containers_[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
}

void ClockApp::refresh(bool force) {
    const ClockView view{
        .time = time_source::now(),
        .valid = state_.get(StateKey::TimeValid) != 0,
        .hour24 = state_.get(StateKey::TimeFormat) == 0,
        .setupHint = state_.get(StateKey::WifiStatus) == static_cast<int32_t>(WifiStatus::Unconfigured),
    };
    if (!force && view.time.minute == lastMinute_) {
        return;
    }
    lastMinute_ = view.time.minute;
    faces_[active_]->update(view);
}

}  // namespace hamd::apps
