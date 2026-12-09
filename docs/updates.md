# Updates (OTA) and signing

The display updates itself over Wi-Fi from this project's
[GitHub Releases](https://github.com/lukasdiem/ha-mini-display/releases). Every firmware image
is signed; the display refuses to run anything that is not.

## What you see

<div class="screens" markdown>
<figure markdown>![Updating](assets/screens/OtaProgress.png)<figcaption>Downloading</figcaption></figure>
<figure markdown>![Failed](assets/screens/UpdateFailed.png)<figcaption>Failed: change Wi-Fi or retry</figcaption></figure>
</div>

1. An update starts when you press **Check for update** in Home Assistant, tap **Check now**
   on the display, or the automatic check runs (on USB or above 50 % battery).
2. The display turns Wi-Fi on, reads the latest `manifest.json` from GitHub Releases and
   compares versions.
3. If there is a newer version, it downloads it into the spare firmware slot and shows progress.
   Zigbee pauses for about a minute. Don't unplug it.
4. It checks the signature and the checksum, then restarts into the new version.
5. The new version only marks itself good after it has rejoined Zigbee and drawn a screen.
   If it can't, the display rolls back to the previous version on the next restart.
6. Wi-Fi turns off again. Status and the running version show as sensors in Home Assistant.

If the update fails (no Wi-Fi, download cut off), nothing changes on the device. Fix Wi-Fi
in [Wi-Fi setup](wifi.md) and retry.

## Security model

| Protection | What it stops |
|---|---|
| **Secure Boot v2** | The chip's ROM checks the bootloader, the bootloader checks every app. An unsigned or modified image never runs, wherever it came from |
| **Signed app images** | The update code verifies the new image's signature *before* switching to it |
| **Flash encryption (release mode)** | Reading firmware, settings or the stored Wi-Fi password over USB |
| **Anti-rollback** | Reinstalling an older signed build with known bugs |
| **HTTPS** with the ESP-IDF certificate bundle | Tampering in transit (defence in depth; the signature is what counts) |

The public key's digest is burned into the chip's eFuses on the first secure flash and can't
be changed afterwards.

## Release pipeline (for maintainers)

Releases are built by GitHub Actions when a tag `v*` is pushed:

1. Build the firmware with `espressif/esp-idf-ci-action`. Version and secure version come from the tag.
2. Sign `app.bin` with `espsecure.py sign_data`, using the private key stored as a secret in
   the protected `release` environment (a maintainer must approve each run).
3. Publish a GitHub Release with the signed `ha-mini-display.bin` and `manifest.json`
   (`version`, `secure_version`, `size`, `sha256`, asset URL).

!!! danger "Back up the signing key"
    The private signing key exists only as a GitHub secret and an offline backup. If it is
    lost, devices that trust it can never be updated over the air again.

Raise the **secure version** only when an older release must never be installed again
(for example after a security fix). Devices refuse any image with a lower secure version.
