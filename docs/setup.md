# Set up with Home Assistant

!!! warning "Needs released firmware"
    Pairing, the ZHA quirk and the entities below work in the current firmware. The flashing
    guide, the pairing screen and the blueprints are still being built.

## 1. Flash the firmware

First flash is over USB. Release builds use Secure Boot and flash encryption, which a
one-time script enables on the first flash (it burns eFuses, so it cannot be undone on that
board). A step-by-step `flashing` guide will be added with the first release.

After that, all updates arrive over the air (see [Updates](updates.md)).

## 2. Install the ZHA quirk

The display exposes its data through one manufacturer-specific Zigbee cluster (`0xFC00`).
The **ZHA quirks v2** file [`ha/zha_quirks/ha_mini_display.py`](https://github.com/lukasdiem/ha-mini-display/blob/main/ha/zha_quirks/ha_mini_display.py)
tells Home Assistant what each attribute means and turns them into entities. CI checks it
against zha-quirks 2.5.1 and against the firmware's attribute table on every change.

1. Copy `ha_mini_display.py` to a folder in your HA config, for example
   `/config/custom_zha_quirks/`.
2. Point ZHA at it in `configuration.yaml`:

    ```yaml
    zha:
      custom_quirks_path: /config/custom_zha_quirks/
    ```

3. Restart Home Assistant.

If you add the quirk after pairing, restart Home Assistant and then use **Reconfigure** on the
display's device page so the new entities appear.

## 3. Pair the display

<div class="screens" markdown>
<figure markdown>![Pairing screen](assets/screens/Pairing.png)<figcaption>Pairing: the display searches for a network</figcaption></figure>
<figure markdown>![Device info](assets/screens/DeviceInfo.png)<figcaption>Device info: hold to re-pair</figcaption></figure>
</div>

1. In Home Assistant, go to **Settings > Devices & services > Zigbee Home Automation > Add device**.
2. Power the display. A new display searches for an open network on its own and tries again
   every 30 seconds until it finds one.
3. The display joins within a minute and shows up as **ha-mini-display HAMD-C6-147**. Time and
   time zone come from the coordinator, so the clock is right without Wi-Fi.

The display runs on USB power and joins as a Zigbee **router**, so it also extends your mesh.
It remembers the network across restarts and updates.

!!! note "Not built yet"
    The pairing screen and the **Re-pair** button shown above are planned. Until then the
    display pairs silently, and removing it in Home Assistant makes it search again on the
    next restart.

## 4. What you get in Home Assistant

The device page shows these entities. HA writes each change straight to the display.

| Entity | Type | Use |
|---|---|---|
| Alert | switch | On shows the full-screen alert, off clears it |
| Alert kind | select | `Range hood` or `Generic`; picks the icon and text |
| Alert power | number (W) | Optional, shown on the alert. `65535` means unknown |
| Washer remaining, Dryer remaining | number (min) | Drives the laundry countdown. `65535` means off |
| Start kitchen timer | number (s) | Writing a value starts a timer of that length (up to 5999 s); `0` cancels it |
| Windows open | number | How many windows are open. The reminder starts when this goes above 0 |
| Window reminder after | number (min) | How long a window may stay open before the reminder, 1 to 120 |
| Brightness | number (%) | Backlight, 5 to 100 |
| Default app | select | `Clock`, `Laundry` or `Kitchen timer`; shown when no alert needs the screen |
| Clock face, Language, Time format | select | See [Settings](settings.md) |

Settings are kept on the display across restarts.

## 5. Automations

Entity ids below assume the device is named "Mini display"; use the ones on your device page.

**Range hood alert.** Turn the alert on while the hood's smart plug draws power:

```yaml
triggers:
  - trigger: numeric_state
    entity_id: sensor.range_hood_plug_power
    above: 10
    for: "00:00:05"
    id: "on"
  - trigger: numeric_state
    entity_id: sensor.range_hood_plug_power
    below: 5
    for: "00:00:10"
    id: "off"
actions:
  - if:
      - condition: trigger
        id: "on"
    then:
      - action: select.select_option
        target:
          entity_id: select.mini_display_alert_kind
        data:
          option: Range_hood
      - action: switch.turn_on
        target:
          entity_id: switch.mini_display_alert
    else:
      - action: switch.turn_off
        target:
          entity_id: switch.mini_display_alert
```

**Laundry.** Forward the remaining minutes whenever they change, and `65535` once the machine
is off. When a machine finishes, the display shows a "done" screen until you tap OK.

```yaml
triggers:
  - trigger: state
    entity_id: sensor.washer_remaining_minutes
actions:
  - action: number.set_value
    target:
      entity_id: number.mini_display_washer_remaining
    data:
      value: >-
        {{ states('sensor.washer_remaining_minutes') | int(65535)
           if is_state('sensor.washer_state', 'running') else 65535 }}
```

**Window reminder.** Count the open windows and send the number. A template sensor keeps it in
one place; only send it in the heating season if you air with open windows in summer:

```yaml
template:
  - sensor:
      - name: Open windows
        state: >-
          {{ ['binary_sensor.kitchen_window', 'binary_sensor.terrace_door', 'binary_sensor.bedroom_window']
             | select('is_state', 'on') | list | count }}
```

```yaml
triggers:
  - trigger: state
    entity_id: sensor.open_windows
actions:
  - action: number.set_value
    target:
      entity_id: number.mini_display_windows_open
    data:
      value: "{{ states('sensor.open_windows') | int(0) }}"
```

**Kitchen timer from HA.** For example from a voice assistant or a button:

```yaml
actions:
  - action: number.set_value
    target:
      entity_id: number.mini_display_start_kitchen_timer
    data:
      value: 600  # 10 minutes
```

Ready-made blueprints will follow in `ha/blueprints/`.
