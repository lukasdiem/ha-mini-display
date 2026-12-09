# Screens and apps

The display shows one app at a time. Which one is decided by priority:

1. **Alert** takes over immediately and wakes the screen. It stays until Home Assistant clears it.
2. **Info** apps (laundry) show when the display wakes, and rotate if several have something to show.
3. **Your default app** (the clock unless you change it) shows when nothing else wants the screen.

Swipe left or right to switch between apps that have something to show. Long-press anywhere
to open [Settings](settings.md).

All screenshots below are the real 172 x 320 layout.

## Clock

Four faces. Pick one in **Settings > Clock face** or from Home Assistant.

<div class="screens" markdown>
<figure markdown>![Stack](assets/screens/ClockStack.png)<figcaption>Stack</figcaption></figure>
<figure markdown>![Line](assets/screens/ClockLine.png)<figcaption>Line</figcaption></figure>
<figure markdown>![Classic](assets/screens/AnalogClassic.png)<figcaption>Classic</figcaption></figure>
<figure markdown>![Arc](assets/screens/AnalogArc.png)<figcaption>Arc</figcaption></figure>
<figure markdown>![Dimmed](assets/screens/ClockDimmed.png)<figcaption>Dimmed, while idle</figcaption></figure>
</div>

Time and time zone come from the Zigbee coordinator, so the clock is right without Wi-Fi.

## Alerts

<div class="screens" markdown>
<figure markdown>![Alert](assets/screens/AlertHood.png)<figcaption>Full-screen alert</figcaption></figure>
<figure markdown>![Banner](assets/screens/AlertBanner.png)<figcaption>Hidden for 5 min: stays as a banner</figcaption></figure>
<figure markdown>![Cleared](assets/screens/AlertCleared.png)<figcaption>Cleared</figcaption></figure>
</div>

The first alert is the range hood warning: while the hood runs, lighting the fireplace would
pull smoke into the room. An automation can also send its own text, in any language.

## Laundry

<div class="screens" markdown>
<figure markdown>![Laundry](assets/screens/LaundryBoth.png)<figcaption>Washer and dryer</figcaption></figure>
<figure markdown>![Done](assets/screens/LaundryDone.png)<figcaption>Done: tap OK once unloaded</figcaption></figure>
<figure markdown>![Laundry in German](assets/screens/LaundryBoth.de.png)<figcaption>Same screen in German</figcaption></figure>
</div>

One ring per machine, with minutes left and the end time. The app hides itself when both
machines are off.

## System screens

<div class="screens" markdown>
<figure markdown>![Pairing](assets/screens/Pairing.png)<figcaption>Pairing</figcaption></figure>
<figure markdown>![Updating](assets/screens/OtaProgress.png)<figcaption>Updating</figcaption></figure>
<figure markdown>![Update failed](assets/screens/UpdateFailed.png)<figcaption>Update failed</figcaption></figure>
<figure markdown>![Device info](assets/screens/DeviceInfo.png)<figcaption>Device info</figcaption></figure>
</div>

## Design

The UI uses the **Midnight Teal** palette: a near-black background (good for an always-on
panel and for battery), one teal accent, blue for the washer, orange for the dryer and amber
for alerts. Text is Inter with tabular figures, so digits don't jump as the clock ticks.
This site uses the same colors.
