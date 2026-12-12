# ha-mini-display: software design

Status: **decisions made** (framework, ZHA, power, OTA). Design language follows separately.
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
| zigbee/ endpoint + clusters, time sync; ota/ Wi-Fi https OTA |
| drivers/ jd9853 panel, axs5106l touch, qmi8658 imu, battery   |
+-------------------------------------------------------------+
| ESP-IDF, FreeRTOS, LVGL 9 (esp_lvgl_port), esp-zigbee-sdk     |
+-------------------------------------------------------------+
```

Data flows one way: **Zigbee attribute write -> state_store -> event -> app_manager -> apps**.
Apps never touch Zigbee directly. That keeps apps testable and lets the UI be developed in an
LVGL desktop simulator (SDL) with a fake state_store.

### 3.0 Language and coding rules

Firmware is written in **C++20** (ESP-IDF's GCC toolchain supports it; set explicitly in CMake). Rules for a small MCU without PSRAM:

- **No exceptions, no RTTI** (ESP-IDF defaults). Errors are returned as `esp_err_t` or a small `Result<T>` type.
- **No heap allocation after startup** where avoidable: apps, faces and drivers are static objects; containers are fixed-size (`std::array`, a small ring buffer). LVGL keeps its own pool.
- Use classes, `enum class`, `constexpr`, `std::string_view`, `std::span`, RAII guards (e.g. LVGL lock, I2C transaction). Avoid `<iostream>` and heavy STL pieces that pull in code size.
- **C APIs are wrapped thinly, not hidden**:
  - LVGL: apps use LVGL's C API directly inside `build()`; a few helpers in `ui/` (themed card, label, arc, `LvglLock` RAII for the LVGL mutex). No full C++ widget wrapper, which would cost flash and lag LVGL releases.
  - Zigbee SDK: its C callbacks go to one `ZigbeeDevice` singleton that decodes attribute writes and pushes typed values into `StateStore`. Apps never see Zigbee types.
  - Drivers: each a small class over the `esp_lcd` / `i2c_master` C API.
- Formatting with `clang-format`, static checks with `clang-tidy` in CI.

### 3.1 Modular "apps" model

```cpp
namespace hamd {

enum class Priority : uint8_t { None, Idle, Info, Alert };

class App {
public:
    virtual ~App() = default;
    virtual std::string_view id() const = 0;      // "clock", "alert", "laundry"
    virtual void build(lv_obj_t* screen) = 0;      // create widgets once
    virtual void onShow() {}                       // start timers/animations
    virtual void onHide() {}                       // stop timers
    virtual void onState(StateKey key) {}          // react to state changes
    virtual Priority wantsFocus() const = 0;       // asked after every state change
};

} // namespace hamd
```

- Apps are statically allocated objects registered in `apps/registry.cpp`. Adding an app means one new folder and one table entry.
- **app_manager** asks every app for `want_focus()` after each state change and shows the highest priority.
  - `ALERT` (hood running): takes over immediately, wakes the backlight, stays until the state clears.
  - `INFO` (washer/dryer running): shown on wake or touch, rotates if several apps want INFO.
  - `IDLE` (clock): the fallback.
- Touch gestures: swipe left/right cycles apps that want focus; long press opens settings (clockface, brightness).

### 3.2 First apps

| App | Inputs | Notes |
|---|---|---|
| Clock | Zigbee Time cluster (UTC + time zone/DST from coordinator), settings.clockface | Faces are subclasses of `ClockFace` (`clock/faces/digital_*.cpp`, `analog_*.cpp`), selected in settings or from HA |
| Alert | `alert.active`, `alert.kind` (e.g. HOOD) | Full screen, high contrast, "Don't light the fireplace" message, pulsing accent; never sleeps while active |
| Laundry | `washer.remaining_min`, `dryer.remaining_min`, `*.state` | Ring progress per machine; hides when both idle; optional "done" banner |

### 3.3 Translations (i18n)

English is the default, German ships from day one, more languages are a file away.

- **String tables** with LVGL's [`lv_i18n`](https://github.com/lvgl/lv_i18n): one YAML file per language (`i18n/en.yml`, `i18n/de.yml`), compiled to C at build time. Code uses `_("alert.hood.title")`; plural forms (e.g. "1 Minute / 5 Minuten") are handled. 
- **Adding a language = adding one file.** Copy `i18n/en.yml` to e.g. `i18n/fr.yml` and translate it. Everything else is derived at build time:
  - the C string tables (`lv_i18n compile`),
  - the `language` enum and the list in the settings app and HA select (generated from the files present, ordered by a fixed code list so existing values never shift),
  - the font glyph set: a build script scans all language files and passes exactly the characters used to `lv_font_conv`, so new letters (é, ł, ...) get included automatically.
  - Missing keys fall back to English at runtime. CI reports coverage per language and fails only for languages marked `complete: true` in the file header, so a partial translation can land and improve over time.
  - `docs/adding-a-language.md` walks through it.
- **Language choice**: a `language` setting (custom cluster attribute, select entity in HA) plus the on-device settings app. HA doesn't push its own UI language to Zigbee devices, so the HA blueprint can set it once from your HA language; default `en`.
- **Locale formatting** goes with the language: weekday and month names, date order (Mi., 9. Dez. vs Wed, Dec 9), 24 h vs 12 h (own setting, default 24 h for German).
- **Text from HA**: the alert app also accepts an optional `alert_text` string attribute, so an automation can send its own wording (in any language) instead of the built-in text.
- **Fonts**: generated with LVGL's font converter, subset to the characters the language files actually use plus digits and symbols (°, €, en dash), so German umlauts and ß render correctly without wasting flash. Scripts outside Latin/Cyrillic/Greek (e.g. CJK) would need a larger font and are out of scope for now.
- **Text must fit, checked automatically**: German strings are often 30 to 40 % longer than English. Rules:
  - Every label has a fixed max width and a defined overflow mode (wrap to N lines or shrink to a smaller font step, never clip silently).
  - A CI job renders every screen in every language in the headless LVGL simulator and fails if any label overflows its box; it uploads screenshots per language so layouts can be reviewed in the PR.
  - Design rule: short labels, numbers and icons first, words second.

## 4. Home Assistant <-> device over Zigbee

The device runs on USB power and is a Zigbee **router** (no battery, no sleep). It exposes one endpoint with:

- Standard clusters: Basic, Identify, **Time (client)** for clock sync.
- One **manufacturer-specific cluster** (`0xFC00`) with writable attributes. Its attributes are sent
  without a manufacturer code, so ZHA's generic write path works. The built ones are listed in
  `firmware/components/zigbee/include/hamd/zigbee/attributes.hpp`, which is the source of truth;
  `tools/check_quirk.py` checks the quirk against it in CI. The rest of this table is the plan:

| Attr | Type | Meaning |
|---|---|---|
| 0x0000 alert_active | bool | Show alert app |
| 0x0001 alert_kind | enum8 | GENERIC, HOOD, ... |
| 0x0003 alert_power | uint16 (W, 0xFFFF = unknown) | Shown on the alert |
| 0x0010 washer_remaining | uint16 (min, 0xFFFF = idle) | |
| 0x0011 dryer_remaining | uint16 (min, 0xFFFF = idle) | |
| 0x0020 clockface | enum8 | Selected face |
| 0x0021 brightness | uint8 | Backlight % |
| 0x0022 idle_timeout | uint16 (s) | Backlight off delay |
| 0x0023 default_app | enum8 | App shown when idle (clock, laundry, ...) |
| 0x0024 alert_mask | bitmap32 | Alert kinds this display shows (bit per kind) |
| 0x0025 sleep_mode | enum8 | never, light_only, deep_after_idle |
| 0x0026 deep_sleep_after | uint16 (min) | Idle time before deep sleep (battery only) |
| 0x0027 deep_wake_interval | uint16 (min) | Timer wake to poll for alerts while in deep sleep |
| 0x0028 auto_update | bool | Daily/periodic update check on or off |
| 0x0029 update_interval | uint16 (h) | Hours between automatic checks |
| 0x002A language | enum8 | en, de, ... |
| 0x002B time_format | enum8 | 24h, 12h |
| 0x0050 timer_start | uint16 (s, 0 = stop) | Starts the kitchen timer |
| 0x0060 windows_open | uint8 | Open windows, from contact sensors |
| 0x0061 window_remind_after | uint8 (min) | Reminder delay for open windows |
| 0x0002 alert_text | string | Optional custom alert text from HA |
| 0x0030 ota_check | uint8 (write 1) | Start an update check over Wi-Fi |
| 0x0031 ota_status | enum8 + uint8 % | Reported: idle, checking, downloading, failed |
| 0x0032 fw_version | string | Reported: running version |
| 0x0040 wifi_ssid | string (write-only) | Wi-Fi for OTA only |
| 0x0041 wifi_psk | string (write-only) | Never reported back |

HA side (**ZHA**, decided), shipped in this repo under `ha/`:
- A **ZHA quirks v2** file (installed via `zha: custom_quirks_path:`) that defines the custom cluster and exposes the attributes as HA entities (switch, select, number). Writes from HA go straight to the device's attributes.
- ZHA's coordinator answers Time cluster reads, which the clock uses for sync.
- Example **automations / blueprint**: hood plug power > threshold -> write `alert_active`; washer/dryer remaining-time sensors -> write `*_remaining`.

As a router the display is always listening, so writes arrive within a second. Time: the display reads
Time and LocalTime from the coordinator hourly, sets the clock and a fixed UTC offset (a Wi-Fi time zone
setting wins, since it knows DST rules), and switches Wi-Fi off while Zigbee time is fresh. If Zigbee time
is older than 6 h, Wi-Fi comes back as a fallback.

### 4.1 Settings

All user settings live in one `settings` module, stored in NVS, and are editable two ways:
- **From HA**: each setting is a custom cluster attribute (table above), exposed by the ZHA quirk as select, number or switch entities on the device page. Changes arrive within a second, no reflash.
- **On the device**: a settings app (long press) for the common ones: default app, clockface, brightness.

| Setting | Default | Notes |
|---|---|---|
| Default app | clock | Any registered app that can be idle; shown when no alert or info app wants focus |
| Alert subscriptions | hood | Bitmask of alert kinds. HA sends `alert_active` + `alert_kind`; the display ignores kinds it isn't subscribed to, so several displays can share one automation |
| Sleep mode | deep_after_idle | `never` (always light sleep), `light_only`, `deep_after_idle`; deep sleep is only ever used on battery |
| Deep sleep after | 30 min | Idle time on battery before deep sleep |
| Deep sleep wake interval | 5 min | Trade-off between battery life and alert latency |
| Auto update | on | Off means updates only start from the HA button |
| Update interval | 24 h | Only runs on USB or battery above 50 % |
| Clockface, brightness, idle timeout | digital, 70 %, 30 s | |

New apps register their own settings keys with the module, so adding an app doesn't touch the settings code.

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

## 6. Signed OTA pipeline: **Wi-Fi pull from GitHub Releases** (decided)

Security model:
- **Secure Boot v2 (ECDSA-P256 or RSA-3072)** enabled: the ROM verifies the bootloader, the bootloader verifies every app at boot, and `esp_https_ota` verifies the new app's signature before switching partitions. An unsigned or altered image never runs, regardless of where it came from.
- **Flash encryption (release mode)** so images, NVS and the stored Wi-Fi password cannot be read or swapped over USB.
- **Anti-rollback** via the secure version in the app header, so older signed builds with known bugs can't be reinstalled.
- **HTTPS with the ESP-IDF certificate bundle** for transport. TLS is defence in depth only; the signature is what makes the image trusted.
- The private signing key lives only as a GitHub Actions secret in a protected `release` environment (required reviewer: you). The public key digest is burned into eFuses on first secure flash. Losing the key means no more OTA for that device, so keep an offline backup.

Build pipeline (GitHub Actions, on tag `v*`):
1. Build with `espressif/esp-idf-ci-action`; version and secure version come from the tag.
2. Sign `app.bin` with `espsecure.py sign_data` using the key from secrets.
3. Publish a GitHub Release with the signed `ha-mini-display.bin` and a small `manifest.json` (`version`, `secure_version`, `size`, `sha256`, asset URL).

Device update flow:
1. **Trigger**: HA writes `ota_check = 1` on the custom cluster (a button entity from the ZHA quirk), or the periodic auto-check runs (`auto_update`, `update_interval`, see 4.1). Auto-checks run only on USB power or battery above 50 %.
2. Device brings Wi-Fi up (station only), fetches `https://github.com/lukasdiem/ha-mini-display/releases/latest/download/manifest.json`, and compares versions.
3. If newer: downloads the signed bin with `esp_https_ota` (follows GitHub's redirect to its asset CDN) into the inactive OTA slot. Shows a progress screen.
4. Signature, then SHA-256 check, then switch boot partition and reboot. The new app marks itself valid only after it rejoins Zigbee and draws a frame; otherwise the bootloader rolls back (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`).
5. Wi-Fi is switched off again. Status (`idle / checking / downloading % / failed:<reason>`) and the running version are reported back as custom cluster attributes, so HA shows them as sensors.

Radio trade-off: Wi-Fi and 802.15.4 share one radio on the C6. ESP-IDF's coexistence time-slices them, but the design simply treats Zigbee as paused for the ~1 minute the update takes; the parent buffers messages and the device rejoins afterwards.

Wi-Fi credentials:
- Not compiled into the firmware (builds are public and identical for everyone).
- Normal path: written once from HA through write-only custom cluster attributes (`wifi_ssid`, `wifi_psk`), carried over the encrypted Zigbee network, stored in encrypted NVS.
- **Fallback on the device** (if Zigbee pairing or HA provisioning fails): Settings > Wi-Fi shows a scan list of nearby networks (strongest first, lock icon for secured ones). Picking one opens a password field with LVGL's on-screen keyboard, shown in landscape for usable key size, with a show/hide toggle. The device tests the connection, then saves on success or shows the error.
- **Recovery mode**: holding BOOT (GPIO8) during power-up, or choosing it in settings, starts a screen with: Wi-Fi setup (above), "Update now from GitHub", and "Reset Zigbee pairing". This lets a device with broken Zigbee still fetch a fixed signed firmware.
- **WiFiManager-style captive portal** (decided), in recovery mode only since it pauses Zigbee: the display opens an access point `ha-mini-display-XXXX` and shows a QR code to join it. The phone's captive-portal check opens a page listing scanned networks; you pick one, type the password, and the display tests it and saves it. Built from ESP-IDF parts: `esp_http_server`, the DNS server from Espressif's `captive_portal` example, and `esp_wifi` scan. That is the same flow as Arduino WiFiManager without pulling in the Arduino core.
- USB serial console as a last resort.

First flash is over USB with `idf.py` plus a one-time script that enables secure boot and flash encryption (documented in `docs/flashing.md` later).

## 7. Dependencies

Rule: **use established, maintained packages first**; write our own code only for the glue that is specific to this project.
Preference order: ESP-IDF built-in > Espressif managed component > widely used community component (vendored) > own code.

### 7.1 Platform and system (Espressif)

| Need | Package | Source |
|---|---|---|
| SDK, RTOS, power management, sleep | ESP-IDF (v5.5 LTS or v6.x, pinned to whichever esp-zigbee-sdk officially supports) | Espressif |
| Zigbee end device, ZCL, Time cluster | `espressif/esp-zigbee-lib` + `espressif/esp-zboss-lib` | Component Registry |
| Wi-Fi connection, scan | `esp_wifi`, `esp_netif`, `esp_event` | ESP-IDF built-in |
| Captive portal (WiFiManager-style) | `esp_http_server` + `dns_server` from IDF's `protocols/http_server/captive_portal` example | ESP-IDF built-in / example |
| HTTPS download + OTA write, rollback | `esp_https_ota`, `app_update`, `esp_crt_bundle` | ESP-IDF built-in |
| Secure boot, signing, flash encryption | Secure Boot v2, `espsecure.py`, `espefuse.py` | ESP-IDF built-in |
| Settings storage | NVS (`nvs_flash`, encrypted NVS) | ESP-IDF built-in |
| Manifest JSON parsing | `cJSON` (`espressif/cjson` on IDF 6) | ESP-IDF / Registry |
| BOOT button (short/long press, debounce) | `espressif/button` | Component Registry |
| Battery voltage | `esp_adc` with calibration | ESP-IDF built-in |
| Backlight PWM | `driver/ledc` | ESP-IDF built-in |
| Unit tests on device | Unity, `pytest-embedded` | ESP-IDF built-in |

### 7.2 Display, touch, sensors, UI

| Need | Package | Source |
|---|---|---|
| UI toolkit | `lvgl/lvgl` 9.x | Component Registry |
| LVGL task, tick, display + touch glue | `espressif/esp_lvgl_port` | Component Registry |
| Panel base API | `esp_lcd` | ESP-IDF built-in |
| Touch base API | `espressif/esp_lcd_touch` | Component Registry |
| JD9853 panel init | `mydazy/esp_lcd_jd9853` or Waveshare's IDF demo driver, **vendored** | Community |
| AXS5106L touch | `mydazy/esp_lcd_touch_axs5106l` or Waveshare's demo driver, **vendored** | Community |
| QMI8658 IMU (wake on tap/tilt) | `waveshare/qmi8658` (board vendor) or `espp/qmi8658` | Component Registry |
| UI development on desktop | LVGL PC simulator (SDL2) | LVGL |
| Translations | `lv_i18n` (YAML to C, plurals) | LVGL |
| Fonts | `lv_font_conv` (glyph subset from language files) | LVGL |

Display and touch drivers are vendored because they are small, single-maintainer packages; we pin a reviewed copy and can patch it.

### 7.3 Build, CI, HA side

| Need | Package |
|---|---|
| CI build | `espressif/esp-idf-ci-action` |
| Release upload | `softprops/action-gh-release` |
| Lint / format | `clang-format`, `clang-tidy` |
| HA integration | ZHA quirks v2 (zigpy), as a custom quirk file |

### 7.4 What stays custom, and why

| Piece | Why no package |
|---|---|
| App manager, apps, clockfaces, theme | This is the product itself |
| `StateStore`, `Settings` facade over NVS | Thin typed layer (~200 lines) over NVS and events so apps don't depend on Zigbee or NVS keys |
| Custom Zigbee cluster definition + ZHA quirk | Device-specific data model; built on esp-zigbee-lib and zigpy APIs |
| GitHub release check (fetch `manifest.json`, compare versions, hand URL to `esp_https_ota`) | ~100 lines. Existing GitHub OTA components ([esp_ghota](https://components.espressif.com/components/fishwaldo/esp_ghota/versions/0.0.1), [esp_gh_ota](https://components.espressif.com/components/matterizelabs/esp_gh_ota)) are either unmaintained or very new; we re-evaluate before implementation and adopt one if it's mature |
| Power manager (sleep policy, wake sources) | Policy is specific to this board and use; built on IDF's `esp_pm` and sleep APIs |
| On-device Wi-Fi picker screen | UI only; connection, scan and storage use `esp_wifi` |
| Captive portal page (one HTML page + 3 HTTP handlers) | Arduino WiFiManager would need the Arduino core as a component (pins IDF version, adds flash); the ESP-IDF WiFiManager ports found are very young ([esp_wifi_manager](https://components.espressif.com/components/tuanpmt/esp_wifi_manager)) |

## 8. Build and maintainability

Goals: anyone can build it with one command, builds are reproducible, and upgrades are deliberate.

- **One-command build**: `docker run --rm -v $PWD:/project -w /project/firmware espressif/idf:<pinned> idf.py build`, wrapped as `make build` / `make flash` / `make sim`. A **VS Code devcontainer** uses the same image, so local, devcontainer and CI builds are identical. A native ESP-IDF install also works.
- **Pinned versions**: ESP-IDF image tag pinned in one place (`.idf-version`), component versions locked in `dependencies.lock` (committed), LVGL major version pinned. GitHub Actions pinned by version.
- **Upgrades on purpose**: Dependabot opens PRs for GitHub Actions and the IDF image; component bumps via `idf.py update-dependencies` in a PR, which CI must build before merge.
- **CI on every PR**: firmware build, LVGL simulator build, text-fit check and screenshots for every screen in every language, missing-translation check, `clang-format` check, `clang-tidy`, host unit tests for `StateStore`/`Settings`/app manager logic. Release workflow only on tags.
- **Future-proof seams**: board specifics (pins, panel, touch) live in one `board/` header and driver component, so another ESP32-C6/H2 board is a new board file, not a rewrite. Apps talk only to `StateStore`, so the Zigbee layer could later be swapped (e.g. Thread/Matter) without touching UI code.
- **Docs**: `README` quick start, `docs/flashing.md` (first secure flash), `docs/adding-an-app.md`.

## 9. Repository layout (planned)

```
firmware/
  main/            app_main.cpp, wiring
  components/
    core/          state_store, power_manager, settings
    ui/            app_manager, theme, fonts
    apps/clock/ apps/alert/ apps/laundry/
    zigbee/        clusters, time sync
    ota/           Wi-Fi bring-up, manifest check, esp_https_ota
    drivers/       jd9853, axs5106l, qmi8658, battery
  board/           pin map and board config (Waveshare C6 1.47 touch)
  sdkconfig.defaults, partitions.csv (factory-less, ota_0/ota_1), dependencies.lock
sim/               LVGL SDL simulator build of ui/ + apps/
ha/
  zha/             quirks v2 file for the custom cluster
  blueprints/      hood alert, laundry
.github/workflows/ build.yml, release.yml (sign + ota file + index)
docs/
.devcontainer/      same pinned espressif/idf image as CI
Makefile           build, flash, sim, format
```

## 10. Design language (to decide next)

To settle in a follow-up: color palette (dark base with one accent, alert red/amber), typography (one variable-width sans for UI, tabular figures for clock), clockface set, motion style. The theme lives in `ui/theme` so palettes can be swapped without touching apps.
