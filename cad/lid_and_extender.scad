// Task 2 (19 Dec 2026): a stronger LID and a 40 mm STORAGE EXTENDER for the tank you already printed.
// The extender plugs into the top of the tank, exactly like the lid did. Its own top is a copy of the tank's top,
// so the same lid fits either the tank or the extender.
//   tank alone       : about 1.0 litre
//   tank + extender  : about 1.5 litres (+0.5 L)
// Units mm. Coordinates are the tank's own (the tank's rim top is at z = z_rim).
include <revised/feeder_grinder9.scad>
gr_part = "none";
output = "assembly";   // [assembly, lid_print, ext_print, lid_asm, ext_asm]

/* ---------- lid ---------- */
lx_t    = 1.6;     // lid plate: 1.6 mm (was 0.6). A cat may stand on it.
lx_ring = 1.2;     // the ring that plugs into the tank / extender: 1.2 mm wall (was 0.8)
lx_rib  = 1.2;     // the two ribs under the plate
lx_ribh = 5;       // rib depth under the plate

/* ---------- extender ---------- */
ex_h    = 40;      // height added on top of the tank
ex_fl   = 2;       // solid band at the bottom that joins the wall to the plug ring
ex_ring = 1.2;     // plug ring wall (goes 4 mm down inside the tank's rim, like the lid's ring)

ring_o = tw + rim_in + fit_lid;            // the plug ring's outside: the tank's rim inside, less the push-fit gap
ring_i = ring_o + lx_ring;                 // the lid ring's inside
ering_i = ring_o + ex_ring;                // the extender ring's inside

// ---------- the lid: flat plate, ring underneath, two ribs ----------
module lid2() translate([0, 0, z_rim]) difference() {
    union() {
        linear_extrude(lx_t) tplan(0);
        translate([0, 0, -lid_plug]) linear_extrude(lid_plug + 0.01) difference() { tplan(ring_o); tplan(ring_i); }
        box(inlet_x - (hop_L/2 - ring_i - 0.3), inlet_x + (hop_L/2 - ring_i - 0.3), -lx_rib/2, lx_rib/2, -lx_ribh, 0.01);   // rib along
        box(inlet_x - 30 - lx_rib/2, inlet_x - 30 + lx_rib/2, -(hop_W/2 - ring_i - 0.3), hop_W/2 - ring_i - 0.3, -lx_ribh, 0.01);   // rib across
    }
    // the two holes in the ring line up with the two holes in the tank's (or extender's) rim, 2 mm below the top: optional M3 screws
    for (s = [-1, 1]) translate([inlet_x, s*(hop_W/2 - ring_o - lx_ring/2), -2]) rotate([90, 0, 0]) cylinder(d=3.0, h=lx_ring + 2, center=true, $fn=24);
}

// ---------- the extender: an open oval tube, 40 mm tall ----------
module extender() translate([0, 0, z_rim]) difference() {
    union() {
        linear_extrude(ex_h) tplan(0);                                                                  // outside of the wall
        translate([0, 0, -lid_plug]) linear_extrude(lid_plug + 0.01) tplan(ring_o);                    // plug ring (outside)
    }
    translate([0, 0, -lid_plug - 1]) linear_extrude(lid_plug + ex_fl + 1.01) tplan(ering_i);         // inside of the ring and the bottom band
    hull() { slice(ex_fl) tplan(ering_i); slice(ex_fl + (ering_i - tw)) tplan(tw); }                   // 45 degree step out to the wall: no overhang
    translate([0, 0, ex_fl + (ering_i - tw) - 0.01]) linear_extrude(ex_h - 4 - ex_fl - (ering_i - tw) + 0.02) tplan(tw);   // inside of the wall
    translate([0, 0, ex_h - 4]) linear_extrude(5) tplan(tw + rim_in);                                  // thicker top rim, the same as the tank's: the lid fits
    // bottom: two holes in the ring, in line with the two holes in the tank's rim (M3 screws hold the extender on)
    for (s = [-1, 1]) translate([inlet_x, s*(hop_W/2 - 1), -2]) rotate([90, 0, 0]) cylinder(d=3.0, h=8, center=true, $fn=24);
    // top: the same two lid-screw holes and the two finger notches as on the tank
    for (s = [-1, 1]) translate([inlet_x, s*(hop_W/2 - 1), ex_h - 2]) rotate([90, 0, 0]) cylinder(d=3.0, h=6, center=true, $fn=24);
    for (e = [-1, 1]) translate([inlet_x + e*(hop_L/2 - 1), 0, ex_h]) cube([6, 12, 3], center=true);
}

tank_up = rise + 0.8;   // where your printed tank sits in the assembly (on the 1.2 mm patch, roof 0.8 mm higher)

if (output == "lid_print")      translate([0, 0, z_rim + lx_t]) mirror([0, 0, 1]) lid2();          // plate on the bed, ring and ribs up
else if (output == "ext_print") translate([0, 0, z_rim + ex_h]) mirror([0, 0, 1]) extender();      // top rim on the bed, plug ring up
else if (output == "lid_asm")   translate([0, 0, tank_up + ex_h]) lid2();
else if (output == "ext_asm")   translate([0, 0, tank_up]) extender();
else {
    color([0.70, 0.80, 0.95, 0.6]) translate([0, 0, tank_up]) tank9();
    color([0.98, 0.90, 0.55]) translate([0, 0, tank_up]) extender();
    color([0.15, 0.16, 0.20]) translate([0, 0, tank_up + ex_h]) lid2();
    color("SlateGray") head();
}
