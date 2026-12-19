// Cat feeder - "grinder" style, version 9: the agreed design, built on version 7.
// Units: mm. Frame: X along the auger (motor at +X, cat's end at -X), Z up, barrel axis at 0.
//
// What is new compared with version 7 (see feeder_grinder7.scad for the unchanged modules):
//  - The box ENDS at x = -5.5, in front of the barrel's flange ears. The motor and its plate are outside.
//  - Low flat roof: top 31.1 (underside 30.3, 0.3 mm over the socket rim at 30.0). Square back edge, 7 mm slope on the other three.
//  - A separate 1.2 mm patch lies on the roof under the tank's flange (roof 0.8 + patch 1.2 = 2.0 mm). The tank sits on it.
//  - Walls 0.8 everywhere. Ribs under the deck 1.6 thick x 14 deep. No poles or columns.
//  - The stand carries a flat TONGUE out through its back wall. Two printed posts stand on it and hold a small TRAY
//    for the motor (floor top = motor underside, inside width exactly 42.3, walls 10 mm high, no back wall).
//  - The bottom of the front part is closed by a separate FLOOR PLATE at the height of the barrel's outlet lip.
//    The whole outlet (72 x 53 mm) stays open. Only the slider hangs below.
//  - The rear door has TWO screws. The wire hole (12 mm) is at y = -34 in the back wall.
//
// Printed parts and how they lie on the bed (no supports anywhere except under the tank's flange):
//   head (roof down), stand (deck down), floor_plate (top face down, lip up), patch (flat), tank (neck down, supports under flange),
//   lid, rear_door, slider, posts (upright), tray (floor down).
//
// Use: set gr_part, F6, File > Export > STL.

include <feeder_grinder7.scad>

/* ---------- overrides of the version 7 numbers ---------- */
body_r    = -5.5;     // back of the box: in front of the barrel's flange ears (they are at x = -4 .. 0)
body_f    = -165.6;   // front of the box. Your printed end cap's outer face is at x = -157.0 (3.0 mm plate); the front cap inner face is at -164.8 (7.8 mm gap, accepted)
z_head    = 31.1;     // roof top
screw_x   = 30;       // tank screws at x = inlet_x +- 30 (-70 and -10)
screw_y   = 28.5;
fl_y      = 66;       // flange width
roof_play = 1;
drib_t    = 1.6;      // side ribs under the deck
crib_t    = 2.4;      // cross rib
drib_h    = 14;
patch_t   = 1.2;      // the separate patch on the roof
patch_x0  = -80;      // patch outline (x), back end at the inside of the back wall
patch_y   = 33;       // half width

/* ---------- new numbers ---------- */
gap_c     = 0.3;      // clearance between the box and the barrel's parts
z_fl      = -31.9;    // top of the front floor plate, raised 3 mm (decided): the barrel's outlet mouth (bottom rim at -34.6) sticks out 1.9 mm below the plate's underside (-32.7)
fl_t      = 0.8;
z_flb     = z_fl - fl_t;                         // underside of the floor plate
win_x0    = -161;     // the barrel's whole outlet: stays open
win_x1    = -86.5;    // the slider's back wall is at x = -88.5 .. -87.7, so the opening reaches 1.2 mm past it
win_y     = 26.5;     // outlet is 46 wide, plus room for the slider's walls
wire_y    = -34;      // the motor's plug sits on this side
wire_z    = -10;
wire_d    = 12;
tongue_t  = 2.0;
tongue_w  = 66;
x_t       = 14;       // end of the tongue
post_x    = 9;
post_y    = 15;
post_d    = 8;
cr_floor  = 1.2;      // tray floor
cr_wall   = 0.8;
cr_in     = 42.3/2;   // motor is 42.3 across: the tray fits it exactly
cr_x0     = 4.2;      // tray starts just behind the motor plate (the plate ends at x = 4)
cr_xw     = 33;       // the tray's side walls end here; the floor goes on to the motor's end (x = 44)
cr_hw     = 10;       // side walls 10 mm high
rise      = patch_t;  // the tank sits on the patch

