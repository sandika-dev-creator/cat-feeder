# Printing guide

Every STL in [`stl/`](../stl) is **already in print orientation**: do not rotate, scale or "repair" it.
All parts are designed to print with **no supports**, except where the table says otherwise.

## Settings for all parts

- 0.2 mm layers, 100 % scale, 3 top and 3 bottom layers
- Infill 20 % (the tank: 100 %)
- Wall count **exactly** as in the table. Thin walls are sized to a whole number of 0.4 mm lines, so don't let the slicer thicken or thin them.
- Keep every 3.0 mm screw hole as it is (M3 screws)
- No "elephant foot" on the first layer: it matters most on the barrel flange and the auger hub

## Feeder body (`stl/feeder/`)

| File | Size (mm) | Material / colour | Walls | Lies on the bed | Supports |
|---|---|---|---|---|---|
| `head.stl` | 172 x 102 x 72 | PLA black | 4 (1.6 mm roof) | roof on the bed | only if the preview shows small spots at the 45° edges |
| `stand.stl` | 94 x 118 x 75 | PLA black | 4 (1.6 mm) | deck on the bed | none (two small bridges) |
| `tank.stl` | 150 x 102 x 126 | PLA | 4 (1.6 mm), **100 % infill** | neck down | yes, only under the flat flange |
| `lid.stl` | 150 x 102 x 7 | PLA | 4 (1.6 mm plate) | plate on the bed, ring and ribs up | none |
| `tank_extender.stl` | 150 x 102 x 44 | PLA | 4 (1.6 mm) | top rim on the bed, plug ring up | none |
| `front_cap.stl` | 64 x 102 x 7 | PLA black | 2 (1.0 mm panel, solid) | outer face on the bed | tiny, only if the preview needs it |
| `floor_plate.stl` | 107 x 102 x 8 | PLA skin colour | 5 (2.0 mm) | as in the file | none |
| `slider.stl` | 64 x 41 x 28 | PLA skin colour | 5 (2.0 mm) | as in the file | none (45° underside) |
| `patch.stl` | 74 x 66 x 1 | PLA green | solid | flat | none |
| `motor_tray.stl` | 40 x 44 x 11 | PLA black | 2 | floor down | none |
| `motor_posts.stl` (2 posts) | 8 x 38 x 17 | PLA skin colour | 2 | upright | none |

## Auger module (`stl/auger_module/`)

| File | Size (mm) | Walls | Lies on the bed | Supports |
|---|---|---|---|---|
| `auger.stl` | 44 x 44 x 154 | 3 | standing, wide hub on the bed | none |
| `barrel.stl` | 71 x 65 x 161 | 2 | round flange on the bed | none |
| `motor_plate.stl` | 63 x 63 x 6 | 2 | flat | none |
| `end_cap.stl` | 49 x 65 x 6 | 2 | flat side on the bed | none |

Print the auger and the barrel **upright, exactly as in the file**, so the tube and the auger come out round. Remove all strings and blobs from inside the tube and from the auger blades.

## Electronics box (`stl/electronics_box/`)

| File | Size (mm) | Walls | Lies on the bed | Supports |
|---|---|---|---|---|
| `box.stl` | 61 x 78 x 71 | 4 (1.6 mm) | top on the bed (upside down) | none |
| `back_panel_with_tray.stl` | 71 x 62 x 89 | 2 mm panel, 2 mm tray | outer face on the bed, tray standing up | none |
| `bottom_plate.stl` | 59 x 58 x 10 | solid | flat | none |

The back panel's holes fit these parts (tronic.lk codes): fuse holder PR0005, mini rocker BU0028, 9 mm button BU0134, DC socket CN0033. The OLED (DM0029, 27 x 27 mm) fits the window and 4 M3 holes in the box's right side wall. If your parts differ, change the numbers at the top of `cad/elec_box.scad` first.

## Food safety

PLA and PETG are fine for **dry** kibble. Wash the tank in lukewarm soapy water and let it dry fully before use. Never use the feeder for wet food.
