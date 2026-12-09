# ha-mini-display: software design

Status: **draft**. Open decisions are marked _(pending)_ and use the recommended option until decided.
No firmware is implemented yet.

## 1. Hardware facts that drive the design

Board: Waveshare ESP32-C6-Touch-LCD-1.47 ([wiki](https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47)).

| Part | Detail | Consequence |
|---|---|---|
| SoC | ESP32-C6, 512 KB SRAM, 8 MB flash, **no PSRAM** | LVGL uses partial draw buffers (~1/10 screen), not a full 110 KB framebuffer |
| Radio | Wi-Fi 6 and 802.15.4 share **one** RF path | Zigbee and Wi-Fi time-share; Wi-Fi use pauses Zigbee |
| LCD | JD9853, 172x320, SPI (CS 14, DC 15, RST 22, BL 23) | Panel has its own GRAM, so the MCU can sleep while a static image stays on screen; backlight is the main power draw |
| Touch | AXS5106L, I2C (SDA 18, SCL 19), INT **GPIO21**, RST 20 | GPIO21 can wake from **light sleep only**; deep sleep wake on the C6 is limited to GPIO0 to 7 ([ESP-IDF sleep modes](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32c6/api-reference/system/sleep_modes.html)) |
| IMU | QMI8658A, INT1 GPIO5, INT2 GPIO6 | Tap or tilt can wake from deep sleep (GPIO5/6 are LP IOs) |
| Power | ETA6098 charger, battery ADC on GPIO0 (VBAT = 3 x ADC) | Firmware can detect USB vs battery and pick a sleep policy |
| Button | BOOT on GPIO8 | Usable as a "pair / reset" button while awake |

## 2. Framework decision: **ESP-IDF + LVGL 9** (decided)

