// Cat feeder - auger dispensing module (mechanism only)
// Units: mm. Designed for kibble up to ~10 mm (works with smaller kibble too).
//
// Printed parts:  auger, barrel, motor_plate, end_cap, hopper_adapter, baffle (optional)
// Test kit first: motor_plate + test_ring + test_auger (checks motor fit and tip gap)
//
// Bought parts:   NEMA 17 stepper, 75 mm PVC pipe + end cap (hopper),
//                 M3x8 set screw + M3 nut (auger hub), 4x M3x6 (motor),
//                 4x M3x10 (plate to barrel), 2x M3x10 (end cap), 2x M4 or wood screws (foot)
//
// Use: open in OpenSCAD, pick `part` in the Customizer, F6, File > Export > STL.
// Every part except "assembly" is placed in its print orientation.

part = "assembly"; // [assembly, exploded, section, section_nopipe, auger, barrel, motor_plate, end_cap, hopper_adapter, baffle, test_ring, test_auger]

/* [Auger] */
auger_od  = 44;
core_d    = 14;
flight_t_root = 5;    // blade thickness at the core
flight_t_tip  = 3;    // blade thickness at the tip (tip is fully rounded)
root_fillet   = 3;    // rounded corner where the blade meets the core
pitch_in  = 30;   // short pitch under the inlet (meters the food)
pitch_out = 34;   // longer pitch after the inlet (food loosens, never packs)
turns_in  = 2;
turns_out = 2;
hub_len   = 12;   // full-diameter hub at the motor end
pin_d     = 10;   // guide pin at the far end

/* [Clearances] */
tip_gap  = 0.6;   // radial gap, auger tip to barrel. Crumbs pass, kibble can't wedge.
fit      = 0.3;   // per side, push fits (generous: no test print)
pin_play = 0.3;   // radial play in the guide bushing (guides, does not clamp)

/* [Barrel] */
wall      = 2.0;   // thin tube wall: 5 printed lines, no load on it
flange_t  = 4;
inlet_w   = 38;   // across the auger
inlet_len = 56;   // along the auger (~2 short pitches)
outlet_w  = 42;
relief_depth = 1.2;  // extra gap at the edge where flights leave an opening
relief_ang   = 25;   // how gradually that gap closes back to tip_gap
axial_relief = 6;    // ramp at the downstream end of the inlet
collar_top = 30;     // height of the hopper socket above the auger axis
foot_len   = 45;

/* [Motor: NEMA 17] */
shaft_d     = 5.3;   // a little loose; the set screw takes up the play
shaft_depth = 22;    // room for shafts up to ~28 mm (17HS4401: 20-24 mm)
motor_boss_d = 22.4;
motor_holes  = 31;
grub_z = 6;          // set screw height in the hub

/* [Hopper] */
pipe_od   = 75;      // PVC pipe used as the food tank
pipe_ledge_d = 70;   // pipe end rests on this ledge
funnel_h  = 40;
socket_h  = 12;
sleeve_h  = 8;
throat_h  = 6;
aw        = 1.2;     // adapter wall (3 printed lines, only holds food)
baffle_len = 60;

$fn = 96;

