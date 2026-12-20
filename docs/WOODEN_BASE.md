# Wooden base and load cell

The feeder stands on a wooden base with **two levels**:

- a raised **riser** at the back carries the stand and the electronics box;
- the **bowl** sits 1-1/2" lower, on a load cell, so its rim stays about 8 mm under the slider's tip and every meal can be weighed.

The riser's front is a hollow curve that wraps around the bowl, and the front of the base is a half circle that follows the bowl.
Only about 3/8" of wood shows in front of the bowl, so the cat eats standing on the floor, not on the base.

![The feeder on its wooden base](images/feeder_on_wooden_base_top.png)

---

## 1. Cutting list (inches)

![Wood cut list](images/wood_cut_list.png)

| Piece | Qty | Thickness | Size | Shape |
|---|---|---|---|---|
| **A** Bottom board | 1 | 3/4" | 14" x 6-3/4" | front end a full half circle (radius 3-3/8"), back corners R 2-1/2" |
| **B1** Riser, top piece | 1 | 3/4" | 6-3/4" wide, 8-1/2" along the sides, 6-5/8" in the middle | front: a hollow curve, radius 4"; back corners R 2-1/2"; cable groove |
| **B2** Riser, bottom piece | 1 | 3/4" | same as B1 | same shape, no groove |
| **C** Bowl plate | 1 | 1/4" plywood | 5" round | 2 holes 3/16", countersunk on top |

**The easy way to draw the riser:** mark point **C** on board A, 3-3/8" from the front tip, on the centre line. It is the centre of A's front half circle.
From C, draw a circle with a 4" radius: that line is the riser's curved front. Cut B1 and B2 to it, soften the two pointed tips a little,
then glue B2 on A and B1 on B2, flush with A's back end and both sides (1-1/2" high together).

**Cable groove** (B1 only): in the top face, in the middle of the curved edge, 1-1/4" long, 5/16" wide, 1/4" deep.
The HX711 cable passes through it, under the stand's front wall, into the stand.

**Bowl plate holes:** don't measure them. Hold the load cell on the plate and mark through the cell's own two holes (they are 15 mm apart).

## 2. Where everything goes

![Marking the bottom board](images/wood_marking.png)

| What | Where |
|---|---|
| Point **C** | 3-3/8" from the front tip, on the centre line = centre of the bowl = **middle of the load cell** |
| Load cell | on the centre line, its middle on C, the end with the wires toward the riser |
| Block (printed) | under the cell's wire end; its 2 wood screws 1" behind C, 1/2" each side of the centre line |
| Stop screws | on the line through C, 1-1/2" each side of the centre line |
| HX711 | under the front edge of the bowl plate, beside the cell's free end (tape or 2 small screws) |
| Riser tips | 5-1/2" from the front tip |
| Stand and electronics box | on the riser: put them on, mark through their ears, screw them down |

| Top view | Side view (cut through the middle) |
|---|---|
| ![Top view](images/base_top_view.png) | ![Side view](images/base_side_view.png) |

## 3. The load cell

![Load cell assembly](images/load_cell_assembly.png)

A bar load cell is held at one end and carries the bowl at the other. In between it bends a tiny amount, and that bend is what it measures.

**Which cell:** the common bar, **80 x 12.7 x 12.7 mm**, with an HX711 board.
A **5 kg** cell is the better choice for a cat: it reads to about ±0.5–1 g (plenty for a 20 g meal) and survives a cat leaning on the bowl.
A 1 kg cell reads finer but can be damaged by about 1.5 kg. Both have the same size and holes.

1. Bolt the printed **block** (`stl/load_cell/cell_block.stl`) under the cell's fixed end (the end with the wires): 2 x M5 x 12 from below.
2. Screw the block onto board A at its marks: the middle of the cell on C, the wires toward the riser.
3. Put the printed **spacer** (`stl/load_cell/cell_spacer.stl`) on the free end, the bowl plate on top: 2 x M4 x 16 flat-head bolts from above, through the plate and the spacer into the cell.
4. Drive the two **stop screws** into the board and turn them until their heads are **1.5 mm under the plate** (a 1.5 mm coin fits the gap). A cat pressing on the bowl then lands on them instead of overloading the cell.
5. Fix the HX711. Cell wires: red E+, black E-, white A-, green A+. Its cable runs along the board, up the riser front and through the groove into the stand, to the junction board.

**Check:** the plate may touch **only** the spacer. Nothing else may touch the cell between its two ends.

![Bowl plate](images/bowl_plate.png)

## 4. The bowl

- About **150 mm across the rim** and **at most 30 mm tall** (a shallow bowl is also kinder to the cat's whiskers).
- A light bowl (plastic or thin steel) leaves more of the load cell's range for food.
- Stick a non-slip rubber pad on the plate so the bowl can't slide.
- If your bowl is taller, make the riser thicker by the same amount, or the rim reaches the slider.

## 5. Numbers and checks

- All sizes live in [`cad/loadcell_mount.scad`](../cad/loadcell_mount.scad): bowl size, load cell holes, wood thickness, riser curve.
- The whole feeder, the electronics box, the wood, the load cell and the bowl were checked together: **31 parts, no overlaps**.
- Bowl rim: 8 mm under the slider's tip. Gap between the bowl's rim and the riser's curve: about 1".
