# Case

OpenSCAD source (`case.scad`) and ready-to-print STLs (`stl/`) for the ESP32-C6-Touch-LCD-1.47 housing (USB-powered).

Printing, bill of materials, assembly and the official Waveshare drawings are in [docs/hardware/case.md](../../docs/hardware/case.md).

```sh
openscad -D 'part="housing"' -o stl/housing.stl case.scad
openscad -D 'part="button"'  -o stl/button.stl  case.scad
```
