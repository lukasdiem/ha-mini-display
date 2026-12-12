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
constexpr std::size_t kPool = 16;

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

lv_obj_t* machine(lv_obj_t* parent, uint32_t color) {
    constexpr int32_t kW = 24;
    constexpr int32_t kH = 28;
    lv_obj_t* body = box(parent, kW, kH);
    lv_obj_set_style_radius(body, 5, 0);
    lv_obj_set_style_border_width(body, 2, 0);
    lv_obj_set_style_border_color(body, theme::color(color), 0);
    lv_obj_t* door = ring(body, 14, 2, color);
    lv_obj_align(door, LV_ALIGN_BOTTOM_MID, 0, -4);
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

lv_obj_t* washer(lv_obj_t* parent, uint32_t color) {
    lv_obj_t* body = machine(parent, color);
    line(body, scaled({{5, 4}, {9, 4}}, kGrid), 2, color);  // control panel
    return body;
}

lv_obj_t* dryer(lv_obj_t* parent, uint32_t color) {
    lv_obj_t* body = machine(parent, color);
    line(body, scaled({{5, 4}, {6, 4}}, kGrid), 2, color);  // two dots
    line(body, scaled({{9, 4}, {10, 4}}, kGrid), 2, color);
    return body;
}

}  // namespace hamd::apps::icons
