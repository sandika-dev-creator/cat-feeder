# Electronics

![Wiring diagram](images/wiring.png)

## Parts list

### On the Veroboard
| Part | Qty | Notes |
|---|---|---|
| ESP32 DevKit V1, 30-pin | 1 | on 2 x 15-pin female headers |
| TMC2209 stepper driver (StepStick, e.g. BTT V1.2) | 1 | on 2 x 8-pin female headers, with its heatsink |
| Electrolytic capacitor 100 µF, 35 V | 1 | C1, across 12 V at the driver |
| Stripboard (Veroboard) | 1 | cut to 27 holes x 20 strips (about 69 x 51 mm) |
| Thin solid wire | - | 12 wire links |

### Connected by wire
| Part | Qty | Where it goes |
|---|---|---|
| MP1584 buck converter | 1 | bottom plate of the box. **Set to 5.0 V before connecting.** |
| DS1302 clock module + CR2032 battery | 1 | bottom plate of the box |
| 0.96" OLED, I2C, SSD1306 (4 pins), 27 x 27 mm board | 1 | right side wall of the box, 4 x M3 screws + nuts |
| Momentary push button, 9 mm (mode) | 1 | back panel, must spring back (not latching) |
| Mini rocker switch (power) | 1 | back panel (a rocker is safer than a toggle against curious paws) |
| Panel-mount fuse holder + slow-blow glass fuse 5 x 20 mm, T2A or T2.5A | 1 | back panel |
| DC socket, 5.5 x 2.1 mm, panel mount with nut | 1 | back panel |
| 12 V 2 A wall adapter | 1 | sealed, approved type |
| NEMA 17 stepper motor | 1 | on the motor plate |
| AS5600 magnetic encoder (+ diametric magnet on the auger) | 1 | end cap; its DIR pin joined to GND on the sensor |
| Load cell + HX711 | 1 | HX711 next to the load cell |
| 10-way 5 mm screw terminal on a small piece of stripboard | 1 | the "junction board" inside the stand (see below) |

### Protection: only what is needed
- **Slow-blow fuse (T2A or T2.5A)** in the 12 V line: blows on a short circuit, but not on the motor's start-up surge. Never use a fast (F) fuse here.
- **C1 100 µF** at the TMC2209: smooths the motor's current pulses.
- **No separate 3.3 V regulator is needed.** Everything on 3.3 V draws about 0.3 A at most (ESP32 with Wi-Fi, OLED, AS5600, HX711, clock). The ESP32 board's own regulator handles this with about 0.5 W of heat.

## ESP32 pins

| Function | ESP32 pin |
|---|---|
| Stepper STEP / DIR / EN | 18 / 5 / 23 |
| I2C SCL / SDA (AS5600 + OLED share the bus) | 17 / 16 |
| HX711 DT / SCK | 4 / 15 |
| DS1302 CLK / DAT / RST | 32 / 33 / 25 |
| Mode button (to GND, use the internal pull-up) | 13 |

**Do not use 12, 14, 26, 27, 34, 35** in the firmware: they are tied to GND, 3.3 V or the I2C lines on the board.
The TMC2209 runs in standalone STEP/DIR mode at **1/8 microstepping** (MS1 = MS2 = GND).

## The Veroboard

Holes are named **strip letter + column number**, e.g. `D4`. Strips run left to right. Column 1 (left) faces the box's back panel; column 27 (right) reaches into the stand.

| Component side | Copper side (mirrored) |
|---|---|
| ![Component side](images/veroboard_component_side.png) | ![Copper side](images/veroboard_copper_side.png) |

- **Left end (column 1):** things on the back panel and the clock: 12 V in, DS1302, OLED, mode button.
- **Right end (column 27):** buck converter, motor, AS5600, HX711 (the last three through the junction board).
- **No mounting holes.** An M3 hole would cut into the neighbouring 12 V strip. The tray in the box is a plain flat plate: fix the board on it with double-sided foam tape.
- Outside wires are **soldered straight into the holes** (2.54 mm screw terminals were not available). Put a cable tie or hot glue near each end of the board for strain relief.

### Soldering, step by step

| Step | Picture |
|---|---|
| 1. Cut the board to 27 x 20 and mark strip A and column 1 on **both** sides | ![Step 1](images/soldering/STEP1_cut_and_mark.png) |
| 2. Cut the copper at 25 places (copper side, mirrored). Twist a 3 mm drill bit by hand; check each cut with a meter. | ![Step 2](images/soldering/STEP2_cuts_copper_side.png) |
| 3. Solder the 12 wire links. Keep them flat: the ESP32 sits above some of them. | ![Step 3](images/soldering/STEP3_links.png) |
| 4. Female headers for the ESP32 and the TMC2209, and C1 (+ leg in B23) | ![Step 4](images/soldering/STEP4_headers_and_C1.png) |
| 5. Safety check before any power: no beep between 12 V, 5 V, 3.3 V and GND | ![Step 5](images/soldering/STEP5_safety_check.png) |
| 6. Solder the outside wires. O27 and Q27 stay empty. | ![Step 6](images/soldering/STEP6_outside_wires.png) |
| 7. Power up one part at a time and measure | ![Step 7](images/soldering/STEP7_power_up.png) |

### First power-up
1. Buck set to 5.0 V, **no modules plugged in**. Switch on and check: D22 = 12 V, R4 = 5 V.
2. Switch off and plug in the ESP32 (USB towards strip T). Check: R14 = 3.3 V.
3. Switch off and plug in the TMC2209: **EN pin in D16, VM pin in D22**. A driver plugged in backwards burns instantly. Set Vref low before the first motor run.

## Junction board (inside the stand)

The motor, AS5600 and HX711 cables run through holes in the printed parts. A small screw-terminal board inside the stand lets the head and stand come apart without pulling plugs through those holes.

| Screws | Signals |
|---|---|
| 4 | Motor A2, A1, B1, B2 (coil pairs: A2 + A1, B1 + B2) |
| 2 | 3V3 and GND, shared by the AS5600 and the HX711 |
| 2 | AS5600 SCL, SDA |
| 2 | HX711 DT, SCK |

Feeder-side wires are soldered to the strips; the wires to the main board go into the screws. With 5 mm terminals each screw uses every second strip, so 10 screws need about 20 strips (51 x 10 mm). No cuts are needed.

## Before the first run
- Check the DC socket polarity with a meter.
- Set the TMC2209 Vref low, then raise it until the motor turns reliably.
- **Never plug or unplug the motor with the power on.**
