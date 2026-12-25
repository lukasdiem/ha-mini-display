// =============================================================================
// ha-mini-display - 3D-printable case
// Waveshare ESP32-C6-Touch-LCD-1.47 (SKU 31203, no pin header)
//
// Parts:
//   * housing - one-piece shell. The display drops in from the front and is
//               screwed from the back into its own four M2 brass standoffs.
//               Four 4 x 2 mm magnet pockets on the back, USB-C opening.
//   * button  - separate push button, print 2. Drop one into each side hole
//               from the inside before inserting the display; the display then
//               keeps it captive.
//
// Coordinates follow Waveshare's official STEP model, so the board model can be
// dropped in for fit checks: X = width, Y = length (USB-C at -Y),
// Z = depth (+Z = towards the viewer / glass, the PCB back is at Z = -3.35).
//
// Usage:  openscad -D 'part="housing"' -o housing.stl case.scad
//         part = "housing" | "button" | "assembly" | "exploded" | "print"
// =============================================================================

part = "assembly";
show_board = false;        // needs board.stl (exported from the STEP model)
board_stl  = "board.stl";
$fn = 72;

// ---------------------------------------------------------------- board ----
// All values from the official Waveshare mechanical drawing / STEP model.
mod_w        = 24.56;   // display module outline (black frame)
mod_l        = 44.50;
mod_r        = 5.75;    // outline corner radius
glass_front  = 3.26;    // Z of the cover glass front
frame_bottom = -2.15;   // Z of the frame's back face
pcb_back     = -3.35;   // Z of the PCB back side
pcb_hw       = 12.04;   // PCB half width
standoff_end = -7.39;   // Z of the M2x4 brass standoff ends (factory fitted)
standoff_x   = 8.5;     // standoff pattern 17.0 x 39.0
standoff_y   = 19.5;

// side-push switches BOOT (-X) and RESET (+X)
btn_y        = -14.5;   // plunger centre
btn_z        = -5.0;
btn_tip_x    = 11.56;   // |X| of the plunger tip

// USB-C receptacle (opening faces -Y)
usb_w        = 8.94;
usb_h        = 3.16;
usb_z        = -5.02;
usb_face_y   = -22.52;
usb_zmin     = -6.60;

// ----------------------------------------------------------------- case ----
clr        = 0.30;      // display-to-housing gap per side
wall       = 2.0;       // side wall
floor_t    = 2.6;       // back wall (magnet pocket 2.1 + 0.5)
front_r    = 0.8;       // round-over on the front edge
back_r     = 3.0;       // soft round-over towards the back (floats off the wall)
rim_ch     = 0.3;       // small chamfer on the inner rim edge

// screws: M2 x 5 countersunk (ISO 10642 / DIN 7991) into the board's standoffs
scr_d      = 2.3;
scr_head_d = 4.2;

// magnets: 4 x 2 mm discs, glued
mag_d      = 4.2;       // 4.0 + 0.2 for glue
mag_depth  = 2.1;
mag_pos    = [8.0, 10.0];  // +-X, +-Y (clear of the screws and the antenna)

// USB-C
usb_open_w = usb_w + 0.8;
usb_open_h = usb_h + 0.8;
usb_rec_w  = 12.6;      // outer recess for the plug overmould
usb_rec_h  = 7.0;
usb_rec_d  = 0.6;
usb_groove = 0.35;      // hidden groove so the receptacle clears the wall
                        // while the display is lowered in

// push buttons
cap_w      = 5.0;       // visible pill (Y)
cap_h      = 2.2;       // visible pill (Z)
cap_proud  = 0.6;       // how far the cap stands out of the wall
hole_clr   = 0.2;       // hole clearance per side
fl_w       = 7.0;       // flange (Y)
fl_z0      = -6.9;      // flange bottom (Z)
fl_z1      = -3.6;      // flange top (Z), must stay below the PCB
fl_t       = 0.8;       // flange thickness (X)
fl_pocket  = 0.4;       // flange pocket depth in the wall
btn_gap    = 0.15;      // gap nub -> plunger at rest
nub_w      = 2.0;
nub_h      = 2.0;

// ------------------------------------------------------------- derived ----
z_top    = glass_front;                     // rim flush with the cover glass
z_floor  = standoff_end;                    // standoffs sit on the floor
z_bot    = z_floor - floor_t;
cav_hw   = mod_w/2 + clr;
cav_hl   = mod_l/2 + clr;
cav_r    = mod_r + clr;
out_hw   = cav_hw + wall;
out_hl   = cav_hl + wall;
out_r    = cav_r + wall;                    // concentric with the display corners

x_wall_in = cav_hw;
x_pocket  = cav_hw + fl_pocket;             // flange seat
x_fl_in   = x_pocket - fl_t;                // flange inner face
nub_len   = x_fl_in - btn_tip_x - btn_gap;

echo(str("Outer size: ", 2*out_hw, " x ", 2*out_hl, " x ", z_top - z_bot, " mm, corner R", out_r));
echo(str("Nub length: ", nub_len));

// ------------------------------------------------------------- helpers ----
module rr2d(hw, hl, r) { offset(r) square([2*(hw - r), 2*(hl - r)], center = true); }
module rrect(hw, hl, r, h) { linear_extrude(h) rr2d(hw, hl, r); }
module slab(hw, hl, r, z, inset) translate([0, 0, z]) rrect(hw - inset, hl - inset, r - inset, 0.01);