// ---------- derived stations along the axis (assembly z, 0 = plate front face) ----------
bore_d   = auger_od + 2*tip_gap;
bore_r   = bore_d/2;
tube_od  = bore_d + 2*wall;
plate_t  = 4;
spigot_d = bore_d + 6;                       // centring ring on the motor plate
spigot_h = 2;
z_auger0  = spigot_h + 1;                       // 1 mm behind the back wall
z_fl1     = z_auger0 + hub_len;
z_fl2     = z_fl1 + turns_in*pitch_in;
z_fl_end  = z_fl2 + turns_out*pitch_out;
inlet_z0  = z_fl1 - 3;
inlet_z1  = inlet_z0 + inlet_len;
outlet_z0 = inlet_z1 + pitch_out;               // one closed pitch: food can't trickle through
outlet_z1 = z_fl_end + 5;                       // flights stop inside the outlet
z_bore_end = outlet_z1 + 6;                     // end cap inner face
core_end  = z_bore_end - 4;
cap_t     = 3;
spigot_len = 3;
pin_len   = z_bore_end + cap_t - core_end;
inlet_mid = (inlet_z0 + inlet_z1)/2;
plug      = [inlet_len, inlet_w] + [2, 2]*aw;     // hopper adapter plug (outer)
socket    = plug + [2, 2]*fit;                    // matching socket in the barrel collar
collar_z0 = 0;                                    // collar stands on the print bed (no overhang)
collar_z1 = inlet_mid + socket.x/2 + 3;
collar_w  = socket.y + 6;
foot_x    = tube_od/2 + 15;
flange_w  = 64;
ear_y     = tube_od/2 - 1;                      // screw tabs for the end cap
ear_hole  = ear_y + 4.5;
in_edge   = asin((inlet_w/2)/bore_r);           // inlet edge angle from the top
out_edge  = 180 - asin((outlet_w/2)/bore_r);    // outlet edge angle from the top

// ---------- helpers ----------
function pol(r, a) = [r*cos(a), r*sin(a)];
module rect_prism(s, h) linear_extrude(h) square(s, center=true);
module slab(s) linear_extrude(0.01) square(s, center=true);

// Ramp that opens the bore at an opening edge (angle te) and closes back
// over relief_ang in direction d (+1/-1), so a kibble is eased out, not cut.
module relief(te, d) polygon([
    pol(bore_r - 1, te - d*5), pol(bore_r + relief_depth, te - d*5),
    pol(bore_r + relief_depth, te), pol(bore_r - 0.01, te + d*relief_ang),
    pol(bore_r - 1, te + d*relief_ang)]);

// ---------- auger ----------
// Axial blade thickness at radius r: tapers from root to tip, with rounded
// root corners and a fully rounded tip.
function blade_t(r) = let(
        rc = core_d/2, R = auger_od/2, d = max(r - rc, 0),
        lin = flight_t_root + (flight_t_tip - flight_t_root)*d/(R - rc),
        fil = d < root_fillet ? 2*(root_fillet - sqrt(pow(root_fillet, 2) - pow(root_fillet - d, 2))) : 0,
        tr = flight_t_tip/2, e = R - r,
        tip = e < tr ? 2*sqrt(max(0, pow(tr, 2) - pow(tr - e, 2))) : lin)
    min(lin + fil, tip);

// A helical blade's cross-section is a sector whose angle at radius r is
// 360 * thickness / pitch, so the shape above becomes a polygon in polar form.
module flight(p, turns) {
    r0 = core_d/2 - 0.5;
    rs = [for (r = [r0 : 0.25 : auger_od/2]) r];
    half = [for (r = rs) 180*blade_t(r)/p];
    pts = concat([for (i = [0 : len(rs) - 1]) pol(rs[i], half[i])],
                 [for (i = [len(rs) - 2 : -1 : 0]) pol(rs[i], -half[i])]);   // tip point shared
    linear_extrude(height=p*turns, twist=360*turns, slices=ceil(p*turns*3), convexity=6)
        polygon(pts);
}

// z=0 is the motor end. Printed standing on the hub.
module auger() {
    core_len = core_end - z_auger0;
    difference() {
        union() {
            cylinder(d=auger_od, h=hub_len);
            cylinder(d=core_d, h=core_len);
            translate([0, 0, hub_len]) flight(pitch_in, turns_in);
            translate([0, 0, hub_len + turns_in*pitch_in]) flight(pitch_out, turns_out);
            translate([0, 0, core_len - 0.01]) cylinder(d=pin_d, h=pin_len + 0.01);
        }
        translate([0, 0, -1]) cylinder(d=shaft_d, h=shaft_depth + 1);
        // Two M3 x 10 Phillips pan-head screws at 90° (one on the shaft flat), each
        // through an M3 nut dropped into its slot from the motor face. The screw head
        // sits in a pocket below the hub surface so it can't touch the barrel.
        for (a = [0, 90]) rotate([0, 0, a]) {
            translate([0, 0, grub_z]) rotate([0, 90, 0]) cylinder(d=3.2, h=auger_od, $fn=24);
            translate([5.2, -2.9, -1]) cube([2.6, 5.8, grub_z + 3.3 + 1]);
            translate([11.5, 0, grub_z]) rotate([0, 90, 0]) cylinder(d=6.6, h=auger_od, $fn=32);
        }
    }
}