| | ESP-IDF + LVGL 9 | PlatformIO (ESP-IDF) | ESPHome + LVGL |
|---|---|---|---|
| Zigbee | Full esp-zigbee-sdk: custom clusters, sleepy end device, OTA client | Same code | [Zigbee component](https://esphome.io/components/zigbee/) on C6 exposes only binary_sensor, sensor, switch, number; docs say H2 is more reliable than C6 |
| Zigbee OTA | Yes (ZCL OTA Upgrade cluster) | Yes | No |
| Signed apps / secure boot | Native (Secure Boot v2, signed app images) | Possible, less documented | Not supported out of the box |
| Board drivers | ESP-IDF components exist for JD9853 and AXS5106L, plus Waveshare's IDF demo | Same | JD9853 not in `mipi_spi`; AXS5106 touch only in an unmerged docs preview |
| Effort | Most code, best control | Same code, slower to pick up new IDF releases | Least code, but hits the limits above |

**Recommendation: plain ESP-IDF (v5.5 LTS line or newer) with the IDF Component Manager**, built locally with `idf.py` and in CI with `espressif/esp-idf-ci-action`. ESPHome cannot cover Zigbee OTA, signing, or a rich HA-to-device data model today. PlatformIO adds a layer without adding capability.

## 3. Architecture

```
+-------------------------------------------------------------+
| apps/            clock | alert | laundry | (future apps)      |
|   each implements app_t: init, show, hide, on_state, priority |
+-------------------------------------------------------------+
| ui/  app_manager (stack + priority), theme (colors, fonts),   |
|      transitions, LVGL screen per app                         |
+-------------------------------------------------------------+
| core/ state_store (typed key/value + change events)           |
|       power_manager (sleep policy, backlight, wake sources)   |
|       settings (NVS: clockface, brightness, timeouts)         |
+-------------------------------------------------------------+
| zigbee/ endpoint + clusters, time sync, OTA client            |
| drivers/ jd9853 panel, axs5106l touch, qmi8658 imu, battery   |
+-------------------------------------------------------------+
| ESP-IDF, FreeRTOS, LVGL 9 (esp_lvgl_port), esp-zigbee-sdk     |
+-------------------------------------------------------------+
```

Data flows one way: **Zigbee attribute write -> state_store -> event -> app_manager -> apps**.
Apps never touch Zigbee directly. That keeps apps testable and lets the UI be developed in an
LVGL desktop simulator (SDL) with a fake state_store.

### 3.1 Modular "apps" model

```c
typedef struct {
    const char *id;                       // "clock", "alert", "laundry"
    void (*init)(lv_obj_t *screen);        // build widgets once
    void (*show)(void);                    // start timers/animations
    void (*hide)(void);                    // stop timers, free transient objects
    void (*on_state)(state_key_t key);     // react to state changes
    app_priority_t (*want_focus)(void);    // NONE, IDLE, INFO, ALERT
} app_t;
```

- Apps register in a static table (`apps/registry.c`). Adding an app means one new folder and one table entry.
- **app_manager** asks every app for `want_focus()` after each state change and shows the highest priority.
  - `ALERT` (hood running): takes over immediately, wakes the backlight, stays until the state clears.
  - `INFO` (washer/dryer running): shown on wake or touch, rotates if several apps want INFO.
  - `IDLE` (clock): the fallback.
- Touch gestures: swipe left/right cycles apps that want focus; long press opens settings (clockface, brightness).

### 3.2 First apps

| App | Inputs | Notes |
|---|---|---|
| Clock | Zigbee Time cluster (UTC + time zone/DST from coordinator), settings.clockface | Faces are sub-modules (`clock/faces/digital_*.c`, `analog_*.c`), selected in settings or from HA |
| Alert | `alert.active`, `alert.kind` (e.g. HOOD) | Full screen, high contrast, "Don't light the fireplace" message, pulsing accent; never sleeps while active |
| Laundry | `washer.remaining_min`, `dryer.remaining_min`, `*.state` | Ring progress per machine; hides when both idle; optional "done" banner |

## 4. Home Assistant <-> device over Zigbee

The device is a Zigbee **end device** (sleepy when idle). It exposes one endpoint with:

- Standard clusters: Basic, Identify, Power Configuration (battery %), **Time (client)** for clock sync, OTA Upgrade (client).
- One **manufacturer-specific cluster** (`0xFC00`, private manufacturer code) with writable attributes:

| Attr | Type | Meaning |
|---|---|---|
| 0x0000 alert_active | bool | Show alert app |
| 0x0001 alert_kind | enum8 | HOOD, ... |
| 0x0010 washer_remaining | uint16 (min, 0xFFFF = idle) | |
| 0x0011 dryer_remaining | uint16 (min, 0xFFFF = idle) | |
| 0x0020 clockface | enum8 | Selected face |
| 0x0021 brightness | uint8 | Backlight % |
| 0x0022 idle_timeout | uint16 (s) | Backlight off delay |

HA side (**ZHA**, decided), shipped in this repo under `ha/`:
- A **ZHA quirks v2** file (installed via `zha: custom_quirks_path:`) that defines the custom cluster and exposes the attributes as HA entities (switch, select, number). Writes from HA go straight to the device's attributes.
- ZHA's coordinator answers Time cluster reads, which the clock uses for sync.
- Example **automations / blueprint**: hood plug power > threshold -> write `alert_active`; washer/dryer remaining-time sensors -> write `*_remaining`.

Because a sleepy end device only receives data when it polls its parent, writes are buffered by the parent
and delivered at the next poll. Poll interval sets alert latency (see 5).

## 5. Power strategy: **USB and battery, switched automatically** (decided)

| State | Display | MCU / radio | Wake sources | Est. draw* |
|---|---|---|---|---|
| Active | Backlight on, LVGL running | Awake, Zigbee polling fast (~1 s) | - | 30 to 60 mA |
| Idle-dim | Backlight off or very low, clock frozen on panel GRAM | Auto light sleep, Zigbee sleepy end device polling every ~5 s, wake each minute to redraw clock | Touch (GPIO21), IMU, timer, Zigbee poll | ~1 to 3 mA avg |
| Deep sleep (battery only, long idle) | Panel off | Deep sleep, timer wake every N min to poll for alerts | IMU tap/tilt (GPIO5/6), timer | tens of uA |

*Estimates to be measured on hardware.

- On USB: never enter deep sleep, use Idle-dim. Alerts arrive within one poll interval.
- On battery: Idle-dim for a configurable time, then deep sleep. Alerts are then delayed up to the timer interval, which is a real trade-off for the hood warning.
- Backlight PWM via LEDC, dimmed smoothly.
- Power source detection: battery ADC (GPIO0) trend plus charger state at boot and on each wake; `power_manager` switches policy when USB is plugged or unplugged, with hysteresis so a brief dip doesn't flip modes.
- The Zigbee Power Configuration cluster reports battery % and voltage so HA can show it and warn when low.

## 6. Signed OTA pipeline _(pending transport, recommended: Zigbee)_

Security model:
- **Secure Boot v2 (RSA-3072 or ECDSA-P256)** enabled: the ROM verifies the bootloader, the bootloader verifies every app at boot, and the OTA code verifies the new app's signature before switching partitions. An unsigned or altered image never runs.
- **Flash encryption (release mode)** recommended so images and NVS cannot be read or swapped over USB.
- **Anti-rollback** via secure version in the app header, so old vulnerable signed builds can't be reinstalled.
- The private signing key lives only as a GitHub Actions secret (or better, in an environment with required reviewers). The public key digest is burned into eFuses on first secure flash. Losing the key means no more OTA for that device, so keep an offline backup.

Pipeline (GitHub Actions, on tag `v*`):
1. Build with `esp-idf-ci-action`.
2. Sign `app.bin` with `espsecure.py sign_data` using the key from secrets.
3. Wrap the signed app in a Zigbee OTA file with esp-zigbee-sdk's `image_builder_tool.py` (manufacturer code, image type, file version derived from the tag).
4. Publish a GitHub Release with: signed `app.bin` (Wi-Fi/USB), `.ota` file (Zigbee), and an OTA index JSON.
5. ZHA picks it up via `zigpy_config.ota.extra_providers` pointing at the release's index JSON (or a local `advanced` folder as fallback), see [background](https://privatehomelab.com/zha-ota-firmware-updates-extra-providers-explained/).
   - The update appears as a normal HA update entity.

Transport trade-off:
- **Zigbee OTA**: no Wi-Fi credentials on the device, works through HA. Slow: ~1.5 MB at a few KB/s (Espressif measured up to ~8 KB/s with tuning, [docs](https://docs.espressif.com/projects/esp-zigbee-sdk/en/latest/esp32/user-guide/zcl_ota_upgrade.html)), so several minutes to tens of minutes. Device stays awake (on USB) during transfer.
- **Wi-Fi pull from GitHub**: fast, but needs stored Wi-Fi credentials and pauses Zigbee because the radio is shared.
- In both cases the signature is checked on the device, so the transport does not need to be trusted.

First flash is over USB with `idf.py` plus a one-time script that enables secure boot (documented in `docs/flashing.md` later).

## 7. Dependencies

| Dependency | Source | Purpose |
|---|---|---|
| ESP-IDF v5.5.x (LTS) or newer | Espressif | SDK, FreeRTOS, secure boot, OTA, power management |
| `espressif/esp-zigbee-lib` + `esp-zboss-lib` | IDF Component Registry | Zigbee end device, ZCL, OTA client |
| `lvgl/lvgl` 9.x | IDF Component Registry | UI |
| `espressif/esp_lvgl_port` | IDF Component Registry | LVGL tick/task, display + touch glue |
| JD9853 `esp_lcd` driver | `mydazy/esp_lcd_jd9853` or Waveshare demo, vendored | Panel init |
| AXS5106L `esp_lcd_touch` driver | `mydazy/esp_lcd_touch_axs5106l` or Waveshare demo, vendored | Touch |
| QMI8658 driver | small in-repo driver | Wake on tap/tilt |
| LVGL SDL simulator | lvgl | Develop UI on desktop |
| GitHub Actions: `espressif/esp-idf-ci-action`, `softprops/action-gh-release` | GitHub | Build, sign, release |
| ZHA (zigpy, quirks v2) | HA side | Custom cluster quirk + OTA provider |

Third-party drivers are vendored (copied in with license) so a vanished registry package can't break builds.

## 8. Repository layout (planned)

```
firmware/
  main/            app entry, wiring
  components/
    core/          state_store, power_manager, settings
    ui/            app_manager, theme, fonts
    apps/clock/ apps/alert/ apps/laundry/
    zigbee/        clusters, time sync, ota
    drivers/       jd9853, axs5106l, qmi8658, battery
  sdkconfig.defaults, partitions.csv (factory-less, ota_0/ota_1)
sim/               LVGL SDL simulator build of ui/ + apps/
ha/
  zha/             quirks v2 file for the custom cluster
  blueprints/      hood alert, laundry
.github/workflows/ build.yml, release.yml (sign + ota file + index)
docs/
```

## 9. Design language (to decide next)

To settle in a follow-up: color palette (dark base with one accent, alert red/amber), typography (one variable-width sans for UI, tabular figures for clock), clockface set, motion style. The theme lives in `ui/theme` so palettes can be swapped without touching apps.
