# Vendored driver

Copied unmodified from Waveshare's board examples:
https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47 at commit `643e6d1a0673190658bfc149c97ff8218daf2973`,
path `examples/esp-idf/03_lvgl_example/components/esp_lcd_touch_axs5106`.

License: Apache-2.0 (see `LICENSE`, Copyright 2026 Waveshare).

Why vendored: it is a small single-maintainer driver; a pinned, reviewed copy
can be patched here if needed (see docs/design.md, section 7.2). Record any
local change below.

## Local changes

- Added `idf_component.yml` declaring the `espressif/esp_lcd_touch` dependency (the upstream example declared it in its `main`).
