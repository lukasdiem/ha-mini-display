#include "alert/alert_app.hpp"

#include <cstdio>

#include "common/icons.hpp"
#include "hamd/alerts.hpp"
#include "hamd/i18n.hpp"
#include "hamd/theme.hpp"
#include "hamd/time_source.hpp"
#include "hamd/widgets.hpp"

namespace hamd::apps {

namespace {

using i18n::Str;

// Layout (172 x 320), from the UI spec's AlertHood screen.
constexpr int32_t kHeaderY = 14;
constexpr int32_t kIconCenterY = 92;
constexpr int32_t kOuterRing = 100;
constexpr int32_t kInnerRing = 76;
constexpr int32_t kDisc = 62;
constexpr int32_t kIconSize = 34;
constexpr int32_t kTextY = 150;
constexpr int32_t kButtonInset = 10;
constexpr int32_t kButtonHeight = 46;
constexpr int32_t kBannerHeight = 26;
constexpr int32_t kNoteHeight = 62;
constexpr uint32_t kOnAlert = 0x1A1206;  // dark ink on the amber disc and banner
constexpr uint32_t kPulseMs = 1200;

struct KindText {
    Str title;
    Str detail;
    Str banner;
    Str cleared;
    Str clearedDetail;
};

KindText textFor(int32_t kind) {
    if (kind == static_cast<int32_t>(AlertKind::Hood)) {
        return {Str::alert_hood_title, Str::alert_hood_detail, Str::alert_hood_banner, Str::alert_hood_cleared,
                Str::alert_hood_cleared_detail};
    }
    return {Str::alert_generic_title, Str::alert_generic_detail, Str::alert_generic_banner, Str::alert_generic_cleared,
            Str::alert_generic_cleared_detail};
}

lv_obj_t* circle(lv_obj_t* parent, int32_t diameter) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, diameter, diameter);
    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(obj, LV_ALIGN_TOP_MID, 0, kIconCenterY - (diameter / 2));
    return obj;
}

