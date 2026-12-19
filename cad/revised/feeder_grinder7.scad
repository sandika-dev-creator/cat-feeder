// Cat feeder - "grinder" style, version 7: no adapter. The tank screws to the roof of the body.
// Units: mm. Frame: same as assembly() in auger_module.scad after its rotation:
// X along the auger (motor at +X, front at -X), Z up, axis at 0.
//
// A small adapter is glued to the barrel (plug and lip) and carries a flange above the body.
// The tank (funnel and oval tube in one piece) bolts to that flange with 4 small screws. Take the
// lid off, undo the screws, lift the tank away and wash it: it is open at both ends.
// The body is as wide as the tank, so the sides run straight from the plinth to the lid.
// The motor sticks out of the back by 8 mm under a very small cover.
// Only the base is plywood.
//
// Printed parts: head, stand, rear_door, motor_gate, motor_cover, adapter, tank, lid, slider, barrel_rest
// Bought parts:  plywood base, 4 rubber feet, 3 small screws that keep the bowl in place,
//                4 self-tapping M3 x 8 screws for the tank, small self-tapping screws (M3 and M4),
//                glue for the adapter (epoxy or thick CA glue)
//
// Use: pick `gr_part` in the Customizer, F6, File > Export > STL.

include <auger_module.scad>
part = "none";   // switches off the output of auger_module.scad

gr_part = "view"; // [view, exploded, cutaway, head, stand, rear_door, motor_gate, motor_cover, tank, lid, slider, barrel_rest, none]

/* [Body] */
hw       = 1.6;    // replacement head wall: 4 nominal 0.4 mm lines
body_w   = 102;    // the same as the tank
body_f   = -165;   // front of the nose (outlet spout ends at x = -161)
body_r   = 36;     // back wall: in line with the back of the tank. The motor sticks out 8 mm.
cr       = 20;     // upright corners
z_head   = 34.6;   // top of the body: clears the barrel's collar (z = 30)
chamfer  = 7;      // 45 degree edge around the top: prints without support, deck-down
deck_t   = 1.6;
floor_t  = 1.2;    // ring at the bottom of the body: rests on the stand
seat     = 4;
srib_t   = 1.2;    // upright ribs on the long sides
srib_h   = 6;
gap      = 1.5;    // adapter to the hole in the deck

/* [Tank] */
hop_W    = 102;    // width
hop_L    = 150;    // length
hop_R    = 51;     // corner radius: 51 = a stadium (oval), 20 = a rounded rectangle
cone_h   = 70;     // throat to full size: the long sides are 66 degrees (your adapter: 68), the ends 57
z_rim    = 150.0;    // top of the tank wall. This one number sets how much food fits (1 litre).
tw       = 1.6;    // tank wall: 4 printed lines (0.8 was far too floppy, 1.2 still thin for a tank this big)
rim_in   = 1.2;    // extra wall in the top 4 mm, for stiffness and for the lid

/* [Tank mount: the tank screws to the roof, and its neck slips into the barrel's socket] */
tank_fl   = 1.2;   // the tank's flange: it lies on the roof
fl_x      = 80;    // flange outline
fl_y      = 60;
screw_x   = 35;    // the four screws, from the centre of the inlet
screw_y   = 26;
screw_hole = 5;    // holes in the flange are bigger than the screws (M3 + washer): the tank can settle onto the socket
neck_play = 0.2;   // neck to the barrel's socket, per side: a close slip fit, not glued
neck_z0   = 24;    // bottom of the neck: 2 mm above the socket's floor
roof_play = 1;     // neck to the hole in the roof, per side
pad_t     = 3;     // the roof is this thick around the tank (a solid pad, no ribs): 3 mm, 1.6 mm above the socket rim
pad_x     = 86;    // outline of the thick area
pad_y     = 66;

/* [Lid] */
lid_t    = 0.6;
lid_plug = 4;
fit_lid  = 0.12;   // lid ring to tank, per side: a snug push-fit. 0.2 is loose, 0.05 is very tight.
rib_t    = 0.8;    // the two stiffening ribs under the lid plate: thickness
rib_h    = 6;      // and how far they stand down from the plate

