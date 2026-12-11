#include "clock/stack_face.hpp"

#include <cstdio>

#include "hamd/i18n.hpp"
#include "hamd/theme.hpp"
#include "hamd/widgets.hpp"

namespace hamd::apps {

namespace {
// Layout from the UI spec (ClockStack): 104 px digits on a 96 px rhythm.
// LVGL places a label by its font's full line box (ascender to descender),
// which is taller than the digits, so the boxes overlap on purpose.
constexpr int32_t kHoursY = 19;
constexpr int32_t kMinutesY = 115;
constexpr int32_t kDateY = 234;
constexpr int32_t kHintY = 258;
constexpr int32_t kDigitTracking = -5;
}  // namespace

void StackFace::build(lv_obj_t* parent) {
    const auto& f = theme::fonts();
    const int32_t textWidth = theme::kScreenWidth - (2 * theme::kSidePadding);

    hours_ = ui::label(parent, {.font = f.clockBold, .color = theme::rgb::kText, .letterSpace = kDigitTracking});
    lv_obj_align(hours_, LV_ALIGN_TOP_MID, 0, kHoursY);

    minutes_ = ui::label(parent, {.font = f.clockLight, .color = theme::rgb::kAccent, .letterSpace = kDigitTracking});
    lv_obj_align(minutes_, LV_ALIGN_TOP_MID, 0, kMinutesY);

    date_ = ui::label(parent, {.font = f.body, .color = theme::rgb::kMuted, .width = textWidth, .maxLines = 1});
    lv_obj_align(date_, LV_ALIGN_TOP_MID, 0, kDateY);

    hint_ = ui::label(parent, {.font = f.status, .color = theme::rgb::kAccent, .width = textWidth, .maxLines = 2});
    lv_obj_align(hint_, LV_ALIGN_TOP_MID, 0, kHintY);
}

void StackFace::update(const ClockView& view) {
    if (!view.valid) {
        static_cast<void>(std::snprintf(hoursText_, sizeof hoursText_, "--"));
        static_cast<void>(std::snprintf(minutesText_, sizeof minutesText_, "--"));
        lv_label_set_text_static(hours_, hoursText_);
        lv_label_set_text_static(minutes_, minutesText_);
        lv_label_set_text_static(date_, i18n::tr(i18n::Str::clock_waiting));
        lv_label_set_text_static(hint_, view.setupHint ? i18n::tr(i18n::Str::clock_setup_hint) : "");
        return;
    }

    int hour = view.time.hour;
    if (!view.hour24) {
        hour = hour % 12 == 0 ? 12 : hour % 12;
    }
    static_cast<void>(std::snprintf(hoursText_, sizeof hoursText_, view.hour24 ? "%02d" : "%d", hour));
    static_cast<void>(std::snprintf(minutesText_, sizeof minutesText_, "%02d", view.time.minute));

    char day[4];
    static_cast<void>(std::snprintf(day, sizeof day, "%d", view.time.day));
    i18n::format(dateText_, i18n::tr(i18n::Str::clock_date_short),
                 {{"wd", i18n::tr(i18n::StrList::clock_weekday_short, static_cast<std::size_t>(view.time.weekday))},
                  {"d", day},
                  {"mon", i18n::tr(i18n::StrList::clock_month_short, static_cast<std::size_t>(view.time.month))}});

    lv_label_set_text_static(hours_, hoursText_);
    lv_label_set_text_static(minutes_, minutesText_);
    lv_label_set_text_static(date_, dateText_);
    lv_label_set_text_static(hint_, "");
}

}  // namespace hamd::apps
