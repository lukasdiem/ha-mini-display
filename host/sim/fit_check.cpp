#include "fit_check.hpp"

#include <algorithm>
#include <cstring>
#include <string_view>

#include "hamd/theme.hpp"
#include "hamd/widgets.hpp"

namespace hamd::sim {

namespace {

struct LabelInfo {
    const char* text;
    const lv_font_t* font;
    int32_t letterSpace;
    int32_t lineSpace;
};

int32_t textWidth(std::string_view s, const LabelInfo& l) {
    std::string buf(s);
    lv_point_t size{};
    lv_text_get_size(&size, buf.c_str(), l.font, l.letterSpace, l.lineSpace, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

std::string quote(const char* text) {
    std::string s = "\"";
    s += text;
    s += "\"";
    return s;
}

void checkLabel(lv_obj_t* obj, std::vector<std::string>& out) {
    const LabelInfo l{
        lv_label_get_text(obj),
        lv_obj_get_style_text_font(obj, LV_PART_MAIN),
        lv_obj_get_style_text_letter_space(obj, LV_PART_MAIN),
        lv_obj_get_style_text_line_space(obj, LV_PART_MAIN),
    };
    if (l.text == nullptr || l.text[0] == '\0') {
        return;
    }
    const int32_t boxWidth = lv_obj_get_content_width(obj);
    const int32_t lineHeight = lv_font_get_line_height(l.font);

    // Labels that shorten their text by design (e.g. a network name ending in
    // "...") only get the position checks.
    const lv_label_long_mode_t mode = lv_label_get_long_mode(obj);
    const bool truncates = mode == LV_LABEL_LONG_MODE_DOTS || mode == LV_LABEL_LONG_MODE_CLIP;

    // Lines after wrapping at the label's width.
    lv_point_t wrapped{};
    lv_text_get_size(&wrapped, l.text, l.font, l.letterSpace, l.lineSpace, boxWidth, LV_TEXT_FLAG_NONE);
    const int32_t lines = (wrapped.y + l.lineSpace) / (lineHeight + l.lineSpace);
    const uint8_t allowed = ui::maxLines(obj);
    if (!truncates && allowed > 0 && lines > allowed) {
        out.push_back(quote(l.text) + " wraps to " + std::to_string(lines) + " lines, allowed " +
                      std::to_string(allowed) + " (width " + std::to_string(boxWidth) + " px)");
    }

    // Single words wider than the box.
    std::string_view text(l.text);
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find_first_of(" \n", start);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        const std::string_view word = text.substr(start, end - start);
        if (!truncates && !word.empty() && textWidth(word, l) > boxWidth) {
            out.push_back(quote(l.text) + ": word \"" + std::string(word) + "\" is wider than " +
                          std::to_string(boxWidth) + " px");
        }
        start = end + 1;
    }

    // Position: on screen and out of the rounded corners.
    lv_area_t a{};
    lv_obj_get_coords(obj, &a);
    if (a.x1 < 0 || a.y1 < 0 || a.x2 >= theme::kScreenWidth || a.y2 >= theme::kScreenHeight) {
        out.push_back(quote(l.text) + " is partly off screen");
    }
    // The text's own extent inside the box, for the corner check.
    const int32_t inkWidth = std::min(boxWidth, wrapped.x);
    int32_t inkX1 = a.x1;
    const lv_text_align_t align = lv_obj_get_style_text_align(obj, LV_PART_MAIN);
    if (align == LV_TEXT_ALIGN_CENTER) {
        inkX1 = a.x1 + ((boxWidth - inkWidth) / 2);
    } else if (align == LV_TEXT_ALIGN_RIGHT) {
        inkX1 = a.x2 - inkWidth;
    }
    const int32_t inkX2 = inkX1 + inkWidth;
    const int32_t c = theme::kCornerSafe;
    const bool left = inkX1 < c;
    const bool right = inkX2 > theme::kScreenWidth - c;
    const bool top = a.y1 < c;
    const bool bottom = a.y2 > theme::kScreenHeight - c;
    if ((left || right) && (top || bottom)) {
        out.push_back(quote(l.text) + " reaches into a rounded corner");
    }
}

void walk(lv_obj_t* obj, std::vector<std::string>& out) {
    if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }
    if (lv_obj_check_type(obj, &lv_label_class)) {
        checkLabel(obj, out);
    }
    const uint32_t n = lv_obj_get_child_count(obj);
    for (uint32_t i = 0; i < n; ++i) {
        walk(lv_obj_get_child(obj, static_cast<int32_t>(i)), out);
    }
}

}  // namespace

std::vector<std::string> checkTextFit(lv_obj_t* screen) {
    std::vector<std::string> out;
    lv_obj_update_layout(screen);
    walk(screen, out);
    return out;
}

}  // namespace hamd::sim