/* [Motor cover] */
mc_w     = 47;     // clears the motor, 42.3 wide
mc_b     = 47.5;   // back of the cover (the motor ends at x = 44)
mc_top   = 30;     // room above the motor for the plug and the wires

/* [Plinth and stand] */
x_stand_f = -72;   // the plinth's front
deck_pt  = 0.8;    // the stand's deck: the ribs under it carry the barrel
drib_t   = 0.8;    // ribs under the deck
drib_h   = 8;
door_y   = 30;     // half the door's width: the back wall is straight this far
door_m   = 8;      // door stops this far above the base

/* [Bowl and slider] */
bowl_d    = 120;   // top of your bowl: measure it before printing
bowl_foot = 95;    // flat bottom of your bowl
bowl_h    = 30;
bowl_x    = -178;  // centre of the bowl
slope_a   = 45;    // the slider. Don't go lower: the food must always slide.
st        = 0.8;
slope_lip = 10;
stop_r    = 53;    // 3 small screws in the plywood keep the bowl in its place

/* [Base] */
board_b  = 55;     // rear edge of the base: reaches past the end of the motor cover
board_l  = 300;
board_w  = 180;
ply      = 12;
feet     = 4;

// ---------- derived ----------
z_deck  = -foot_x;                           // barrel foot stands on this
inlet_x = -inlet_mid;
z_motor = -21.15;                            // underside of the motor
z_t0    = z_head + tank_fl;                  // the tank's funnel starts here, on the roof
z_c     = z_t0 + cone_h;                     // full size from here
z_tt    = z_rim + lid_t;                     // top of the lid
slope_x0  = -88.5;
slope_end = -132;
z_end   = -36 - (slope_x0 - slope_end)*tan(slope_a);
z_brim  = z_end - st/cos(slope_a) - 4;
z_low   = z_brim - bowl_h;                   // underside of the bowl
z_board = z_low;                             // top of the base
door_z0 = z_board + door_m;
door_z1 = z_deck - deck_pt - drib_h - 3;
screws  = [for (sx = [-1, 1], sy = [-1, 1]) [inlet_x + sx*screw_x, sy*screw_y]];
neck_x  = socket.x - 2*neck_play;            // the neck: the barrel's socket, less the play
neck_y  = socket.y - 2*neck_play;

// ---------- helpers ----------
module box(x0, x1, y0, y1, z0, z1) translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
module slice(z) translate([0, 0, z]) linear_extrude(0.01) children();
module rrect(x0, x1, w, r) hull() for (x = [x0 + r, x1 - r], y = [-1, 1])
    translate([x, y*(w/2 - r)]) circle(r=r);
module throat(i) translate([inlet_x, 0]) square([inlet_len + 2*i, inlet_w + 2*i], center=true);
// The tank seen from above, made smaller by i all round.
module tplan(i) hull() for (sx = [-1, 1], sy = [-1, 1])
    translate([inlet_x + sx*(hop_L/2 - hop_R), sy*(hop_W/2 - hop_R)]) circle(r=hop_R - i, $fn=120);
module fl_plan() translate([inlet_x, 0]) offset(r=6) square([fl_x - 12, fl_y - 12], center=true);

// Outlines of the body and the plinth.
module plan_body(i) rrect(body_f + i, body_r - i, body_w - 2*i, max(cr - i, 0.5));
module plan_stand(i) rrect(x_stand_f + i, body_r - i, body_w - 2*i, max(cr - i, 0.5));

