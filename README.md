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

## Build and first flash

The first flash always goes over USB. A **development build** is safe to flash: it does not
enable Secure Boot or flash encryption, so nothing on the chip is changed permanently and you
can reflash as often as you like. (Release images are different; see
[docs/release-signing.md](docs/release-signing.md) before flashing one.)

**1. Build** (needs only [Docker](https://docs.docker.com/get-docker/)):

```sh
git clone https://github.com/lukasdiem/ha-mini-display.git
cd ha-mini-display
docker compose run --rm build        # or: make build
```

The first run downloads the ESP-IDF image (a few GB) and the firmware's components.
The result is in `firmware/build/`: `merged-binary.bin` (everything in one file, for the
browser flasher) plus the separate app, bootloader and partition table.

No Docker? Every CI run of a pull request or of `main` builds the same files: open the run
under **Actions > CI**, and download the `firmware-dev` artifact.

**2. Connect the board** with a USB-C data cable. It shows up as a serial port:
`/dev/ttyACM0` on Linux, `/dev/cu.usbmodem…` on macOS (`ls /dev/cu.usbmodem*`),
`COM…` on Windows (Device Manager). If no port appears, hold **BOOT**, plug the cable in,
then release BOOT.

**3. Flash**, using whichever of these suits you:

- **In the browser, nothing to install**: open Espressif's web flasher
  [espressif.github.io/esptool-js](https://espressif.github.io/esptool-js/) in **Chrome or Edge**
  (it needs Web Serial; Firefox and Safari lack it).
  1. Baudrate 460800, click **Connect** and pick the board's serial port.
  2. Flash Address `0x0`, choose `firmware/build/merged-binary.bin`.
  3. Click **Program**, wait until it reports the flash as done, then unplug and replug
     the USB cable to start the new firmware.

- **Linux**, all in Docker, with the serial monitor afterwards (exit with `Ctrl+]`):

  ```sh
  PORT=/dev/ttyACM0 docker compose run --rm flash    # or: make flash PORT=/dev/ttyACM0
  ```

- **macOS / Windows**: Docker cannot reach USB devices there, so flash from the host with
  esptool (Python 3):

  ```sh
  python3 -m pip install esptool
  make flash-host PORT=/dev/cu.usbmodem1101
  # without make:
  cd firmware/build
  python3 -m esptool --chip esp32c6 -p /dev/cu.usbmodem1101 -b 460800 write_flash @flash_args
  ```

After the reset the display shows the clock face. Until Zigbee is in (next step), it has no
time source, so it shows `--` and "Waiting for time".

### Testing the clock over Wi-Fi (developer option)

Until the display gets its time over Zigbee, a development build can join your Wi-Fi and set
the clock from the internet:

```sh
cp firmware/sdkconfig.dev.example firmware/sdkconfig.dev   # git-ignored
# edit firmware/sdkconfig.dev: Wi-Fi name, password, time zone
rm -f firmware/sdkconfig                                   # pick up the new settings
docker compose run --rm build
```

Then flash as above. Within a few seconds of booting the clock shows the time (2.4 GHz Wi-Fi only).
The serial log shows `time synced: ...`; Linux: `PORT=/dev/ttyACM0 docker compose run --rm flash`.

The password ends up in plain text in that build, so don't share the image. To switch it off,
delete `firmware/sdkconfig.dev` and `firmware/sdkconfig` and rebuild. Release builds never
include it.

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
