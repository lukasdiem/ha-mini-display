# Wi-Fi setup and recovery

The display only uses Wi-Fi to download firmware updates. Zigbee handles everything else.
Wi-Fi credentials are never compiled into the firmware; they are stored in encrypted flash
on the device and never reported back.

There are three ways to give the display your Wi-Fi.

## From Home Assistant (normal way)

Write the network name and password to the display's Wi-Fi entities on its device page in
Home Assistant. They travel over the encrypted Zigbee network. The password is write-only.

## On the display

<div class="screens" markdown>
<figure markdown>![Wi-Fi list](assets/screens/WifiList.png)<figcaption>Nearby networks, strongest first</figcaption></figure>
<figure markdown>![Password](assets/screens/WifiPassword.png){ .wide }<figcaption>Turn the display sideways to type</figcaption></figure>
</div>

1. Long-press the screen to open **Settings**, then **Wi-Fi**.
2. Pick your network. Only 2.4 GHz networks work.
3. Turn the display sideways and type the password on the on-screen keyboard. The eye icon
   shows what you typed.
4. Tap **Join**. The display tests the connection and saves it only if it works.

## By phone, with a QR code

Typing on a 1.47" screen is fiddly, so the display can open a small setup hotspot instead.

<div class="screens" markdown>
<figure markdown>![Set up by phone](assets/screens/WifiPhone.png)<figcaption>Scan the code with your phone camera</figcaption></figure>
</div>

1. In **Settings > Wi-Fi**, choose **Set up by phone** (or start it from the recovery menu).
2. Scan the QR code with your phone camera, or join the hotspot named on screen
   (`HA-Display-XXXX`) by hand.
3. Your phone opens a setup page by itself (captive portal). Choose your Wi-Fi and enter the password.
4. The display tests the connection, saves it and closes the hotspot. The hotspot closes
   by itself after 5 minutes.

Zigbee is paused while the hotspot is open, because both share one radio.

## Recovery mode

If Zigbee pairing is broken, or an update went wrong, recovery mode still gets the display back:

1. Hold **BOOT** while plugging in USB (or choose recovery in the settings).
2. The recovery screen offers:
    - **Wi-Fi setup**, on the display or by phone as above
    - **Update now from GitHub**, which installs the latest signed release
    - **Reset Zigbee pairing**, after which the display opens the pairing screen

Holding **BOOT** for 5 seconds while the display runs restarts it.

As a last resort, the USB serial console is always available.
