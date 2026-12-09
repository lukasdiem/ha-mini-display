#pragma once

// Board support for the Waveshare ESP32-C6-Touch-LCD-1.47 (172x320 JD9853 LCD,
// AXS5106L touch). Pins from the board schematic and Waveshare's IDF examples.

#include <cstdint>

#include "driver/gpio.h"
#include "esp_err.h"

namespace hamd::board {

namespace pins {
inline constexpr gpio_num_t kSpiSclk = GPIO_NUM_1;
inline constexpr gpio_num_t kSpiMosi = GPIO_NUM_2;
inline constexpr gpio_num_t kSpiMiso = GPIO_NUM_3;
inline constexpr gpio_num_t kLcdCs = GPIO_NUM_14;
inline constexpr gpio_num_t kLcdDc = GPIO_NUM_15;
inline constexpr gpio_num_t kLcdRst = GPIO_NUM_22;
inline constexpr gpio_num_t kLcdBacklight = GPIO_NUM_23;
inline constexpr gpio_num_t kI2cSda = GPIO_NUM_18;
inline constexpr gpio_num_t kI2cScl = GPIO_NUM_19;
inline constexpr gpio_num_t kTouchInt = GPIO_NUM_21;  // light-sleep wake only
inline constexpr gpio_num_t kTouchRst = GPIO_NUM_20;
inline constexpr gpio_num_t kImuInt1 = GPIO_NUM_5;  // deep-sleep capable
inline constexpr gpio_num_t kImuInt2 = GPIO_NUM_6;
inline constexpr gpio_num_t kBatteryAdc = GPIO_NUM_0;
inline constexpr gpio_num_t kBootButton = GPIO_NUM_8;
}  // namespace pins

inline constexpr int kWidth = 172;
inline constexpr int kHeight = 320;
inline constexpr int kPanelColumnOffset = 34;  // the 172-px panel sits in a 240-px controller frame

// Brings up SPI, LCD, I2C, touch and LVGL (via esp_lvgl_port). Backlight stays off.
esp_err_t init();

// 0..100 %. 0 switches the backlight off.
void setBacklight(uint8_t percent);

// RAII guard for the LVGL mutex. Every LVGL call outside the LVGL task needs one.
class LvglLock {
public:
    LvglLock();
    ~LvglLock();
    LvglLock(const LvglLock&) = delete;
    LvglLock& operator=(const LvglLock&) = delete;
    LvglLock(LvglLock&&) = delete;
    LvglLock& operator=(LvglLock&&) = delete;
};

}  // namespace hamd::board
