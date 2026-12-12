#pragma once

// Small LVGL building blocks shared by the apps.

#include <cstdint>

#include "lvgl.h"

namespace hamd::apps::layout {

// A transparent, non-scrolling container that passes taps and swipes on.
lv_obj_t* plain(lv_obj_t* parent);

// A filled rectangle (cards, buttons, banners); not clickable until a handler is added.
lv_obj_t* panel(lv_obj_t* parent, int32_t width, int32_t height, int32_t radius, uint32_t color);

// A circle of the given diameter, centred horizontally with its centre at centerY.
lv_obj_t* circle(lv_obj_t* parent, int32_t diameter, int32_t centerY);

// A button: a panel that calls cb(e) with user data on click.
lv_obj_t* button(lv_obj_t* parent, int32_t width, int32_t height, uint32_t color, lv_event_cb_t cb, void* user);

void setVisible(lv_obj_t* obj, bool visible);

}  // namespace hamd::apps::layout
