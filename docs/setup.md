# Set up with Home Assistant

!!! warning "Needs released firmware"
    These steps describe the planned flow. The firmware, the ZHA quirk and the blueprints
    are being built; file names below may still change.

## 1. Flash the firmware

First flash is over USB. Release builds use Secure Boot and flash encryption, which a
one-time script enables on the first flash (it burns eFuses, so it cannot be undone on that
board). A step-by-step `flashing` guide will be added with the first release.

After that, all updates arrive over the air (see [Updates](updates.md)).

## 2. Install the ZHA quirk

The display exposes its data through one manufacturer-specific Zigbee cluster. A
**ZHA quirks v2** file in this repo (`ha/zha/`) tells Home Assistant what each attribute means
and turns them into entities.

1. Copy the quirk file from `ha/zha/` to a folder in your HA config, for example
   `/config/custom_zha_quirks/`.
2. Point ZHA at it in `configuration.yaml`:

    ```yaml
    zha:
      custom_quirks_path: /config/custom_zha_quirks/
    ```

3. Restart Home Assistant.

## 3. Pair the display

<div class="screens" markdown>
<figure markdown>![Pairing screen](assets/screens/Pairing.png)<figcaption>Pairing: the display searches for a network</figcaption></figure>
<figure markdown>![Device info](assets/screens/DeviceInfo.png)<figcaption>Device info: hold to re-pair</figcaption></figure>
</div>

1. Power the display. A new display opens the **Pairing** screen on its own.
2. In Home Assistant, go to **Settings > Devices & services > Zigbee Home Automation > Add device**.
3. The display joins within a minute and shows the clock. Time comes from the coordinator,
   so there is nothing else to set.

To pair again later (new coordinator, moved house), open **Settings > Device info** on the
display and hold **Re-pair**, or use the recovery menu (see [Wi-Fi and recovery](wifi.md#recovery-mode)).

## 4. What you get in Home Assistant

The device page shows:

| Entity | Type | Use |
|---|---|---|
| Alert active, alert kind, alert text | switch, select, text | Trigger the full-screen alert from an automation |
| Washer / dryer remaining | number (minutes) | Drives the laundry countdown |
| Clock face, default app, brightness, sleep... | select, number, switch | All [settings](settings.md) |
| Check for update | button | Start an update over Wi-Fi |
| Update status, firmware version | sensor | Progress and result of updates |
| Battery | sensor | Percent and voltage |

## 5. Automations

Blueprints in `ha/blueprints/` cover the first use cases:

- **Range hood alert:** when the hood's smart plug draws more than a threshold, set
  `alert_active` with kind `hood`. The display shows "Don't light the fireplace" until the
  hood turns off.
- **Laundry:** forward the washer's and dryer's remaining time to the display. When a
  machine finishes, the display shows a "done" card until you tap OK.

Several displays can share one automation: each display only shows the alert kinds it is
subscribed to (see [Settings > Alerts](settings.md#alerts)).

!!! tip "Messages arrive on the next poll"
    The display is a *sleepy* Zigbee end device. Your coordinator holds messages until the
    display checks in: within seconds on USB, or up to the wake interval in battery deep sleep.
