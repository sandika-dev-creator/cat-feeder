// LOAD CELL MOUNT (task 3, 19 Dec 2026). Units mm, same coordinates as the feeder (x to the back, z up).
// A bought bowl stands on a WOODEN PLATE (5" disc, 1/4" plywood). The plate, with a printed SPACER under it, is
// bolted to the FREE end of a bar load cell; the cell's FIXED end is bolted to a printed BLOCK, and the block is
// screwed to the lower level of the WOODEN BASE. Two wood screws in the base, beside the cell, act as STOPS
// 1.5 mm under the plate, so a cat leaning on the bowl cannot overload the cell.
// PRINT ONLY 2 PARTS: the block and the spacer. Everything else is wood or bought.
// The wood under the bowl is LOWER than the wood under the stand, so the bowl's rim stays under the slider tip.
//
//   side view:   [ bowl ]
//   |stop|       ===========plate=========   <- 1/4" plywood disc (a non-slip pad keeps the bowl in place)
//   |    |       [spacer]                    <- 5 mm printed: the gap above the cell
//                ##########cell##########     <- 80 x 12.7 x 12.7 bar (1 kg or 5 kg)
//                                 [block]     <- 8 mm: the gap under the cell
//                -------- wood, lower level --------
//
// MEASURE YOUR LOAD CELL AND YOUR BOWL, then change the numbers in the two blocks below.

output = "assembly";   // [assembly, spacer_print, block_print, plate_asm, spacer_asm, block_asm, stops_asm, cell_asm, bowl_asm, wood_asm]

/* ---------- your load cell (common 80 x 12.7 x 12.7 bar, 1 kg or 5 kg) ---------- */
lc_L   = 80;      // length
lc_W   = 12.7;    // width
lc_H   = 12.7;    // height
lc_h1  = 5;       // centre of the hole nearest the end, from that end
lc_h2  = 20;      // centre of the second hole, from the same end (holes 15 mm apart)
lc_df  = 5.4;     // FIXED end (bolted to the block): M5 holes -> 5.4 mm clearance in the plastic
lc_dm  = 4.4;     // FREE end (bolted to the plate):  M4 holes -> 4.4 mm clearance in the plastic

/* ---------- your bowl (bought) ---------- */
bowl_bot = 110;   // diameter of the bowl's foot (where it touches the plate)
bowl_top = 150;   // diameter at the rim
bowl_h   = 30;    // height (a shallow bowl: cats prefer it, and it keeps the rim under the slider tip)

/* ---------- fixed numbers from the feeder ---------- */
z_upper  = -114.631;        // top of the wood under the stand (the riser)
tip_x    = -132;            // the slider's tip
tip_z    = -82.3;
rim_gap  = 5;               // the bowl's rim stays this far under the slider tip
back_gap = 8;               // the bowl's back rim stays this far behind the tip (food falls inside the bowl)

/* ---------- the mount ---------- */
blk_h  = 8;      // block height = gap under the cell (the M5 bolt heads sit in it from below)
blk_L  = 28;     // block length (covers both holes)
blk_W  = 34;     // block width: room for 2 wood screws beside the cell
sp_h   = 5;      // spacer height = gap above the cell
sp_L   = 26;
IN     = 25.4;
pl_t   = 0.25*IN;   // wooden plate: 1/4" plywood
stop_gap  = 1.5; // stop posts end this far under the plate (a 1 kg cell bends only about 0.3 mm at full load)
stop_d    = 12;

riser_t = 1.5*IN;  // the riser under the stand and the box: two 3/4" boards. The bowl area is this much lower.
board_t = 0.75*IN; // the bottom board: 3/4"
stack   = blk_h + lc_H + sp_h + pl_t;                   // lower wood to the plate's top face: 31.7
z_lower = z_upper - riser_t;                            // top of the bottom board (bowl area)
rim_z   = z_lower + stack + bowl_h;                     // the bowl's rim: must stay under the slider tip
step    = riser_t;
bowl_cx = tip_x + back_gap - bowl_top/2;                // bowl centre (x)
pl_d    = 5*IN;                                         // wooden plate: 5" disc
cell_x0 = bowl_cx - lc_L/2;                             // the cell is centred under the bowl, along x
echo(STACK=stack, BOWL_AREA_LOWER_BY=step, RIM_UNDER_SLIDER_TIP_BY=tip_z - rim_z, BOWL_CENTRE_X=bowl_cx);
assert(tip_z - rim_z >= 3, "bowl too tall: its rim would reach the slider tip. Use a shallower bowl or a thicker riser.");

module box(x0, x1, y0, y1, z0, z1) translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);