// screws from underneath, up through the stand's bosses into the head's tabs
bosses = [[-62, 47.2], [-62, -47.2], [-34, 47.2], [-34, -47.2], [-14.2, 42.3], [-14.2, -42.3]];
tabs   = [[-62, 47.2], [-62, -47.2], [-34, 47.2], [-34, -47.2], [-14.2, 42.3], [-14.2, -42.3]];   // same points as the stand's bosses (written out: 'tabs = bosses' silently gave an empty list)
foots  = [[-28, 22], [-28, -22]];
lugs   = [[-66, 1], [-28, 1], [-66, -1], [-28, -1]];                              // 2 ears on each long wall, at the two ends of the straight part
lugs_f = [35, -35];                                                              // 2 ears on the front wall (y positions), sticking forward
lugs_b = [29, -29];                                                              // 2 small ears on the back wall, beside the door opening
ftabs  = [[-140, 47.2], [-140, -47.2], [-90, 47.2], [-90, -47.2]];   // the floor plate's four screws

// the stand's outline: square at the front (it carries the head's walls all the way), round at the back
module plan_body(i) hull() {
    translate([body_f + i, -(body_w/2 - i)]) square([0.5, body_w - 2*i]);
    for (s = [-1, 1]) translate([body_r - cr, s*(body_w/2 - cr)]) circle(r=max(cr - i, 0.5), $fn=64);
}
cap_t = 0.8;
roof_rib_x = [-160, -148, -136, -124, -112, -100];   // positions of the roof ribs
cap_rib_y  = [-20, 20];            // positions of the ribs on the cap      // the separate front cap: a flat plate, closes the front of the head
module plan_stand(i) hull() {
    translate([x_stand_f + i, -(body_w/2 - i)]) square([0.5, body_w - 2*i]);
    for (s = [-1, 1]) translate([body_r - cr, s*(body_w/2 - cr)]) circle(r=max(cr - i, 0.5), $fn=64);
}

// tank flange screws: 8 all round the flange (4 corners, 2 mid-sides, 2 on the front band). The back band is only 4 mm wide: no screws there.
screws = [[-70, 28.5], [-70, -28.5], [-10, 28.5], [-10, -28.5], [-40, 28.5], [-40, -28.5], [-75, 12], [-75, -12]];

// ---------- the opening the barrel comes out of at the back of the head ----------
module barrel_cut() {
    x0 = body_r - hw - 1;
    translate([x0, 0, 0]) rotate([0, 90, 0]) cylinder(r=25.4 + gap_c, h=hw + 2, $fn=72);                  // the round tube
    box(x0, body_r + 1, -(23.7 + gap_c), 23.7 + gap_c, 0, z_head - deck_t);                              // the socket box with its rim
    box(x0, body_r + 1, -(3.3 + gap_c), 3.3 + gap_c, z_deck - 1, -20);                                   // the web down to the foot
    box(body_r - hw - seat - 1, body_r + 1, -(32.6 + gap_c), 32.6 + gap_c, z_deck - 1, -36.6 + gap_c);   // the foot plate (also through the ring behind the wall)
    box(x0, body_r + 1, -(25.4 + gap_c), 25.4 + gap_c, z_deck - 1, z_head - deck_t);                     // open at the bottom: the head is lowered straight down over the barrel
    translate([x0, wire_y, wire_z]) rotate([0, 90, 0]) cylinder(d=wire_d, h=hw + 2, $fn=40);             // the motor's wires
}