// Back flange and motor plate outline: a ring around the bore plus arms out to
// the 4 corner screws. The rest of the 64 mm square is left out to save plastic.
module flange_shape(h) {
    cylinder(r=spigot_d/2 + 4, h=h);
    for (x = [-1, 1], y = [-1, 1]) hull() {
        translate([x*26, y*26, 0]) cylinder(r=5.5, h=h);
        translate([x*14, y*14, 0]) cylinder(r=5.5, h=h);
    }
}

// ---------- barrel ----------
// Axis along z, inlet on +x (up), outlet on -x (down). Printed flange-down.
module outlet_collar(inner) {
    o  = inner ? 0 : 2;
    x0 = inner ? -tube_od/2 : -(bore_r + 1);
    xb = tube_od/2 + 10;   // bottom of the spout
    f  = xb + x0;          // 45° flare down to x = -xb
    hull() {
        translate([x0, -(outlet_w/2 + o), outlet_z0 - o]) cube([0.01, outlet_w + 2*o, outlet_z1 - outlet_z0 + 2*o]);
        translate([-xb, -(outlet_w/2 + o), outlet_z0 - o - f])
            cube([0.01, outlet_w + 2*o, outlet_z1 - outlet_z0 + 2*o + 2*f]);
    }
}

module ear_block(s, chamfer) {
    y0 = s > 0 ? ear_y : -ear_y - 9;
    hull() {
        translate([-6, y0, outlet_z1]) cube([12, 9, z_bore_end - outlet_z1]);
        if (chamfer) translate([-6, s > 0 ? ear_y : -ear_y - 1.5, outlet_z1 - 8]) cube([12, 1.5, 0.01]);
    }
}

module barrel() {
    difference() {
        union() {
            flange_shape(flange_t);
            translate([-foot_x, -12, 0]) cube([foot_x - 20, 24, flange_t]);   // ties the foot to the flange
            cylinder(d=tube_od, h=z_bore_end);
            translate([0, -collar_w/2, collar_z0]) cube([collar_top, collar_w, collar_z1 - collar_z0]);
            outlet_collar(false);
            // foot (a flat plate under the module) and the web that ties it to the tube
            translate([-foot_x, -flange_w/2, 0]) cube([3, flange_w, foot_len]);
            translate([-foot_x, -3, 0]) cube([foot_x - bore_r - 1, 6, foot_len]);
            for (s = [-1, 1]) ear_block(s, true);
        }
        translate([0, 0, -1]) cylinder(d=bore_d, h=z_bore_end + 2);
        translate([0, 0, -1]) cylinder(d=spigot_d + 2*fit, h=1 + spigot_h + fit);
        // inlet, with eased edges
        translate([0, -inlet_w/2, inlet_z0]) cube([collar_top + 1, inlet_w, inlet_len]);
        translate([collar_top - sleeve_h, -socket.y/2, inlet_mid - socket.x/2])
            cube([sleeve_h + 1, socket.y, socket.x]);   // socket for the hopper adapter plug
        for (s = [-1, 1]) translate([0, 0, inlet_z0]) linear_extrude(inlet_len) relief(s*in_edge, s);
        intersection() {
            translate([0, 0, inlet_z1 - 0.01])
                cylinder(r1=bore_r + relief_depth, r2=bore_r - 0.01, h=axial_relief);
            translate([0, 0, inlet_z1 - 1]) linear_extrude(axial_relief + 2)
                polygon([[0, 0], pol(80, -in_edge - 3), pol(80, 0), pol(80, in_edge + 3)]);
        }
        // outlet: open drop, widening downwards
        translate([-tube_od/2 - 0.01, -outlet_w/2, outlet_z0]) cube([tube_od/2, outlet_w, outlet_z1 - outlet_z0]);
        outlet_collar(true);
        for (s = [-1, 1]) translate([0, 0, outlet_z0]) linear_extrude(outlet_z1 - outlet_z0) relief(s*out_edge, -s);
        // screw holes: plate (from behind), end cap, foot
        for (x = [-1, 1], y = [-1, 1]) translate([x*26, y*26, -1]) cylinder(d=2.8, h=flange_t + 2, $fn=24);
        for (s = [-1, 1]) translate([0, s*ear_hole, outlet_z1 - 9]) cylinder(d=2.8, h=20, $fn=24);
        for (s = [-1, 1]) translate([-foot_x - 1, s*22, 28]) rotate([0, 90, 0]) cylinder(d=4.5, h=6, $fn=24);
    }
}

