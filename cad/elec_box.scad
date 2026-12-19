// ELECTRONICS BOX v3 (2026-12-19): small and low, behind the stand. Nothing else changes:
// your stand, posts, tray, motor plate and motor stay exactly as they are.
//  - Take off the stand's small rear door. The box's front plate goes on in its place, with the SAME 4 screw holes
//    (M3 screw + nut, like the door), plus 2 ears screwed into the plywood.
//  - Back panel: fuse holder + vents (top), power rocker + mode button (middle), DC socket + name (bottom, under the tray).
//    It comes off with 4 side screws. A flat tray is fixed to it.
//    The Veroboard (24 x 20 holes, about 61 x 51 mm) lies flat on the tray; its front end reaches a little through the
//    old door opening into the stand. Pull the panel and the whole board slides out.
//    Seen from behind (facing the back panel): OLED window in the RIGHT side wall (+y). Left wall: vents only.
//    The DS1302 clock is mounted separately and wired to the board's 5-pin terminal.
// Units mm, same coordinates as the feeder (x to the back, z up). Box printed upside down (top on the bed).
include <revised/feeder_grinder9.scad>

output = "assembly"; // [assembly, box_print, panel_print, plate_print, box_asm, panel_asm, plate_asm]

// ---- parts on the back panel (tronic.lk codes). MEASURE yours and change these numbers if needed ----
fuse_d  = 12.3;  fuse_y = -10;  fuse_z = -61;    // PR0005 panel fuse holder 5x20 (round hole); its body runs above the board
rock_w  = 13.2;  rock_h = 8.7;                   // BU0028 mini rocker (front 15 x 10.5, body 13 x 8.5): rectangular hole
rock_y  = -13;   rock_z = -80;
btn_d   = 7.2;   btn_y  = 12;   btn_z  = -80;    // BU0134 small 9 mm momentary mode button: 7 mm threaded neck + nut (MEASURE the neck)
sock_d  = 12.0;  sock_y = 14;   sock_z = -105;   // CN0033 DC-022 socket: low, under the tray (keep the bottom plate's back-right corner free)
// ---- OLED 0.96" (SSD1306, I2C, 4 pins) in the right side wall ----
oled_w   = 27;    oled_h = 27;            // DM0029 board, 27 x 27 mm (x along the wall, z up)
oled_cx  = 34.5;  oled_cz = -59.5;        // centre of the board on the wall (high, so the ESP32 slides out under it)
oled_hx  = 23;    oled_hz = 23;           // the OLED's 4 corner holes, centre to centre: 4 x M3 holes in the wall
win_w    = 24;    win_h  = 13;            // the window you look through
win_dz   = 1.0;                           // window centre above the board centre (the screen sits nearer the pin header)