// ---------- head: roof and walls. Printed upside down, roof on the bed ----------
module head_vol2(inner) {
    hwi = inner ? hw : 0;
    zb  = inner ? z_deck - 1 : z_deck;
    zt  = inner ? z_head - deck_t : z_head;
    ci  = chamfer - (z_head - zt) + 1.4142*hwi;
    hull() {
        translate([0, 0, zb]) linear_extrude(0.01) plan_body(hwi);
        translate([0, 0, z_head - chamfer - 0.4142*hwi]) linear_extrude(0.01) plan_body(hwi);
        // top: 7 mm slope on the front and the two sides, a square edge at the back
        translate([0, 0, zt - 0.01]) linear_extrude(0.01) hull() {
            plan_body(ci);
            translate([body_r - hwi - 0.01, -(body_w/2 - ci - 2)]) square([0.01, body_w - 2*ci - 4]);
            translate([body_f + hwi + 0.01, -(body_w/2 - ci - 2)]) square([0.01, body_w - 2*ci - 4]);
        }
    }
}
// wedge block that carries a screw: sits on the floor, slopes 45 degrees up into the wall (prints roof-down with no supports)
wedge_w = 9;      // how far the wedge reaches from the wall
wedge_h = wedge_w/tan(40);   // height: the slope is 40 degrees from vertical (smooth, no steps)
module wedge(p, z0) intersection() {
    hull() {
        translate([0, 0, z0]) linear_extrude(0.01) intersection() {
            translate(p) circle(r=6.5, $fn=32);
            difference() { plan_body(hw - 0.05); plan_body(hw + wedge_w); }
        }
        translate([0, 0, z0 + wedge_h]) linear_extrude(0.01) intersection() {
            translate(p) circle(r=6.5, $fn=32);
            difference() { plan_body(hw - 0.05); plan_body(hw + 0.3); }
        }
    }
    head_vol2(false);
}

module head() difference() {
    union() {
        difference() {
            head_vol2(false);
            head_vol2(true);
            // in front of the stand the walls stop on the floor plate
            box(body_f - 1, x_stand_f, -body_w, body_w, z_deck - 2, z_fl);
        }
        // ribs on the long sides, standing on the floor plate
        for (x = [-100], s = [-1, 1])
            box(x - srib_t/2, x + srib_t/2, s > 0 ? body_w/2 - hw - srib_h : -body_w/2 + hw,
                s > 0 ? body_w/2 - hw : -body_w/2 + hw + srib_h, z_fl, z_head - chamfer);
        // (no ledge along the bottom edge: it would need a support wall all round. The walls simply stand on the deck and the floor plate.)
        // six thin ribs under the front roof, 12 mm apart, 0.3 mm above the barrel tube: a cat sitting there is carried onto the tube
        for (x = roof_rib_x) intersection() {      // clipped to the head's outer shape so no rib corner pokes out through the sloped edge
            difference() {
                box(x - 0.4, x + 0.4, -(body_w/2 - hw - 1), body_w/2 - hw - 1, 25.5, z_head - deck_t + 0.1);
                translate([x - 1, 0, 0]) rotate([0, 90, 0]) cylinder(r=25.4 + gap_c, h=2, $fn=72);
            }
            head_vol2(false);
        }
        // the front roof (in front of the tank) is 1.2 mm thick instead of 0.8: a cat can sit on it
        intersection() {
            box(body_f + cap_t - 0.01, -92, -body_w/2, body_w/2, z_head - deck_t - 0.4, z_head - deck_t + 0.1);
            head_vol2(false);
        }
        for (sy = [-1, 1]) box(body_f + cap_t, body_f + cap_t + 10, sy*33 - 5, sy*33 + 5, 22.3, z_head - deck_t + 0.1);   // screw blocks for the front cap, hanging from the roof
        for (t = tabs) wedge(t, z_deck);
        for (t = ftabs) wedge(t, z_fl);
    }
    // the hole for the tank's neck, and the four tank screws
    translate([inlet_x, 0, z_head - deck_t - 1]) linear_extrude(deck_t + 2)
        square([neck_x + 2*roof_play, neck_y + 2*roof_play], center=true);
    for (b = screws) translate([b.x, b.y, z_head - deck_t - 1]) cylinder(d=3.0, h=deck_t + 2, $fn=24);
    // pilot holes for the screws that come up from underneath
    for (t = tabs) translate([t.x, t.y, z_deck - 1]) cylinder(d=3.0, h=14, $fn=24);
    for (t = ftabs) translate([t.x, t.y, z_fl - 1]) cylinder(d=3.0, h=14, $fn=24);
    box(body_f - 1, body_f + cap_t, -body_w, body_w, z_fl - 3, z_head + 3);                       // the front is open: the cap closes it
    for (sy = [-1, 1]) translate([body_f + cap_t - 1, sy*33, 26.3]) rotate([0, 90, 0]) cylinder(d=3.0, h=12, $fn=24);   // pilot holes for the cap screws
    box(body_f + hw, -158.5, -24, 24, z_fl - 1, z_fl + floor_t + 1);     // the front ring keeps clear of the barrel's outlet lip
    barrel_cut();
}

