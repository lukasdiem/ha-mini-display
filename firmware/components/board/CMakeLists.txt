# board: everything specific to the Waveshare ESP32-C6-Touch-LCD-1.47.
# Another board is a new board component with the same header.
idf_component_register(
  SRCS src/board.cpp
  INCLUDE_DIRS include
  REQUIRES esp_lcd esp_driver_spi esp_driver_i2c esp_driver_ledc esp_driver_gpio
           esp_lcd_jd9853 esp_lcd_touch_axs5106 espressif__esp_lvgl_port lvgl__lvgl)