bx0    = body_r + 0.2;        // box front face, 0.2 off the stand's back wall
x_bb   = 56;                   // back of the box (motor ends at 44); the panel adds 2 mm
by     = 31;                   // half width: the flat part of the stand's back wall
bx_top     = -44;                  // top of the box: just under the stand's tongue (-41.6); 2 holes let the post screws' heads through
rb     = 4;                    // back corners
fp_t   = 2.0;                  // front plate
pan_t  = 2.0;
pf_y   = 27.9;                 // panel side flanges, inside face
door_zb = z_dm - door_oz;      // -97 / -67: the stand's rear-door opening
door_zt = z_dm + door_oz;
bw_win  = door_oy + 0.5;        // window in the front plate: a little bigger than the door opening
tr_y   = 26.7;                 // tray half width (opening is 27)
tr_z0  = z_board + 20;        // tray underside: 20 mm above the box bottom (sits 2.3 mm above the stand opening edge)
tr_ft  = 2.0;                  // plain tray plate thickness
b_x0   = 32;                   // board back edge: 24 mm of room behind it for the panel parts and their wires
b_len  = 24*2.54;              // 61
tr_x0  = b_x0 - b_len - 1.8;   // tray front lip
function hx(c) = b_x0 - 1.27 - 2.54*c;     // board hole (column c, 0 = back) -> x
function hy(r) = 25.4 - 1.27 - 2.54*r;     // board hole (strip r, 0 = A)   -> y
function pscr(s) = s > 0 ? [-100, -90] : [-100, -60];   // panel screws: heights (right side stays below the OLED)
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
    for (s = [-1, 1]) for (z = pscr(s)) translate([x_bb - 3, s*by, z]) rotate([90, 0, 0]) cylinder(d=3.0, h=6, center=true, $fn=24);
    for (s = [-1, 1], i = [0 : 2]) box(2 + i*7, 5 + i*7, s > 0 ? by - 3 : -by - 1, s > 0 ? by + 1 : -by + 3, -60, -54);   // vents, high
    for (s = [-1, 1]) translate([post_x, s*post_y, bx_top - hw - 1]) cylinder(d=9, h=hw + 2, $fn=36);   // the motor posts' screw heads (and screwdriver access)
    box(oled_cx - win_w/2, oled_cx + win_w/2, by - 3, by + 1, oled_cz + win_dz - win_h/2, oled_cz + win_dz + win_h/2);   // OLED window (RIGHT side wall)
    for (i = [-1, 1], k = [-1, 1]) translate([oled_cx + i*oled_hx/2, by + 1, oled_cz + k*oled_hz/2]) rotate([90, 0, 0]) cylinder(d=3.0, h=hw + 2, $fn=24);   // OLED: 4 x M3 holes
    for (s = [-1, 1], x = tab_x) translate([x, s*by, tab_z]) rotate([90, 0, 0]) cylinder(d=3.0, h=6, center=true, $fn=24);   // bottom plate's 4 screws
}

module panel() difference() {
    union() {
        box(x_bb, x_bb + pan_t, -by, by, z_board, bx_top);
        for (s = [-1, 1]) box(x_bb - 6, x_bb + 0.01, s > 0 ? pf_y : -(by - hw - 0.1), s > 0 ? by - hw - 0.1 : -pf_y, z_board + 2, s > 0 ? -84 : bx_top - hw - 0.2);
        // the tray: one plain flat plate, nothing on it (cut and fix the board as you like)
        box(tr_x0, x_bb + 0.01, -tr_y, tr_y, tr_z0, tr_z0 + tr_ft);
    }
    for (s = [-1, 1]) for (z = pscr(s)) translate([x_bb - 3, s*by, z]) rotate([90, 0, 0]) cylinder(d=3.0, h=12, center=true, $fn=24);
    translate([x_bb - 1, fuse_y, fuse_z]) rotate([0, 90, 0]) cylinder(d=fuse_d, h=pan_t + 2, $fn=48);  // fuse holder
    for (z = [-64, -60, -56]) box(x_bb - 1, x_bb + pan_t + 1, 6, 23, z - 0.8, z + 0.8);              // vents
    box(x_bb - 1, x_bb + pan_t + 1, rock_y - rock_w/2, rock_y + rock_w/2, rock_z - rock_h/2, rock_z + rock_h/2);   // power rocker switch
    translate([x_bb - 1, btn_y, btn_z]) rotate([0, 90, 0]) cylinder(d=btn_d, h=pan_t + 2, $fn=40);     // mode button
    translate([x_bb - 1, sock_y, sock_z]) rotate([0, 90, 0]) cylinder(d=sock_d, h=pan_t + 2, $fn=48);  // 12 V socket
    translate([x_bb + pan_t - name_depth, -12, -105]) rotate([90, 0, 90]) linear_extrude(name_depth + 0.1)
        text(name_text, size=door_name_size, font="Liberation Sans:style=Bold", halign="center", valign="center");
}

// ---------- bottom plate: plain and flat, lies on the plywood inside the box, under the tray (about 15 mm of room) ----------
// Put the clock, the converter, the fuse holder or anything else anywhere on it (tape / glue).
// Held by the box: 4 small tabs at its edges, screwed from OUTSIDE through the box's side walls (3 mm screws).
pl_t   = 2.0;
pl_y   = 29.1;                                  // box inside is 29.4
pl_x0  = bx0 + fp_t + 0.3;
pl_x1  = x_bb - 0.4;
tab_x  = [8, 44];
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
