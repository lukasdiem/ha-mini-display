/* LVGL configuration for the host simulator and tests.
 * Mirrors the device settings in firmware/sdkconfig.defaults where it matters
 * for layout: colour depth, memory pool size, enabled widgets.
 * Everything not set here uses LVGL's defaults (lv_conf_internal.h). */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16

/* Same pool as the device (CONFIG_LV_MEM_SIZE_KILOBYTES), so the simulator
 * runs out of memory where the device would. */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_BUILTIN
#define LV_MEM_SIZE (96 * 1024U)

#define LV_USE_OS LV_OS_NONE
#define LV_DEF_REFR_PERIOD 33

#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1
#define LV_USE_ASSERT_OBJ 1

/* Wi-Fi setup screen (CONFIG_LV_USE_QRCODE) */
#define LV_USE_QRCODE 1

#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#ifdef HAMD_SIM_SDL
#define LV_USE_SDL 1
#define LV_SDL_INCLUDE_PATH <SDL2/SDL.h>
#endif

#endif /* LV_CONF_H */
