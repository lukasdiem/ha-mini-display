# Settings

Every setting can be changed in two places:

- **On the display:** long-press anywhere to open Settings.
- **In Home Assistant:** each setting is an entity on the display's device page, so you can
  also change it from automations. Changes reach the display within a second.

<div class="screens" markdown>
<figure markdown>![Settings](assets/screens/SettingsMenu.png)<figcaption>Settings menu</figcaption></figure>
</div>

| Setting | Default | What it does |
|---|---|---|
| Brightness | 70 % | Backlight level while active |
| Clock face | Stack | Stack, Line, Classic or Arc |
| Default app | Clock | Shown when no alert or other app needs the screen |
| Screen off after | 30 s | Idle time before the backlight goes off |
| Deep sleep | on, battery only | See [Sleep](#sleep) |
| Auto update | on, daily | See [Updates](updates.md) |
| Alerts | Range hood | Which alert kinds this display shows |
| Window reminder after | 10 min | How long a window may stay open before the reminder |
| Language | English | English or German, more can be [added](adding-a-language.md) |
| Time format | 24 h | 24 h or 12 h |
| Wi-Fi | none | Only for updates, see [Wi-Fi](wifi.md) |

## Clock face and default app

<div class="screens" markdown>
<figure markdown>![Clock face](assets/screens/SetClockface.png)<figcaption>Swipe through the faces</figcaption></figure>
<figure markdown>![Default app](assets/screens/SetDefaultApp.png)<figcaption>Default app</figcaption></figure>
</div>

If the default app has nothing to show (for example laundry while both machines are off),
the clock opens instead. Alerts always come first.

## Sleep

<div class="screens" markdown>
<figure markdown>![Sleep](assets/screens/SetSleep.png)<figcaption>Sleep</figcaption></figure>
<figure markdown>![Sleep in German](assets/screens/SetSleep.de.png)<figcaption>Ruhemodus</figcaption></figure>
</div>

| Setting | Default | Notes |
|---|---|---|
| Screen off after | 30 s | The last image stays faintly visible while the chip light-sleeps |
| Deep sleep | on | Only ever used on battery. On USB the display stays reachable |
| Deep sleep after | 30 min | Idle time on battery before deep sleep |
| Check for alerts every | 5 min | While in deep sleep. Shorter means faster alerts, less battery |

A tap or a tilt wakes the display from any sleep state.

## Alerts

<div class="screens" markdown>
<figure markdown>![Alerts](assets/screens/SetAlerts.png)<figcaption>Choose what this display shows</figcaption></figure>
</div>

Home Assistant sends every alert with a kind (range hood, washer done, ...). A display ignores
kinds that are switched off here, so one automation can serve several displays in different rooms.

## Updates

<div class="screens" markdown>
<figure markdown>![Updates](assets/screens/SetUpdates.png)<figcaption>Updates</figcaption></figure>
</div>

Auto update checks every 6 hours, daily or weekly, but only on USB or above 50 % battery.
**Check now** starts a check right away. See [Updates (OTA)](updates.md).

## Language

<div class="screens" markdown>
<figure markdown>![Language](assets/screens/SetLanguage.png)<figcaption>Language</figcaption></figure>
</div>

Device names and custom alert texts come from Home Assistant and are shown as sent.
