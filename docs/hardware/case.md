# Case

A compact, 3D-printable housing for the Waveshare **ESP32-C6-Touch-LCD-1.47** (SKU 31203, without pin header). The display sits flush in a thin, even frame whose corners follow the display's own R5.75 radius. It's screwed from the back into the board's four M2 standoffs, and four magnets let it stick to any steel surface. The device is powered over USB-C. There's no battery.

![Case, front](img/case-hero.png)

| | |
|---|---|
| Outer size | 29.2 x 49.1 x 13.3 mm, corner radius R8.05 (concentric with the display) |
| Printed parts | 1 housing, 2 push buttons |
| Fasteners | 4x M2 x 5 countersunk screws, into the display's own standoffs |
| Magnets | 4x disc 4 x 2 mm (glued) |
| Source | [`hardware/case/case.scad`](https://github.com/lukasdiem/ha-mini-display/blob/main/hardware/case/case.scad) (OpenSCAD, all dimensions are parameters) |
| STL | [`housing.stl`](https://github.com/lukasdiem/ha-mini-display/blob/main/hardware/case/stl/housing.stl), [`button.stl`](https://github.com/lukasdiem/ha-mini-display/blob/main/hardware/case/stl/button.stl) (print 2). Both are already in print orientation. |

## Design

* **Flush front.** The display drops in from the front. Its cover glass ends level with the housing rim, and a 0.3 mm gap runs evenly around it. The wall is 2 mm thick all round and the corners are concentric with the display's, so the frame looks the same width everywhere. The front edge has a small 0.8 mm round-over. Towards the back, a larger 3 mm round-over makes the device look like it floats off the wall.
* **Fixed by the display's own mounting points.** The board ships with four M2 x 4 brass standoffs (17.0 x 39.0 mm pattern). They sit directly on the housing floor, and four countersunk M2 screws from the back pull the display down. That's what sets the display's position. No inserts, clips or glue are needed.
* **Push buttons.** BOOT (left) and RESET (right), seen from the front with the USB-C port at the bottom, are side-push switches on the board's long edges. Each one gets a separate printed push button: a pill-shaped cap that stands 0.6 mm out of the wall, and a flange inside that sits in a pocket in the wall. A small nub on the button rests 0.15 mm from the switch plunger. The switch's own spring pushes the button back out. The buttons go in from the inside and the display then holds them in place. No tools or glue are needed.
* **USB-C.** It's a clean stadium-shaped opening with a shallow recess so the plug's overmould seats fully. A hidden 0.35 mm groove on the inside lets the connector clear the wall while you lower the display in.
* **Magnets.** The four pockets (Ø 4.2 x 2.1 mm) are on the back, clear of the screws and away from the chip antenna at the top.

![Side, push button](img/case-side.png)
![Back](img/case-back.png)
![Exploded view](img/case-exploded.png)

The cross-sections below were made against Waveshare's official STEP model. An automated check finds no overlap between the housing, the buttons and the board, both when the display is fully in place and at every step as it's lowered in from the front.

![Cross-sections](img/case-section.png)

## Bill of materials

| Qty | Part | Note |
|---|---|---|
| 1 | Waveshare ESP32-C6-Touch-LCD-1.47 | keep the 4 brass standoffs that come fitted on the back |
| 4 | M2 x 5 countersunk screw (ISO 10642 / DIN 7991) | M2 x 6 also works |
| 4 | Neodymium disc magnet 4 x 2 mm | glue with CA or 2K epoxy |

## Printing

* PETG or PLA, 0.2 mm layers (0.12 mm for the buttons), 3 to 4 walls, 20 % infill. No supports are needed.
* `housing.stl` prints with the back face down. The round-over at the back is a 45° overhang at most.
* `button.stl` prints with the cap face down, so the visible surface comes out smooth. Print two.
* If the buttons are tight, sand the cap lightly or set `hole_clr` a bit higher.

## Assembly

1. Glue the four magnets into the pockets on the back. Keep the polarity the same on all four if you plan to use a magnetic counter-plate.
2. Hold the housing with the USB-C opening towards you. From the inside, push one button into each side hole, cap first, until the flange sits in its pocket.
3. Lower the display in from the front, glass up, with the USB-C port at the opening. Keep the buttons pressed lightly against the wall with a finger while you do this.
4. Turn the housing over and fit the four M2 screws through the back into the standoffs. Tighten them gently.

## Adjusting

Every dimension is a parameter at the top of `case.scad`. The ones you're most likely to change are `clr` (gap around the display), `wall`, `front_r`/`back_r` (edge shape), `hole_clr` and `btn_gap` (button fit and pre-travel), and `mag_d`/`mag_depth`/`mag_pos`. To re-export:

```sh
cd hardware/case
openscad -D 'part="housing"' -o stl/housing.stl case.scad
openscad -D 'part="button"'  -o stl/button.stl  case.scad
```

`part` can also be `assembly`, `exploded` or `print` (all parts on one plate). For a fit check with the real board, convert the STEP model from [vendor/](vendor/ESP32-C6-Touch-LCD-1.47-STEP.zip) to `hardware/case/board.stl` (for example with FreeCAD or CadQuery) and set `show_board = true`.

## Official Waveshare documentation

These files were downloaded from Waveshare's resources page and are stored in [`vendor/`](vendor/ESP32-C6-Touch-LCD-1.47-Mechanical.pdf). Copyright © Waveshare.

* Wiki: <https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47>
* Resources page: <https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47/Resources-And-Documents>
* Mechanical drawing: [PDF](vendor/ESP32-C6-Touch-LCD-1.47-Mechanical.pdf), [DXF](vendor/ESP32-C6-Touch-LCD-1.47-Mechanical.dxf), [STEP (zip)](vendor/ESP32-C6-Touch-LCD-1.47-STEP.zip)
* [Schematic](vendor/ESP32-C6-Touch-LCD-1.47-Schematic.pdf)
* [Dimensions](vendor/ESP32-C6-Touch-LCD-1.47-dimensions.jpg), [pinout](vendor/ESP32-C6-Touch-LCD-1.47-pinout.jpg), [onboard components](vendor/ESP32-C6-Touch-LCD-1.47-onboard.jpg)
* Example code: <https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47>
* ESP32-C6 [datasheet](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf) and [technical reference manual](https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf)