// ---------- patch: a flat plate that lies on the roof under the tank's flange ----------
module patch() difference() {
    box(patch_x0, body_r - hw, -patch_y, patch_y, z_head, z_head + patch_t);
    translate([inlet_x, 0, z_head - 1]) linear_extrude(patch_t + 2) square([neck_x + 2*roof_play, neck_y + 2*roof_play], center=true);
    for (b = screws) translate([b.x, b.y, z_head - 1]) cylinder(d=3.0, h=patch_t + 2, $fn=24);
}

// the tank's flange is cut off at the box's back wall (the flange would hang out past it)
module tank9() difference() {
    tank();
    translate([body_r + 0.2 - 1, -60, z_head - 0.5]) cube([20, 120, tank_fl + 1]);
}

// ---------- slider (final): sits INSIDE the barrel's funnel frame ----------
// The two side walls lie against the inside faces of the frame's 2 mm walls (frame inner width 42, slider 41 outside).
// The wall top follows the funnel's back slope. The floor is below the frame and slopes at 45 degrees to the bowl.
// Four M3 x 6 screws, two per side, go from outside through the frame wall into thickened pads on the slider wall.
in_w      = 41;                                     // outside width of the slider
slider_holes = [[-113.4, -32.3], [-102, -31.5]];      // [x, z] of the two screw positions on each side (where you put the green dots)
module slider_wallprofile() polygon([[-101.5, -26], [-92.6, -34.9], [slope_x0 - 0.2, -36 - st/cos(slope_a) + st*tan(slope_a)],
                     [slope_end, z_end - st/cos(slope_a)], [slope_end, z_end + slope_lip],
                     [-122, -36 - (slope_x0 + 122)*tan(slope_a) + slope_lip], [-115, -26]]);
module slider() {
    // floor: a plate 0.8 thick under the 45 degree line, in_w wide
    rotate([90, 0, 0]) linear_extrude(in_w, center=true)
        polygon([[slope_x0, -36], [slope_end, z_end], [slope_end, z_end - st/cos(slope_a)], [slope_x0, -36 - st/cos(slope_a)]]);
    for (sg = [-1, 1]) difference() {
        union() {
            // wall
            translate([0, sg*(in_w/2 - st/2), 0]) rotate([90, 0, 0]) linear_extrude(st, center=true) slider_wallprofile();
        }
        for (h = slider_holes) translate([h[0], sg*(in_w/2 - 1.5), h[1]]) rotate([90, 0, 0]) cylinder(d=3.0, h=3.6, center=true, $fn=24);
    }
}

