# Cat feeder firmware v2: complete guide

This guide is for **you when you build it** and for **anyone (or any AI agent) who changes the code later**.
Read it from the top the first time. Each part says *what*, *why* and *how*.

- Sketch: [`cat_feeder_v2/`](cat_feeder_v2) (the feeder program)
- Test sketch: [`hardware_test_v2/`](hardware_test_v2) (tests every part, one by one)
- Hardware: Veroboard v8, see [`../docs/ELECTRONICS.md`](../docs/ELECTRONICS.md)

> **Honest status.** This code was written against the documented APIs of the ESP32 Arduino core and the libraries below.
> Its syntax was checked on a PC, but it has **not yet run on the real feeder**. Expect small fixes on the first compile
> or test. Section 11 says how to find them quickly.

---

## Contents
1. [What the firmware does](#1-what-the-firmware-does)
2. [What you need](#2-what-you-need)
3. [Safety before the first power-up](#3-safety-before-the-first-power-up)
4. [Test every part with the test sketch](#4-test-every-part-with-the-test-sketch)
5. [Flash the feeder program and first start](#5-flash-the-feeder-program-and-first-start)
6. [Calibration](#6-calibration)
7. [Daily use: button, screen, web page](#7-daily-use-button-screen-web-page)
8. [How it works inside (the logic)](#8-how-it-works-inside-the-logic)
9. [All settings](#9-all-settings)
10. [Web API](#10-web-api)
11. [Troubleshooting](#11-troubleshooting)
12. [For the next developer or AI agent](#12-for-the-next-developer-or-ai-agent)

---

## 1. What the firmware does

| Feature | How |
|---|---|
| Feeds on a schedule | Up to 6 meals a day, each with its own time and grams |
| Exact portions | Weighs the bowl (load cell) and stops when the portion has arrived |
| Works without the scale | Falls back to counting auger turns ("grams per turn"), which it **learns** from every weighed meal |
| Anti-clog motion | Every pulse: 1 turn forward, 1/4 turn back |
| **Jam detection** | The AS5600 reads the auger's real angle; if the auger falls 40° behind the motor, it is stuck |
| **Jam release** | Turns back half a turn, waits, retries slowly (more force). 3 tries, then a JAM alarm |
| Tank-empty warning | Auger turned freely but (almost) no food arrived |
| Bowl checks | Bowl lifted off: no feeding. Bowl still full at meal time: the meal is skipped |
| Eating tracker | Logs how many grams the cat ate between meals |
| Daily limit | Scheduled meals and web feeds respect the daily limit. A manual turn is recorded in the estimated total. |
| Clock without Wi-Fi | DS3231 module with a coin battery (on the I2C wires); set from the internet or your phone |
| Connectivity | Offline keeps the radio off except for direct control. Online joins saved Wi-Fi. Both run enabled meals. |
| OLED | Tap to open or scroll. Hold for half a second to select. |
| OLED screen | Clock, next meal, bowl, today's total, alarms. Turns off after 60 s (no burn-in) |
| Survives power cuts | Settings and today's totals live in flash; a meal is never given twice |
| Updates over Wi-Fi | Arduino IDE network port during direct control only |

---

## 2. What you need

**Software**
1. **Arduino IDE 2.x.**
2. **ESP32 board package:** *Tools > Board > Boards Manager*, search **esp32** by Espressif, install it (2.0.14 or newer; 3.x works too).
3. **Libraries:** *Tools > Manage Libraries*, install:

| Library | Author | Used for |
|---|---|---|
| HX711 | Bogdan Necula (bogde) | Optional. Install when enabling the load cell. |
| U8g2 | olikraus | Firmware display: 1.3-inch SH1106. |
| Adafruit SSD1306 + Adafruit GFX | Adafruit | Only for the older SSD1306 hardware test. |

Everything else (Wi-Fi, web server, flash storage, OTA, mDNS) is part of the ESP32 package.

**Board settings** (*Tools* menu):
- Board: **ESP32 Dev Module**
- Partition scheme: **Default 4MB with spiffs** (it has room for updates over Wi-Fi)
- Upload speed: 921600 (use 115200 if uploads fail)

**Hardware:** the finished Veroboard v8, USB cable, a multimeter, a small screwdriver, a kitchen scale or a known weight (e.g. 100 g).

---

## 3. Safety before the first power-up

Do these with **no modules in their sockets** (ESP32 and A4988 out):

1. **Buck converter to 5.0 V.** Power the board with 12 V and turn the buck's screw until its output reads **5.0 V**. A wrong voltage here kills the ESP32.
2. **No shorts:** beep test between 12 V, 5 V, 3.3 V and GND. No beeps.
3. Plug in the **ESP32** (USB toward strip T). Check 3.3 V on the 3V3 strip.
4. With the A4988 out, check for 12 V at D22 relative to GND (Q4). Switch off, then fit the **A4988** with **ENABLE in D17 and VMOT in D22**. A driver put in backwards burns at once. Stick its small heatsink on the chip.
5. **Never plug or unplug the motor while the power is on.** It destroys the driver.

**Set the motor current (Vref) of the A4988:**
- Measure between the small potentiometer on the driver and GND, with 12 V on (no motor needed).
- Look at the two tiny resistors next to the chip. Their code sets the formula: motor current = Vref / (8 x resistor).

| Resistor code | Start at (about 0.6 A) | Highest (about 0.9 A) |
|---|---|---|
| **R100** (most red/green boards) | 0.48 V | 0.72 V |
| **R068** (Pololu) | 0.33 V | 0.49 V |
| **R050** | 0.24 V | 0.36 V |

- If the auger stalls on normal kibble, raise Vref in small steps up to the "highest" value.
- The A4988 runs hotter than other drivers: keep its heatsink on. After a few minutes of feeding you must be able to keep a finger on the motor and the heatsink. If not, lower Vref.

---

## 4. Test every part with the test sketch

Open `hardware_test_v2/hardware_test_v2.ino`, upload it, open the Serial Monitor (**115200 baud, "Newline"**), and type a number:

| # | Test | Good result | If not |
|---|---|---|---|
| 1 | I2C scan | `found 0x36 = AS5600`, `found 0x3C = OLED` and `found 0x68 = DS3231 clock` (a `0x57` memory chip on the clock board may also show: ignore it) | Check 3V3, GND, SDA = 16, SCL = 17. If the OLED is at 0x3D, change `OLED_ADDR` in `config.h` |
| 2 | AS5600 angle | "Magnet: detected", angle changes smoothly when you turn the auger by hand | "Too weak": magnet too far (best 1–3 mm). "Too strong": too close. It must be a **diametric** magnet |
| 3 | Motor forward | The auger turns once. "Sensor saw: about +360 or -360" | 0 = auger did not turn (coupling loose) or no magnet. Buzzing but no turn: one coil pair is wrong (swap A1/A2) or Vref is too low |
| 4 | Motor back | Turns back once | |
| 5 | HX711 | A raw number that **changes when you press the bowl plate** | Not ready: check DT = 4, SCK = 15. Number doesn't change: load cell wires (E+ red, E- black, A- white, A+ green) |
| 6 | Clock read | A date and time | "HALTED": not set yet or battery flat. Do test 7 |
| 7 | Clock set | Type `2026-12-19 17:30:00`, then 6 shows it running | Check the clock's SDA, SCL, VCC, GND wires (it shares SDA 16 / SCL 17) |
| 8 | OLED | "OLED OK" and a circle | |
| 9 | Button | "PRESSED" while you hold it | Button wired to pin 13 and GND? |

**Direction:** in test 3, food must move **toward the outlet**. If it goes the other way, set `DIR_FORWARD_HIGH` to `false` in `config.h` (or swap one motor coil pair).

Only continue when all 9 tests pass.

---

## 5. Flash the feeder program and first start

1. Open `cat_feeder_v2/cat_feeder_v2.ino`. The other files (`config.h`, `auger.h` and so on) open as tabs: they belong together.
2. Optionally change in `config.h`: `OTA_PASS` (password for updates over Wi-Fi). **Never** put your home Wi-Fi password in the code: you type it on the web page and it is kept only inside the feeder.
3. After the kitten and **Meaw**, the saved connectivity mode starts. Version 2.5 defaults to Offline with scheduling enabled on upgrade. Review saved meals with the hopper empty.
4. Tap to open the menu. Hold **Offline**, then highlight **Wi-Fi control** and hold for half a second.
   - Join **CatFeeder** using the password displayed on the OLED. The default is `catfeeder123` until you save a custom direct password.
   - Connect your phone to it and open **http://192.168.4.1**.
   - Select Online to use saved Wi-Fi. If the clock is unset, open the direct page to sync it.
   - Opening the local dashboard syncs the phone time even with a valid clock. Online requests internet time on network join and remote dashboard connection. A stopped RTC or an offset of at least 5 minutes triggers a persistent battery reminder on the OLED and dashboard. Dismiss it on the dashboard after checking the clock.
5. In Settings, open Wi-Fi and save your phone hotspot or router SSID and password. Use 2.4 GHz.
   - Saving closes setup. Enable your phone hotspot and select Online. See [online access](online/README.md) for remote pairing.
6. **Meals:** set the times and grams, then save.

---

## 6. Calibration

### 6.1 The scale (once)
After fitting the load cell, set LOAD_CELL_CONNECTED to 1 in config.h, install HX711, and upload again. With the flag off, scheduled and web feeds estimate grams by counting auger turns.

1. Put the **empty bowl** on the plate. Web page: **Tare**. The bowl now reads 0 g.
2. Put a **known weight** in the bowl (a 100 g weight, or something you weighed on a kitchen scale). Type its weight and press **Calibrate scale**.
3. Check: take the weight out (0 g), put it back (100 g). Within ±1 g is good.
4. After you change the bowl: **Tare** again (the calibration stays).

### 6.2 Grams per turn (automatic)
- It starts at 8 g per turn. After every weighed feed the feeder updates it a little (20 % toward the measured value).
- After 5–10 meals it matches your kibble. You can see it on the page (Settings, "grams per turn").
- If you change the kibble brand, it re-learns by itself.

### 6.3 The angle sensor direction (automatic)
- The first time the motor feeds, the feeder learns whether the AS5600 counts up or down. It learns again at each power-up.
- If the magnet or sensor orientation changes, restart so the feeder learns it again.

### 6.4 Fine-tuning a portion
- **Food still falling** (default 1.5 g): if meals always come out 1–2 g too heavy, raise it; too light, lower it.
- **Speed** (default 40 rpm): slower is stronger. Big kibble: try 30.
- **Step back** (default 0.25 turn): more = better against clogging, but slower.

---

## 7. Daily use: button, screen, web page

### The mode button
| Action | What happens |
|---|---|
| Tap on the home screen | Open the menu. It closes after 30 seconds of inactivity. |
| Tap in the menu | Cycle through Offline, Online and Back. Hold Back to return home. |
| Hold Offline | Switch off station Wi-Fi and highlight Automatic feeding first, followed by Manual feeding, Wi-Fi control and Back. Back returns to the main menu. |
| Hold Online | Join saved Wi-Fi or retry immediately. |
| Hold Automatic feeding | Resume saved meals and return home. Opening Offline alone preserves a deliberate schedule pause. |
| Hold Manual | Run one forward turn, then return home without changing the saved mode. |
| Hold Wi-Fi control | Open the direct hotspot. Tap to wake a dark display, then tap to close the hotspot. |


In Settings, Run saved meals controls the schedule in both modes. Direct access requires the hotspot password. Remote access uses a password. Keep the owner key for first setup and password recovery. See [online access](online/README.md).

Manual stops early if the AS5600 detects a jam. A manual turn is counted in the day’s estimated total.

### The OLED screen

![Approximate Meaw startup screen](../docs/images/Meaw.png)

- **Menu:** Offline, Online and Back. Scheduled feeding continues during navigation.
- **Manual:** current turn, completed turn, or a fault.
- **Home:** time, next meal or paused status, mode and click instruction.

### Alarms
| Alarm | Meaning | What to do |
|---|---|---|
| Auger jammed | Stuck even after 3 release tries | Unplug, empty the tank, free the auger by hand, look for a big piece or a foreign object |
| Tank empty? | The auger turned but (almost) no food came out | Fill the tank. The alarm clears itself at the next good meal |
| (log) bowl not on the plate | The bowl was lifted off | Put it back |
| (log) bowl still has X g | The cat didn't eat the last meal | Nothing: the meal was skipped on purpose (setting "max in bowl") |

---

## 8. How it works inside (the logic)

### 8.1 Two tasks running side by side
```mermaid
flowchart LR
  subgraph loop["loop()  - never waits long"]
    B[button] --> Q
    S[schedule check, 1 per second] --> Q
    W[web page: Feed now] --> Q
    H[scale reading HX711] --> V[(bowlG / fastG)]
    D[OLED 4 x per second]
    N[Wi-Fi, web, OTA]
  end
  Q[[feed queue]] --> F
  subgraph task["feedTask  - its own FreeRTOS task"]
    F[doFeed: pulses, jam check, weight] --> L[(log, today's total)]
  end
  V -. reads .-> F
```
- The feed worker sends STEP pulses directly, with a speed ramp and short yields to the OLED/web loop.
- The feed runs in **feedTask**. While the auger turns, `loop()` keeps the screen, the button and the web page alive.
- The AS5600, the OLED and the DS3231 clock share the I2C wires. A **mutex** (`i2cMutex`) makes sure only one uses them at a time.
- The log and the "last result" text are shared too and protected by `textMutex`.

### 8.2 One feed, step by step
```mermaid
flowchart TD
  A[feed request: grams, source] --> C1{daily limit reached?}
  C1 -- yes --> X1[skip, log]
  C1 -- no --> C2{scale: bowl on the plate?}
  C2 -- no --> X2[skip: bowl missing]
  C2 -- yes --> C3{scheduled meal and bowl still full?}
  C3 -- yes --> X3[skip: cat didn't eat]
  C3 -- no --> W0[weigh: start weight]
  W0 --> P{enough food in the bowl? or turns used up?}
  P -- no --> M[forward 1 turn, watching the angle]
  M -- stuck --> R[release: back 1/2 turn, retry slowly, up to 3 x]
  R -- freed --> BK
  R -- still stuck --> J[JAM alarm, stop]
  M -- ok --> BK[back 1/4 turn, pause 0.35 s]
  BK --> P
  P -- yes --> E[settle 1.5 s, weigh again]
  J --> E
  E --> T{turned a lot, almost nothing came?}
  T -- yes --> EM[TANK EMPTY alarm]
  T -- no --> LR[learn grams per turn]
  EM --> SV[add to today, log, save]
  LR --> SV
```

### 8.3 Jam detection: the maths
Every 10 ms while the motor turns (in `augerMove()`, `auger.h`):
```
motor angle  = (steps done since the move started) x 360 / 800
auger angle  = sensorSign x (AS5600 angle change since the move started, counted past 360)
lag          = (motor angle - auger angle) x direction
lag > 40 deg  ->  STUCK: stop the motor at once
```
- The first 25° of each move are not judged (play in the coupling, start-up).
- **Counting past 360:** the AS5600 only gives 0–4095 (0–360°). When it jumps from 4090 to 10, that is +16 counts, not −4080. The code takes the shortest way round, which works as long as it reads at least twice per half turn (at 40 rpm and 10 ms, the auger turns only 2.4° between reads).
- **Why the stepper slips:** when the load is too high, the motor's rotor falls back to the previous magnetic position ("skips steps"), so the motor angle keeps counting while the auger stands still. The lag then grows by about 7° per skip, and 40° is reached within a fraction of a second.

### 8.4 The release routine
1. Turn **back half a turn** at 15 rpm. That pulls the kibble out of the pinch point.
2. Wait 0.4 s.
3. Turn **forward one turn at 15 rpm**. A stepper has more force at low speed.
4. Freed: carry on with the meal at normal speed. Still stuck: do it again, up to 3 times. Then the JAM alarm.

### 8.5 Weighing during a feed
- The HX711 is read in `loop()` about 10 times a second (`scaleUpdate()`). Two smoothed values: `fastG` (follows quickly) and `bowlG` (calmer, for the screen).
- During the pulses the code compares `fastG - startWeight` with `portion - food still falling`, after each short pause, when the bowl is calm.
- At the end it waits 1.5 s, then until two readings 0.3 s apart agree within 0.5 g (`scaleSettled()`).
- A cat eating during a feed makes the number lower; the feed then simply gives a little more, up to the turn limit.

### 8.6 Learning "grams per turn"
After each weighed feed without a jam: `measured = delivered / turns`, then `gramsPerTurn = 0.8 × old + 0.2 × measured`. That is slow enough to ignore one odd meal, and quick enough to follow a new kibble within a few days.

### 8.7 The schedule and power cuts
- Automatic checks once a second in the background, even with Wi-Fi off. The clock must be valid. Use different minutes for enabled meals.
- A busy motor causes a retry within the same minute. After that minute the meal is skipped.
- The last 12 feed outcomes and most recent completion survive restarts. Without a load cell, the quantity is estimated from motor turns.
- A restart during dispensing counts the requested portion toward the daily limit as a precaution. Check the bowl. The motor never resumes an interrupted turn.
- `day.lastMealKey` (day × 1440 + minute) is **saved to flash before the feed starts**, so a reboot in the same minute cannot give the meal twice.
- **A meal that falls while the power is off is not given later.** That is on purpose: after a long power cut, a late double meal is worse than a skipped one.
- Today's total resets at midnight (it is saved, so a reboot does not reset the daily limit).
- **No clock = no scheduled meals.** The button and the web page still work.

### 8.8 Time keeping
```
power on -> read DS3231 -> set the ESP32 clock (local time, TZ = UTC+5:30)
Wi-Fi on your network -> internet time (NTP) -> write it into the DS3231
hotspot -> the web page sends the phone's time -> write it into the DS3231
every 6 hours -> read the DS3231 again (the ESP32's own clock drifts a little)
```

### 8.9 Wi-Fi life cycle

Online tries for 15 seconds, then powers down the radio for 5 minutes before retrying. Without a saved SSID it stays off. In Settings > Power saving, adjust the retry delay (1–60 minutes), direct hotspot inactivity limit (1–30 minutes, default 5), idle light sleep and connected modem sleep. Visible dashboard polls count as activity. Idle light sleep requires a dark home screen, radio off, no pending network work, alarm or motor activity. The button or timer wakes it within 500 ms (80 ms with the scale enabled).

For Arduino OTA, open direct control and join CatFeeder. Under Tools > Port choose the catfeeder network port. If OTA_PASS is still the factory placeholder, use the direct password. Keep an OTA-capable partition scheme. Test before closing the enclosure.

## 9. All settings

### On the web page (kept in flash, `settings.h`)
| Setting | Default | Meaning |
|---|---|---|
| Meals 1–6 | All off on a fresh device, 20 g each | time, grams, on/off |
| Daily limit | 120 g | all feeds together, per day |
| Max in bowl | 30 g | a scheduled meal is skipped if the bowl already holds this |
| Grams per turn | 8 (learned) | used when the scale is off |
| Food still falling | 1.5 g | stop this much before the portion |
| Speed | 40 rpm | normal auger speed |
| Step back | 0.25 turn | after each forward turn |
| Use the scale | on | off = feed by turns only |
| Screen off after | 60 s | |
| Home Wi-Fi name, password, hotspot password | empty, empty, temporary OLED key | |

### In the code (`config.h`, needs a new upload)
Pins, microstepping (4), `DIR_FORWARD_HIGH`, stall limit 40°, 3 release tries, click timing, time zone, `OTA_PASS`.

---

## 10. Web API
The web page uses these; any app can too. Base address: `http://catfeeder.local` or the IP address.

| Method, path | Parameters | Does |
|---|---|---|
| GET `/api/status` | | everything: time, bowl, today, next meal, alarm, settings, meals (JSON) |
| POST `/api/history/clear` | confirm=1 | Clear the diary, last result and log while idle. Daily totals and schedules remain. |
| GET `/api/log` | | last 24 events, newest first |
| POST `/api/feed` | `g` (optional) | feed now |
| POST `/api/stop` | | stop the motor at once |
| POST `/api/meals` | `e0..e5` (1/0), `t0..t5` (HH:MM), `g0..g5` | save meals |
| POST `/api/settings` | `limit, maxbowl, gpt, inflight, rpm, back, usescale, screen` | save settings |
| POST `/api/tare` | | empty bowl = 0 g |
| POST `/api/scalecal` | `w` (grams) | calibrate with a known weight |
| POST `/api/jog` | `d=f` or `d=b` | one test turn |
| POST `/api/clear` | | clear the alarm |
| POST `/api/time` | `epoch` (seconds since 1970, UTC) | set the clock |
| POST /api/mode | schedule=1 or schedule=0 | Enable or pause meals |
| POST /api/power | light, modem, retry, hotspot | Save sleep switches and timeout minutes |
| POST `/api/wifi` | `ssid, pass, ap` | save Wi-Fi details and reconnect |
| POST `/api/wifioff` | | Wi-Fi off |

Parameters are sent as a normal form (`application/x-www-form-urlencoded`). Example:
`curl -X POST -d "g=15" http://catfeeder.local/api/feed`

---

## 11. Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| Compile error in `esp_sntp.h` / `sntp_get_sync_status` | very old ESP32 package | update the ESP32 board package |
| Upload fails | boot mode | hold the ESP32's BOOT button while it says "Connecting..." |
| Keeps restarting ("Brownout") | weak 5 V | check the buck converter (5.0 V) and the 12 V adapter (2 A) |
| "STALL" on every feed, but the auger turns | wrong sensor direction learned, or magnet slipping | reset `sensorSign` (section 6.3); glue the magnet |
| Jam alarm with no jam | stall limit too tight, or the coupling has play | raise `STALL_LAG_DEG` to 60 in `config.h` |
| Motor buzzes, doesn't turn | Vref too low, or one coil pair swapped | section 3; swap A1/A2 |
| Wrong direction | | `DIR_FORWARD_HIGH = false` |
| Portions always too heavy | food still falling too low | raise "food still falling" |
| Weight drifts | load cell touching something, or a draught | the plate must touch only the spacer; tare again |
| "Tank empty?" with a full tank | kibble bridging over the auger inlet | tap the tank; raise "step back" to 0.35 |
| Clock wrong after a power cut | DS3231 coin cell flat | new CR2032, then set the time (Wi-Fi) |
| catfeeder.local doesn't open | phone without mDNS (some Android) | use the IP from the OLED |
| Can't find CatFeeder | Direct mode is closed | Open Offline > Wi-Fi control on the OLED |

**Reading the log:** the Serial Monitor (115200) shows every event, every STALL with the motor and auger angles, and the learned sensor direction. The web page shows the last 24 events.

---

## 12. For the next developer or AI agent

### File map
| File | Owns | Talks to |
|---|---|---|
| `config.h` | pins and fixed numbers | everything |
| `settings.h` | `Settings cfg` (flash), `DayState day` | everything |
| `clock_ds3231.h` | DS3231 driver (I2C, 0x68), ESP32 clock, `timeText()` | feeder, display, net |
| `auger.h` | STEP pulses, AS5600, `augerMove()` (the stall check) | feeder, net (jog) |
| `scale.h` | HX711, tare, calibration, smoothing | feeder, display, net |
| `feeder.h` | `feedTask`, `doFeed()`, release, alarms, log, schedule | loop, net, display |
| `display.h` | OLED screens | loop |
| `net.h` | Wi-Fi state machine, web API, OTA, NTP | loop |
| `web_page.h` | gzip dashboard generated by running node pack-dashboard.mjs from firmware | net |
| `cat_feeder_v2.ino` | `setup()`, `loop()`, the button | all |

All `.h` files are included **once**, by the `.ino`, in the order shown there. They contain code (not only declarations). Keep it that way, or split them into `.h` + `.cpp` properly.

### Rules that must stay true
1. **Never drive the motor from two places at once.** Only `feedTask` and `apiJog` call `augerMove()`, and `jogBusy` / `fs.busy` keep them apart.
2. **Every I2C access** (AS5600, OLED) goes through `i2cLock()` / `i2cUnlock()`.
3. **`loop()` must never block for long** (no `delay()` over a few ms). Long jobs belong in `feedTask`.
4. **Save `day.lastMealKey` before feeding**, never after.
5. **Pins 26 and 27 are off-limits** on this board (they sit on the I2C strips).
6. **No secrets in the code:** Wi-Fi passwords come from the web page and live in flash only.
7. If you change `struct Settings`, **raise `SETTINGS_VERSION`** (old data no longer fits; defaults are loaded).
8. `fs` fields written by `feedTask` are `volatile`; `fs.lastResult` only via `setResult()` / `getResult()`.

### How to add things
- **A new setting:** add it to `Settings`, give it a default in `defaultSettings()`, raise `SETTINGS_VERSION`, read it in `apiSettings()`, show it in `apiStatus()` (`"set"` part) and on the page.
- **A new alarm:** add it to `enum Alarm` and `alarmText()`, set `fs.alarm` where it happens.
- **A new web action:** write `apiSomething()` in `net.h`, register it in `webInit()`, call it from the page with `fetch('/api/something', {method:'POST', body:...})`.
- **TMC2209 option:** check that your module has the same 12.70 mm row spacing and the expected pinout for this board before using the same headers. Remove H16–I16 and F18–R18, add F16–E16 (MS2 to GND), and set `MICROSTEPS` to 8.

### Test checklist after any change
1. Compiles without warnings.
2. Hardware test sketch: all 9 pass.
3. Feed 20 g with the scale: 18–22 g arrives, the log says so.
4. Check a jam with a suitable test fixture, keeping hands away from the auger: "Stuck: release try 1..3", then "JAMMED", alarm on the OLED.
5. Empty tank: "tank empty?" after about 1.5 × the expected turns.
6. Lift the bowl, press Feed: "bowl not on the plate".
7. Power off during a feed, power on: no second feed in the same minute, today's total kept.
8. Select Wi-Fi, open the page, and confirm the idle Wi-Fi timeout.
9. Verify that a single click only changes the highlight, and a one-second hold on Manual runs one forward turn.

### Known limits
- One scale reading per pulse is taken while the bowl may still be moving a little. Food still falling covers this.
- The release routine cannot fix a jam caused by a big foreign object: that is what the alarm is for.
- A meal missed during a power cut is not made up (on purpose, see 8.7).
- Only trusted users should join CatFeeder. The local page has no per-user login. Keep the owner key private.
