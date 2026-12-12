#include "common/icons.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <numbers>

#include "hamd/theme.hpp"

namespace hamd::apps::icons {

namespace {

// Shapes are defined on a 24 x 24 grid and scaled per size. LVGL keeps a
// pointer to a line's points, so every scaled copy lives in a fixed pool.
constexpr int32_t kGrid = 24;
constexpr std::size_t kFlamePoints = 25;
constexpr std::size_t kPool = 32;

struct Polyline {
    std::array<lv_point_precise_t, kFlamePoints> pts{};
    uint32_t count = 0;
};

Polyline& allocate() {
    static std::array<Polyline, kPool> pool;
    static std::size_t used = 0;
    Polyline& p = pool[used % kPool];  // icons are built once at startup; wrap is a safety net
    ++used;
    p = Polyline{};
    return p;
}

lv_obj_t* box(lv_obj_t* parent, int32_t w, int32_t h) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, w, h);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

lv_obj_t* line(lv_obj_t* parent, const Polyline& p, int32_t width, uint32_t color) {
    lv_obj_t* obj = lv_line_create(parent);
    lv_line_set_points(obj, p.pts.data(), p.count);
    lv_obj_set_style_line_width(obj, width, 0);
    lv_obj_set_style_line_rounded(obj, true, 0);
    lv_obj_set_style_line_color(obj, theme::color(color), 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    return obj;
}

Polyline& scaled(std::initializer_list<lv_point_precise_t> grid, int32_t size, int32_t offset = 0) {
    Polyline& p = allocate();
    for (const auto& g : grid) {
        p.pts[p.count++] = {offset + ((g.x * size) / kGrid), offset + ((g.y * size) / kGrid)};
    }
    return p;
}

lv_obj_t* ring(lv_obj_t* parent, int32_t diameter, int32_t border, uint32_t color) {
    lv_obj_t* obj = box(parent, diameter, diameter);
    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(obj, border, 0);
    lv_obj_set_style_border_color(obj, theme::color(color), 0);
    return obj;
}

lv_obj_t* machine(lv_obj_t* parent, uint32_t color, int32_t height) {
    const int32_t width = (height * 6) / 7;
    const int32_t stroke = height >= 20 ? 2 : 1;
    lv_obj_t* body = box(parent, width, height);
    lv_obj_set_style_radius(body, (height * 5) / 28, 0);
    lv_obj_set_style_border_width(body, stroke, 0);
    lv_obj_set_style_border_color(body, theme::color(color), 0);
    lv_obj_t* door = ring(body, height / 2, stroke, color);
    lv_obj_align(door, LV_ALIGN_BOTTOM_MID, 0, -height / 7);
    return body;
}

}  // namespace

lv_obj_t* check(lv_obj_t* parent, int32_t size, uint32_t circle, uint32_t mark) {
    lv_obj_t* obj = box(parent, size, size);
    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(obj, theme::color(circle), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    const Polyline& p = scaled({{7, 12}, {10, 15}, {17, 8}}, size);
    line(obj, p, std::max<int32_t>(2, size / 16), mark);
    return obj;
}

lv_obj_t* noFlame(lv_obj_t* parent, int32_t size, uint32_t color) {
    lv_obj_t* obj = box(parent, size, size);
    // Teardrop: x = sin(t) * sin(t/2), y = cos(t); tip at the top.
    Polyline& flame = allocate();
    const double cx = size / 2.0;
    const double top = size * 0.12;
    const double height = size * 0.76;
    const double halfWidth = size * 0.30;
    for (std::size_t i = 0; i < kFlamePoints; ++i) {
        const double t = 2.0 * std::numbers::pi * static_cast<double>(i) / (kFlamePoints - 1);
        const double x = std::sin(t) * std::sin(t / 2.0);
        const double y = (1.0 - std::cos(t)) / 2.0;
        flame.pts[flame.count++] = {static_cast<int32_t>(std::lround(cx + (x * halfWidth))),
                                    static_cast<int32_t>(std::lround(top + (y * height)))};
    }
    const int32_t width = std::max<int32_t>(2, size / 12);
    line(obj, flame, width, color);
    line(obj, scaled({{4, 4}, {20, 20}}, size), width, color);
    return obj;
}

lv_obj_t* washer(lv_obj_t* parent, uint32_t color, int32_t height) {
    lv_obj_t* body = machine(parent, color, height);
    const int32_t width = (height * 6) / 7;
    line(body, scaled({{5, 4}, {9, 4}}, width), height >= 20 ? 2 : 1, color);  // control panel
    return body;
}

lv_obj_t* dryer(lv_obj_t* parent, uint32_t color, int32_t height) {
    lv_obj_t* body = machine(parent, color, height);
    const int32_t width = (height * 6) / 7;
    const int32_t stroke = height >= 20 ? 2 : 1;
    line(body, scaled({{5, 4}, {6, 4}}, width), stroke, color);  // two dots
    line(body, scaled({{9, 4}, {10, 4}}, width), stroke, color);
    return body;
}

lv_obj_t* cross(lv_obj_t* parent, int32_t size, uint32_t color) {
    lv_obj_t* obj = box(parent, size, size);
    const int32_t width = std::max<int32_t>(2, size / 8);
    line(obj, scaled({{5, 5}, {19, 19}}, size), width, color);
    line(obj, scaled({{19, 5}, {5, 19}}, size), width, color);
    return obj;
}

lv_obj_t* window(lv_obj_t* parent, int32_t size, uint32_t color) {
    lv_obj_t* obj = box(parent, size, size);
    const int32_t width = std::max<int32_t>(2, size / 12);
    // Frame, then the left sash's cross bar, then the right sash swung open.
    line(obj, scaled({{3, 3}, {21, 3}, {21, 21}, {3, 21}, {3, 3}}, size), width, color);
    line(obj, scaled({{12, 3}, {12, 21}}, size), width, color);
    line(obj, scaled({{3, 12}, {12, 12}}, size), width, color);
    line(obj, scaled({{12, 3}, {18, 7}, {18, 23}, {12, 21}}, size), width, color);
    return obj;
}

lv_obj_t* stopwatch(lv_obj_t* parent, int32_t size, uint32_t color) {
    lv_obj_t* obj = box(parent, size, size);
    const int32_t width = std::max<int32_t>(2, size / 12);
    const int32_t dial = (size * 18) / kGrid;
    lv_obj_t* face = ring(obj, dial, width, color);
    lv_obj_align(face, LV_ALIGN_BOTTOM_MID, 0, 0);
    line(obj, scaled({{10, 1}, {14, 1}}, size), width, color);    // crown
    line(obj, scaled({{12, 1}, {12, 5}}, size), width, color);    // stem
    line(obj, scaled({{12, 15}, {16, 11}}, size), width, color);  // hand
    return obj;
}

}  // namespace hamd::apps::icons