// ---------- tank: funnel and oval tube in one piece, with a flange and a neck ----------
// The flange lies on the roof and is screwed to it. The neck goes down through the hole in the roof
// and slips into the barrel's socket. Print it neck down.
// PRINT NOTE: the flange is a flat ceiling about 80 x 60 mm, 10.6 mm above the bed. SUPPORTS ARE NEEDED
// under the flange for this part only (outside the neck, easy to snap off from the side). No other part needs them.
module tank_cav() {
    hull() {
        slice(z_t0) throat(0);
        slice(z_c) tplan(tw);
    }
    translate([0, 0, z_c - 0.01]) linear_extrude(z_rim - 4 - z_c + 0.01) tplan(tw);
    translate([0, 0, z_rim - 4 - 0.01]) linear_extrude(5) tplan(tw + rim_in);
    translate([0, 0, neck_z0 - 1]) linear_extrude(z_head + tank_fl - neck_z0 + 1.02) throat(0);   // the food path through the neck
}
// all the space the food can fill, from the socket in the barrel up to the rim
module hop_cav() {
    tank_cav();
    translate([0, 0, collar_top - sleeve_h - 1]) linear_extrude(neck_z0 - (collar_top - sleeve_h - 1) + 0.02) throat(0);
}
module tank() difference() {
    union() {
        translate([0, 0, z_head]) linear_extrude(tank_fl) fl_plan();
        translate([inlet_x, 0, neck_z0]) linear_extrude(z_head - neck_z0 + 0.01) square([neck_x, neck_y], center=true);
        hull() {
            slice(z_t0) throat(tw);
            slice(z_c) tplan(0);
        }
        translate([0, 0, z_c - 0.01]) linear_extrude(z_rim - z_c + 0.01) tplan(0);
    }
    tank_cav();
    for (b = screws) translate([b.x, b.y, z_head - 1]) cylinder(d=screw_hole, h=tank_fl + 2, $fn=24);
    // two holes through the thick rim, at the same height as the holes in the lid's ring
    for (s = [-1, 1]) translate([inlet_x, s*(hop_W/2 - 1), z_rim - 2]) rotate([90, 0, 0]) cylinder(d=3.0, h=6, center=true, $fn=24);
    // two small finger notches, at the two ends of the rim: a fingertip gets under the lid here
    for (e = [-1, 1]) translate([inlet_x + e*(hop_L/2 - 1), 0, z_rim]) cube([6, 12, 3], center=true);
}

// ---------- lid: flat, with a ring that plugs into the top of the tank ----------
// ---------- lid: a flat plate as big as the tank, with a ring that goes inside the top of the tank ----------
// The ring has a small gap to the tank's rim, all the way round (fit_lid).
// Two thin ribs under the plate make the thin plate stiff. They print standing up: no supports.
// Two holes in the ring, at the same height as the two holes in the tank's rim: an M3 screw goes
// through the tank and into the ring when you want the lid held down.
module lid() translate([0, 0, z_rim]) difference() {
    union() {
        linear_extrude(lid_t) tplan(0);
        translate([0, 0, -lid_plug]) difference() {
            linear_extrude(lid_plug + 0.01) tplan(tw + rim_in + fit_lid);
            translate([0, 0, -1]) linear_extrude(lid_plug + 2) tplan(tw + rim_in + fit_lid + 0.8);
        }
        // one rib along the length
        box(inlet_x - (hop_L/2 - tw - rim_in - fit_lid - 0.3), inlet_x + (hop_L/2 - tw - rim_in - fit_lid - 0.3), -rib_t/2, rib_t/2, -rib_h, 0.01);
        // one rib across, 30 mm in front of the screw holes
        box(inlet_x - 30 - rib_t/2, inlet_x - 30 + rib_t/2, -(hop_W/2 - tw - rim_in - fit_lid - 0.3), (hop_W/2 - tw - rim_in - fit_lid - 0.3), -rib_h, 0.01);
    }
    for (s = [-1, 1]) translate([inlet_x, s*(hop_W/2 - tw - rim_in - fit_lid - 0.4), -2]) rotate([90, 0, 0])
        cylinder(d=3.0, h=3, center=true, $fn=24);
}

