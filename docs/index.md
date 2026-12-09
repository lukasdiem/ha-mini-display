---
hide:
  - navigation
  - toc
---

# HA Mini Display

<div class="hero" markdown>
<div markdown>

<p class="tagline">A tiny touch display for Home Assistant. It talks Zigbee, runs on USB or battery, and shows what matters at a glance: the time, a laundry countdown, and alerts like "don't light the fireplace while the range hood runs".</p>

[Get started](hardware/board.md){ .md-button .md-button--primary }
[Software design](design.md){ .md-button }

</div>
<div class="screens" markdown>
<figure markdown>![Clock](assets/screens/ClockStack.png)<figcaption>Clock</figcaption></figure>
<figure markdown>![Laundry](assets/screens/LaundryBoth.png)<figcaption>Laundry</figcaption></figure>
<figure markdown>![Alert](assets/screens/AlertHood.png)<figcaption>Alert</figcaption></figure>
</div>
</div>

!!! info "Project status"
    The design is settled and the firmware is being built. Pages here describe how the display
    **will** work; steps that depend on unreleased firmware are marked. Follow progress on
    [GitHub](https://github.com/lukasdiem/ha-mini-display).

## What it is

- **Hardware:** the [Waveshare ESP32-C6 1.47" Touch LCD](hardware/board.md) (172 x 320 px), optionally with a LiPo battery and a 3D-printed case.
- **Connection:** Zigbee 3.0 to Home Assistant through **ZHA**. No cloud, no MQTT broker. Wi-Fi is only switched on for firmware updates.
- **Apps:** clock (four faces), laundry countdown for washer and dryer, full-screen alerts. More apps are a folder and a table entry away.
- **Settings** on the device and as entities in Home Assistant.
- **Signed updates** pulled over Wi-Fi from GitHub Releases. Secure Boot v2 refuses anything not signed by this project.
- **Languages:** English and German from day one. Adding a language is [one YAML file](adding-a-language.md).

## How it fits together

```
 Home Assistant (ZHA + custom quirk)
        |  Zigbee: writes attributes (alert, laundry minutes, settings)
        v
 HA Mini Display (ESP32-C6, sleepy end device)
        |  Wi-Fi, only during an update
        v
 GitHub Releases (signed firmware + manifest.json)
```

Home Assistant automations decide *what* to show (for example "range hood draws more than
50 W" or "washer has 23 minutes left") and write it to the display over Zigbee. The display
decides *how* to show it, and which app gets the screen.

## Where to go next

| I want to... | Read |
|---|---|
| Know which board, battery and case to get | [Hardware](hardware/board.md) |
| Add the display to Home Assistant | [Set up with Home Assistant](setup.md) |
| Fix Wi-Fi for updates, or recover a device | [Wi-Fi setup and recovery](wifi.md) |
| Change what is shown and when it sleeps | [Settings](settings.md) |
| Understand updates and signing | [Updates (OTA)](updates.md) |
| Translate the UI | [Adding a language](adding-a-language.md) |
| Read the architecture | [Software design](design.md) |
