// =============================================================================
// ha-mini-display - 3D-printable case
// Waveshare ESP32-C6-Touch-LCD-1.47 (SKU 31203, no pin header)
// + LiPo LP402535 (3.7 V, 320 mAh, 25.5 x 37.0 x 4.3 mm)
//
// Two printed parts:
//   * front shell - bezel, walls, USB-C opening, two flexure side buttons,
//                   four bosses for M2 heat-set inserts
//   * back cover  - battery bay floor, 4 magnet pockets (4 x 2 mm),
//                   pads that press the board's brass standoffs forward,
//                   countersunk M2 screw holes
//
// Coordinates follow Waveshare's official STEP model, so the board model can be
// dropped in for fit checks: X = width, Y = length (USB-C at -Y),
// Z = depth (+Z = towards the viewer / glass, the PCB back is at Z = -3.35).
//
// Usage:  openscad -D 'part="front"' -o front.stl case.scad
//         part = "front" | "back" | "assembly" | "exploded" | "print"
// =============================================================================

part = "assembly";
show_board = false;        // needs board.stl (exported from the STEP model)
board_stl  = "board.stl";
$fn = 64;

// ---------------------------------------------------------------- board ----
// All values from the official Waveshare mechanical drawing / STEP model.
mod_w        = 24.56;   // display module outline (black frame)
mod_l        = 44.50;
mod_r        = 5.75;    // outline corner radius
frame_front  = 2.85;    // Z of the frame's front face
glass_w      = 22.28;   // cover glass (sits 0.4 mm proud of the frame)
glass_l      = 42.24;
pcb_back     = -3.35;   // Z of the PCB back side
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

// -------------------------------------------------------------- battery ----
bat_w = 25.5;
bat_l = 37.0;
bat_t = 4.3;

// ----------------------------------------------------------------- case ----
clr        = 0.25;      // board-to-case clearance per side
wall       = 3.0;       // wall thickness next to the display
lip        = 1.0;       // bezel lip in front of the display frame
win_margin = 0.2;       // window clearance around the cover glass
win_r      = 4.5;       // window corner radius
win_chamf  = 0.6;       // chamfer on the window edge
case_r     = 4.0;       // outer corner radius (plan view)
edge_ch    = 1.0;       // front edge chamfer
back_ch    = 0.5;       // back edge chamfer
bat_clr    = 0.3;       // battery clearance per side
bat_gap    = 0.25;      // air gap between battery and parts above it
preload    = 0.1;       // standoff pads press the board this much forward

// heat-set insert, e.g. Ruthex M2 x 4 (OD 3.6, recommended hole 3.2)
ins_d      = 3.2;
ins_depth  = 6.0;
boss_r     = 2.6;

// screws: M2 x 6 countersunk (ISO 10642 / DIN 7991)
scr_d      = 2.3;
scr_head_d = 4.2;

// magnets: 4 x 2 mm discs, glued
mag_d      = 4.2;       // 4.0 + 0.2 for glue
mag_depth  = 2.1;
mag_pos    = [9.5, 12.0];  // +-X, +-Y (kept away from the chip antenna at +Y)

back_t     = 2.6;       // back cover thickness

// flexure buttons
flex_t     = 1.0;       // thickness of the spring tab
flex_len   = 10.5;      // length along Y (hinge towards +Y)
flex_h     = 3.6;       // height along Z
flex_slot  = 0.5;       // cut width around the tab
nub_w      = 2.0;       // nub size (Y)
nub_h      = 2.2;       // nub size (Z)
nub_gap    = 0.15;      // gap nub -> plunger at rest
pad_proud  = 0.4;       // raised pad on the outside of the button

// ------------------------------------------------------------- derived ----
z_front  = frame_front + lip;
z_rim    = standoff_end - bat_t - bat_gap;      // shell/back-cover seam
z_back   = z_rim - back_t;

out_hw   = mod_w/2 + clr + wall;
out_hl   = mod_l/2 + clr + wall;
cav_hw   = mod_w/2 + clr;                       // display layer cavity
cav_hl   = mod_l/2 + clr;
cav_r    = mod_r + clr;
bcav_hw  = max(bat_w/2 + bat_clr, cav_hw);      // battery layer cavity
bcav_hl  = cav_hl;

// insert bosses sit in the gap left by the module's rounded corners
boss_off = (mod_r + clr + boss_r) / sqrt(2);
boss_x   = mod_w/2 - mod_r + boss_off;
boss_y   = mod_l/2 - mod_r + boss_off;

