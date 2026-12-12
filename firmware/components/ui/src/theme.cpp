#include "hamd/theme.hpp"

namespace hamd::theme {

const Fonts& fonts() {
    static const Fonts kFonts{
        .status = &inter_11_semibold,
        .body = &inter_13_medium,
        .title = &inter_15_bold,
        .emphasis = &inter_17_semibold,
        .headline = &inter_22_bold,
        .number = &inter_display_40_bold,
        .clockBold = &inter_display_104_bold,
        .clockLight = &inter_display_104_light,
    };
    return kFonts;
}

void styleScreen(lv_obj_t* screen) {
    lv_obj_set_style_bg_color(screen, color(rgb::kBackground), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(screen, color(rgb::kText), 0);
    lv_obj_set_style_text_font(screen, fonts().body, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
}

}  // namespace hamd::theme
