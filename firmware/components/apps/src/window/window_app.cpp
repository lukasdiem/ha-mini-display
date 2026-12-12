#include "window/window_app.hpp"

#include <cstdio>

#include "common/icons.hpp"
#include "common/layout.hpp"
#include "hamd/i18n.hpp"
#include "hamd/theme.hpp"
#include "hamd/time_source.hpp"
#include "hamd/widgets.hpp"

namespace hamd::apps {

namespace {

using i18n::Plural;
using i18n::Str;

// Layout (172 x 320), shared with the alert screen so both feel the same.
constexpr int32_t kInset = 10;
constexpr int32_t kClockY = 10;
constexpr int32_t kHeaderY = 14;
constexpr int32_t kIconCenterY = 92;
constexpr int32_t kRing = 86;
constexpr int32_t kDisc = 62;
constexpr int32_t kIconSize = 34;
constexpr int32_t kTextY = 150;
constexpr int32_t kButtonHeight = 46;
constexpr int32_t kButtonBottom = 24;    // above the page dots
constexpr uint32_t kOnAlert = 0x1A1206;  // dark ink on amber
constexpr uint32_t kTickMs = 1000;
constexpr uint32_t kMsPerMinute = 60U * 1000U;

}  // namespace

WindowApp::~WindowApp() {
    if (tick_ != nullptr) {
        lv_timer_delete(tick_);
    }
}

void WindowApp::build(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    const int32_t width = theme::kScreenWidth - (2 * kInset);
    screen_ = screen;

    clock_ = ui::label(screen, {.font = f.body, .color = theme::rgb::kMuted, .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(clock_, theme::kSidePadding, kClockY);
    header_ = ui::label(screen, {.font = f.status, .color = theme::rgb::kAlert, .letterSpace = 2});
    lv_obj_align(header_, LV_ALIGN_TOP_MID, 0, kHeaderY);

    ring_ = layout::circle(screen, kRing, kIconCenterY);
    lv_obj_set_style_border_width(ring_, 2, 0);
    disc_ = layout::circle(screen, kDisc, kIconCenterY);
    lv_obj_set_style_bg_opa(disc_, LV_OPA_COVER, 0);
    iconCalm_ = icons::window(disc_, kIconSize, theme::rgb::kAccent);
    lv_obj_center(iconCalm_);
    iconDue_ = icons::window(disc_, kIconSize, kOnAlert);
    lv_obj_center(iconDue_);

    lv_obj_t* text = layout::plain(screen);
    lv_obj_set_size(text, width, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(text, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(text, 4, 0);
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, kTextY);
    title_ = ui::label(text, {.font = f.headline, .color = theme::rgb::kText, .width = width, .maxLines = 2});
    detail_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = width});
    hint_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = width});

    later_ = layout::button(screen, width, kButtonHeight, theme::rgb::kAlertBackground, onLater, this);
    lv_obj_set_style_border_width(later_, 1, 0);
    lv_obj_set_style_border_color(later_, theme::color(theme::rgb::kAlertRing), 0);
    lv_obj_align(later_, LV_ALIGN_BOTTOM_MID, 0, -kButtonBottom);
    laterLabel_ = ui::label(later_, {.font = f.title, .color = theme::rgb::kText, .width = width - 16});
    lv_obj_center(laterLabel_);

    watch_.update(state_.get(StateKey::WindowsOpen), lv_tick_get());
    changed();
}

void WindowApp::onShow() {
    shown_ = true;
    refresh();
}

void WindowApp::onState(StateKey key) {
    switch (key) {
        case StateKey::WindowsOpen:
            watch_.update(state_.get(StateKey::WindowsOpen), lv_tick_get());
            changed();
            break;
        case StateKey::WindowRemindMin:
            changed();
            break;
        case StateKey::TimeFormat:
        case StateKey::TimeValid:
            refresh();
            break;
        default:
            break;
    }
}

uint32_t WindowApp::remindMs() const {
    const int32_t minutes = state_.get(StateKey::WindowRemindMin);
    return static_cast<uint32_t>(minutes > 0 ? minutes : 1) * kMsPerMinute;
}

