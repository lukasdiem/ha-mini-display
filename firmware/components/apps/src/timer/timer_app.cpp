#include "timer/timer_app.hpp"

#include "common/icons.hpp"
#include "common/layout.hpp"
#include "hamd/i18n.hpp"
#include "hamd/theme.hpp"
#include "hamd/time_source.hpp"
#include "hamd/widgets.hpp"

namespace hamd::apps {

namespace {

using i18n::Str;
using Phase = KitchenTimer::Phase;

// Layout (172 x 320)
constexpr int32_t kInset = 10;
constexpr int32_t kClockY = 10;
constexpr int32_t kTitleY = 30;
constexpr int32_t kArcSize = 132;
constexpr int32_t kArcY = 62;
constexpr int32_t kArcWidth = 8;
constexpr int32_t kArcText = 104;
constexpr int32_t kGap = 6;
constexpr int32_t kRowY = 204;
constexpr int32_t kRowHeight = 42;
constexpr int32_t kButtonHeight = 46;
constexpr int32_t kButtonBottom = 24;  // above the page dots
constexpr int32_t kCrossSize = 18;

constexpr int32_t kRingCenterY = 92;
constexpr int32_t kOuterRing = 100;
constexpr int32_t kInnerRing = 76;
constexpr int32_t kDisc = 62;
constexpr int32_t kIconSize = 34;
constexpr int32_t kRingTextY = 150;
constexpr uint32_t kOnAlert = 0x1A1206;  // dark ink on amber
constexpr uint32_t kPulseMs = 600;

constexpr uint32_t kTickMs = 250;

void pulse(void* obj, int32_t value) {
    lv_obj_set_style_opa(static_cast<lv_obj_t*>(obj), static_cast<lv_opa_t>(value), 0);
}

}  // namespace

TimerApp::~TimerApp() {
    if (tick_ != nullptr) {
        lv_timer_delete(tick_);
    }
}

void TimerApp::build(lv_obj_t* screen) {
    screen_ = screen;
    buildSetter(screen);
    buildRinging(screen);
    refresh();
}

void TimerApp::buildSetter(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    const int32_t width = theme::kScreenWidth - (2 * kInset);
    const int32_t half = (width - kGap) / 2;

    setter_ = layout::plain(screen);
    lv_obj_set_size(setter_, LV_PCT(100), LV_PCT(100));

    clock_ = ui::label(setter_, {.font = f.body, .color = theme::rgb::kMuted, .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(clock_, theme::kSidePadding, kClockY);
    title_ = ui::label(setter_, {.font = f.headline,
                                 .color = theme::rgb::kText,
                                 .width = theme::kScreenWidth - (2 * theme::kSidePadding),
                                 .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(title_, theme::kSidePadding, kTitleY);

    arc_ = lv_arc_create(setter_);
    lv_obj_set_size(arc_, kArcSize, kArcSize);
    lv_obj_align(arc_, LV_ALIGN_TOP_MID, 0, kArcY);
    lv_arc_set_rotation(arc_, 270);
    lv_arc_set_bg_angles(arc_, 0, 360);
    lv_arc_set_range(arc_, 0, 1000);
    lv_obj_remove_style(arc_, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(arc_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(arc_, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(arc_, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_style_arc_width(arc_, kArcWidth, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc_, kArcWidth, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_, theme::color(theme::rgb::kSurface2), LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc_, theme::color(theme::rgb::kAccent), LV_PART_INDICATOR);

    digits_ = ui::label(arc_, {.font = f.number, .color = theme::rgb::kText, .letterSpace = -1});
    lv_obj_align(digits_, LV_ALIGN_CENTER, 0, -8);
    sub_ = ui::label(arc_, {.font = f.status, .color = theme::rgb::kMuted, .width = kArcText});
    lv_obj_align(sub_, LV_ALIGN_CENTER, 0, 22);

    lv_obj_t* plus1 = layout::button(setter_, half, kRowHeight, theme::rgb::kSurface, onPlus1, this);
    lv_obj_set_pos(plus1, kInset, kRowY);
    plus1Label_ = ui::label(plus1, {.font = f.title, .color = theme::rgb::kText});
    lv_obj_center(plus1Label_);
    lv_obj_t* plus5 = layout::button(setter_, half, kRowHeight, theme::rgb::kSurface, onPlus5, this);
    lv_obj_set_pos(plus5, kInset + half + kGap, kRowY);
    plus5Label_ = ui::label(plus5, {.font = f.title, .color = theme::rgb::kText});
    lv_obj_center(plus5Label_);

    const int32_t bottomY = theme::kScreenHeight - kButtonBottom - kButtonHeight;
    lv_obj_t* clear = layout::button(setter_, kButtonHeight, kButtonHeight, theme::rgb::kSurface, onClear, this);
    lv_obj_set_pos(clear, kInset, bottomY);
    lv_obj_center(icons::cross(clear, kCrossSize, theme::rgb::kMuted));
    primary_ =
        layout::button(setter_, width - kButtonHeight - kGap, kButtonHeight, theme::rgb::kAccent, onPrimary, this);
    lv_obj_set_pos(primary_, kInset + kButtonHeight + kGap, bottomY);
    primaryLabel_ = ui::label(primary_, {.font = f.title, .color = theme::rgb::kBackground});
    lv_obj_center(primaryLabel_);
}

void TimerApp::buildRinging(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    const int32_t width = theme::kScreenWidth - (2 * kInset);

    ringing_ = layout::plain(screen);
    lv_obj_set_size(ringing_, LV_PCT(100), LV_PCT(100));

    lv_obj_t* outer = layout::circle(ringing_, kOuterRing, kRingCenterY);
    lv_obj_set_style_border_width(outer, 1, 0);
    lv_obj_set_style_border_color(outer, theme::color(theme::rgb::kAlertRing), 0);
    lv_obj_t* inner = layout::circle(ringing_, kInnerRing, kRingCenterY);
    lv_obj_set_style_border_width(inner, 2, 0);
    lv_obj_set_style_border_color(inner, theme::color(theme::rgb::kAlert), 0);
    lv_obj_t* disc = layout::circle(ringing_, kDisc, kRingCenterY);
    lv_obj_set_style_bg_color(disc, theme::color(theme::rgb::kAlert), 0);
    lv_obj_set_style_bg_opa(disc, LV_OPA_COVER, 0);
    lv_obj_center(icons::stopwatch(disc, kIconSize, kOnAlert));

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, inner);
    lv_anim_set_exec_cb(&a, pulse);
    lv_anim_set_values(&a, LV_OPA_20, LV_OPA_COVER);
    lv_anim_set_duration(&a, kPulseMs);
    lv_anim_set_playback_duration(&a, kPulseMs);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);

    lv_obj_t* text = layout::plain(ringing_);
    lv_obj_set_size(text, width, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(text, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(text, 4, 0);
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, kRingTextY);
    ringTitle_ = ui::label(text, {.font = f.headline, .color = theme::rgb::kText, .width = width});
    ringDetail_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = width});
    overdue_ = ui::label(text, {.font = f.headline, .color = theme::rgb::kAlert});

    lv_obj_t* stop = layout::button(ringing_, width, kButtonHeight, theme::rgb::kAlert, onStop, this);
    lv_obj_align(stop, LV_ALIGN_BOTTOM_MID, 0, -kButtonBottom);
    stopLabel_ = ui::label(stop, {.font = f.title, .color = kOnAlert});
    lv_obj_center(stopLabel_);
}

void TimerApp::onShow() {
    shown_ = true;
    refresh();
}

void TimerApp::onState(StateKey key) {
    if (key == StateKey::TimerStart) {
        const int32_t seconds = state_.get(StateKey::TimerStart);
        if (seconds == kIdle) {
            return;
        }
        // Taken: mark it so the same value from HA counts as a new request.
        state_.set(StateKey::TimerStart, kIdle);
        if (seconds > 0) {
            timer_.start(seconds, lv_tick_get());
        } else {
            timer_.clear();
        }
        changed();
    } else if (key == StateKey::TimeFormat || key == StateKey::TimeValid) {
        refresh();
    }
}

Priority TimerApp::wantsFocus() const {
    switch (timer_.phase(lv_tick_get())) {
        case Phase::Ringing:
            return Priority::Alert;
        case Phase::Running:
        case Phase::Paused:
            return Priority::Info;
        case Phase::Setting:
            break;
    }
    return Priority::Idle;
}

void TimerApp::onPlus1(lv_event_t* e) {
    auto* self = static_cast<TimerApp*>(lv_event_get_user_data(e));
    self->timer_.add(60, lv_tick_get());
    self->changed();
}

void TimerApp::onPlus5(lv_event_t* e) {
    auto* self = static_cast<TimerApp*>(lv_event_get_user_data(e));
    self->timer_.add(5 * 60, lv_tick_get());
    self->changed();
}

void TimerApp::onClear(lv_event_t* e) {
    auto* self = static_cast<TimerApp*>(lv_event_get_user_data(e));
    if (self->timer_.phase(lv_tick_get()) == Phase::Setting) {
        self->timer_.clear();
    } else {
        self->timer_.reset();
    }
    self->changed();
}

void TimerApp::onPrimary(lv_event_t* e) {
    auto* self = static_cast<TimerApp*>(lv_event_get_user_data(e));
    const uint32_t now = lv_tick_get();
    switch (self->timer_.phase(now)) {
        case Phase::Setting:
            self->timer_.start(now);
            break;
        case Phase::Running:
            self->timer_.pause(now);
            break;
        case Phase::Paused:
            self->timer_.resume(now);
            break;
        case Phase::Ringing:
            break;
    }
    self->changed();
}

void TimerApp::onStop(lv_event_t* e) {
    auto* self = static_cast<TimerApp*>(lv_event_get_user_data(e));
    self->timer_.reset();
    self->changed();
}

void TimerApp::onTick(lv_timer_t* timer) {
    static_cast<TimerApp*>(lv_timer_get_user_data(timer))->changed();
}

void TimerApp::changed() {
    const uint32_t now = lv_tick_get();
    const Phase phase = timer_.phase(now);
    state_.set(StateKey::TimerLeft, phase == Phase::Setting ? kIdle : timer_.secondsLeft(now));
    const bool ticking = phase == Phase::Running || phase == Phase::Ringing;
    if (ticking && tick_ == nullptr) {
        tick_ = lv_timer_create(onTick, kTickMs, this);
    } else if (!ticking && tick_ != nullptr) {
        lv_timer_delete(tick_);
        tick_ = nullptr;
    }
    if (shown_ || phase != lastPhase_) {
        refresh();
    }
    if (phase != lastPhase_) {
        lastPhase_ = phase;
        requestFocusCheck();
    }
}

void TimerApp::refresh() {
    const uint32_t tick = lv_tick_get();
    const Phase phase = timer_.phase(tick);
    const bool ring = phase == Phase::Ringing;
    const LocalTime now = time_source::now();
    const bool hour24 = state_.get(StateKey::TimeFormat) == 0;
    const bool timeValid = state_.get(StateKey::TimeValid) != 0;

    lv_obj_set_style_bg_color(screen_, theme::color(ring ? theme::rgb::kAlertBackground : theme::rgb::kBackground), 0);
    layout::setVisible(setter_, !ring);
    layout::setVisible(ringing_, ring);

    if (ring) {
        const auto length = durationText(timer_.duration());
        lv_label_set_text_static(ringTitle_, i18n::tr(Str::timer_done));
        i18n::format(ringDetailText_, i18n::tr(Str::timer_done_detail), {{"t", length.data()}});
        lv_label_set_text_static(ringDetail_, ringDetailText_.data());
        const auto over = durationText(static_cast<int32_t>(timer_.ringingMs(tick) / 1000));
        i18n::format(overdueText_, i18n::tr(Str::timer_overdue), {{"t", over.data()}});
        lv_label_set_text_static(overdue_, overdueText_.data());
        lv_label_set_text_static(stopLabel_, i18n::tr(Str::timer_stop));
        return;
    }

    clockText_ = clockText({.hour = now.hour, .minute = now.minute}, hour24);
    lv_label_set_text_static(clock_, timeValid ? clockText_.data() : "");
    lv_label_set_text_static(title_, i18n::tr(Str::app_timer));

    const int32_t left = timer_.secondsLeft(tick);
    digitsText_ = durationText(left);
    lv_label_set_text_static(digits_, digitsText_.data());
    lv_arc_set_value(arc_, timer_.permilleLeft(tick));

    switch (phase) {
        case Phase::Running: {
            const auto ends = clockText(addMinutes(now, (now.second + left) / 60), hour24);
            i18n::format(subText_, i18n::tr(Str::timer_ends), {{"t", ends.data()}});
            lv_label_set_text_static(sub_, timeValid ? subText_.data() : "");
            lv_label_set_text_static(primaryLabel_, i18n::tr(Str::timer_pause));
            break;
        }
        case Phase::Paused:
            lv_label_set_text_static(sub_, i18n::tr(Str::timer_paused));
            lv_label_set_text_static(primaryLabel_, i18n::tr(Str::timer_resume));
            break;
        case Phase::Setting:
        case Phase::Ringing:
            lv_label_set_text_static(sub_, left == 0 ? i18n::tr(Str::timer_set) : "");
            lv_label_set_text_static(primaryLabel_, i18n::tr(Str::timer_start));
            break;
    }
    const bool canStart = phase != Phase::Setting || left > 0;
    lv_obj_set_style_bg_opa(primary_, canStart ? LV_OPA_COVER : LV_OPA_40, 0);

    const char* minutes = i18n::tr(Str::unit_min);
    i18n::format(plus1Text_, "+1 {u}", {{"u", minutes}});
    i18n::format(plus5Text_, "+5 {u}", {{"u", minutes}});
    lv_label_set_text_static(plus1Label_, plus1Text_.data());
    lv_label_set_text_static(plus5Label_, plus5Text_.data());
}

}  // namespace hamd::apps
