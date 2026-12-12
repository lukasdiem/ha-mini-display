#include "clock/clock_app.hpp"

#include <cstdio>

#include "common/icons.hpp"
#include "common/layout.hpp"
#include "common/time_text.hpp"
#include "hamd/theme.hpp"
#include "hamd/widgets.hpp"
#include "hamd/wifi_control.hpp"

namespace hamd::apps {

namespace {
constexpr uint32_t kTickMs = 1000;

// Chip row under the date (172 x 320), sitting on the page dots. Wraps to a
// second row upwards if needed.
constexpr int32_t kChipRowBottom = 22;
constexpr int32_t kChipHeight = 22;
constexpr int32_t kChipGap = 5;
constexpr int32_t kChipPad = 7;
constexpr int32_t kChipIcon = 13;

int32_t chipValue(StateKey key, int32_t value) {
    // Laundry and timer: kIdle when off. Windows: a count.
    if (key == StateKey::WindowsOpen) {
        return value > 0 ? value : kIdle;
    }
    return value;
}
}  // namespace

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
    buildChips(screen);
    selectFace();
    refresh(true);
}

void ClockApp::buildChips(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    chipRow_ = layout::plain(screen);
    lv_obj_set_size(chipRow_, theme::kScreenWidth - (2 * theme::kSidePadding), LV_SIZE_CONTENT);
    lv_obj_align(chipRow_, LV_ALIGN_BOTTOM_MID, 0, -kChipRowBottom);
    lv_obj_set_flex_flow(chipRow_, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(chipRow_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(chipRow_, kChipGap, 0);
    lv_obj_set_style_pad_row(chipRow_, 4, 0);

    for (Chip& chip : chips_) {
        chip.obj = layout::button(chipRow_, LV_SIZE_CONTENT, kChipHeight, theme::rgb::kSurface, onChip, &chip);
        lv_obj_set_style_radius(chip.obj, kChipHeight / 2, 0);
        lv_obj_set_style_pad_hor(chip.obj, kChipPad, 0);
        lv_obj_set_flex_flow(chip.obj, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(chip.obj, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(chip.obj, 4, 0);
        lv_obj_set_user_data(chip.obj, this);
        switch (chip.key) {
            case StateKey::WasherRemaining:
                icons::washer(chip.obj, theme::rgb::kWasher, kChipIcon);
                break;
            case StateKey::DryerRemaining:
                icons::dryer(chip.obj, theme::rgb::kDryer, kChipIcon);
                break;
            case StateKey::TimerLeft:
                icons::stopwatch(chip.obj, kChipIcon, theme::rgb::kAccent);
                break;
            default:
                icons::window(chip.obj, kChipIcon, theme::rgb::kAlert);
                break;
        }
        chip.label = ui::label(chip.obj, {.font = f.status, .color = theme::rgb::kText});
    }
}

void ClockApp::onChip(lv_event_t* e) {
    auto* chip = static_cast<Chip*>(lv_event_get_user_data(e));
    auto* self = static_cast<ClockApp*>(lv_obj_get_user_data(chip->obj));
    self->requestShow(chip->app);
}

void ClockApp::refreshChips() {
    const bool hint = state_.get(StateKey::TimeValid) == 0;  // the face uses this space
    for (Chip& chip : chips_) {
        const int32_t value = chipValue(chip.key, state_.get(chip.key));
        const bool show = !hint && value != kIdle;
        layout::setVisible(chip.obj, show);
        if (!show) {
            continue;
        }
        if (chip.key == StateKey::TimerLeft) {
            chip.text = durationText(value);
        } else if (chip.key == StateKey::WindowsOpen || value < 60) {
            static_cast<void>(std::snprintf(chip.text.data(), chip.text.size(), "%ld", static_cast<long>(value)));
        } else {
            static_cast<void>(std::snprintf(chip.text.data(), chip.text.size(), "%ld:%02ld",
                                            static_cast<long>(value / 60), static_cast<long>(value % 60)));
        }
        lv_label_set_text_static(chip.label, chip.text.data());
    }
}

void ClockApp::onShow() {
    refresh(true);
    refreshChips();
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
            refreshChips();
            break;
        case StateKey::WasherRemaining:
        case StateKey::DryerRemaining:
        case StateKey::TimerLeft:
        case StateKey::WindowsOpen:
            refreshChips();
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