// ---------- floor plate: closes the bottom of the front part. The whole outlet stays open. ----------
// Prints upside down: its top face on the bed, the 5 mm lip pointing up. No supports.
module floor_plate() difference() {
    union() {
        translate([0, 0, z_flb]) linear_extrude(fl_t) intersection() {
            plan_body(0);
            translate([body_f - 1, -body_w]) square([x_stand_f - body_f + 1, 2*body_w]);
        }
        // the lip: closes the step down to the stand's deck
        box(x_stand_f - 1, x_stand_f, -body_w/2, body_w/2, z_deck - deck_pt, z_flb + 0.01);
    }
    box(win_x0, win_x1, -win_y, win_y, z_flb - 1, z_fl + 1);          // the open outlet
    for (t = ftabs) translate([t.x, t.y, z_flb - 1]) cylinder(d=3.0, h=fl_t + 2, $fn=24);
    for (sy = [-1, 1]) translate([body_f + cap_t + 3, sy*33, z_flb - 1]) cylinder(d=3.0, h=fl_t + 2, $fn=24);   // the cap's two bottom screws
}

// ---------- stand: the plinth, the deck, the tongue. Printed upside down, deck on the bed ----------
module tongue() box(body_r - 1, x_t, -tongue_w/2, tongue_w/2, z_deck - tongue_t, z_deck);
z_dm   = (door_z0 + door_z1)/2;      // middle of the door
door_oy = 27;                         // opening: half width  (54 wide: the socket, button and light are within 25.5)
door_oz = 15;                         // opening: half height (30 high)
dscr_z  = 21;                         // door screws sit this far above/below the middle (nut on the inside of the thin wall)
door_t  = 1.6;                        // the door is a flat plate on the OUTSIDE of the back wall
module lug_wedge(l) {      // OUTSIDE the wall: flat face on the plywood, slopes up into the wall; 10 mm long, 8 mm out
    sgn = l.y > 0 ? 1 : -1;
    yo = sgn*body_w/2;                                // outer face of the wall
    translate([l.x - 5, 0, 0]) rotate([90, 0, 90]) linear_extrude(10)
        polygon([[yo - sgn*0.1, z_board], [yo + sgn*8, z_board], [yo + sgn*8, z_board + 2], [yo - sgn*0.1, z_board + 11.5]]);   // 2 mm end (no knife edge), slope 40 degrees from vertical
}
module lug_front(y) {      // OUTSIDE the front wall: same wedge, sticking forward (-x), 10 mm wide, centred on y
    translate([0, y + 5, 0]) rotate([90, 0, 0]) linear_extrude(10)
        polygon([[x_stand_f + 0.1, z_board], [x_stand_f - 8, z_board], [x_stand_f - 8, z_board + 2], [x_stand_f + 0.1, z_board + 11.5]]);
}
module lug_back(y) {       // OUTSIDE the back wall: a smaller wedge (5 out, 8 tall) so it stays below the door opening (which starts 8 mm up)
    translate([0, y + 2.5, 0]) rotate([90, 0, 0]) linear_extrude(5)
        polygon([[body_r - 0.1, z_board], [body_r + 5, z_board], [body_r + 5, z_board + 2], [body_r - 0.1, z_board + 7.9]]);
}
module stand() {
    difference() {
        union() {
            translate([0, 0, z_board]) linear_extrude(z_deck - deck_pt - z_board + 0.01) difference() {
                plan_stand(0);
                plan_stand(hw);
            }
            translate([0, 0, z_deck - deck_pt]) linear_extrude(deck_pt) plan_stand(0);
            // ribs under the deck: 1.6 thick, 14 deep
            translate([0, 0, z_deck - deck_pt - drib_h]) linear_extrude(drib_h + 0.01) intersection() {
                plan_stand(hw/2);
                union() {
                    for (y = [-22, 22]) translate([x_stand_f, y - drib_t/2]) square([140, drib_t]);
                    for (x = [-28]) translate([x - crib_t/2, -70]) square([crib_t, 140]);
                }
            }
            for (b = bosses) translate([b.x, b.y, z_deck - deck_pt - 5]) cylinder(d=7, h=5.01, $fn=24);      // half-bosses beside the wall
            for (b = foots) translate([b.x, b.y, z_deck - deck_pt - 9]) cylinder(d=9, h=9.01, $fn=24);
            for (l = lugs) lug_wedge(l);
            for (y = lugs_f) lug_front(y);
            for (y = lugs_b) lug_back(y);                                                    // 45 degree wedges for the base screws: no supports
            // vertical ribs on the inside of the walls (0.8 thick, 6 deep), deck to base: they stop the thin walls bowing under the load
            for (sy = [-1, 1], x = [-28]) box(x - 0.4, x + 0.4, sy > 0 ? body_w/2 - hw - 6 : -(body_w/2 - hw + 0.1), sy > 0 ? body_w/2 - hw + 0.1 : -(body_w/2 - hw - 6), z_board, z_deck - deck_pt);
            for (sy = [-1, 1]) box(x_stand_f + hw - 0.1, x_stand_f + hw + 6, sy*25 - 0.4, sy*25 + 0.4, z_board, z_deck - deck_pt);           // front wall
            for (sy = [-1, 1]) box(body_r - hw - 6, body_r - hw + 0.1, sy*29 - 0.4, sy*29 + 0.4, z_board, z_deck - deck_pt);               // back wall, beside the door opening
            tongue();
        }
        // screws come up from underneath: through the boss and the deck, into the head's tab
        for (b = bosses) translate([b.x, b.y, z_deck - deck_pt - 10]) cylinder(d=3.0, h=10 + deck_pt + 0.01, $fn=24);
        for (b = foots) translate([b.x, b.y, z_deck - deck_pt - 60]) cylinder(d=3.0, h=61, $fn=24);   // open all the way down through the pole and the ribs under it
        for (l = lugs) translate([l.x, l.y > 0 ? body_w/2 + 4 : -body_w/2 - 4, z_board - 1]) cylinder(d=3.0, h=14, $fn=24);   // pilot holes in the outside wedges
        for (y = lugs_f) translate([x_stand_f - 4, y, z_board - 1]) cylinder(d=3.0, h=14, $fn=24);   // pilot holes in the front ears
        for (y = lugs_b) translate([body_r + 2.5, y, z_board - 1]) cylinder(d=3.0, h=14, $fn=24);    // pilot holes in the back ears
        translate([-22, -38, z_deck - deck_pt - 1]) cylinder(d=12, h=deck_pt + 2, $fn=40);     // the motor's wires go down here
        for (sg = [-1, 1]) translate([post_x, sg*post_y, z_deck - tongue_t - 1]) cylinder(d=3.0, h=tongue_t + 2, $fn=24);   // the tray's two screws come up through the tongue
        box(body_r - hw - 1, body_r + 1, -door_oy, door_oy, z_dm - door_oz, z_dm + door_oz);              // the (smaller) opening
        for (y = [-24, 24], t = [-1, 1]) translate([body_r - hw - 1, y, z_dm + t*dscr_z]) rotate([0, 90, 0]) cylinder(d=3.0, h=3, $fn=24);   // screw holes through the wall
    }
}