// ---------- motor plate ----------
// Front face at z=0 (against the barrel), motor behind. Motor screws go in from
// the front first, then the auger, then the barrel slides on and is screwed from behind.
module motor_plate() {
    difference() {
        union() {
            translate([0, 0, -plate_t]) flange_shape(plate_t);
            cylinder(d=spigot_d, h=spigot_h);
        }
        translate([0, 0, -plate_t - 1]) cylinder(d=motor_boss_d, h=1 + 2.2);
        translate([0, 0, -plate_t - 1]) cylinder(d=8, h=plate_t + spigot_h + 2);
        for (x = [-1, 1], y = [-1, 1]) {
            translate([x*motor_holes/2, y*motor_holes/2, -plate_t - 1]) cylinder(d=3.4, h=plate_t + 4, $fn=24);
            translate([x*motor_holes/2, y*motor_holes/2, -2.5]) cylinder(d=6.5, h=spigot_h + 4, $fn=32);
            translate([x*26, y*26, -plate_t - 1]) cylinder(d=3.4, h=plate_t + 2, $fn=24);
            translate([x*26, y*26, -plate_t - 1]) cylinder(d=6.5, h=3.5, $fn=32);
        }
    }
}

// ---------- end cap with loose guide bushing ----------
module end_cap() {
    difference() {
        union() {
            translate([0, 0, z_bore_end]) cylinder(d=tube_od, h=cap_t);
            translate([0, 0, z_bore_end - spigot_len]) cylinder(d=bore_d - 2*fit, h=spigot_len + 0.01);
            for (s = [-1, 1]) translate([-6, s > 0 ? ear_y : -ear_y - 9, z_bore_end]) cube([12, 9, cap_t]);
        }
        translate([0, 0, z_bore_end - spigot_len - 1]) cylinder(d=pin_d + 2*pin_play, h=cap_t + spigot_len + 2);
        for (s = [-1, 1]) translate([0, s*ear_hole, z_bore_end - 1]) cylinder(d=3.4, h=cap_t + 2, $fn=24);
    }
}

// ---------- hopper adapter ----------
// Local frame: Z up from the collar top, X along the auger, Y across.
// The plug at the bottom pushes into the socket in the barrel collar, the lip
// rests on the collar top, and the PVC pipe pushes into the round top socket.
module hopper_adapter() {
    th = [inlet_len, inlet_w];
    so = pipe_od + 2*fit;
    difference() {
        union() {
            translate([0, 0, -sleeve_h]) rect_prism(plug, sleeve_h + throat_h);
            rect_prism(plug + [4, 4], aw);
            hull() {
                translate([0, 0, throat_h]) slab(th + [2, 2]*aw);
                translate([0, 0, throat_h + funnel_h]) cylinder(d=so + 2*aw, h=0.01);
            }
            translate([0, 0, throat_h + funnel_h]) cylinder(d=so + 2*aw, h=socket_h);
        }
        translate([0, 0, -sleeve_h - 1]) rect_prism(th, sleeve_h + throat_h + 1.01);
        hull() {
            translate([0, 0, throat_h]) slab(th);
            translate([0, 0, throat_h + funnel_h]) cylinder(d=pipe_ledge_d, h=0.01);
        }
        translate([0, 0, throat_h + funnel_h]) cylinder(d=so, h=socket_h + 1);
    }
}