// the cell: FIXED end toward the stand (+x), FREE end toward the front (-x)
z_cell = z_lower + blk_h;
fix_x  = cell_x0 + lc_L;                                // fixed end face
free_x = cell_x0;                                       // free end face
z_pl   = z_cell + lc_H + sp_h;                          // underside of the plate
module cell() box(cell_x0, cell_x0 + lc_L, -lc_W/2, lc_W/2, z_cell, z_cell + lc_H);

module block() difference() {
    box(fix_x - blk_L, fix_x, -blk_W/2, blk_W/2, z_lower, z_lower + blk_h);
    for (h = [lc_h1, lc_h2]) {
        translate([fix_x - h, 0, z_lower - 1]) cylinder(d=lc_df, h=blk_h + 2, $fn=32);          // M5 bolt up into the cell
        translate([fix_x - h, 0, z_lower - 1]) cylinder(d=9.5, h=1 + blk_h - 3, $fn=40);        // its head, from below: 3 mm of plastic left
    }
    for (s = [-1, 1]) translate([fix_x - blk_L/2, s*(blk_W/2 - 4), z_lower - 1]) {               // 2 wood screws
        cylinder(d=3.0, h=blk_h + 2, $fn=24);
        translate([0, 0, blk_h - 2.5 + 1]) cylinder(d1=3.0, d2=6.5, h=2.51, $fn=32);            // countersink
    }
}

module spacer() difference() {
    box(free_x, free_x + sp_L, -lc_W/2 - 1, lc_W/2 + 1, z_pl - sp_h, z_pl);
    for (h = [lc_h1, lc_h2]) translate([free_x + h, 0, z_pl - sp_h - 1]) cylinder(d=lc_dm, h=sp_h + 2, $fn=32);
}

module plate() translate([bowl_cx, 0, z_pl]) difference() {                 // WOOD (for the drawings and checks only)
    cylinder(d=pl_d, h=pl_t, $fn=120);
    for (h = [lc_h1, lc_h2]) translate([free_x + h - bowl_cx, 0, -1]) cylinder(d=4.5, h=pl_t + 2, $fn=32);
}
module stops() for (s = [-1, 1]) translate([bowl_cx, s*1.5*IN, z_lower]) cylinder(d=8, h=z_pl - 1.5 - z_lower, $fn=24);   // 2 wood screws (heads)

module bowl() color([0.65, 0.82, 0.95, 0.6]) translate([bowl_cx, 0, z_pl + pl_t])
    difference() { cylinder(d1=bowl_bot, d2=bowl_top, h=bowl_h, $fn=96); translate([0, 0, 2]) cylinder(d1=bowl_bot - 4, d2=bowl_top - 4, h=bowl_h, $fn=96); }
bx0 = bowl_cx - 3.375*IN;                                       // front tip of the base: half circle centred on the bowl
module rr(x0, x1, w, rf, rb) hull() {                                          // rounded rectangle: front corners rf, back corners rb
    for (s = [-1, 1]) { translate([x0 + rf, s*(w/2 - rf)]) circle(r=rf, $fn=48); translate([x1 - rb, s*(w/2 - rb)]) circle(r=rb, $fn=48); }
}
module wood() color([0.85, 0.72, 0.5]) {
    // bottom board 14" x 6-3/4", front end a half circle around the bowl, back corners R 2-1/2"
    translate([0, 0, z_lower - board_t]) linear_extrude(board_t) rr(bx0, bx0 + 14*IN, 6.75*IN, 3.375*IN - 0.01, 2.5*IN);
    // riser (two 3/4" boards): the board's back part, its front a hollow 4" radius arc around the bowl (centre = bowl centre)
    translate([0, 0, z_lower]) linear_extrude(riser_t) difference() {
        intersection() { rr(bx0, bx0 + 14*IN, 6.75*IN, 3.375*IN - 0.01, 2.5*IN); translate([bowl_cx, -100]) square([400, 200]); }
        translate([bowl_cx, 0]) circle(r=4*IN, $fn=160);
    }
}

if (output == "spacer_print")      translate([-free_x, 0, -(z_pl - sp_h)]) spacer();
else if (output == "block_print")  translate([-fix_x, 0, -z_lower]) block();
else if (output == "plate_asm")    plate();
else if (output == "spacer_asm")   spacer();
else if (output == "block_asm")    block();
else if (output == "stops_asm")    stops();
else if (output == "cell_asm")     cell();
else if (output == "bowl_asm")     bowl();
else if (output == "wood_asm")     wood();
else { color([0.95, 0.85, 0.6]) plate(); color([0.95, 0.6, 0.3]) spacer(); color([0.35, 0.65, 0.35]) block(); color("Gray") stops();
       color([0.7, 0.72, 0.76]) cell(); bowl(); wood(); }
