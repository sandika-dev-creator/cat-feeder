# Cat Feeder

A DIY automatic cat feeder built around a 3D-printed auger (screw conveyor) driven by a NEMA 17 stepper motor and an ESP32.
It feeds dry kibble on a schedule, can weigh the food in the bowl, and is designed to be printed by a print service and built with simple tools.

![Cat feeder, front view](docs/images/feeder_front.png)

| Side view | Cut-away: the auger inside the barrel |
|---|---|
| ![Side view](docs/images/feeder_side.png) | ![Cut-away](docs/images/feeder_cutaway.png) |

---

## On its wooden base

The feeder stands on a two-level wooden base. The bowl sits 1-1/2" lower, on a load cell, so it can weigh every meal.

| Front | Back (electronics box) |
|---|---|
| ![On the wooden base, front](docs/images/feeder_on_wooden_base_front.png) | ![On the wooden base, back](docs/images/feeder_on_wooden_base_back.png) |

| Base, top view (inches) | Base, side view |
|---|---|
| ![Wooden base top view](docs/images/base_top_view.png) | ![Wooden base side view](docs/images/base_side_view.png) |

Sizes, cutting list and the load cell steps: [docs/WOODEN_BASE.md](docs/WOODEN_BASE.md).

## How it works

1. Kibble sits in the **tank** on top (about 1 litre, or about 1.5 litres with the 40 mm **tank extender**).
2. It falls into the **barrel**, where a printed **auger** turns slowly.
3. Each turn pushes a small, repeatable amount of food forward. It turns 1 turn forward, then 1/4 turn back, which frees stuck kibble.
4. The food drops through the **slider** (a chute) into the **bowl**.
5. An **AS5600 magnetic sensor** on the end cap measures how far the auger really turned.
6. A **load cell + HX711** weighs the bowl, so the feeder knows how much food actually came out.
7. A **DS1302 clock** keeps time without Wi-Fi. Wi-Fi is only switched on with the **mode button**, which keeps the ESP32 cool.
8. A small **OLED** in the side of the electronics box shows the status.

## Main parts

| Part | What it does |
|---|---|
| ESP32 DevKit (30-pin) | The brain: schedule, motor control, sensors, Wi-Fi |
| TMC2209 stepper driver | Drives the NEMA 17 quietly (1/8 microstepping, STEP/DIR mode) |
| NEMA 17 stepper motor | Turns the auger |
| AS5600 magnetic encoder | Measures the auger's real rotation |
| Load cell + HX711 | Weighs the food in the bowl |
| DS1302 clock module | Keeps the time without the internet |
| MP1584 buck converter | 12 V to 5 V for the ESP32 |
| 0.96" OLED (SSD1306, I2C) | Status display in the side of the electronics box |
| 12 V 2 A wall adapter | Power |

The full parts list is in [docs/ELECTRONICS.md](docs/ELECTRONICS.md).

## Repository layout

```
cad/                  OpenSCAD source (edit numbers here, then export STL)
  revised/            the current feeder design (head, stand, tank, ...)
  baseline/           the previous version, used only for comparison checks
  roof_revision.scad  exports the head, front cap, floor plate and slider
  lid_and_extender.scad  the 1.6 mm lid and the 40 mm tank extender
  loadcell_mount.scad the load cell block and spacer, and the wooden base (for checks)
  elec_box.scad       the electronics box, back panel + board tray, bottom plate
stl/                  print-ready files (already in print orientation)
  feeder/             head, stand, tank, tank extender, lid, front cap, floor plate, slider, patch, motor tray + posts
  auger_module/       auger, barrel, motor plate, end cap
  electronics_box/    box, back panel with board tray, bottom plate
  load_cell/          block and spacer for the bar load cell
firmware/             ESP32 Arduino sketches
docs/                 guides and pictures
```

## Guides

| Guide | What is in it |
|---|---|
| [docs/PRINTING.md](docs/PRINTING.md) | Every part: material, colour, walls, infill, supports, weight |
| [docs/ELECTRONICS.md](docs/ELECTRONICS.md) | Parts list, wiring diagram, ESP32 pins, Veroboard layout, soldering steps, power-up |
| [docs/ASSEMBLY.md](docs/ASSEMBLY.md) | Screws and the order to put everything together |
| [docs/WOODEN_BASE.md](docs/WOODEN_BASE.md) | The two-level wooden base (sizes in inches) and how the load cell goes together |
| [firmware/GUIDE.md](firmware/GUIDE.md) | The full firmware guide: install, test, calibrate, daily use, how the logic works, web API, troubleshooting |
| [firmware/README.md](firmware/README.md) | Which sketch does what |

## Electronics at a glance

![Wiring diagram](docs/images/wiring.png)

The electronics live on a **Veroboard (stripboard), 27 x 20 holes**. It lies on a flat tray in a small printed box behind the stand. Pull the back panel off and the board slides out with it.

| Electronics box | Tank extender and lid |
|---|---|
| ![Electronics box](docs/images/electronics_box.png) | ![Tank extender and lid](docs/images/tank_extender_and_lid.png) |

| Component side | Copper side (cuts) |
|---|---|
| ![Veroboard component side](docs/images/veroboard_component_side.png) | ![Veroboard copper side](docs/images/veroboard_copper_side.png) |

## The web page

Press the feeder's button once and open **http://catfeeder.local** (or the IP address on the OLED). Without home Wi-Fi the feeder makes its own hotspot, **CatFeeder**.

<img src="docs/images/web_page.png" width="320" alt="The feeder's web page">

Feed now, meal times, the bowl's weight, today's total, a diary of meals, scale calibration, an auger test and the Wi-Fi settings. The page works without the internet.

## Editing the design

1. Install [OpenSCAD](https://openscad.org/).
2. Open `cad/revised/feeder_grinder9.scad` to see and change the feeder. Every size is a named number near the top of the file.
3. Export the print files:
   - `cad/roof_revision.scad` with `output = "head_print"` (or `cap_print`, `floor_print`, `slider_print`)
   - `cad/elec_box.scad` with `output = "box_print"` (or `panel_print`, `plate_print`)
   - `cad/lid_and_extender.scad` with `output = "lid_print"` (or `ext_print`)
   - Then **File > Export > STL**.

All screw holes are 3.0 mm, for M3 screws.

## Project status

- [x] Auger module (auger, barrel, motor plate, end cap) printed and tested
- [x] Feeder body: head 13 mm longer with room for the AS5600, 1.6 mm roof, 2.0 mm floor plate and slider
- [x] Electronics box design, clash-checked against every part
- [x] Veroboard layout (checked: every connection correct, no shorts)
- [x] Electronics box: fuse holder, power rocker, mode button and DC socket on the back panel, OLED in the right side wall
- [x] 1.6 mm lid and 40 mm tank extender (+0.5 litre), checked against the printed tank
- [x] Whole assembly clash-checked: 24 parts, no overlaps; the back panel and board slide out freely
- [x] Firmware v2 for the new board: weighed portions, jam detection and release with the AS5600, DS1302 clock, OLED, mode button with Wi-Fi on demand, web page ([firmware/GUIDE.md](firmware/GUIDE.md))
- [ ] First run of firmware v2 on the real feeder
- [x] Two-level wooden base and load cell mount under the bowl, clash-checked with the whole feeder

## Safety

- Use a sealed, approved 12 V adapter. Mains voltage never enters the feeder.
- A slow-blow 5 x 20 mm fuse (T2A or T2.5A) protects the 12 V line.
- Never plug or unplug the motor while the power is on (it destroys the driver).
- Use dry kibble only, and wash the tank before first use.
