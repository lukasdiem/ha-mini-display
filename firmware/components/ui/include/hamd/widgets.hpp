#pragma once

// Small helpers over LVGL's C API for the widgets every app needs. They apply
// the theme and record each label's overflow rule, which the simulator's
// text-fit check reads back.

#include <cstdint>

#include "lvgl.h"

namespace hamd::ui {

struct LabelSpec {
    const lv_font_t* font = nullptr;  // theme::fonts().*
    uint32_t color = 0xEEF2F6;        // theme::rgb::*
    int32_t width = LV_SIZE_CONTENT;  // fixed px width, or LV_SIZE_CONTENT for one-liners
    uint8_t maxLines = 1;             // wrap up to this many lines; more is a fit error
    lv_text_align_t align = LV_TEXT_ALIGN_CENTER;
    int32_t letterSpace = 0;
};

lv_obj_t* label(lv_obj_t* parent, const LabelSpec& spec);

// Overflow rule recorded by label(); 0 for labels not made by label().
uint8_t maxLines(const lv_obj_t* label);

}  // namespace hamd::ui
