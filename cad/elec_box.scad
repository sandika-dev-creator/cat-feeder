// ELECTRONICS BOX v2 (2026-12-17): small and low, behind the stand. Nothing else changes:
// your stand, posts, tray, motor plate and motor stay exactly as they are.
//  - Take off the stand's small rear door. The box's front plate goes on in its place, with the SAME 4 screw holes
//    (M3 screw + nut, like the door), plus 2 ears screwed into the plywood.
//  - Back panel (12 V socket, button, vents, name) comes off with 4 side screws. A flat tray is fixed to it.
//    The Veroboard (24 x 20 holes, about 61 x 51 mm) lies flat on the tray; its front end reaches a little through the
//    old door opening into the stand. Pull the panel and the whole board slides out. ESP32 USB: slot in the right side wall.
//    The DS1302 clock is mounted separately and wired to the board's 5-pin terminal.
// Units mm, same coordinates as the feeder (x to the back, z up). Box printed upside down (top on the bed).
include <revised/feeder_grinder9.scad>

output = "assembly"; // [assembly, box_print, panel_print, plate_print, box_asm, panel_asm, plate_asm]

sock_d = 12.5;                 // 12 V DC socket hole: MEASURE your socket's threaded part and put that + 0.3 here
sw_d   = 6.3;                  // power switch hole (MTS-101 mini toggle, 6 mm thread)
btn_d  = 12;                   // mode button hole

bx0    = body_r + 0.2;        // box front face, 0.2 off the stand's back wall
x_bb   = 46;                   // back of the box (motor ends at 44); the panel adds 2 mm
by     = 31;                   // half width: the flat part of the stand's back wall
bx_top     = -50;                  // top of the box (the post screws' heads under the tongue are at about -44.6)
rb     = 4;                    // back corners
fp_t   = 2.0;                  // front plate
pan_t  = 2.0;
pf_y   = 27.9;                 // panel side flanges, inside face
door_zb = z_dm - door_oz;      // -97 / -67: the stand's rear-door opening
door_zt = z_dm + door_oz;
bw_win  = door_oy + 0.5;        // window in the front plate: a little bigger than the door opening
tr_y   = 26.7;                 // tray half width (opening is 27)
tr_z0  = door_zb + 0.1;        // tray floor underside: slides over the opening's bottom edge
tr_ft  = 1.6;
so_h   = 4;                    // spacers: board bottom 5.6 mm above the tray's underside
b_x0   = x_bb - 14;            // board back edge (32): 14 mm of room behind it for the socket / switch / fuse wires
b_len  = 24*2.54;              // 61
tr_x0  = b_x0 - b_len - 1.8;   // tray front lip
function hx(c) = b_x0 - 1.27 - 2.54*c;     // board hole (column c, 0 = back) -> x
function hy(r) = 25.4 - 1.27 - 2.54*r;     // board hole (strip r, 0 = A)   -> y
so_pts = [[3, 0], [3, 19], [17, 0], [20, 19]];   // holes on the empty edge strips A and T: nothing connected there
pscr   = [-100, -60];          // panel screws: heights
ear_x  = 30;

module plan_b(i) hull() {
    translate([bx0, -(by - i)]) square([0.5, 2*(by - i)]);
    for (s = [-1, 1]) translate([x_bb - rb, s*(by - rb)]) circle(r=max(rb - i, 0.3), $fn=40);
}
module ear(s) {      // wedge outside the side wall, flat on the plywood
    ey = s*by;
    translate([ear_x - 5, 0, 0]) rotate([90, 0, 90]) linear_extrude(10)
        polygon([[ey - s*0.1, z_board], [ey + s*8, z_board], [ey + s*8, z_board + 2], [ey - s*0.1, z_board + 11.5]]);
}
module elec_box() difference() {
    union() {
        translate([0, 0, z_board]) linear_extrude(bx_top - z_board) difference() {           // side walls
            plan_b(0);
            union() { plan_b(hw); translate([bx0 - 1, -(by - hw)]) square([x_bb - bx0 + 10, 2*(by - hw)]); }
        }
        translate([0, 0, bx_top - hw]) linear_extrude(hw) plan_b(0);                         // top
        box(bx0, bx0 + fp_t, -by, by, z_board, bx_top);                                      // front plate (window cut below)
        for (s = [-1, 1]) ear(s);
    }
    box(bx0 - 1, bx0 + fp_t + 1, -bw_win, bw_win, door_zb - 0.5, door_zt + 0.5);             // window = the door opening
    for (s = [-1, 1]) box(body_r - 0.5, body_r + 5.6, s > 0 ? 26 : -32, s > 0 ? 32 : -26, z_board - 1, z_board + 11);   // room for the stand's back ears + screw heads
    for (y = [-24, 24], t = [-1, 1]) translate([bx0 - 1, y, z_dm + t*dscr_z]) rotate([0, 90, 0]) cylinder(d=3.0, h=fp_t + 2, $fn=24);   // the old door's 4 screw holes
    for (s = [-1, 1]) translate([ear_x, s*(by + 4), z_board - 1]) cylinder(d=3.0, h=14, $fn=24);
    for (s = [-1, 1], z = pscr) translate([43, s*by, z]) rotate([90, 0, 0]) cylinder(d=3.0, h=6, center=true, $fn=24);
    for (s = [-1, 1], i = [0 : 2]) box(10 + i*8, 14 + i*8, s > 0 ? by - 3 : -by - 1, s > 0 ? by + 1 : -by + 3, -60, -54);   // vents, high
    box(2, 19, -by - 1, -by + 3, -86, -70);                                                  // ESP32 USB cable (right side wall)
    for (s = [-1, 1], x = tab_x) translate([x, s*by, tab_z]) rotate([90, 0, 0]) cylinder(d=3.0, h=6, center=true, $fn=24);   // bottom plate's 4 screws
}

