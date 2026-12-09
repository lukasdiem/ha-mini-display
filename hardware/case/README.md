# Case

OpenSCAD source (`case.scad`) and ready-to-print STLs (`stl/`) for the ESP32-C6-Touch-LCD-1.47 + LP402535 battery case.

Printing, bill of materials, assembly and the official Waveshare drawings are in [docs/hardware/case.md](../../docs/hardware/case.md).

```sh
openscad -D 'part="front"' -o stl/case_front.stl case.scad
openscad -D 'part="back"'  -o stl/case_back.stl  case.scad
```