// ---------- rear door: button, light and the power socket. Two small screws. ----------
module rear_door() difference() {
    union() {
        box(body_r, body_r + door_t, -29, 29, z_dm - 17, z_dm + 17);                        // plate: covers the 54 x 30 opening with 2 mm to spare
        for (y = [-24, 24], t = [-1, 1])                                                    // four small ears with the screw holes
            box(body_r, body_r + door_t, y - 5, y + 5, t > 0 ? z_dm + 15 : z_dm - 25, t > 0 ? z_dm + 25 : z_dm - 15);
    }
    translate([body_r - 1, 0, z_dm]) rotate([0, 90, 0]) cylinder(d=12.5, h=door_t + 2, $fn=40);
    translate([body_r - 1, -20, z_dm]) rotate([0, 90, 0]) cylinder(d=5.2, h=door_t + 2, $fn=24);
    translate([body_r - 1, 20, z_dm]) rotate([0, 90, 0]) cylinder(d=11, h=door_t + 2, $fn=32);
    for (y = [-24, 24], t = [-1, 1]) translate([body_r - 1, y, z_dm + t*dscr_z]) rotate([0, 90, 0]) cylinder(d=3.0, h=door_t + 2, $fn=24);
    // the name, small, engraved 0.4 mm in the outer face above the middle hole; reads left to right when you stand behind the feeder
    if (door_has_name) translate([body_r + door_t - name_depth, 0, z_dm + 11.8]) rotate([90, 0, 90]) linear_extrude(name_depth + 0.1)
        text(name_text, size=door_name_size, font="Liberation Sans:style=Bold", halign="center", valign="center");
}

