#include "hamd/board.hpp"

#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_jd9853.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_axs5106.h"
#include "esp_lvgl_port.h"

namespace hamd::board {

namespace {

constexpr const char* kTag = "board";
constexpr spi_host_device_t kSpiHost = SPI2_HOST;
constexpr uint32_t kPixelClockHz = 80U * 1000U * 1000U;
constexpr int kDrawBufferLines = 32;  // partial buffers: no PSRAM on the C6
constexpr i2c_port_num_t kI2cPort = I2C_NUM_0;
constexpr ledc_mode_t kLedcMode = LEDC_LOW_SPEED_MODE;
constexpr ledc_channel_t kLedcChannel = LEDC_CHANNEL_0;
constexpr ledc_timer_t kLedcTimer = LEDC_TIMER_0;
constexpr uint32_t kLedcMaxDuty = (1U << 10U) - 1U;

esp_lcd_panel_io_handle_t g_io = nullptr;
esp_lcd_panel_handle_t g_panel = nullptr;
esp_lcd_touch_handle_t g_touch = nullptr;
i2c_master_bus_handle_t g_i2c = nullptr;

esp_err_t initBacklight() {
    ledc_timer_config_t timer{};
    timer.speed_mode = kLedcMode;
    timer.timer_num = kLedcTimer;
    timer.duty_resolution = LEDC_TIMER_10_BIT;
    timer.freq_hz = 5000;
    timer.clk_cfg = LEDC_AUTO_CLK;
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), kTag, "backlight timer");

    ledc_channel_config_t channel{};
    channel.speed_mode = kLedcMode;
    channel.channel = kLedcChannel;
    channel.timer_sel = kLedcTimer;
    channel.gpio_num = pins::kLcdBacklight;
    channel.duty = 0;
    return ledc_channel_config(&channel);
}

esp_err_t initDisplay() {
    spi_bus_config_t bus{};
    bus.sclk_io_num = pins::kSpiSclk;
    bus.mosi_io_num = pins::kSpiMosi;
    bus.miso_io_num = pins::kSpiMiso;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = kWidth * kDrawBufferLines * 2;
    ESP_RETURN_ON_ERROR(spi_bus_initialize(kSpiHost, &bus, SPI_DMA_CH_AUTO), kTag, "spi bus");

    // Same values as the driver's JD9853_PANEL_IO_SPI_CONFIG, set field by field for C++.
    esp_lcd_panel_io_spi_config_t io{};
    io.cs_gpio_num = pins::kLcdCs;
    io.dc_gpio_num = pins::kLcdDc;
    io.spi_mode = 0;
    io.pclk_hz = kPixelClockHz;
    io.trans_queue_depth = 10;
    io.lcd_cmd_bits = 8;
    io.lcd_param_bits = 8;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(kSpiHost), &io, &g_io), kTag,
                        "panel io");

    esp_lcd_panel_dev_config_t dev{};
    dev.reset_gpio_num = pins::kLcdRst;
    dev.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    dev.bits_per_pixel = 16;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_jd9853(g_io, &dev, &g_panel), kTag, "panel");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(g_panel), kTag, "panel reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(g_panel), kTag, "panel init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(g_panel, true), kTag, "panel invert");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(g_panel, kPanelColumnOffset, 0), kTag, "panel gap");
    return esp_lcd_panel_disp_on_off(g_panel, true);
}

esp_err_t initTouch() {
    i2c_master_bus_config_t bus{};
    bus.clk_source = I2C_CLK_SRC_DEFAULT;
    bus.i2c_port = kI2cPort;
    bus.scl_io_num = pins::kI2cScl;
    bus.sda_io_num = pins::kI2cSda;
    bus.glitch_ignore_cnt = 7;
    bus.flags.enable_internal_pullup = 1;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus, &g_i2c), kTag, "i2c bus");

    i2c_device_config_t dev{};
    dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev.device_address = ESP_LCD_TOUCH_IO_I2C_AXS5106_ADDRESS;
    dev.scl_speed_hz = 400000;
    i2c_master_dev_handle_t handle = nullptr;
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(g_i2c, &dev, &handle), kTag, "touch device");

    esp_lcd_touch_config_t cfg{};
    cfg.x_max = kWidth;
    cfg.y_max = kHeight;
    cfg.rst_gpio_num = pins::kTouchRst;
    cfg.int_gpio_num = pins::kTouchInt;
    cfg.flags.mirror_x = 1;  // portrait, as in Waveshare's example
    return esp_lcd_touch_new_i2c_axs5106(handle, &cfg, &g_touch);
}

esp_err_t initLvgl() {
    lvgl_port_cfg_t port = ESP_LVGL_PORT_INIT_CONFIG();
    port.task_priority = 4;
    port.task_stack = 8 * 1024;
    port.task_max_sleep_ms = 500;
    ESP_RETURN_ON_ERROR(lvgl_port_init(&port), kTag, "lvgl port");

    lvgl_port_display_cfg_t disp{};
    disp.io_handle = g_io;
    disp.panel_handle = g_panel;
    disp.buffer_size = static_cast<uint32_t>(kWidth * kDrawBufferLines);
    disp.double_buffer = true;
    disp.hres = kWidth;
    disp.vres = kHeight;
    disp.color_format = LV_COLOR_FORMAT_RGB565;
    disp.flags.buff_dma = true;
    disp.flags.swap_bytes = true;
    lv_display_t* display = lvgl_port_add_disp(&disp);
    ESP_RETURN_ON_FALSE(display != nullptr, ESP_FAIL, kTag, "lvgl display");

    lvgl_port_touch_cfg_t touch{};
    touch.disp = display;
    touch.handle = g_touch;
    ESP_RETURN_ON_FALSE(lvgl_port_add_touch(&touch) != nullptr, ESP_FAIL, kTag, "lvgl touch");
    return ESP_OK;
}

}  // namespace

esp_err_t init() {
    ESP_RETURN_ON_ERROR(initBacklight(), kTag, "backlight");
    ESP_RETURN_ON_ERROR(initDisplay(), kTag, "display");
    ESP_RETURN_ON_ERROR(initTouch(), kTag, "touch");
    return initLvgl();
}

void setBacklight(uint8_t percent) {
    const uint32_t p = percent > 100 ? 100U : percent;
    ledc_set_duty(kLedcMode, kLedcChannel, (p * kLedcMaxDuty) / 100U);
    ledc_update_duty(kLedcMode, kLedcChannel);
}

LvglLock::LvglLock() {
    lvgl_port_lock(0);
}
LvglLock::~LvglLock() {
    lvgl_port_unlock();
}

}  // namespace hamd::board
