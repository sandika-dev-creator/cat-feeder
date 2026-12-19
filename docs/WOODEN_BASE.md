# Wooden base and load cell

The feeder stands on a wooden base with **two levels**. The stand and the electronics box sit on a raised **riser** at the back.
The bowl sits **1-1/2" lower**, on a load cell, so its rim stays about 8 mm under the slider's tip and the food drops inside it.
Only about 3/8" of wood shows in front of the bowl, so the cat can eat standing on the floor.

![The feeder on its wooden base](images/feeder_on_wooden_base_front.png)

| Top view | Side view |
|---|---|
| ![Top view](images/base_top_view.png) | ![Side view](images/base_side_view.png) |

## Wood (sizes in inches)

| Piece | Size | Shape |
|---|---|---|
| Bottom board | 3/4" thick, 14" x 6-3/4" | front end a half circle (radius 3-3/8") around the bowl, back corners R 2-1/2" |
| Riser | two 3/4" boards glued = 1-1/2", 6-3/4" x 6-3/4" | back corners R 2-1/2", front corners R 3/4"; flush with the board's back end and sides |
| Bowl plate | 1/4" plywood, 5" disc | 2 holes 3/16", countersunk on top, marked through the load cell's own holes |

Cut a cable groove in the riser's top at its front edge, on the centre line: 1-1/4" long, 5/16" wide, 1/4" deep.

## Load cell

![Load cell assembly](images/load_cell_assembly.png)

A bar load cell (1 kg or 5 kg, 80 x 12.7 x 12.7 mm) is held at one end and carries the bowl at the other:

1. Bolt the printed **block** (`stl/load_cell/cell_block.stl`) under the cell's fixed end (the end with the wires): 2 x M5 x 12 from below.
2. Screw the block onto the bottom board. The middle of the cell goes on the centre of the front half circle (3-3/8" from the front tip, on the centre line), wires toward the stand.
3. Put the printed **spacer** (`stl/load_cell/cell_spacer.stl`) on the free end and the bowl plate on top: 2 x M4 x 16 flat-head bolts from above.
4. Two **stop screws** in the board, 1-1/2" each side of the centre line under the plate's middle, heads 1.5 mm under the plate. A cat leaning on the bowl lands on them instead of overloading the cell.
5. The HX711 sits on the board between the plate and the riser. Its cable runs up the riser front and through the groove into the stand.

The plate may touch **only** the spacer. The bowl should be about 150 mm across the rim and at most 30 mm tall; a non-slip pad keeps it in place.

![Bowl plate](images/bowl_plate.png)

The numbers are in `cad/loadcell_mount.scad` (bowl size, load cell holes, wood thickness). If your bowl is taller, make the riser thicker by the same amount.