module panel() difference() {
    union() {
        box(x_bb, x_bb + pan_t, -by, by, z_board, bx_top);
        for (s = [-1, 1]) box(40, x_bb + 0.01, s > 0 ? pf_y : -(by - hw - 0.1), s > 0 ? by - hw - 0.1 : -pf_y, z_board + 2, bx_top - hw - 0.2);
        // the tray: floor, low side rails (the board's edges rest on them), front lip, 4 spacers
        box(tr_x0, x_bb + 0.01, -tr_y, tr_y, tr_z0, tr_z0 + tr_ft);
        for (s = [-1, 1]) box(tr_x0, x_bb + 0.01, s > 0 ? tr_y - 1.6 : -tr_y, s > 0 ? tr_y : -tr_y + 1.6, tr_z0, tr_z0 + tr_ft + so_h);
        box(tr_x0, tr_x0 + 1.6, -tr_y, tr_y, tr_z0, tr_z0 + tr_ft + so_h + 2);
        for (p = so_pts) translate([hx(p[0]), hy(p[1]), tr_z0]) cylinder(d=5, h=tr_ft + so_h, $fn=24);   // d5: stays inside the tray's width
    }
    for (p = so_pts) translate([hx(p[0]), hy(p[1]), tr_z0 - 1]) cylinder(d=3.0, h=tr_ft + so_h + 2, $fn=24);
    for (s = [-1, 1], z = pscr) translate([43, s*by, z]) rotate([90, 0, 0]) cylinder(d=3.0, h=12, center=true, $fn=24);
    translate([x_bb - 1, 17, -61]) rotate([0, 90, 0]) cylinder(d=sock_d, h=pan_t + 2, $fn=48);   // 12 V socket
    translate([x_bb - 1, 0, -61]) rotate([0, 90, 0]) cylinder(d=sw_d, h=pan_t + 2, $fn=32);      // power switch
    translate([x_bb - 1, -17, -61]) rotate([0, 90, 0]) cylinder(d=btn_d, h=pan_t + 2, $fn=40);   // mode button
    for (y = [-12, -6, 6, 12]) box(x_bb - 1, x_bb + pan_t + 1, y - 0.75, y + 0.75, -78, -70);      // vents
    translate([x_bb + pan_t - name_depth, 0, -84]) rotate([90, 0, 90]) linear_extrude(name_depth + 0.1)
        text(name_text, size=door_name_size, font="Liberation Sans:style=Bold", halign="center", valign="center");
}

// ---------- bottom plate: plain and flat, lies on the plywood inside the box, under the tray (about 15 mm of room) ----------
// Put the clock, the converter, the fuse holder or anything else anywhere on it (tape / glue).
// Held by the box: 4 small tabs at its edges, screwed from OUTSIDE through the box's side walls (3 mm screws).
pl_t   = 2.0;
pl_y   = 29.1;                                  // box inside is 29.4
pl_x0  = bx0 + fp_t + 0.3;
pl_x1  = x_bb - 0.4;
tab_x  = [8, 34];
tab_z  = z_board + 6;                           // screw height
module bottom_plate() difference() {
    union() {
        translate([0, 0, z_board]) linear_extrude(pl_t) difference() {
            translate([pl_x0, -pl_y]) square([pl_x1 - pl_x0, 2*pl_y]);
            for (s = [-1, 1]) translate([pl_x0 - 1, s > 0 ? 25.5 : -32]) square([body_r + 6.5 - pl_x0 + 1, 6.5]);   // the stand's back ears
        }
        for (s = [-1, 1], x = tab_x) box(x - 5, x + 5, s > 0 ? pl_y - 1.6 : -pl_y, s > 0 ? pl_y : -pl_y + 1.6, z_board, z_board + 10);
    }
    for (s = [-1, 1], x = tab_x) translate([x, s*pl_y, tab_z]) rotate([90, 0, 0]) cylinder(d=3.0, h=6, center=true, $fn=24);
}

if (output == "plate_print") translate([0, 0, -z_board]) bottom_plate();
else if (output == "plate_asm") bottom_plate();
else if (output == "box_print") translate([0, 0, bx_top]) mirror([0, 0, 1]) elec_box();
else if (output == "panel_print") translate([0, 0, x_bb + pan_t]) rotate([0, 90, 0]) panel();
else if (output == "box_asm") elec_box();
else if (output == "panel_asm") panel();
else { color([0.3, 0.32, 0.38]) stand(); color([0.2, 0.21, 0.23]) head(); color([0.85, 0.55, 0.15]) posts(); color([0.3, 0.31, 0.36]) tray();
       color([0.9, 0.75, 0.55]) elec_box(); color([0.85, 0.65, 0.45]) panel(); color([0.6, 0.6, 0.65]) bottom_plate(); m_barrel(); m_plate(); m_motor(); }