flex_y0  = btn_y - nub_w/2 - 1.5;               // free end
flex_y1  = flex_y0 + flex_len;                  // hinge
flex_z0  = btn_z - flex_h/2;

echo(str("Outer size: ", 2*out_hw, " x ", 2*out_hl, " x ", z_front - z_back, " mm"));
echo(str("Insert bosses at +-", boss_x, ", +-", boss_y));

// ------------------------------------------------------------- helpers ----
module rrect(hw, hl, r, h) {
    linear_extrude(h)
        offset(r) square([2*(hw - r), 2*(hl - r)], center = true);
}

// rounded rect slab with straight chamfers at bottom (cb) and top (ct)
module rslab(hw, hl, r, z0, z1, cb = 0, ct = 0) {
    hull() {
        translate([0, 0, z0])        rrect(hw - cb, hl - cb, r - cb, 0.01);
        translate([0, 0, z0 + cb])   rrect(hw, hl, r, 0.01);
        translate([0, 0, z1 - ct - 0.01]) rrect(hw, hl, r, 0.01);
        translate([0, 0, z1 - 0.01]) rrect(hw - ct, hl - ct, r - ct, 0.01);
    }
}

module stadium(w, h, d) {   // in XZ plane, extruded along -Y by d
    rotate([90, 0, 0])
        linear_extrude(d)
            hull() for (s = [-1, 1]) translate([s*(w - h)/2, 0]) circle(d = h);
}

module at_bosses() {
    for (sx = [-1, 1], sy = [-1, 1]) translate([sx*boss_x, sy*boss_y, 0]) children();
}

// ---------------------------------------------------------- front shell ----
module front_shell() {
    difference() {
        rslab(out_hw, out_hl, case_r, z_rim, z_front, back_ch, edge_ch);

        // display layer cavity (tight around the module)
        translate([0, 0, pcb_back - 0.01])
            rrect(cav_hw, cav_hl, cav_r, frame_front - pcb_back + 0.01);
        // battery layer cavity (wider for the battery)
        translate([0, 0, z_rim - 0.01])
            rrect(bcav_hw, bcav_hl, cav_r, pcb_back - z_rim + 0.02);

        // display window with chamfered edge
        hull() {
            translate([0, 0, frame_front - 0.01])
                rrect(glass_w/2 + win_margin, glass_l/2 + win_margin, win_r, 0.01);
            translate([0, 0, z_front - win_chamf])
                rrect(glass_w/2 + win_margin, glass_l/2 + win_margin, win_r, 0.01);
            translate([0, 0, z_front])
                rrect(glass_w/2 + win_margin + win_chamf, glass_l/2 + win_margin + win_chamf,
                      win_r + win_chamf, 0.01);
        }

        // USB-C: through opening + outer recess for the plug's overmould
        translate([0, -cav_hl + 0.5, usb_z]) stadium(usb_w + 0.6, usb_h + 0.6, wall + 1);
        translate([0, -out_hl + 1.75, usb_z]) stadium(12.4, 6.8, 2);

        // flexure button cut-outs (both sides)
        for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0]) flex_cut();

        // insert holes (from the back rim)
        at_bosses() translate([0, 0, z_rim - 0.01]) cylinder(d = ins_d, h = ins_depth);
        // small lead-in chamfer
        at_bosses() translate([0, 0, z_rim - 0.01]) cylinder(d1 = ins_d + 0.8, d2 = ins_d, h = 0.4);
    }
    // bosses (corner gaps next to the module)
    difference() {
        intersection() {
            at_bosses() translate([0, 0, z_rim]) cylinder(r = boss_r, h = frame_front - z_rim);
            rslab(out_hw, out_hl, case_r, z_rim, z_front, back_ch, edge_ch);
        }
        at_bosses() translate([0, 0, z_rim - 0.01]) cylinder(d = ins_d, h = ins_depth);
        at_bosses() translate([0, 0, z_rim - 0.01]) cylinder(d1 = ins_d + 0.8, d2 = ins_d, h = 0.4);
    }
    // flexure tabs with nubs and outer pads
    for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0]) flex_tab();
}