bool WindowApp::due() const {
    return watch_.due(lv_tick_get(), remindMs());
}

Priority WindowApp::wantsFocus() const {
    if (watch_.open() == 0) {
        return Priority::None;
    }
    return due() ? Priority::Alert : Priority::Info;
}

void WindowApp::onLater(lv_event_t* e) {
    auto* self = static_cast<WindowApp*>(lv_event_get_user_data(e));
    self->watch_.later(lv_tick_get());
    self->changed();
}

void WindowApp::onTick(lv_timer_t* timer) {
    static_cast<WindowApp*>(lv_timer_get_user_data(timer))->changed();
}

void WindowApp::changed() {
    const bool open = watch_.open() > 0;
    if (open && tick_ == nullptr) {
        tick_ = lv_timer_create(onTick, kTickMs, this);
    } else if (!open && tick_ != nullptr) {
        lv_timer_delete(tick_);
        tick_ = nullptr;
    }
    const bool isDue = due();
    if (shown_ || isDue != wasDue_) {
        refresh();
    }
    if (isDue != wasDue_) {
        wasDue_ = isDue;
        requestFocusCheck();
    }
}

void WindowApp::refresh() {
    const uint32_t tick = lv_tick_get();
    const bool isDue = due();
    const int32_t open = watch_.open();
    const LocalTime now = time_source::now();
    const bool hour24 = state_.get(StateKey::TimeFormat) == 0;
    const bool timeValid = state_.get(StateKey::TimeValid) != 0;

    lv_obj_set_style_bg_color(screen_, theme::color(isDue ? theme::rgb::kAlertBackground : theme::rgb::kBackground), 0);
    lv_obj_set_style_border_color(ring_, theme::color(isDue ? theme::rgb::kAlertRing : theme::rgb::kLine), 0);
    lv_obj_set_style_bg_color(disc_, theme::color(isDue ? theme::rgb::kAlert : theme::rgb::kSurface), 0);
    layout::setVisible(iconCalm_, !isDue);
    layout::setVisible(iconDue_, isDue);
    layout::setVisible(clock_, !isDue);
    layout::setVisible(header_, isDue);
    layout::setVisible(later_, isDue);

    clockText_ = clockText({.hour = now.hour, .minute = now.minute}, hour24);
    lv_label_set_text_static(clock_, timeValid ? clockText_.data() : "");
    lv_label_set_text_static(header_, i18n::tr(Str::window_header));
    lv_label_set_text_static(laterLabel_, i18n::tr(Str::window_later));

    std::array<char, 12> n{};
    static_cast<void>(std::snprintf(n.data(), n.size(), "%ld", static_cast<long>(open)));
    i18n::format(titleText_, i18n::trPlural(Plural::window_open, open), {{"n", n.data()}});
    lv_label_set_text_static(title_, titleText_.data());

    const auto minutesOpen = static_cast<int32_t>(watch_.openMs(tick) / kMsPerMinute);
    std::array<char, 12> m{};
    static_cast<void>(std::snprintf(m.data(), m.size(), "%ld", static_cast<long>(minutesOpen)));
    i18n::format(detailText_, i18n::trPlural(Plural::window_open_for, minutesOpen), {{"n", m.data()}});
    lv_label_set_text_static(detail_, detailText_.data());

    if (isDue) {
        lv_label_set_text_static(hint_, i18n::trPlural(Plural::window_close, open));
        lv_obj_set_style_text_color(hint_, theme::color(theme::rgb::kAlert), 0);
    } else {
        const auto untilMin =
            static_cast<int32_t>((watch_.msUntilDue(tick, remindMs()) + kMsPerMinute - 1) / kMsPerMinute);
        const auto at = clockText(addMinutes(now, untilMin), hour24);
        i18n::format(hintText_, i18n::tr(Str::window_remind_at), {{"t", at.data()}});
        lv_label_set_text_static(hint_, timeValid ? hintText_.data() : "");
        lv_obj_set_style_text_color(hint_, theme::color(theme::rgb::kMuted), 0);
    }
}

}  // namespace hamd::apps