// ---------- head: the dark body. Printed upside down, deck on the bed ----------
module head_vol(inner) {
    hwi = inner ? hw : 0;
    zb  = inner ? z_deck - 1 : z_deck;
    zt  = inner ? z_head - deck_t : z_head;
    hull() {
        translate([0, 0, zb]) linear_extrude(0.01) plan_body(hwi);
        translate([0, 0, z_head - chamfer - 0.4142*hwi]) linear_extrude(0.01) plan_body(hwi);
        translate([0, 0, zt - 0.01]) linear_extrude(0.01) plan_body(chamfer - (z_head - zt) + 1.4142*hwi);
    }
}
tabs = [[-62, 44], [-62, -44], [0, 44], [0, -44], [24, 44], [24, -44]];   // screws down into the stand
module head() difference() {
    union() {
        difference() {
            head_vol(false);
            head_vol(true);
        }
        // thick pad in the roof under the tank's flange. Printed roof-down, so it builds up with no supports.
        translate([inlet_x - pad_x/2, -pad_y/2, z_head - pad_t]) cube([pad_x, pad_y, pad_t]);
        // ribs on the long sides
        for (x = [-100], s = [-1, 1])
            box(x - srib_t/2, x + srib_t/2, s > 0 ? body_w/2 - hw - srib_h : -body_w/2 + hw,
                s > 0 ? body_w/2 - hw : -body_w/2 + hw + srib_h, z_deck, z_head - chamfer);
        // ring at the bottom, with a tab for each screw
        translate([0, 0, z_deck]) linear_extrude(floor_t) union() {
            difference() {
                plan_body(hw/2);
                plan_body(hw + seat);
            }
            for (t = tabs) translate(t) circle(r=4.5);
        }
    }
    // the hole for the tank's neck, a little bigger than the neck
    translate([inlet_x, 0, z_head - pad_t - 1]) linear_extrude(pad_t + 2)
        square([neck_x + 2*roof_play, neck_y + 2*roof_play], center=true);
    // four small holes for the screws that hold the tank to the roof
    for (b = screws) translate([b.x, b.y, z_head - pad_t - 1]) cylinder(d=2.6, h=pad_t + 2, $fn=24);
    for (t = tabs) translate([t.x, t.y, z_deck - 1]) cylinder(d=3.2, h=floor_t + 2, $fn=24);
    // the motor comes through this slot when the body is lowered on. The cover and the gate close it.
    box(body_r - hw - 1, body_r + 1, -22, 22, z_deck - 1, -z_motor + 0.5);
    // the motor's wires, under the cover
    translate([body_r - hw - 1, 0, 27]) rotate([0, 90, 0]) cylinder(d=10, h=hw + 2, $fn=32);
}

// Fills the slot under the motor.
module motor_gate() {
    box(body_r - hw + 0.1, body_r, -21.7, 21.7, z_deck, z_motor - 0.5);
    box(body_r - hw - 1, body_r - hw + 0.11, -21.7, 21.7, z_deck, z_deck + 1.2);
}

// ---------- motor cover: 2 small screws into the back wall. Open underneath, for air. ----------
module motor_cover() difference() {
    union() {
        difference() {
            translate([body_r, -mc_w/2, z_motor - 3]) cube([mc_b - body_r, mc_w, mc_top - z_motor + 3]);
            translate([body_r - 1, -mc_w/2 + hw, z_motor - 4]) cube([mc_b - body_r + 1 - hw, mc_w - 2*hw, mc_top - z_motor + 4 - hw]);
        }
        for (s = [-1, 1]) box(body_r, body_r + hw, s > 0 ? mc_w/2 - 0.1 : -mc_w/2 - 8, s > 0 ? mc_w/2 + 8 : -mc_w/2 + 0.1, 14, 26);
    }
    for (s = [-1, 1]) translate([0, s*(mc_w/2 + 4.5), 20]) rotate([0, 90, 0]) cylinder(d=3.2, h=60, $fn=24);
}

