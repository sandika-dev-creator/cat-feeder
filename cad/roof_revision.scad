// 2026-11-21: head 13 mm longer at the front, front cap 1.0 mm, floor plate 13 mm longer and 1.2 mm, slider 1.2 mm.
// Built on the 1.6 mm roof revision (2026-11-13). Units mm.
// The stand, tank and all other parts are FROZEN ORIGINAL parts (baseline), not regenerated.
// Print: NEW HEAD + NEW FRONT CAP + NEW FLOOR PLATE. KEEP your existing 1.2 mm patch; the tank and lid sit 0.8 mm higher
// (final roof version). Roof 1.6 mm, ribs 1.2 mm.
include <revised/feeder_grinder9.scad>
use <baseline/reference.scad>
gr_part="none";
output="assembly"; // [assembly,head_print,spacer_print,cap_print,floor_print,slider_print,part,clash]
selected="head";
other="tank";
lift=0;
module pick(n) {
 if(n=="head") head();
 else if(n=="spacer") patch();
 else if(n=="cap") cap_front();
 else if(n=="floor_plate") floor_plate();   // NEW, longer floor plate, 1.2 mm
 else if(n=="slider") slider();             // NEW: 1.2 mm floor and walls
 else if(n=="tank" || n=="lid") translate([0,0,0.8]) existing(n);   // raised 0.8 mm by the thicker roof
 else existing(n);
}
if(output=="head_print") translate([0,0,z_head]) mirror([0,0,1]) head();
else if(output=="spacer_print") translate([0,0,-z_head]) patch();
else if(output=="cap_print") translate([0,0,-body_f]) rotate([0,-90,0]) cap_front();
else if(output=="floor_print") translate([0,0,z_fl]) mirror([0,0,1]) floor_plate();
else if(output=="slider_print") translate([0,0,(slope_x0 + sl_t)*sin(slope_a) - (-36 - sl_t/cos(slope_a) + sl_t*tan(slope_a))*cos(slope_a)]) rotate([0,slope_a,0]) slider();
else if(output=="part") pick(selected);
else if(output=="clash") intersection(){ translate([0,0,lift]) pick(selected); pick(other); }
else {
 color("SlateGray") head();
 color("SeaGreen") patch();
 color("Gray") cap_front();
 color("DarkOrange") floor_plate();
 color([0.85,0.65,0.25,0.55]) pick("tank");
 color("DimGray") existing("stand");
 color("LightGray") existing("barrel");
 color("Silver") existing("motor_plate");
 color("Silver") existing("end_cap");
 color("Black") existing("motor");
 color("BurlyWood") slider();
 for(n=["posts","tray","rear_door","lid"]) color("DarkSlateGray") pick(n);
}
