#pragma once

// The one theme file: colours, fonts, sizes. Apps take every visual value from
// here, so a new palette or font is a change in this file only.
// Palette: "Midnight Teal" from the UI spec.

#include <cstdint>

#include "lvgl.h"

LV_FONT_DECLARE(inter_11_semibold)
LV_FONT_DECLARE(inter_13_medium)
LV_FONT_DECLARE(inter_15_bold)
LV_FONT_DECLARE(inter_17_semibold)
LV_FONT_DECLARE(inter_22_bold)
LV_FONT_DECLARE(inter_display_40_bold)
LV_FONT_DECLARE(inter_display_104_bold)
LV_FONT_DECLARE(inter_display_104_light)

namespace hamd::theme {

// ---- Colours (0xRRGGBB)
namespace rgb {
inline constexpr uint32_t kBackground = 0x0A0E13;
inline constexpr uint32_t kSurface = 0x151B23;   // cards, chips, back button
inline constexpr uint32_t kSurface2 = 0x1F2731;  // tracks, inactive toggles
inline constexpr uint32_t kLine = 0x2A3441;
inline constexpr uint32_t kText = 0xEEF2F6;
inline constexpr uint32_t kMuted = 0x9AA7B5;   // secondary text, 4.5:1 on background
inline constexpr uint32_t kDim = 0x3A4654;     // inactive dots and ticks
inline constexpr uint32_t kAccent = 0x2DD4BF;  // teal
inline constexpr uint32_t kWasher = 0x60A5FA;
inline constexpr uint32_t kDryer = 0xFB923C;
inline constexpr uint32_t kAlert = 0xFFB020;
inline constexpr uint32_t kAlertBackground = 0x130E07;  // alert screen: warm near-black
inline constexpr uint32_t kAlertRing = 0x6B4A12;        // rings around the alert icon
inline constexpr uint32_t kDanger = 0xF87171;
inline constexpr uint32_t kOk = 0x34D399;
}  // namespace rgb

inline lv_color_t color(uint32_t rgb) {
    return lv_color_hex(rgb);
}

// ---- Fonts
struct Fonts {
    const lv_font_t* status;      // 11 px semibold: status bar, captions
    const lv_font_t* body;        // 13 px medium: dates, secondary lines
    const lv_font_t* title;       // 15 px bold: screen titles
    const lv_font_t* emphasis;    // 17 px semibold: weekday, list values
    const lv_font_t* headline;    // 22 px bold: alert and result headlines
    const lv_font_t* number;      // 40 px digits: laundry minutes
    const lv_font_t* clockBold;   // 104 px digits
    const lv_font_t* clockLight;  // 104 px digits
};
const Fonts& fonts();

// ---- Geometry
inline constexpr int32_t kScreenWidth = 172;
inline constexpr int32_t kScreenHeight = 320;
inline constexpr int32_t kCornerRadius = 22;  // the panel's rounded corners
inline constexpr int32_t kCornerSafe = 12;    // keep text out of this square in each corner
inline constexpr int32_t kSidePadding = 18;
inline constexpr int32_t kTouchTarget = 44;  // minimum touch size

// ---- Motion
inline constexpr uint32_t kTransitionMs = 220;

// Applies the background and text defaults to a new screen.
void styleScreen(lv_obj_t* screen);

}  // namespace hamd::theme
