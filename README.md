# ha-mini-display

[![Release](https://img.shields.io/github/v/release/lukasdiem/ha-mini-display?include_prereleases&sort=semver&label=release)](https://github.com/lukasdiem/ha-mini-display/releases/latest)
[![CI](https://img.shields.io/github/actions/workflow/status/lukasdiem/ha-mini-display/ci.yml?branch=main&label=CI)](https://github.com/lukasdiem/ha-mini-display/actions/workflows/ci.yml)
[![Security](https://img.shields.io/github/actions/workflow/status/lukasdiem/ha-mini-display/security.yml?branch=main&label=security)](https://github.com/lukasdiem/ha-mini-display/actions/workflows/security.yml)
[![Docs](https://img.shields.io/github/actions/workflow/status/lukasdiem/ha-mini-display/docs.yml?branch=main&label=docs)](https://github.com/lukasdiem/ha-mini-display/actions/workflows/docs.yml)

A small Home Assistant display on the Waveshare ESP32-C6-Touch-LCD-1.47 (172x320, touch),
talking to Home Assistant over Zigbee. It shows a clock, and takes over the screen for
alerts (e.g. "range hood on, don't light the fireplace") and laundry timers.

Status: early. The firmware scaffold, simulator and CI are in place; Zigbee, settings,
power management and OTA follow step by step. Documentation: **[lukasdiem.github.io/ha-mini-display](https://lukasdiem.github.io/ha-mini-display/)**
(design: [docs/design.md](docs/design.md)).

## Quick start

Only Docker is needed for the firmware; the simulator needs cmake, ninja, a C++20
compiler and Python 3 with PyYAML.

```sh
make build   # firmware, in the pinned ESP-IDF image   -> firmware/build/ha-mini-display.bin
make sim     # every screen in every language            -> build/screens/index.html
make test    # unit tests with AddressSanitizer + UBSan
make check   # everything CI checks except the firmware build
```

More in [docs/development.md](docs/development.md). Releases are signed for Secure Boot:
[docs/release-signing.md](docs/release-signing.md).

## Layout

```
firmware/            ESP-IDF project (C++20, LVGL 9)
  components/core    state store, time source (no ESP-IDF or LVGL)
  components/ui      theme, fonts, translations, app manager
  components/apps    clock (more to come)
  components/board   Waveshare board bring-up: LCD, touch, backlight
  components/esp_lcd_*  vendored Waveshare drivers (Apache-2.0)
host/                simulator and unit tests, built from the same sources
i18n/                one YAML file per language
tools/               translation compiler, font generator
.github/workflows/   CI, security checks, signed releases
```