// ---------- motor support: two posts and a small tray ----------
post_h = (z_motor - cr_floor) - z_deck;      // from the tongue's top to the tray floor's underside
module posts() for (s = [-1, 1]) translate([post_x, s*post_y, z_deck]) difference() {
    cylinder(d=post_d, h=post_h, $fn=40);
    translate([0, 0, -1]) cylinder(d=3.0, h=post_h + 2, $fn=24);
}
module tray() difference() {
    union() {
        box(cr_x0, 44, -(cr_in + cr_wall), cr_in + cr_wall, z_motor - cr_floor, z_motor);                // floor
        for (s = [-1, 1]) box(cr_x0, cr_xw, s > 0 ? cr_in : -(cr_in + cr_wall), s > 0 ? cr_in + cr_wall : -cr_in,
                              z_motor, z_motor + cr_hw);                                                 // side walls
    }
    // the two screws come up from underneath: only a pilot hole in the floor
    for (s = [-1, 1]) translate([post_x, s*post_y, z_motor - cr_floor - 1]) cylinder(d=3.0, h=cr_floor + 2, $fn=24);
}

// ---------- the assembled view ----------
// ---------- front cap: a flat plate. Two screws at the top go into blocks under the roof. ----------
// ---- name engraved on the front cap's outer face ----
name_text = "Rezukhie";      // change the text here
cap_has_name = false;        // the front cap is back to plain (no name)
door_has_name = true;        // the name is engraved small on the rear door instead
door_name_size = 4.5;        // letter height on the door (mm)
name_size = 12;              // letter height in mm (bold, about 8 chars = about 60 mm wide)
name_depth = 0.4;            // engraving depth; the plate behind the text is thickened inside so it stays stiff
name_z = (z_fl + z_head)/2;  // vertical centre of the text on the face
module cap_front() difference() {
    union() {
        translate([body_f, 0, 0]) rotate([90, 0, 90]) linear_extrude(cap_t)
            polygon([[-body_w/2, z_fl], [body_w/2, z_fl], [body_w/2, z_head - chamfer], [body_w/2 - chamfer, z_head],
                     [-body_w/2 + chamfer, z_head], [-body_w/2, z_head - chamfer]]);
        for (sy = [-1, 1]) box(body_f + cap_t - 0.1, body_f + cap_t + 6, sy*33 - 4, sy*33 + 4, z_fl, z_fl + 8);   // two screw blocks at the bottom
        // pad on the inside, behind the name, so the engraving does not weaken the 0.8 mm plate
        if (cap_has_name) box(body_f + cap_t - 0.01, body_f + cap_t + 0.8, -40, 40, name_z - name_size/2 - 3, name_z + name_size/2 + 3);
    }
    // the name: engraved from the outer face, readable from the front
    if (cap_has_name) translate([body_f + name_depth, 0, name_z]) rotate([90, 0, -90]) linear_extrude(name_depth + 0.05)
        text(name_text, size=name_size, font="Liberation Sans:style=Bold", halign="center", valign="center");
    for (sy = [-1, 1]) translate([body_f - 1, sy*33, 26.3]) rotate([0, 90, 0]) cylinder(d=3.0, h=cap_t + 2, $fn=24);       // top screws go through here
    for (sy = [-1, 1]) translate([body_f + cap_t + 3, sy*33, z_fl - 1]) cylinder(d=3.0, h=12, $fn=24);                      // bottom screws come up from below
}


