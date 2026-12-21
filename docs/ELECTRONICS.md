# Electronics

![Wiring diagram](images/wiring.png)

## Parts list

### On the Veroboard
| Part | Qty | Notes |
|---|---|---|
| ESP32 DevKit V1, 30-pin | 1 | on 2 x 15-pin female headers |
| A4988 stepper driver (StepStick) | 1 | on 2 x 8-pin female headers, with its heatsink |
| Electrolytic capacitor 100 µF, 35 V | 1 | C1, across 12 V at the driver |
| Stripboard (Veroboard) | 1 | cut to 27 holes x 20 strips (about 69 x 51 mm) |
| Thin insulated solid wire (0.5 mm, e.g. from network cable) | - | 9 wire links |

### Connected by wire
| Part | Qty | Where it goes |
|---|---|---|
| MP1584 buck converter | 1 | bottom plate of the box. **Set to 5.0 V before connecting.** |
| DS3231 clock module (pins 32K, SQW, SCL, SDA, VCC, GND) + CR2032 battery | 1 | bottom plate of the box |
| 0.96" OLED, I2C, SSD1306 (4 pins), 27 x 27 mm board | 1 | right side wall of the box, 4 x M3 screws + nuts |
| Momentary push button, 9 mm (mode) | 1 | back panel, must spring back (not latching) |
| Mini rocker switch (power) | 1 | back panel (a rocker is safer than a toggle against curious paws) |
| Panel-mount fuse holder + slow-blow glass fuse 5 x 20 mm, T2A or T2.5A | 1 | back panel |
| DC socket, 5.5 x 2.1 mm, panel mount with nut | 1 | back panel |
| 12 V 2 A wall adapter | 1 | sealed, approved type |
| NEMA 17 stepper motor | 1 | on the motor plate |
| AS5600 magnetic encoder (+ diametric magnet on the auger) | 1 | end cap; its DIR pin joined to GND on the sensor |
| Bar load cell 80 x 12.7 x 12.7 mm (5 kg recommended, 1 kg works) + HX711 | 1 | under the bowl; HX711 under the bowl plate's front edge ([WOODEN_BASE.md](WOODEN_BASE.md)) |
| 5 x two-way 5 mm (5.08) screw terminals + stripboard 10 x 19 holes | 1 | the "junction board" inside the stand (see below) |

### Protection: only what is needed
- **Slow-blow fuse (T2A or T2.5A)** in the 12 V line: blows on a short circuit, but not on the motor's start-up surge. Never use a fast (F) fuse here.
- **C1 100 µF** at the A4988: smooths the motor's current pulses.
- **No separate 3.3 V regulator is needed.** Everything on 3.3 V draws about 0.3 A at most (ESP32 with Wi-Fi, OLED, AS5600, HX711, clock). The ESP32 board's own regulator handles this with about 0.5 W of heat.

## ESP32 pins

| Function | ESP32 pin |
|---|---|
| Stepper STEP / DIR / EN | 18 / 5 / 23 |
| I2C SCL / SDA (AS5600, OLED and DS3231 clock share the bus) | 17 / 16 |
| HX711 DT / SCK | 4 / 15 |
| DS3231 clock | on the I2C bus (address 0x68), no pins of its own. 32K and SQW are not connected |
| Mode button (to GND, use the internal pull-up) | 13 |

**Do not use 26 or 27** in the firmware: they sit on the I2C strips on the board.
The A4988 runs at **1/4 microstepping**: MS1 = GND, MS2 = 3.3 V (link F18-R18), MS3 left open (the chip pulls it low). RESET and SLEEP are joined by H16–I16. This layout uses an A4988 module with 12.70 mm between the header rows. See the firmware guide for the TMC2209 wiring if you have one with the same header spacing.

## The Veroboard

Holes are named **strip letter + column number**, e.g. `D4`. Strips run left to right. Column 1 (left) faces the box's back panel. Column 27 (right) reaches into the stand.

Fit the A4988 headers at **D17–K17** and **D22–K22**. The rows are five hole spacings apart (12.70 mm), with four empty columns between them. If you wired the earlier columns 17 and 22 layout, move the two links below. Keep H16–I16 for RESET and SLEEP. The same 24 copper cuts apply.

