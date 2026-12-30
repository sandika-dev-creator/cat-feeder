<div align="center">

<img src="docs/images/rezukhie_labs_logo.png" width="300" alt="Rezukhie Labs">

# Rezukhie's Cat Feeder

**A DIY automatic cat feeder with a 3D-printed auger, optional weighing, jam detection and a phone dashboard.**
Built around an ESP32, a NEMA 17 stepper and an A4988 driver. Designed in OpenSCAD, printed by a print service, and assembled with simple tools.

**[Open the live dashboard](https://rezukhie-feeder.rezukhielabs.workers.dev/) · [Explore the modes](#modes-and-dashboard) · [Set up your own feeder](firmware/online/README.md)**

![ESP32](https://img.shields.io/badge/ESP32-Arduino-00979D?logo=arduino&logoColor=white)
![OpenSCAD](https://img.shields.io/badge/CAD-OpenSCAD-F9D72C)
![3D printed](https://img.shields.io/badge/parts-3D%20printed%20PLA-orange)
![Status](https://img.shields.io/badge/status-building-yellow)
![License](https://img.shields.io/badge/license-MIT-blue)

<a href="https://sandika-dev-creator.github.io/cat-feeder/3d/"><img src="docs/images/feeder_on_wooden_base_top.png" width="620" alt="The cat feeder on its wooden base. Click for the interactive 3D view"></a>

**[Open the 3D view](https://sandika-dev-creator.github.io/cat-feeder/3d/)** (or click the picture): drag to turn it, scroll to zoom, use the *Explode* slider to take it apart, untick parts to hide them.

</div>

---

## Contents

- [What it does](#what-it-does)
- [Gallery](#gallery)
- [How it works](#how-it-works)
- [Modes and dashboard](#modes-and-dashboard)
- [Build it](#build-it)
- [What you need](#what-you-need)
- [Electronics](#electronics)
- [Wooden base and load cell](#wooden-base-and-load-cell)
- [Firmware](#firmware)
- [Repository layout](#repository-layout)
- [Changing the design](#changing-the-design)
- [Project status](#project-status)
- [Safety](#safety)
- [License](#license)

---

## What it does

| | |
|---|---|
| **Feeds on a schedule** | Up to 6 meals a day, each with its own time and amount |
| **Portion control** | Estimates portions by auger turns by default. Enable and calibrate the HX711 load cell for weighed portions. |
| **Frees jams by itself** | A magnetic angle sensor on the auger notices when it stops turning; the feeder backs off and retries slowly |
| **Warns you** | Jammed auger, empty tank, bowl lifted off, meal skipped because the bowl was still full |
| **Tracks eating** | With the scale enabled, estimates how much food left the bowl between meals. |
| **Manual feeding** | Select Manual feeding and hold the button for one forward turn. |
| **Offline and Online** | The ESP32 keeps the schedule locally, even if the network drops. |
| **Keeps time without internet** | A DS3231 clock with a coin cell; set from the internet or your phone |
| **Survives power cuts** | Settings and today's total are kept; a meal is never given twice |
| **Holds about 1.5 litres** | 1 litre tank + a 40 mm extender |

## Gallery

| Front | Back, with the electronics box |
|---|---|
| ![Front](docs/images/feeder_front_view.png) | ![Back](docs/images/feeder_on_wooden_base_back.png) |

| Inside: the auger in its barrel | Electronics box | Tank extender and lid |
|---|---|---|
| ![Cut-away](docs/images/feeder_cutaway.png) | ![Electronics box](docs/images/electronics_box.png) | ![Tank extender and lid](docs/images/tank_extender_and_lid.png) |

## How it works

1. Kibble waits in the **tank** on top.
2. It falls into the **barrel**, where a printed **auger** (a screw) turns slowly.
3. The auger moves in pulses: **1 turn forward, 1/4 turn back**. The step back loosens kibble that tries to pack.
4. The food drops down the **slider** (a chute) into the **bowl**.
5. The **load cell** under the bowl weighs it. When the portion has arrived, the auger stops.
6. The **AS5600** sensor reads a magnet on the end of the auger. If the auger falls 40° behind the motor, something is stuck:
   the feeder turns back half a turn and tries again slowly (a stepper is strongest at low speed). After 3 tries it raises a **jam alarm**.
7. If the auger turned freely but almost nothing arrived, the **tank is empty**.
8. Every weighed meal teaches the feeder how many grams one turn gives, so it still feeds accurately if the scale is switched off.

```mermaid
flowchart LR
  A[Meal time] --> B{Daily limit OK?<br/>Bowl on the plate?<br/>Bowl not still full?}
  B -- no --> S[Skip and log it]
  B -- yes --> P[Pulse: 1 turn forward,<br/>1/4 turn back]
  P --> J{Auger stuck?}
  J -- yes --> R[Back 1/2 turn,<br/>retry slowly, 3 x]
  R -- still stuck --> AL[Jam alarm]
  R -- freed --> W
  J -- no --> W{Enough food<br/>in the bowl?}
  W -- no --> P
  W -- yes --> D[Weigh, log,<br/>learn grams per turn]
```

## Modes and dashboard

**[Open Rezukhie’s feeder](https://rezukhie-feeder.rezukhielabs.workers.dev/)** · [Pair a device or deploy your own site](firmware/online/README.md)

The ESP32 runs the meal schedule. The website lets you check the bowl, adjust portions and review meals from your phone. The hosted dashboard requires a password. [See the sign-in screen](docs/images/Dashboard_login.png) or open [the demo](firmware/web/index.html) from a downloaded copy of this repository.

### Dashboard preview

These screenshots use sample data. Select an image to enlarge it.

| Home | Schedule |
|:---:|:---:|
| [<img src="docs/images/Dashboard_home.png" width="275" alt="Home showing the next meal and daily total">](docs/images/Dashboard_home.png) | [<img src="docs/images/Dashboard_schedule.png" width="275" alt="Six daily meal slots">](docs/images/Dashboard_schedule.png) |
| Check the next meal or give a portion. | Set times, portions and enabled meals. |
| **History** | **Settings** |
| [<img src="docs/images/Dashboard_history.png" width="275" alt="Feeding diary with Clear history">](docs/images/Dashboard_history.png) | [<img src="docs/images/Dashboard_settings.png" width="275" alt="Schedule and power controls">](docs/images/Dashboard_settings.png) |
| Review events and clear the diary. | Use the bottom tab for feeding and power options. |

### Using the OLED

Tap to open the menu or move the highlight. Hold for half a second to select. **Back** returns one level. The home screen kitten blinks and moves its tail. Falling kibble marks an active feed, and a heart marks a completed manual turn.

| Selection | What happens |
|---|---|
| **Offline → Automatic feeding** | First option under Offline. Resumes the saved schedule and returns home. |
| **Offline → Manual feeding** | Runs the auger forward one turn, then stops. |
| **Offline → Wi-Fi control** | Shows the CatFeeder hotspot name and password. Connect and open [192.168.4.1](http://192.168.4.1) for setup, calibration and wireless updates. |
| **Online** | Joins a saved 2.4 GHz router or phone hotspot. A paired feeder can receive remote commands and report its status. |

### What happens if Wi-Fi drops?

The DS3231 keeps local time. Enabled meals continue in either mode with a valid clock. **Settings → Run saved meals** pauses or resumes the schedule. Online tries for 15 seconds, then rests for five minutes by default. Select Online again to retry immediately. Adjust the delay and sleep options under **Settings → Power saving**.

### Feeding history

**History → Clear history** asks for confirmation before removing the event log, feeding diary and last completed feed. It preserves the daily total, duplicate-meal protection and saved meals. The button requires the matching ESP32 update. New events appear as they happen.

## Build it

| Step | What | Guide |
|---|---|---|
| 1 | Print the parts (all in print orientation, almost no supports) | [docs/PRINTING.md](docs/PRINTING.md) |
| 2 | Build the Veroboard and the junction board | [docs/ELECTRONICS.md](docs/ELECTRONICS.md) |
| 3 | Make the wooden base (sizes in inches) and fit the load cell | [docs/WOODEN_BASE.md](docs/WOODEN_BASE.md) |
| 4 | Put it all together | [docs/ASSEMBLY.md](docs/ASSEMBLY.md) |
| 5 | Test every part, flash the firmware, calibrate the scale | [firmware/GUIDE.md](firmware/GUIDE.md) |

## What you need

**Printed** (PLA, about 0.2 mm layers): head, stand, tank, tank extender, lid, front cap, floor plate, slider, patch, motor tray and posts,
auger, barrel, motor plate, end cap, electronics box (box, back panel, bottom plate), load cell block and spacer.
Sizes, walls and weights: [docs/PRINTING.md](docs/PRINTING.md).

**Electronics**

| Part | Notes |
|---|---|
| ESP32 DevKit, 30 pin | the brain |
| A4988 driver | 1/4 microstepping, 12.70 mm between the Veroboard header rows (columns 17 and 22) |
| NEMA 17 stepper | turns the auger |
| AS5600 + diametric magnet | the auger's real angle (jam detection) |
| Bar load cell 80 x 12.7 mm (5 kg recommended) + HX711 | weighs the bowl |
| DS3231 clock module + CR2032 | time without internet |
| MP1584 buck converter | 12 V to 5 V (set to 5.0 V first) |
| 0.96" OLED, SSD1306, I2C | status screen |
| Mini rocker switch, 9 mm push button | power and mode |
| Panel fuse holder + T2A / T2.5A slow-blow glass fuse | protects the 12 V line |
| DC socket 5.5 x 2.1 mm, panel mount | power in |
| 12 V 2 A adapter | sealed, approved type |
| Stripboard, 100 µF 35 V capacitor, female headers, 5 two-way 5 mm screw terminals | the two boards |

Full list with where each part goes: [docs/ELECTRONICS.md](docs/ELECTRONICS.md). Screws: [docs/ASSEMBLY.md](docs/ASSEMBLY.md).

**Wood:** 3/4" board (one 14" x 6-3/4" piece and two riser pieces) and a 5" disc of 1/4" plywood. See [docs/WOODEN_BASE.md](docs/WOODEN_BASE.md).

## Electronics

![Wiring diagram](docs/images/wiring.png)

The electronics sit on a **stripboard (Veroboard), 27 x 20 holes**, on a flat tray inside a small printed box behind the stand.
Take the back panel off and the board slides out with it. The motor, angle sensor and load cell connect through a small **junction board** inside the stand,
so the head and stand can come apart without unsoldering anything.

| Main board, component side | Main board, copper side (cuts) |
|---|---|
| ![Veroboard component side](docs/images/veroboard_component_side.png) | ![Veroboard copper side](docs/images/veroboard_copper_side.png) |

| Junction board, component side | Junction board, copper side |
|---|---|
| ![Junction board component side](docs/images/junction_board_component_side.png) | ![Junction board copper side](docs/images/junction_board_copper_side.png) |

Step-by-step soldering pictures, the ESP32 pins and the first power-up: [docs/ELECTRONICS.md](docs/ELECTRONICS.md).

## Wooden base and load cell

The stand and the box sit on a raised riser whose front curves around the bowl. The bowl sits 1-1/2" lower on a load cell, so its rim stays just under the slider.

| Cutting list | Where everything goes |
|---|---|
| ![Wood cut list](docs/images/wood_cut_list.png) | ![Marking the board](docs/images/wood_marking.png) |

| How the load cell goes together |
|---|
| ![Load cell assembly](docs/images/load_cell_assembly.png) |

All sizes and steps: [docs/WOODEN_BASE.md](docs/WOODEN_BASE.md).

## Firmware

[`firmware/cat_feeder_v2`](firmware/cat_feeder_v2) is the feeder program for the ESP32 (Arduino IDE). [`firmware/hardware_test_v2`](firmware/hardware_test_v2) tests every part on its own first.

Use **ESP32 Dev Module** with **U8g2** for the SH1106 OLED. Install the HX711 library by Bogdan Necula if enabling the scale. For OTA uploads keep the partition scheme already installed on the board.

Change the default hotspot password before regular use. Set a separate private OTA password for your own build. Keep Wi-Fi credentials and pairing keys out of Git.

[Installation, calibration and troubleshooting](firmware/GUIDE.md) · [Dashboard and relay setup](firmware/online/README.md)

## Repository layout

```
cad/                     OpenSCAD source (change the numbers here, then export STL)
  revised/               the current feeder design (head, stand, tank ...)
  baseline/              the previous version, kept for comparison checks
  roof_revision.scad     exports the head, front cap, floor plate and slider
  elec_box.scad          electronics box, back panel with board tray, bottom plate
  lid_and_extender.scad  1.6 mm lid and 40 mm tank extender
  loadcell_mount.scad    load cell block and spacer, plus the wooden base (for checks)
stl/                     print-ready files, already in print orientation
  feeder/  auger_module/  electronics_box/  load_cell/
firmware/
  cat_feeder_v2/         the feeder program
  hardware_test_v2/      test sketch for every part
  online/                Cloudflare Worker, relay and tests
  pack-dashboard.mjs     compresses the dashboard for OTA builds
  web/index.html         the phone page's source (opens in demo mode from disk)
  GUIDE.md               the complete firmware guide
docs/                    PRINTING, ELECTRONICS, WOODEN_BASE, ASSEMBLY, and all pictures
  3d/index.html          the interactive 3D view (published with GitHub Pages)
```

## Changing the design

1. Install [OpenSCAD](https://openscad.org/).
2. Open `cad/revised/feeder_grinder9.scad`. Every size is a named number near the top of the file.
3. Export print files by setting `output` and using **File > Export > STL**:
   - `cad/roof_revision.scad`: `head_print`, `cap_print`, `floor_print`, `slider_print`
   - `cad/elec_box.scad`: `box_print`, `panel_print`, `plate_print`
   - `cad/lid_and_extender.scad`: `lid_print`, `ext_print`
   - `cad/loadcell_mount.scad`: `block_print`, `spacer_print`

All screw holes are 3.0 mm for M3 screws (load cell bolts: M4 and M5).

## Project status

- [x] Auger module printed and tested
- [x] Feeder body: longer head with room for the AS5600, 1.6 mm roof, 2.0 mm floor plate and slider
- [x] Electronics box with fuse holder, power rocker, mode button and DC socket; OLED in the side wall
- [x] Main Veroboard and junction board layouts (every connection checked, no shorts)
- [x] 1.6 mm lid and 40 mm tank extender, checked against the printed tank
- [x] Two-level wooden base with a curved riser, and the load cell mount
- [x] Whole assembly clash-checked: 31 parts, no overlaps; the back panel and board slide out freely
- [x] Firmware v2, hardware test sketch and phone page
- [ ] First run of firmware v2 on the real feeder
- [ ] Photos of the finished feeder

## Safety

- Use a sealed, approved 12 V adapter. Mains voltage never enters the feeder.
- A slow-blow 5 x 20 mm glass fuse (T2A or T2.5A) protects the 12 V line. Never use a fast (F) fuse.
- Never plug or unplug the motor while the power is on: it destroys the driver.
- Dry kibble only. Wash the tank before first use.
- Check the feeder every day anyway: no machine replaces looking at your cat.

## License

[MIT](LICENSE): you may use, copy, change and share the code, the CAD files and the drawings, also in your own builds, as long as you keep the copyright notice. There is no warranty: you build and use the feeder at your own risk.

---

<div align="center">

<img src="docs/images/rezukhie_labs_logo.png" width="160" alt="Rezukhie Labs">

Made by **Sandika Methyuga** ([sandika-dev-creator](https://github.com/sandika-dev-creator)) at **Rezukhie Labs**.

</div>