// ---------- stand: the plinth and the deck. Printed upside down, deck on the bed ----------
bosses = [[-62, 44], [-62, -44], [0, 44], [0, -44], [24, 44], [24, -44]];
foots  = [[-28, 22], [-28, -22]];
lugs   = [[-55, 1], [-25, 1], [8, 1], [-55, -1], [-25, -1], [8, -1]];
module stand() difference() {
    union() {
        translate([0, 0, z_board]) linear_extrude(z_deck - deck_pt - z_board + 0.01) difference() {
            plan_stand(0);
            plan_stand(hw);
        }
        translate([0, 0, z_deck - deck_pt]) linear_extrude(deck_pt) plan_stand(0);
        // ribs under the deck
        translate([0, 0, z_deck - deck_pt - drib_h]) linear_extrude(drib_h + 0.01) intersection() {
            plan_stand(hw/2);
            union() {
                for (y = [-22, 22]) translate([x_stand_f, y - drib_t/2]) square([140, drib_t]);
                for (x = [-28]) translate([x - drib_t/2, -70]) square([drib_t, 140]);
            }
        }
        // bosses for the screws from above
        for (b = concat(bosses, foots)) translate([b.x, b.y, z_deck - deck_pt - 9]) cylinder(d=9, h=9.01, $fn=24);
        // tabs for the screws up through the plywood
        for (l = lugs) box(l.x - 5, l.x + 5, l.y > 0 ? body_w/2 - hw - 8 : -body_w/2 + hw, l.y > 0 ? body_w/2 - hw : -body_w/2 + hw + 8,
                           z_board, z_board + 3);
    }
    for (b = bosses) translate([b.x, b.y, z_deck - deck_pt - 10]) cylinder(d=2.6, h=11, $fn=24);
    for (b = foots) translate([b.x, b.y, z_deck - deck_pt - 10]) cylinder(d=3.4, h=11, $fn=24);
    for (l = lugs) translate([l.x, l.y > 0 ? body_w/2 - hw - 4 : -body_w/2 + hw + 4, z_board - 1]) cylinder(d=2.8, h=5, $fn=24);
    translate([-12, 36, z_deck - deck_pt - 1]) cylinder(d=14, h=deck_pt + 2);    // the motor's wires go down here
    box(body_r - hw - 1, body_r + 1, -door_y, door_y, door_z0, door_z1);        // the door's opening
}

// ---------- rear door: button, light and the power socket. One small screw. ----------
module rear_door() difference() {
    union() {
        box(body_r - hw, body_r, -door_y + 0.2, door_y - 0.2, door_z0 + 0.2, door_z1 - 0.2);
        for (z = [door_z0 - 2, door_z1 - 3])
            box(body_r - 2*hw - 0.1, body_r - hw, -door_y + 6, door_y - 6, z, z + 5);
    }
    zm = (door_z0 + door_z1)/2;
    translate([0, 0, zm]) rotate([0, 90, 0]) cylinder(d=12.5, h=60);
    translate([0, -20, zm]) rotate([0, 90, 0]) cylinder(d=5.2, h=60, $fn=24);
    translate([0, 20, zm]) rotate([0, 90, 0]) cylinder(d=11, h=60, $fn=32);
    translate([0, 0, door_z1 - 6]) rotate([0, 90, 0]) cylinder(d=3.2, h=60, $fn=24);
}

// ---------- optional: a rest under the barrel's nose. A scrap of rubber or foam does the same. ----------
module barrel_rest() difference() {
    union() {
        box(-68, -52, -15, 15, z_deck, z_deck + 1.6);
        for (x = [-68, -55]) box(x, x + 2, -15, 15, z_deck, -17);
    }
    translate([-80, 0, 0]) rotate([0, 90, 0]) cylinder(r=bore_r + wall + 0.2, h=40);
}

// ---------- slider: clips under the outlet and slides the food forward into the bowl ----------
slope_w = 49;
module slider() {
    top = -26;
    z_step = -36 - (slope_x0 + 122)*tan(slope_a);
    difference() {
        rotate([90, 0, 0]) linear_extrude(slope_w + 2*st, center=true)
            polygon([[slope_x0 + st, top], [slope_x0 + st, -36 - st/cos(slope_a) + st*tan(slope_a)],
                     [slope_end, z_end - st/cos(slope_a)], [slope_end, z_end + slope_lip],
                     [-122, z_step + slope_lip], [-115, top]]);
        rotate([90, 0, 0]) linear_extrude(slope_w, center=true)
            polygon([[slope_x0, top + 1], [slope_x0, -36], [slope_end - 10, z_end - 10*tan(slope_a)],
                     [slope_end - 10, top + 1]]);
        for (s = [-1, 1]) translate([-104, s*(slope_w/2 + st/2), -29]) rotate([90, 0, 0])
            cylinder(d=3, h=st + 2, center=true, $fn=24);
    }
}