module stadium_y(w, h, d) {   // stadium in the XZ plane, extruded along -Y
    rotate([90, 0, 0]) linear_extrude(d)
        hull() for (s = [-1, 1]) translate([s*(w - h)/2, 0]) circle(d = h);
}
module stadium_x(w, h, d) {   // stadium in the YZ plane, extruded along +X
    rotate([0, 90, 0]) linear_extrude(d)
        hull() for (s = [-1, 1]) translate([0, s*(w - h)/2]) circle(d = h);
}

// outer body: straight sides, small round-over at the front,
// large round-over at the back
module body() {
    n = 10;
    hull() {
        for (i = [0:n]) {
            a = 90 * i / n;
            slab(out_hw, out_hl, out_r, z_bot + back_r - back_r*cos(a), back_r - back_r*sin(a));
            slab(out_hw, out_hl, out_r, z_top - front_r + front_r*sin(a), front_r - front_r*cos(a));
        }
    }
}

// ------------------------------------------------------------- housing ----
module housing() {
    difference() {
        body();

        // display pocket
        translate([0, 0, z_floor]) rrect(cav_hw, cav_hl, cav_r, z_top - z_floor + 1);
        // inner rim chamfer
        hull() {
            slab(cav_hw, cav_hl, cav_r, z_top - rim_ch, 0);
            translate([0, 0, z_top]) rrect(cav_hw + rim_ch, cav_hl + rim_ch, cav_r + rim_ch, 0.01);
        }

        // USB-C: hidden groove, opening, and outer recess
        translate([-(usb_open_w)/2, -cav_hl - usb_groove, usb_zmin - 0.3])
            cube([usb_open_w, usb_groove + 0.1, z_top - usb_zmin + 1]);
        translate([0, -cav_hl + 0.1, usb_z]) stadium_y(usb_open_w, usb_open_h, wall + 1);
        translate([0, -out_hl + usb_rec_d, usb_z]) stadium_y(usb_rec_w, usb_rec_h, 2);

        // button holes and flange pockets, both sides
        for (m = [0, 1]) mirror([m, 0, 0]) {
            translate([x_wall_in - 0.5, btn_y, btn_z])
                stadium_x(cap_w + 2*hole_clr, cap_h + 2*hole_clr, wall + 1);
            translate([x_wall_in - 0.5, btn_y - fl_w/2 - hole_clr, fl_z0 - hole_clr])
                cube([fl_pocket + 0.5, fl_w + 2*hole_clr, fl_z1 - fl_z0 + 2*hole_clr]);
        }

        // countersunk M2 screws into the board's standoffs
        for (sx = [-1, 1], sy = [-1, 1]) translate([sx*standoff_x, sy*standoff_y, 0]) {
            translate([0, 0, z_bot - 1]) cylinder(d = scr_d, h = floor_t + 2);
            translate([0, 0, z_bot - 0.01])
                cylinder(d1 = scr_head_d, d2 = scr_d - 0.1, h = (scr_head_d - scr_d)/2 + 0.05);
        }

        // magnet pockets
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx*mag_pos[0], sy*mag_pos[1], z_bot - 0.01])
                cylinder(d = mag_d, h = mag_depth + 0.01);
    }
}

// -------------------------------------------------------------- button ----
// modelled in place for the +X side
module button() {
    // cap (visible pill), runs through the wall and stands proud
    translate([x_fl_in + 0.01, btn_y, btn_z]) {
        stadium_x(cap_w, cap_h, out_hw + cap_proud - x_fl_in - 0.3 - 0.01);
        // soft edge on the cap
        translate([out_hw + cap_proud - x_fl_in - 0.3 - 0.01, 0, 0])
            hull() {
                stadium_x(cap_w, cap_h, 0.01);
                translate([0.3, 0, 0]) stadium_x(cap_w - 0.6, cap_h - 0.6, 0.01);
            }
    }
    // flange (keeps it captive, sits in the wall pocket)
    translate([x_fl_in, btn_y - fl_w/2, fl_z0])
        cube([fl_t, fl_w, fl_z1 - fl_z0]);
    // nub that presses the switch plunger
    translate([btn_tip_x + btn_gap, btn_y - nub_w/2, btn_z - nub_h/2])
        cube([nub_len + 0.01, nub_w, nub_h]);
}

// ------------------------------------------------------------- outputs ----
module board() { color("#2b2b2b") import(board_stl); }
module buttons() { button(); mirror([1, 0, 0]) button(); }

housing_col = "#e9e7e3";
button_col  = "#9a968e";

if (part == "housing") {
    // print orientation: back face down
    translate([0, 0, -z_bot]) housing();
} else if (part == "button") {
    // print orientation: cap face down
    translate([0, 0, out_hw + cap_proud]) rotate([0, 90, 0]) translate([0, -btn_y, -btn_z]) button();
} else if (part == "print") {
    translate([0, 0, -z_bot]) housing();
    for (i = [0, 1]) translate([out_hw + 6, -8 + 16*i, out_hw + cap_proud])
        rotate([0, 90, 0]) translate([0, -btn_y, -btn_z]) button();
} else if (part == "housing_asm") {
    housing();
} else if (part == "buttons_asm") {
    buttons();
} else if (part == "exploded") {
    color(housing_col) housing();
    color(button_col) for (m = [0, 1]) mirror([m, 0, 0]) translate([8, 0, 0]) button();
    if (show_board) translate([0, 0, 22]) board();
} else {
    color(housing_col) housing();
    color(button_col) buttons();
    if (show_board) board();
}