// +X side; mirrored for -X
module flex_cut() {
    // U-shaped slot through the wall (open towards +Y = hinge)
    difference() {
        translate([out_hw - wall - 1, flex_y0 - flex_slot, flex_z0 - flex_slot])
            cube([wall + 2, flex_len + flex_slot, flex_h + 2*flex_slot]);
        translate([out_hw - wall - 2, flex_y0, flex_z0])
            cube([wall + 4, flex_len + 1, flex_h]);
    }
    // thin the tab from the inside so it can flex
    translate([bcav_hw - 0.5, flex_y0 - flex_slot, flex_z0 - flex_slot])
        cube([out_hw - flex_t - bcav_hw + 0.5, flex_len + flex_slot, flex_h + 2*flex_slot]);
}

module flex_tab() {
    x_in  = out_hw - flex_t;
    x_tip = btn_tip_x + nub_gap;
    // nub: 45 deg ramps at the tip, so the display frame pushes the tab
    // outwards while the module is slid in from the back (snap past)
    ramp = nub_h/2 - 0.4;
    hull() {
        translate([x_in - 0.01, btn_y - nub_w/2, btn_z - nub_h/2]) cube([0.01, nub_w, nub_h]);
        translate([x_tip + ramp, btn_y - nub_w/2, btn_z - nub_h/2]) cube([0.01, nub_w, nub_h]);
        translate([x_tip, btn_y - nub_w/2, btn_z - 0.4]) cube([0.01, nub_w, 0.8]);
    }
    // raised pill on the outside so the button can be found by touch
    translate([out_hw - 0.01, btn_y, btn_z]) rotate([0, 90, 0])
        linear_extrude(pad_proud, scale = 0.85)
            hull() for (s = [-1, 1]) translate([0, s*1.6]) circle(d = 1.8);
}

// ----------------------------------------------------------- back cover ----
module back_cover() {
    difference() {
        union() {
            rslab(out_hw, out_hl, case_r, z_back, z_rim, back_ch, 0);
            // pads that press the brass standoffs (board) against the bezel
            for (sx = [-1, 1], sy = [-1, 1])
                intersection() {
                    translate([sx*standoff_x, sy*standoff_y, z_rim - 0.01])
                        cylinder(r = 2.2, h = standoff_end + preload - z_rim + 0.01);
                    translate([-out_hw, sy > 0 ? bat_l/2 + bat_clr : -out_hl, z_rim - 1])
                        cube([2*out_hw, out_hl - bat_l/2 - bat_clr, 10]);
                }
        }
        // countersunk M2 screw holes
        at_bosses() {
            translate([0, 0, z_back - 1]) cylinder(d = scr_d, h = back_t + 2);
            translate([0, 0, z_back - 0.01])
                cylinder(d1 = scr_head_d, d2 = scr_d - 0.1, h = (scr_head_d - scr_d)/2 + 0.05);
        }
        // magnet pockets (outside)
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx*mag_pos[0], sy*mag_pos[1], z_back - 0.01]) cylinder(d = mag_d, h = mag_depth + 0.01);
    }
}

// ------------------------------------------------------------- outputs ----
module board() { color("dimgray") import(board_stl); }
module battery() {
    color("silver") translate([-bat_w/2, -bat_l/2, z_rim]) cube([bat_w, bat_l, bat_t]);
}

if (part == "front") {
    // print orientation: front face down
    translate([0, 0, z_front]) rotate([180, 0, 0]) front_shell();
} else if (part == "back") {
    // print orientation: outer face down
    translate([0, 0, -z_back]) back_cover();
} else if (part == "front_asm") {
    front_shell();
} else if (part == "back_asm") {
    back_cover();
} else if (part == "print") {
    translate([-out_hw - 3, 0, z_front]) rotate([180, 0, 0]) front_shell();
    translate([ out_hw + 3, 0, -z_back]) back_cover();
} else if (part == "exploded") {
    color("#e8e6e1") translate([0, 0, 18]) front_shell();
    if (show_board) translate([0, 0, 9]) board();
    translate([0, 0, 0]) battery();
    color("#e8e6e1") translate([0, 0, -8]) back_cover();
} else if (part == "section") {
    // cut at the button plane for fit checks
    intersection() {
        union() {
            color("#e8e6e1") front_shell();
            color("#d0cdc6") back_cover();
            if (show_board) board();
            battery();
        }
        translate([-50, btn_y, -50]) cube([100, 100, 100]);
    }
} else {
    color("#e8e6e1") front_shell();
    color("#d0cdc6") back_cover();
    if (show_board) board();
    battery();
}