// ---------- bought parts ----------
module w_stops() for (a = [60, 180, 300]) translate([bowl_x + stop_r*cos(a), stop_r*sin(a), z_board]) cylinder(d=6, h=5, $fn=24);
module w_base() translate([0, 0, z_board - ply]) linear_extrude(ply)
    hull() for (x = [board_b - 12, board_b - board_l + 12], y = [-1, 1])
        translate([x, y*(board_w/2 - 12)]) circle(r=12);

// ---------- existing and bought parts ----------
module m_barrel() rotate([0, -90, 0]) barrel();
module m_plate() rotate([0, -90, 0]) motor_plate();
module m_endcap() rotate([0, -90, 0]) end_cap();
module m_auger() rotate([0, -90, 0]) translate([0, 0, z_auger0]) auger();
module m_motor() box(4, 44, -21.15, 21.15, -21.15, 21.15);
module m_board() box(-62, 8, -45, 45, z_board + 5, z_board + 6.6);   // 7 x 9 cm circuit, lying flat in the plinth
module m_bowl() translate([bowl_x, 0, z_low]) difference() {
    cylinder(d1=bowl_foot, d2=bowl_d, h=bowl_h);
    translate([0, 0, 1.5]) cylinder(d1=bowl_foot - 3, d2=bowl_d - 2.5, h=bowl_h);
}

// ---------- views ----------
module view() {
    color([0.2, 0.21, 0.23]) { head(); stand(); rear_door(); motor_gate(); motor_cover(); lid(); slider(); }
    color([0.62, 0.65, 0.70, 0.35]) tank();
    color("silver") m_bowl();
    color([0.1, 0.1, 0.1]) { w_base(); w_stops(); }
}
// The tank and the lid lifted away, to show how it comes apart.
module exploded() {
    color([0.2, 0.21, 0.23]) { head(); stand(); rear_door(); motor_gate(); motor_cover(); slider(); }
    color([0.62, 0.65, 0.70, 0.35]) translate([0, 0, 60]) tank();
    color([0.2, 0.21, 0.23]) translate([0, 0, 125]) lid();
    color("silver") m_bowl();
    color([0.1, 0.1, 0.1]) { w_base(); w_stops(); }
}
// Half of everything taken away, to see inside.
module cutaway() {
    intersection() {
        union() { head(); stand(); motor_cover(); tank(); lid(); }
        box(-500, 500, 0, 500, -500, 500);
    }
    m_barrel(); m_plate(); m_endcap(); m_motor(); m_board(); m_auger();
    slider(); m_bowl(); w_base();
}

// ---------- output ----------
if (gr_part == "view") view();
else if (gr_part == "exploded") exploded();
else if (gr_part == "cutaway") cutaway();
else if (gr_part == "head") translate([0, 0, z_head]) mirror([0, 0, 1]) head();
else if (gr_part == "stand") translate([0, 0, z_deck]) mirror([0, 0, 1]) stand();
else if (gr_part == "rear_door") rotate([0, 90, 0]) translate([-body_r, 0, 0]) rear_door();
else if (gr_part == "motor_gate") translate([0, 0, -z_deck]) motor_gate();
else if (gr_part == "motor_cover") rotate([0, 90, 0]) translate([-mc_b, 0, 0]) motor_cover();
else if (gr_part == "tank") translate([-inlet_x, 0, -neck_z0]) tank();
else if (gr_part == "lid") translate([-inlet_x, 0, z_rim + lid_t]) mirror([0, 0, 1]) lid();
else if (gr_part == "barrel_rest") translate([0, 0, -z_deck]) barrel_rest();
else if (gr_part == "slider")
    translate([0, 0, (slope_x0 + st)*sin(slope_a) - (-36 - st/cos(slope_a) + st*tan(slope_a))*cos(slope_a)])
        rotate([0, slope_a, 0]) slider();
