#include "laundry/laundry_app.hpp"

#include <cstdio>

#include "common/icons.hpp"
#include "hamd/widgets.hpp"

namespace hamd::apps {

namespace {

using i18n::Str;

// Layout (172 x 320), from the UI spec's LaundryBoth and LaundryDone screens.
constexpr int32_t kInset = 10;
constexpr int32_t kClockY = 10;
constexpr int32_t kTitleY = 30;
constexpr int32_t kFirstCardY = 64;
constexpr int32_t kCardHeight = 104;
constexpr int32_t kCardGap = 8;
constexpr int32_t kCardPad = 12;
constexpr int32_t kNameY = 8;
constexpr int32_t kNumberY = 30;
constexpr int32_t kBarY = 78;
constexpr int32_t kEndsY = 84;
constexpr int32_t kCheckSize = 64;
constexpr int32_t kCheckY = 62;
constexpr int32_t kDoneTextY = 140;
constexpr int32_t kButtonHeight = 46;
constexpr int32_t kButtonBottom = 24;  // above the page dots
constexpr uint32_t kTickMs = 1000;

lv_obj_t* plain(lv_obj_t* parent) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return obj;
}

void setVisible(lv_obj_t* obj, bool visible) {
    if (visible) {
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

}  // namespace

void LaundryApp::build(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    const int32_t textWidth = theme::kScreenWidth - (2 * theme::kSidePadding);

    clock_ = ui::label(screen, {.font = f.body, .color = theme::rgb::kMuted, .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(clock_, theme::kSidePadding, kClockY);

    // ---- Cards
    cardsView_ = plain(screen);
    lv_obj_set_size(cardsView_, LV_PCT(100), LV_PCT(100));
    title_ = ui::label(
        cardsView_, {.font = f.headline, .color = theme::rgb::kText, .width = textWidth, .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(title_, theme::kSidePadding, kTitleY);
    for (Machine& m : machines_) {
        buildCard(m, cardsView_);
    }

    buildDone(screen);
    for (Machine& m : machines_) {
        m.remaining = state_.get(m.key);
        if (running(m.remaining)) {
            m.total = m.remaining;
        }
    }
    refresh();
}

void LaundryApp::buildCard(Machine& m, lv_obj_t* parent) {
    const auto& f = theme::fonts();
    const int32_t cardWidth = theme::kScreenWidth - (2 * kInset);
    const int32_t inner = cardWidth - (2 * kCardPad);

    m.card = plain(parent);
    lv_obj_set_size(m.card, cardWidth, kCardHeight);
    lv_obj_set_style_radius(m.card, 16, 0);
    lv_obj_set_style_bg_color(m.card, theme::color(theme::rgb::kSurface), 0);
    lv_obj_set_style_bg_opa(m.card, LV_OPA_COVER, 0);

    m.label =
        ui::label(m.card, {.font = f.title, .color = theme::rgb::kText, .width = inner, .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(m.label, kCardPad, kNameY);

    m.number = ui::label(m.card, {.font = f.number, .color = theme::rgb::kText, .letterSpace = -1});
    lv_obj_set_pos(m.number, kCardPad, kNumberY);
    m.unit = ui::label(m.card, {.font = f.body, .color = theme::rgb::kMuted});
    lv_obj_align_to(m.unit, m.number, LV_ALIGN_OUT_RIGHT_BOTTOM, 5, -6);

    lv_obj_t* icon = m.dryer ? icons::dryer(m.card, m.color) : icons::washer(m.card, m.color);
    lv_obj_align(icon, LV_ALIGN_TOP_RIGHT, -kCardPad, kNumberY + 10);

    m.bar = lv_bar_create(m.card);
    lv_obj_remove_style_all(m.bar);
    lv_obj_set_size(m.bar, inner, 4);
    lv_obj_set_pos(m.bar, kCardPad, kBarY);
    lv_obj_set_style_radius(m.bar, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(m.bar, 2, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(m.bar, theme::color(theme::rgb::kSurface2), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(m.bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(m.bar, theme::color(m.color), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(m.bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_bar_set_range(m.bar, 0, 1000);

    m.ends =
        ui::label(m.card, {.font = f.body, .color = theme::rgb::kMuted, .width = inner, .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(m.ends, kCardPad, kEndsY);
}

void LaundryApp::buildDone(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    const int32_t textWidth = theme::kScreenWidth - (2 * kInset);

    doneView_ = plain(screen);
    lv_obj_set_size(doneView_, LV_PCT(100), LV_PCT(100));
    lv_obj_t* check = icons::check(doneView_, kCheckSize, theme::rgb::kOk, theme::rgb::kBackground);
    lv_obj_align(check, LV_ALIGN_TOP_MID, 0, kCheckY);

    lv_obj_t* text = plain(doneView_);
    lv_obj_set_size(text, textWidth, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(text, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(text, 4, 0);
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, kDoneTextY);
    doneTitle_ = ui::label(text, {.font = f.headline, .color = theme::rgb::kText, .width = textWidth, .maxLines = 2});
    doneAt_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = textWidth});
    doneHint_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = textWidth, .maxLines = 2});

    lv_obj_t* ok = lv_obj_create(doneView_);
    lv_obj_remove_style_all(ok);
    lv_obj_set_size(ok, textWidth, kButtonHeight);
    lv_obj_set_style_radius(ok, 14, 0);
    lv_obj_set_style_bg_color(ok, theme::color(theme::rgb::kSurface2), 0);
    lv_obj_set_style_bg_opa(ok, LV_OPA_COVER, 0);
    lv_obj_align(ok, LV_ALIGN_BOTTOM_MID, 0, -kButtonBottom);
    lv_obj_add_event_cb(ok, onOk, LV_EVENT_CLICKED, this);
    okLabel_ = ui::label(ok, {.font = f.title, .color = theme::rgb::kText});
    lv_obj_center(okLabel_);
}

void LaundryApp::onShow() {
    refresh();
    if (timer_ == nullptr) {
        timer_ = lv_timer_create(onTick, kTickMs, this);
    }
}

void LaundryApp::onHide() {
    if (timer_ != nullptr) {
        lv_timer_delete(timer_);
        timer_ = nullptr;
    }
}

void LaundryApp::onState(StateKey key) {
    for (Machine& m : machines_) {
        if (m.key == key) {
            update(m);
        }
    }
    if (key == StateKey::TimeFormat || key == StateKey::TimeValid) {
        refresh();
    }
}

void LaundryApp::update(Machine& m) {
    const int32_t before = m.remaining;
    const int32_t now = state_.get(m.key);
    m.remaining = now;

    if (running(now)) {
        if (!running(before) || now > m.total) {
            m.total = now;  // a new run (or a longer estimate)
        }
        m.done = false;
    } else if (running(before) && (now == 0 || before <= kFinishSlackMin)) {
        const LocalTime t = time_source::now();
        m.done = true;
        m.doneAtTick = lv_tick_get();
        m.finishedAt = {.hour = t.hour, .minute = t.minute};
    }
    refresh();
}

Priority LaundryApp::wantsFocus() const {
    for (const Machine& m : machines_) {
        if (m.done || running(m.remaining)) {
            return Priority::Info;
        }
    }
    return Priority::None;
}

LaundryApp::Machine* LaundryApp::pendingDone() {
    for (Machine& m : machines_) {
        if (m.done) {
            return &m;
        }
    }
    return nullptr;
}

void LaundryApp::onOk(lv_event_t* e) {
    auto* self = static_cast<LaundryApp*>(lv_event_get_user_data(e));
    if (Machine* m = self->pendingDone()) {
        m->done = false;
    }
    self->refresh();
    self->requestFocusCheck();
}

void LaundryApp::onTick(lv_timer_t* timer) {
    auto* self = static_cast<LaundryApp*>(lv_timer_get_user_data(timer));
    bool forgot = false;
    for (Machine& m : self->machines_) {
        if (m.done && lv_tick_elaps(m.doneAtTick) >= kDoneForgetMs) {
            m.done = false;
            forgot = true;
        }
    }
    self->refresh();
    if (forgot) {
        self->requestFocusCheck();
    }
}

void LaundryApp::refresh() {
    const LocalTime now = time_source::now();
    const bool hour24 = state_.get(StateKey::TimeFormat) == 0;
    const bool timeValid = state_.get(StateKey::TimeValid) != 0;

    clockText_ = clockText({.hour = now.hour, .minute = now.minute}, hour24);
    lv_label_set_text_static(clock_, timeValid ? clockText_.data() : "");

    Machine* done = pendingDone();
    setVisible(doneView_, done != nullptr);
    setVisible(cardsView_, done == nullptr);
    if (done != nullptr) {
        const auto at = clockText(done->finishedAt, hour24);
        lv_label_set_text_static(doneTitle_, i18n::tr(done->doneTitle));
        i18n::format(doneAtText_, i18n::tr(Str::laundry_finished_at), {{"t", at.data()}});
        lv_label_set_text_static(doneAt_, doneAtText_.data());
        lv_label_set_text_static(doneHint_, i18n::tr(Str::laundry_unload));
        lv_label_set_text_static(okLabel_, i18n::tr(Str::laundry_ok));
        return;
    }

    lv_label_set_text_static(title_, i18n::tr(Str::app_laundry));
    int32_t y = kFirstCardY;
    for (Machine& m : machines_) {
        const bool show = running(m.remaining);
        setVisible(m.card, show);
        if (show) {
            lv_obj_set_pos(m.card, kInset, y);
            y += kCardHeight + kCardGap;
            refreshCard(m, now, hour24, timeValid);
        }
    }
}

void LaundryApp::refreshCard(Machine& m, const LocalTime& now, bool hour24, bool timeValid) {
    lv_label_set_text_static(m.label, i18n::tr(m.name));
    if (m.remaining < 60) {
        static_cast<void>(
            std::snprintf(m.numberText.data(), m.numberText.size(), "%ld", static_cast<long>(m.remaining)));
        lv_label_set_text_static(m.unit, i18n::tr(Str::laundry_min));
    } else {
        static_cast<void>(std::snprintf(m.numberText.data(), m.numberText.size(), "%ld:%02ld",
                                        static_cast<long>(m.remaining / 60), static_cast<long>(m.remaining % 60)));
        lv_label_set_text_static(m.unit, i18n::tr(Str::laundry_hours));
    }
    lv_label_set_text_static(m.number, m.numberText.data());
    lv_obj_align_to(m.unit, m.number, LV_ALIGN_OUT_RIGHT_BOTTOM, 5, -6);

    const int32_t total = m.total > 0 ? m.total : m.remaining;
    const int32_t doneShare = total > 0 ? ((total - m.remaining) * 1000) / total : 0;
    lv_bar_set_value(m.bar, doneShare, LV_ANIM_OFF);

    const auto ends = clockText(addMinutes(now, m.remaining), hour24);
    i18n::format(m.endsText, i18n::tr(Str::laundry_ends), {{"t", ends.data()}});
    lv_label_set_text_static(m.ends, timeValid ? m.endsText.data() : "");
}

}  // namespace hamd::apps
