# Case

A two-part, 3D-printable case for the Waveshare **ESP32-C6-Touch-LCD-1.47** (SKU 31203, without pin header) and a **LP402535** LiPo (3.7 V, 320 mAh, 25.5 x 37.0 x 4.3 mm). The back has four glued-in magnets, so the display sticks to any steel surface (fridge, metal plate, or a steel disc taped to the wall).

![Case, front](img/case-hero.png)

| | |
|---|---|
| Outer size | 31.1 x 51.0 x 18.4 mm |
| Parts | front shell, back cover |
| Fasteners | 4x M2 heat-set inserts, 4x M2 x 6 countersunk screws |
| Magnets | 4x disc 4 x 2 mm (glued) |
| Source | [`hardware/case/case.scad`](https://github.com/lukasdiem/ha-mini-display/blob/main/hardware/case/case.scad) (OpenSCAD, all dimensions are parameters) |
| STL | [`case_front.stl`](https://github.com/lukasdiem/ha-mini-display/blob/main/hardware/case/stl/case_front.stl), [`case_back.stl`](https://github.com/lukasdiem/ha-mini-display/blob/main/hardware/case/stl/case_back.stl) (already in print orientation) |

## How it works

* **Front shell.** A 1 mm bezel lip holds the display's black frame. The cover glass sits 0.6 mm behind the front, with a chamfered window edge, so the whole touch area can be reached. The display module slides in from the back.
* **Side buttons.** BOOT (left) and RESET (right), seen from the front with the USB-C port at the bottom, are side-push switches on the board's long edges near the USB-C end. Each side wall has a flexure button: a 1 mm spring tab cut out of the wall with a nub that sits 0.15 mm from the switch plunger, plus a small raised pill on the outside so you can find it by touch. These print in place, so there are no loose parts. The nubs have 45° ramps. When you push the display in from the back, the frame pushes the tabs out of the way and they snap back.
* **USB-C.** There's an opening in the bottom end wall, with a recess on the outside so the plug's overmould can seat fully. The remaining wall at the plug is 1 mm thick.
* **Heat-set inserts.** The four bosses sit in the gaps left by the module's rounded corners. They take M2 inserts with a 3.2 mm hole, for example Ruthex M2 x 4 (OD 3.6 mm). The holes are 6 mm deep and have a lead-in chamfer.
* **Back cover.** It closes the battery bay. Four pads press on the board's factory-fitted M2 x 4 brass standoffs with 0.1 mm preload, which holds the display firmly against the bezel. The pads also stop the battery at both ends. The magnet pockets (Ø 4.2 x 2.1 mm) are on the outside, kept away from the chip antenna at the top end.

![Exploded view](img/case-exploded.png)
![Back](img/case-back.png)

The cross-sections below were made against Waveshare's official STEP model. They show the fit at the buttons and along the length. The automated check finds no overlap between the case and the board, apart from the intended 0.1 mm preload on the standoffs.

![Cross-sections](img/case-section.png)

## Bill of materials

| Qty | Part | Note |
|---|---|---|
| 1 | Waveshare ESP32-C6-Touch-LCD-1.47 | ships with 4 brass standoffs on the back, which stay on |
| 1 | LiPo LP402535, 3.7 V 320 mAh | 25.5 x 37.0 x 4.3 mm, Molex 51021 plug |
| 4 | M2 heat-set insert, 3.2 mm hole, ≤ 5 mm long | e.g. Ruthex RX-M2x4 |
| 4 | M2 x 6 countersunk screw (ISO 10642 / DIN 7991) | |
| 4 | Neodymium disc magnet 4 x 2 mm | glue with CA or 2K epoxy |
| – | thin double-sided foam tape | keeps the battery from rattling |

## Printing

* PETG is recommended. It springs better for the flexure buttons and handles a warm wall. PLA works too.
* 0.2 mm layers, 3 to 4 walls, 20 % infill. No supports are needed.
* `case_front.stl` prints face down. The window chamfer and the small overhang under the button nubs print fine without support.
* `case_back.stl` prints with the outside face down. The magnet pockets and countersinks are on the bed side.

## Assembly

1. **Inserts.** With the soldering iron at about 220 °C (PETG) or 200 °C (PLA), press the four M2 inserts into the bosses from the open back of the front shell until they're flush.
2. **Magnets.** Glue the four magnets into the pockets on the back cover. Keep the polarity the same on all four if you plan to use a magnetic counter-plate.
3. **Battery.** The board has **no battery connector**. The battery goes to the **VBAT** and **GND** through-holes, which are the first two holes of the right-hand pin row next to the USB-C port when you look at the back of the board (see the [pinout](vendor/ESP32-C6-Touch-LCD-1.47-pinout.jpg)). Either cut off the Molex plug, or better, solder a matching Molex 51021 (1.25 mm, 2-pin) pigtail to the board so the battery stays removable. **Check the polarity:** red is +, black is −.
4. Slide the display into the front shell from the back, glass first, with the USB-C port at the end that has the opening. It clicks past the two button nubs.
5. Lay the battery into the bay, on a strip of foam tape, with the wires at the USB-C end.
6. Put the back cover on and tighten the four M2 x 6 screws gently. The pads push the board's standoffs, and so the display, against the bezel.

## Adjusting

Every dimension is a parameter at the top of `case.scad`. The ones you're most likely to change are `clr` (fit), `wall`, `nub_gap` (button pre-travel), `ins_d`/`ins_depth` (insert size), `mag_d`/`mag_depth`/`mag_pos` and the battery size. To re-export:

```sh
cd hardware/case
openscad -D 'part="front"' -o stl/case_front.stl case.scad
openscad -D 'part="back"'  -o stl/case_back.stl  case.scad
```

`part` can also be `assembly`, `exploded`, `print` (both parts on one plate) or `section`. For a fit check with the real board, convert the STEP model from [vendor/](vendor/ESP32-C6-Touch-LCD-1.47-STEP.zip) to `hardware/case/board.stl` (for example with FreeCAD or CadQuery) and set `show_board = true`.

## Official Waveshare documentation

These files were downloaded from Waveshare's resources page and are stored in [`vendor/`](vendor/ESP32-C6-Touch-LCD-1.47-Mechanical.pdf). Copyright © Waveshare.

* Wiki: <https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47>
* Resources page: <https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47/Resources-And-Documents>
* Mechanical drawing: [PDF](vendor/ESP32-C6-Touch-LCD-1.47-Mechanical.pdf), [DXF](vendor/ESP32-C6-Touch-LCD-1.47-Mechanical.dxf), [STEP (zip)](vendor/ESP32-C6-Touch-LCD-1.47-STEP.zip)
* [Schematic](vendor/ESP32-C6-Touch-LCD-1.47-Schematic.pdf)
* [Dimensions](vendor/ESP32-C6-Touch-LCD-1.47-dimensions.jpg), [pinout](vendor/ESP32-C6-Touch-LCD-1.47-pinout.jpg), [onboard components](vendor/ESP32-C6-Touch-LCD-1.47-onboard.jpg)
* Example code: <https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47>
* ESP32-C6 [datasheet](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf) and [technical reference manual](https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf)