| Previous link | Link for columns 17 and 22 |
|---|---|
| B22–D22 | B21–D21 |
| K22–Q22 | K21–Q21 |

| Component side | Copper side (mirrored) |
|---|---|
| ![Component side](images/veroboard_component_side.png) | ![Copper side](images/veroboard_copper_side.png) |

- **Left end (column 1):** things on the back panel and the clock: 12 V in, OLED, DS3231 clock, mode button. The clock's wires sit right beside the OLED's on the same strips (SCL, SDA, GND, 3.3 V), so they need no wire links. Strip S is the 3.3 V strip for both.
- **Right end (column 27):** buck converter, motor, AS5600, HX711 (the last three through the junction board).
- **No mounting holes.** An M3 hole would cut into the neighbouring 12 V strip. The tray in the box is a plain flat plate: fix the board on it with double-sided foam tape.
- Outside wires are **soldered straight into the holes** (2.54 mm screw terminals were not available). Put a cable tie or hot glue near each end of the board for strain relief.

### Soldering, step by step

| Step | Picture |
|---|---|
| 1. Cut the board to 27 x 20 and mark strip A and column 1 on **both** sides | ![Step 1](images/soldering/STEP1_cut_and_mark.png) |
| 2. Cut the copper at 24 places (copper side, mirrored). Twist a 3 mm drill bit by hand; check each cut with a meter. | ![Step 2](images/soldering/STEP2_cuts_copper_side.png) |
| 3. Solder the 9 wire links (all straight, no diagonals). Keep them flat: the ESP32 sits above some of them. | ![Step 3](images/soldering/STEP3_links.png) |
| 4. Female headers for the ESP32 and A4988 (columns 17 and 22), and C1 (+ B23, − C23) | ![Step 4](images/soldering/STEP4_headers_and_C1.png) |
| 5. Safety check before any power: no sustained continuity between supply rails or between D17 and D22 | ![Step 5](images/soldering/STEP5_safety_check.png) |
| 6. Solder the outside wires. The HX711 has only DT and SCK here: its 3.3 V and GND come from the AS5600 pair at the junction board. | ![Step 6](images/soldering/STEP6_outside_wires.png) |
| 7. Power up one part at a time and measure | ![Step 7](images/soldering/STEP7_power_up.png) |

### First power-up
1. Buck set to 5.0 V, **no modules plugged in**. Switch on and check: D22 = 12 V and R4 = 5 V, measured against GND at Q4.
2. Switch off and plug in the ESP32 (USB towards strip T). Check: R14 = 3.3 V.
3. Switch off and plug in the A4988: **ENABLE pin in D17, VMOT pin in D22**. A driver plugged in backwards burns instantly. Set Vref low before the first motor run.

## Junction board (inside the stand)

The motor, AS5600 and HX711 cables run through holes in the printed parts. A small screw-terminal board inside the stand lets the head and the stand come apart without pulling plugs through those holes.

| Component side | Copper side (turned over) |
|---|---|
| ![Junction board, component side](images/junction_board_component_side.png) | ![Junction board, copper side](images/junction_board_copper_side.png) |

- **Board:** stripboard, 10 holes x 19 strips (about 25 x 48 mm).
- **No strip cuts at all:** each of the 10 signals has its own strip (strips 1, 3, 5 ... 19), and the strips between stay empty.
- **Screw terminals:** 5 two-way 5 mm blocks in a column, pins in hole 2, screws facing the left. The wires from the main board go into the screws.
- **Feeder wires:** soldered on the same strip at hole 8. 3V3 and GND are shared: the AS5600 at hole 7 and the HX711 at hole 9 on the same strip.
- Strip order: motor A2, A1, B1, B2, 3V3, GND, SCL, SDA, DT, SCK (coil pairs: A2 + A1, B1 + B2).
- Check with a meter that no strip touches its neighbour, then glue the board inside the stand, under the wire hole.

## Before the first run
- Check the DC socket polarity with a meter.
- Set the A4988 Vref low (see the firmware guide for your board's resistor code), then raise it until the motor turns reliably.
- **Never plug or unplug the motor with the power on.**