// ---------- your PRINTED end cap (4_end_cap.stl): plate 3.0 mm thick. The shared name cap_t (0.8 for the new front cap) had made the model's end cap too thin. ----------
ec_t = 3.0;
module end_cap_real() {
    difference() {
        union() {
            translate([0, 0, z_bore_end]) cylinder(d=tube_od, h=ec_t);
            translate([0, 0, z_bore_end - spigot_len]) cylinder(d=bore_d - 2*fit, h=spigot_len + 0.01);
            for (s = [-1, 1]) translate([-6, s > 0 ? ear_y : -ear_y - 9, z_bore_end]) cube([12, 9, ec_t]);
        }
        translate([0, 0, z_bore_end - spigot_len - 1]) cylinder(d=pin_d + 2*pin_play, h=ec_t + spigot_len + 2);
        for (s = [-1, 1]) translate([0, s*ear_hole, z_bore_end - 1]) cylinder(d=3.4, h=ec_t + 2, $fn=24);
    }
}
module m_endcap() rotate([0, -90, 0]) end_cap_real();

module assembled() {
    color([0.25, 0.28, 0.33]) cap_front();
    color([0.20, 0.21, 0.23]) head();
    color([0.30, 0.32, 0.38]) stand();
    color([0.85, 0.55, 0.15]) floor_plate();
    color([0.25, 0.45, 0.30]) rear_door();
    color([0.20, 0.21, 0.23]) patch();
    color([0.85, 0.55, 0.15]) posts();
    color([0.30, 0.31, 0.36]) tray();
    color([0.20, 0.21, 0.23]) slider();
    translate([0, 0, rise]) { color([0.70, 0.80, 0.95, 0.55]) tank9(); color([0.15, 0.16, 0.2]) lid(); }
    color([0.80, 0.50, 0.25]) m_barrel(); color([0.45, 0.46, 0.50]) m_plate(); color([0.1, 0.1, 0.12]) m_motor();
}

// ---------- output: use the p_ names (the plain names belong to version 7's own output block) ----------
gr_part = "none";
if (gr_part == "assembled") assembled();
else if (gr_part == "p_head") translate([0, 0, z_head]) mirror([0, 0, 1]) head();
else if (gr_part == "p_stand") translate([0, 0, z_deck]) mirror([0, 0, 1]) stand();
else if (gr_part == "p_cap") translate([0, 0, -body_f]) rotate([0, -90, 0]) cap_front();
else if (gr_part == "p_floor_plate") translate([0, 0, z_fl]) mirror([0, 0, 1]) floor_plate();
else if (gr_part == "p_patch") translate([0, 0, -z_head]) patch();
else if (gr_part == "p_rear_door") rotate([0, 90, 0]) translate([-body_r, 0, 0]) rear_door();
else if (gr_part == "p_posts") translate([0, 0, -z_deck]) posts();
else if (gr_part == "p_tray") translate([0, 0, -(z_motor - cr_floor)]) tray();
else if (gr_part == "p_tank") translate([-inlet_x, 0, -neck_z0]) tank9();
else if (gr_part == "p_lid") translate([-inlet_x, 0, z_rim + lid_t]) mirror([0, 0, 1]) lid();
else if (gr_part == "p_slider")
    translate([0, 0, (slope_x0 + st)*sin(slope_a) - (-36 - st/cos(slope_a) + st*tan(slope_a))*cos(slope_a)])
        rotate([0, slope_a, 0]) slider();
