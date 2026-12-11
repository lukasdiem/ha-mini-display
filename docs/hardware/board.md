# Hardware

## The board

**Waveshare ESP32-C6-Touch-LCD-1.47** (the version without pin headers is fine).
Vendor docs: [Waveshare wiki](https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47).

| Part | Detail |
|---|---|
| SoC | ESP32-C6: RISC-V, Wi-Fi 6, Bluetooth LE, **802.15.4 (Zigbee / Thread)**, 512 KB SRAM, 8 MB flash, no PSRAM |
| Display | 1.47", 172 x 320 px, JD9853 controller over SPI |
| Touch | AXS5106L capacitive, I2C |
| Motion sensor | QMI8658A 6-axis IMU, used to wake the display on tap or tilt |
| Power | USB-C, ETA6098 LiPo charger, battery voltage readable over ADC |
| Buttons | BOOT and RESET, side-push switches on the two long edges near the USB end. BOOT is used for pairing, restart and recovery |
| Size | Module outline 24.55 x 44.5 mm, USB-C on a short edge, 4 M2 x 4 brass standoffs on the back (17.0 x 39.0 mm pattern) |

!!! note "Wi-Fi and Zigbee share one radio"
    The ESP32-C6 has a single 2.4 GHz radio path. Zigbee pauses for about a minute while the
    display downloads an update over Wi-Fi, then rejoins on its own.

### Pin map

| Function | GPIO |
|---|---|
| LCD CS / DC / RST / backlight | 14 / 15 / 22 / 23 |
| Touch SDA / SCL / INT / RST | 18 / 19 / 21 / 20 |
| IMU INT1 / INT2 | 5 / 6 |
| Battery ADC (VBAT = 3 x reading) | 0 |
| BOOT button | 8 |

The firmware keeps all of this in one board file, so another ESP32-C6 board only needs a new
pin map.

## Battery

The display runs from USB or from a single-cell LiPo. The board has **no battery connector**:
the battery is soldered to the **VBAT** and **GND** through-holes.

The current [case](case.md) is USB-powered and has no room for a battery. If you fit one
anyway, check the polarity before soldering; a reversed cell can damage the charger.

The display detects which one it is on and picks a sleep policy (see [Settings > Sleep](../settings.md#sleep)):

- **On USB** it never deep-sleeps, so alerts show within seconds.
- **On battery** it dims, then deep-sleeps after a while and wakes every few minutes to check
  for alerts, or immediately on a tap.

Battery level and voltage are reported to Home Assistant as sensors.

## Case

A compact 3D-printable housing holds the display flush, screwed to its own M2 standoffs, with
magnets on the back and push buttons for BOOT and RESET. See [Case](case.md) for the STLs, parts list and assembly.

## Zigbee coordinator

You need a Zigbee coordinator that works with **ZHA** in Home Assistant, for example a
Home Assistant Connect ZBT-1 / SkyConnect, a Sonoff ZBDongle, or similar.