// Pressure-relief tent. Drops into the funnel and wedges itself where the gaps
// on each side are ~17 mm, so the column of food rests on it, not on the auger.
module baffle() {
    rotate([90, 0, 90]) difference() {
        linear_extrude(baffle_len, center=true) polygon([[-13, 0], [13, 0], [0, 15]]);
        linear_extrude(baffle_len - 4, center=true) polygon([[-11.2, -1], [11.2, -1], [0, 11.9]]);
    }
}

// ---------- test kit ----------
module test_ring() difference() { cylinder(d=tube_od, h=20); translate([0, 0, -1]) cylinder(d=bore_d, h=22); }
module test_auger() intersection() { auger(); cylinder(d=100, h=hub_len + pitch_in); }

// ---------- assembly ----------
module motor() {
    color("silver") translate([0, 0, -plate_t]) {
        translate([-21.15, -21.15, -40]) cube([42.3, 42.3, 40]);
        cylinder(d=22, h=2);
        cylinder(d=5, h=24);
    }
}

// Bought hardware in the auger hub (auger frame): set screw and nut
module hub_hardware() {
    color("dimgray") translate([2, 0, grub_z]) rotate([0, 90, 0]) cylinder(d=3, h=8, $fn=16);
    color("silver") translate([5.3, -2.75, grub_z - 3.17]) cube([2.4, 5.5, 6.34]);
}

module pvc_pipe(h) color("white", 0.35) difference() {
    cylinder(d=pipe_od, h=h);
    translate([0, 0, -1]) cylinder(d=pipe_od - 4, h=h + 2);
}

// Printed parts are warm colours, bought parts are grey/white.
// ex = 0 assembled, 1 exploded.
module assembly(ex=0, pipe=true) {
    rotate([0, -90, 0]) {
        color("sandybrown") barrel();
        color("darkorange") translate([0, 0, -30*ex]) motor_plate();
        translate([0, 0, -75*ex]) motor();
        translate([-80*ex, 0, z_auger0]) { color("orangered") auger(); hub_hardware(); }
        color("orange") translate([0, 0, 45*ex]) end_cap();
        translate([collar_top + 60*ex, 0, inlet_mid]) rotate([0, 90, 0]) {
            color("gold") hopper_adapter();
            if (pipe) translate([0, 0, throat_h + funnel_h + 1 + 90*ex]) pvc_pipe(ex > 0 ? 120 : 250);
        }
    }
}

module half() intersection() { children(); translate([-500, 0, -500]) cube(1000); }

// ---------- output ----------
if (part == "assembly") assembly();
else if (part == "exploded") assembly(1);
else if (part == "section") half() assembly();
else if (part == "section_nopipe") half() assembly(0, false);
else if (part == "far_end" || part == "far_end_apart") rotate([0, -90, 0]) {
    color("orangered") translate([0, 0, z_auger0]) auger();
    color("orange") translate([0, 0, part == "far_end_apart" ? 30 : 0]) end_cap();
}
else if (part == "auger")          auger();
else if (part == "barrel")         barrel();
else if (part == "motor_plate")    translate([0, 0, plate_t]) motor_plate();
else if (part == "end_cap")        translate([0, 0, z_bore_end + cap_t]) rotate([180, 0, 0]) end_cap();
else if (part == "hopper_adapter") translate([0, 0, sleeve_h]) hopper_adapter();
else if (part == "baffle")         baffle();
else if (part == "test_ring")      test_ring();
else if (part == "test_auger")     test_auger();
