#pragma once

// Icons drawn from LVGL lines and shapes, so they scale, take any colour and
// need no image assets or symbol font. Each returns a container of the given
// size; position it like any object.

#include <cstdint>

#include "lvgl.h"

namespace hamd::apps::icons {

// Filled circle with a check mark.
lv_obj_t* check(lv_obj_t* parent, int32_t size, uint32_t circle, uint32_t mark);

// Flame with a slash: "no open fire".
lv_obj_t* noFlame(lv_obj_t* parent, int32_t size, uint32_t color);

// Front-loader outlines, 24 x 28.
lv_obj_t* washer(lv_obj_t* parent, uint32_t color);
lv_obj_t* dryer(lv_obj_t* parent, uint32_t color);

}  // namespace hamd::apps::icons