lv_obj_t* panel(lv_obj_t* parent, int32_t width, int32_t height, int32_t radius) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_style_radius(obj, radius, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

void setVisible(lv_obj_t* obj, bool visible) {
    if (visible) {
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

void pulse(void* obj, int32_t value) {
    lv_obj_set_style_opa(static_cast<lv_obj_t*>(obj), static_cast<lv_opa_t>(value), 0);
}

}  // namespace

void AlertApp::build(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    const int32_t textWidth = theme::kScreenWidth - (2 * kButtonInset);
    screen_ = screen;
    lv_obj_set_style_bg_color(screen, theme::color(theme::rgb::kAlertBackground), 0);

    header_ = ui::label(screen, {.font = f.status, .color = theme::rgb::kAlert, .letterSpace = 2});
    lv_obj_align(header_, LV_ALIGN_TOP_MID, 0, kHeaderY);

    lv_obj_t* outer = circle(screen, kOuterRing);
    lv_obj_set_style_border_width(outer, 1, 0);
    lv_obj_set_style_border_color(outer, theme::color(theme::rgb::kAlertRing), 0);
    lv_obj_set_style_border_opa(outer, LV_OPA_60, 0);
    pulse_ = circle(screen, kInnerRing);
    lv_obj_set_style_border_width(pulse_, 2, 0);
    lv_obj_set_style_border_color(pulse_, theme::color(theme::rgb::kAlertRing), 0);
    lv_obj_t* disc = circle(screen, kDisc);
    lv_obj_set_style_bg_color(disc, theme::color(theme::rgb::kAlert), 0);
    lv_obj_set_style_bg_opa(disc, LV_OPA_COVER, 0);
    lv_obj_center(icons::noFlame(disc, kIconSize, kOnAlert));

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, pulse_);
    lv_anim_set_exec_cb(&a, pulse);
    lv_anim_set_values(&a, LV_OPA_30, LV_OPA_COVER);
    lv_anim_set_duration(&a, kPulseMs);
    lv_anim_set_playback_duration(&a, kPulseMs);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);

    lv_obj_t* text = lv_obj_create(screen);
    lv_obj_remove_style_all(text);
    lv_obj_set_size(text, textWidth, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(text, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(text, 4, 0);
    lv_obj_remove_flag(text, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, kTextY);
    title_ = ui::label(text, {.font = f.headline, .color = theme::rgb::kText, .width = textWidth, .maxLines = 2});
    detail_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = textWidth});
    power_ = ui::label(text, {.font = f.body, .color = theme::rgb::kAlert, .width = textWidth});

    lv_obj_t* hide = panel(screen, textWidth, kButtonHeight, 14);
    lv_obj_set_style_bg_opa(hide, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(hide, 1, 0);
    lv_obj_set_style_border_color(hide, theme::color(theme::rgb::kAlertRing), 0);
    lv_obj_align(hide, LV_ALIGN_BOTTOM_MID, 0, -kButtonInset);
    lv_obj_add_flag(hide, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(hide, onHide, LV_EVENT_CLICKED, this);
    hideLabel_ = ui::label(hide, {.font = f.title, .color = theme::rgb::kText, .width = textWidth - 16});
    lv_obj_center(hideLabel_);

    buildBanner();
    buildClearedNote();
    wasActive_ = active();
    refresh();
}

void AlertApp::buildBanner() {
    const auto& f = theme::fonts();
    const int32_t width = theme::kScreenWidth - (2 * kButtonInset);
    banner_ = panel(lv_layer_top(), width, kBannerHeight, kBannerHeight / 2);
    lv_obj_set_style_bg_color(banner_, theme::color(theme::rgb::kAlert), 0);
    lv_obj_align(banner_, LV_ALIGN_TOP_MID, 0, 5);
    lv_obj_set_flex_flow(banner_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(banner_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(banner_, 6, 0);
    lv_obj_remove_flag(banner_, LV_OBJ_FLAG_CLICKABLE);
    icons::noFlame(banner_, 16, kOnAlert);
    bannerText_ = ui::label(banner_, {.font = f.title, .color = kOnAlert, .width = width - 40});
    lv_obj_set_width(bannerText_, LV_SIZE_CONTENT);
    lv_obj_add_flag(banner_, LV_OBJ_FLAG_HIDDEN);
}

void AlertApp::buildClearedNote() {
    const auto& f = theme::fonts();
    const int32_t width = theme::kScreenWidth - (2 * kButtonInset);
    constexpr int32_t kCheck = 26;
    constexpr int32_t kPad = 10;
    note_ = panel(lv_layer_top(), width, kNoteHeight, 14);
    lv_obj_set_style_bg_color(note_, theme::color(theme::rgb::kSurface), 0);
    lv_obj_set_style_border_width(note_, 1, 0);
    lv_obj_set_style_border_color(note_, theme::color(theme::rgb::kLine), 0);
    lv_obj_align(note_, LV_ALIGN_BOTTOM_MID, 0, -kButtonInset);
    lv_obj_remove_flag(note_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t* check = icons::check(note_, kCheck, theme::rgb::kOk, theme::rgb::kBackground);
    lv_obj_align(check, LV_ALIGN_LEFT_MID, kPad, 0);

    const int32_t textWidth = width - kPad - kCheck - 8 - kPad;
    lv_obj_t* text = lv_obj_create(note_);
    lv_obj_remove_style_all(text);
    lv_obj_set_size(text, textWidth, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(text, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(text, LV_ALIGN_LEFT_MID, kPad + kCheck + 8, 0);
    noteTitle_ = ui::label(
        text,
        {.font = f.title, .color = theme::rgb::kText, .width = textWidth, .maxLines = 2, .align = LV_TEXT_ALIGN_LEFT});
    noteDetail_ = ui::label(
        text, {.font = f.status, .color = theme::rgb::kMuted, .width = textWidth, .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_add_flag(note_, LV_OBJ_FLAG_HIDDEN);
}

void AlertApp::onState(StateKey key) {
    switch (key) {
        case StateKey::AlertActive:
            if (active() != wasActive_) {
                wasActive_ = active();
                onActiveChanged(wasActive_);
            }
            refresh();
            break;
        case StateKey::AlertSnoozed:
            if (snoozed() && active()) {
                if (snoozeTimer_ == nullptr) {
                    snoozeTimer_ = lv_timer_create(onSnoozeOver, kSnoozeMs, this);
                    lv_timer_set_repeat_count(snoozeTimer_, 1);
                    lv_timer_set_auto_delete(snoozeTimer_, true);
                }
            } else if (snoozeTimer_ != nullptr) {
                lv_timer_delete(snoozeTimer_);
                snoozeTimer_ = nullptr;
            }
            refresh();
            break;
        case StateKey::AlertKind:
        case StateKey::AlertPower:
        case StateKey::TimeFormat:
            refresh();
            break;
        default:
            break;
    }
}

Priority AlertApp::wantsFocus() const {
    return active() && !snoozed() ? Priority::Alert : Priority::None;
}

void AlertApp::onActiveChanged(bool nowActive) {
    if (nowActive) {
        const LocalTime now = time_source::now();
        since_ = {.hour = now.hour, .minute = now.minute};
        if (noteTimer_ != nullptr) {
            lv_timer_delete(noteTimer_);
            noteTimer_ = nullptr;
        }
        return;
    }
    // Ended: forget the snooze and say so for a few seconds.
    state_.set(StateKey::AlertSnoozed, 0);
    if (noteTimer_ == nullptr) {
        noteTimer_ = lv_timer_create(onNoteOver, kClearedNoteMs, this);
        lv_timer_set_repeat_count(noteTimer_, 1);
        lv_timer_set_auto_delete(noteTimer_, true);
    } else {
        lv_timer_reset(noteTimer_);
    }
}

void AlertApp::onHide(lv_event_t* e) {
    static_cast<AlertApp*>(lv_event_get_user_data(e))->state_.set(StateKey::AlertSnoozed, 1);
}

void AlertApp::onSnoozeOver(lv_timer_t* timer) {
    auto* self = static_cast<AlertApp*>(lv_timer_get_user_data(timer));
    self->snoozeTimer_ = nullptr;  // auto-deleted after this call
    self->state_.set(StateKey::AlertSnoozed, 0);
}

void AlertApp::onNoteOver(lv_timer_t* timer) {
    auto* self = static_cast<AlertApp*>(lv_timer_get_user_data(timer));
    self->noteTimer_ = nullptr;
    self->refresh();
}

void AlertApp::refresh() {
    const KindText text = textFor(state_.get(StateKey::AlertKind));
    const bool hour24 = state_.get(StateKey::TimeFormat) == 0;

    lv_label_set_text_static(header_, i18n::tr(Str::alert_header));
    lv_label_set_text_static(title_, i18n::tr(text.title));
    lv_label_set_text_static(detail_, i18n::tr(text.detail));
    lv_label_set_text_static(hideLabel_, i18n::tr(Str::alert_hide));

    const auto since = clockText(since_, hour24);
    const int32_t watts = state_.get(StateKey::AlertPower);
    if (watts != kIdle && watts >= 0) {
        std::array<char, 12> w{};
        static_cast<void>(std::snprintf(w.data(), w.size(), "%ld", static_cast<long>(watts)));
        i18n::format(powerText_, i18n::tr(Str::alert_power_since), {{"w", w.data()}, {"t", since.data()}});
    } else {
        i18n::format(powerText_, i18n::tr(Str::alert_since), {{"t", since.data()}});
    }
    lv_label_set_text_static(power_, powerText_.data());

    lv_label_set_text_static(bannerText_, i18n::tr(text.banner));
    setVisible(banner_, active() && snoozed());

    lv_label_set_text_static(noteTitle_, i18n::tr(text.cleared));
    lv_label_set_text_static(noteDetail_, i18n::tr(text.clearedDetail));
    setVisible(note_, !active() && noteTimer_ != nullptr);
}

}  // namespace hamd::apps
