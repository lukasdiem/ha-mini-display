#include "hamd/widgets.hpp"

#include <cstdint>

#include "hamd/theme.hpp"

namespace hamd::ui {

lv_obj_t* label(lv_obj_t* parent, const LabelSpec& spec) {
    lv_obj_t* obj = lv_label_create(parent);
    lv_label_set_text_static(obj, "");
    if (spec.font != nullptr) {
        lv_obj_set_style_text_font(obj, spec.font, 0);
    }
    lv_obj_set_style_text_color(obj, theme::color(spec.color), 0);
    lv_obj_set_style_text_align(obj, spec.align, 0);
    lv_obj_set_style_text_letter_space(obj, spec.letterSpace, 0);
    lv_obj_set_width(obj, spec.width);
    lv_obj_set_height(obj, LV_SIZE_CONTENT);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_MODE_WRAP);
    // The overflow rule travels with the object so tools can check it.
    lv_obj_set_user_data(
        obj, reinterpret_cast<void*>(static_cast<uintptr_t>(spec.maxLines)));  // NOLINT(performance-no-int-to-ptr)
    return obj;
}

uint8_t maxLines(const lv_obj_t* label) {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): LVGL getters take non-const
    return static_cast<uint8_t>(reinterpret_cast<uintptr_t>(lv_obj_get_user_data(const_cast<lv_obj_t*>(label))));
}

}  // namespace hamd::ui
