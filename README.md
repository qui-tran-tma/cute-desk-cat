# Cute Desk Cat

A small desk cat built on an ESP32-S3 Super Mini. Its face is drawn on a 1.54" TFT screen. Pat its head and it meows and looks happy. Pat it 5 times quickly, or hold your hand on its head, and it shows heart eyes and purrs. If nobody touches it for a while, it gets drowsy and then falls asleep.

![front](docs/cat_front.png)

## Parts (BOM)

| Qty | Part | Notes |
|---|---|---|
| 1 | ESP32-S3 Super Mini | 22.5 × 18 mm, USB-C, 4 MB flash |
| 1 | 1.54" IPS TFT, ST7789, 240×240, SPI | Module board about 31.5 × 39 mm. **Measure yours** (see below) |
| 1 | TTP223 capacitive touch module | 15 × 11 mm. Sits under the roof, between the ears |
| 1 | Passive piezo buzzer, 12 mm | Must be *passive* (driven by `tone`), not active |
| 1 | ST2.9 self-tapping screw, 6.5 or 9.5 mm long | Holds the back plate's bottom; a hidden hook holds the top |
| — | Thin silicone wire, hot glue / CA | |

## Wiring

| Signal | Super Mini GPIO | Goes to |
|---|---|---|
| SPI SCLK | 12 | TFT `SCL` / `SCK` |
| SPI MOSI | 11 | TFT `SDA` / `MOSI` |
| TFT CS | 10 | TFT `CS` (tie to GND if your module has no CS pin) |
| TFT DC | 9 | TFT `DC` / `RS` |
| TFT RST | 8 | TFT `RES` |
| TFT backlight | 7 | TFT `BLK` / `BL` (PWM, dims when asleep) |
| Touch | 4 | TTP223 `I/O` |
| Buzzer | 5 | Piezo + (piezo − to GND) |
| 3V3 / GND | 3V3 / GND | TFT VCC, TTP223 VCC, all GNDs |

The board is powered over USB-C. Every module runs at 3.3 V.

## Firmware

```bash
cd firmware
pio run -t upload && pio device monitor
```

The TFT_eSPI setup lives in `platformio.ini` as build flags, so you don't need to edit `User_Setup.h`. If the colours look inverted, or red and blue are swapped, change `TFT_INVERSION_ON` or `TFT_RGB_ORDER`. You can tune the timings at the top of `src/main.cpp` (`DROWSY_AFTER_MS`, `ASLEEP_AFTER_MS`, …).

If the board won't take an upload: hold **BOOT**, tap **RST**, then release BOOT.

## Enclosure (FDM, PLA, 0.2 mm layers, 0.4 mm nozzle)

The source is `cad/enclosure.py` (text-to-cad / build123d). The STL files in `cad/STL/` are already oriented for printing:

| File | Print | Colour idea |
|---|---|---|
| `shell.stl` | Front face on the bed, no supports | cream |
| `back_plate.stl` | Outer face on the bed | grey |
| `tail.stl` | Flat side down | orange |
| `paw.stl` ×2 | Toe side down, pegs up | pink |

Rebuild after changing a dimension:

```bash
cad run cad/enclosure.py
```

**Measure your display module first.** Board sizes differ between sellers. Set `DISP_BOARD_W`, `DISP_BOARD_H` and `DISP_BOARD_DY` (how far the board's centre sits above the glass's centre) in `cad/enclosure.py`.

## Assembly

1. Flash the firmware and test everything on a breadboard first.
2. Solder short wires to the TFT, TTP223 and piezo.
3. Drop the TFT face-down into the pocket behind the window. Add a dot of hot glue at each corner.
4. Slide the TTP223 into the channel under the roof, pad side up against the roof. Push it in from the back until it hits the stop.
5. Slide the Super Mini into the floor cradle, USB-C facing the back.
6. Press the piezo into the cup on the back plate.
7. Push each paw's two split pegs into the holes at the bottom of the front face until they click.
8. Solder the wires to the Super Mini. Close the back plate top first: tilt it, slide the tongue on its top edge into the pocket under the roof, swing the bottom in, then drive the one ST2.9 screw. Glue the tail on.

---

# Battery version: chubby loaf tabby

![loaf](docs/loaf_front.png)

This version is a wider "loaf" body with an 800 mAh LiPo inside, so the cat runs without a cable. The Super Mini's USB-C port is still the only port: it programs the board, powers it, and charges the battery. The enclosure is `cad/loaf.py` and the firmware env is `esp32s3_supermini_battery`.

## Extra parts

| Qty | Part | Notes |
|---|---|---|
| 1 | 3.7 V 800 mAh LiPo, **802540** (8 × 25 × 40 mm), with protection PCB | **Measure yours.** Set `BAT_T/H/L` in `cad/loaf.py` |
| 1 | TP4056 charger module, USB-C, *with* DW01 protection (the 6-pin one: IN±, B±, OUT±) | Mini module, about 12.5 × 8.8 mm. Its own USB-C port goes unused |
| 1 | SS14 / 1N5817 Schottky diode | Stops the USB 5 V from feeding back into the battery |
| 1 | SS12D00 mini slide switch | Battery on/off |
| 4 | 100 kΩ resistors | Two voltage dividers |

## Power wiring

```
                 Super Mini 5V pin ──────────────┬──────────── TP4056 IN+
                        ▲                        │
                        │  SS14 (cathode → 5V)   └─ 100k ─┬─ 100k ─ GND
 LiPo+ ── TP4056 B+     │                                 └──────── GPIO2 (USB present)
 LiPo− ── TP4056 B−     │
          TP4056 OUT+ ──┴── switch ── SS14 anode
          TP4056 OUT− ───────────────────────────── GND
          TP4056 IN−  ───────────────────────────── GND

 LiPo+ (TP4056 B+) ── 100k ─┬─ 100k ─ GND
                            └──────── GPIO1 (battery voltage)
```

- **When USB is plugged in**, the board runs from USB. The TP4056 takes 5 V from the 5V pin and charges the cell, and the diode keeps USB power from flowing back into the battery. Charging still works with the switch off.
- **When USB is unplugged**, the battery powers the board through the switch and the diode, into the 5V pin and then the board's 3.3 V regulator. The TP4056's input then sits below the battery voltage, so the chip goes to sleep (about 2 µA).
- **Change the charge current.** TP4056 modules ship set to 1 A, which is too much for an 800 mAh cell. Replace the PROG resistor (R3, marked `122`) with **2.4 kΩ**, which gives about 500 mA.
- **Cutoff:** at 3.4 V on the battery, the diode drop plus the regulator's dropout put the 3.3 V rail at its lower limit. The firmware goes into deep sleep below 3.4 V.

## What the battery firmware adds

- A battery icon in the top-right corner. It shows only while charging (with a bolt and a filling animation) or when the battery is under 20 %, and it blinks under 10 %.
- After 5 minutes in the asleep mood on battery, the screen and ESP go into deep sleep. A pat on the head wakes the cat with a startled chirp.
- A hard deep sleep at 3.4 V to protect the cell. Plug in USB, then pat the cat to wake it.
- Rough runtime: about 6–8 h awake with the backlight full, and weeks in deep sleep.

```bash
cd firmware && pio run -e esp32s3_supermini_battery -t upload
```

## Loaf enclosure

| File | Print | Colour idea |
|---|---|---|
| `loaf_shell.stl` | Front face on the bed, no supports | light grey tabby |
| `loaf_back_plate.stl` | Outer face on the bed | grey |
| `loaf_tail.stl` | Flat side down. Its two pegs press into the back plate, with a drop of glue | black |
| `paw.stl` ×2 | Same paws as the cube cat | pink or light grey |

**Inside, seen from the back:**
- **Left:** battery bay. The cell slides in from the back.
- **Middle:** Super Mini cradle on the floor.
- **Right wall:** TP4056 slot. The board slides in with its PCB against the wall.
- **Roof:** TTP223 channel.
- **Back plate:** piezo cup, power switch frame (glue the switch in), the USB-C hole, and two peg holes for the curled tail.

The three grooves on top are tabby stripes. On a multi-colour printer, print `3MF/loaf_shell_multicolour.3mf` and set the three stripe parts to black: they print inside the grooves, no glue. On a single-colour printer, fill the grooves with dark paint or leave them plain.

The paws snap in the same way as on the cube cat: two split pegs per paw, pushed through the front wall until they click.

---

# Rolling version: Kitten Rover

![rover](docs/rover_front.png)

A two-wheeled cat that lives on your desk. Its face is a 1.3" OLED, two N20 gear motors drive it, and a LiPo inside powers it. Pat its head and it wiggles and meows. Pat it 5 times quickly and it purrs, spins round once and is a bit dizzy afterwards. When idle it looks around and sometimes turns to look too. Join its Wi-Fi to drive it from your phone.

The rover moves on its own only by turning on the spot or by short hops that end where they started, so it won't drive off the desk by itself. When you drive it from the phone, it can.

## Parts (BOM)

| Qty | Part | Notes |
|---|---|---|
| 1 | ESP32-C3 Super Mini | 22.5 × 18 mm, no header pins. No charger on board: the TP4056 charges the cell |
| 1 | 1.3" OLED, SH1106, 128×64, I2C, 4-pin (GND VCC SCL SDA) | PCB about 35.4 × 33.5 mm. **Measure yours.** If it's an SSD1306, set `OLED_SSD1306` |
| 1 | MX1508 dual H-bridge module | About 24.7 × 21.5 mm |
| 2 | N20 gear motor, 3–6 V, 100–300 rpm | 3 mm D shaft, gearbox face with two M1.6 holes |
| 1 | 3.7 V LiPo **602035**, measured 6 × 22 × 39 mm with its protection PCB | **Measure yours.** Must be ≤ 22 mm front to back and ≤ 39 mm long. Set `BAT_T/W/L` in `cad/rover.py` |
| 1 | TTP223 touch module, passive 12 mm piezo, SS12D00 slide switch | Same as the cat |
| 2 | 100 kΩ resistors | Battery voltage divider |
| 4 | M1.6 × 4 screws | Gearbox to side wall |
| 4 | ST2.9 × 9.5 self-tapping screws, countersunk | Base to shell, up through the floor |
| 1 | M2 × 8 self-tapping screw + M2 washer | Tail |
| 2 | M2 × 4 grub (set) screws + 2 M2 hex nuts | Wheels to motor shafts (0.9 mm hex key) |
| 1 | TP4056 USB-C mini charger module (about 12.5 × 8.8 mm), with protection | **Measure yours.** Set `TP_L/W` and `TP_OVERHANG` (how far the socket sticks out past the board edge) in `cad/rover.py` |
| 1 | JST-PH 2.0 2-pin plug + socket | The LiPo's lead from the base to the TP4056 in the shell, so the base unplugs |
| — | 15 mm of 1.75 mm filament | Front wheel axle |

## Wiring

| Signal | Super Mini GPIO | Goes to |
|---|---|---|
| Touch | 4 | TTP223 `I/O` (GPIO0–5 can wake the chip from deep sleep) |
| Piezo | 1 | Piezo + (piezo − to GND) |
| Battery sense | 3 (optional) | Middle of the 100k/100k divider from the switched BAT+ to GND. Set `PIN_VBAT` in `include/pins.h`; `-1` = not fitted |
| Charging | 0 (optional) | TP4056 `CHRG` pad (red LED cathode). Set `PIN_CHRG` |
| Charged | 20 (optional) | TP4056 `STDBY` pad (green/blue LED cathode). Set `PIN_STDBY` |
| Left motor | 5, 6 | MX1508 `IN1`, `IN2` |
| Right motor | 7, 8 | MX1508 `IN3`, `IN4` |
| OLED SCL | 9 | `SCL` / `SCK` |
| OLED SDA | 10 | `SDA` |
| 3V3 / GND | 3V3 / GND | OLED VCC, TTP223 VCC, all GNDs |

```
 LiPo+ ── TP4056 B+    TP4056 OUT+ ── switch ──┬── Super Mini 5V pin
 LiPo− ── TP4056 B−                           ├── MX1508 VCC (+)
                                              └── 100k ─┬─ 100k ─ GND
                                                        └──────── battery sense pin
 TP4056 OUT− ──┬── Super Mini GND
               └── MX1508 GND (−)
```

- **Charging.** Plug USB-C into the TP4056 in the +X wall. It charges the cell whether the switch is on or off; its red LED is on while it charges and turns blue/green when full. The Super Mini's own USB-C is for flashing only.
- **Motors.** The MX1508 runs straight from the cell (3.0–4.2 V), so the motors never pull on the 3.3 V regulator. Solder a 100 nF capacitor across each motor's terminals to cut noise.
- **Pin notes.** GPIO2, 8 and 9 are strapping pins. GPIO2 is left free. GPIO9 (OLED SCL) is held high by the OLED's I2C pull-up, so the chip boots normally; don't put anything on it that pulls it low, or the board boots into download mode. GPIO8 also drives the Super Mini's blue LED, so the LED flickers while the right motor runs.

## Firmware

The same rover can be flashed as a cat, a dog or a Wall-E style robot. Pick the character with the PlatformIO env:

```bash
cd firmware_rover
pio run -e cat   -t upload && pio device monitor   # Kitten Rover (default: plain `pio run`)
pio run -e dog   -t upload && pio device monitor   # Puppy Rover
pio run -e walle -t upload && pio device monitor   # Wall-E Rover
```

Pins are in `include/pins.h` (shared with the `motiontest` bench test), tuning in `include/config.h`. Saved settings (home Wi-Fi, time zone) stay when you flash a different character.

Code layout:

| Path | What |
|---|---|
| `src/main.cpp` | Gestures, mood timing, sleep and clock, setup mode on/off. Shared |
| `src/hw/` | Motors and the shared desk-safe moves, piezo, battery, OLED (clock, setup text, battery icon). Shared |
| `src/net/` | Home Wi-Fi + NTP (`timesync`), setup access point and web page (`portal`). Shared |
| `src/persona/persona.h` | The interface a character fills in: one sound + move + duration per mood, idle fidgets, `drawFace()` |
| `src/persona/cat.cpp`, `dog.cpp`, `walle.cpp` | The characters. Each env links exactly one |

To add a character, copy one of the persona files, change its sounds, moves and faces, and add an env in `platformio.ini` that links it.

| | Cat | Dog | Wall-E |
|---|---|---|---|
| Face | slit-pupil eyes, `w` mouth | round eyes, floppy ears, nose, tongue | binocular eye housings on a neck, no mouth |
| Voice | meow, trill, hiss, purr | woof, yip, growl, pant | beeps, boops, buzz, hum |
| Setup Wi-Fi | `KittenRover` | `PuppyRover` | `WallERover` |
| Extra moves | — | quick wag; zoomies spin there and back | curious creep forward and back |

The table below is the cat; the dog and Wall-E use the same gestures and moods with their own faces and sounds.

**Pat the head.** Taps closer than 0.45 s count as one gesture.

| Gesture | Mood | Face | Sound | Wheels |
|---|---|---|---|---|
| 1 tap | Happy | `^ ^` eyes | meow | wiggle left-right |
| 2 taps | Excited | big sparkly eyes | trill | bounce forward-back twice |
| 3 taps | Zoomies, then Dizzy | `> <`, then spiral eyes | "whee", then wobble | one full spin, then a wobble |
| 4+ taps | Grumpy | angry lids | hiss + growl | shake, back off, come back |
| hold 1 s | Love, then Content | hearts | purrs while held | slow sway |
| hold 10 s | Wi-Fi setup on / off | a bar fills from 4 s | rising / falling notes | — |
| tap while it naps | Startled | wide eyes | chirp | hop back |

**Sleep and clock.** No touch for 30 s: sleeping face for 15 s, then the screen shows the time and date (dimmed, a third as bright again from 9 pm to 7 am, nudged a pixel each minute against burn-in; from 8:30 to 9:00 it says "Hello Qui!" next to a steaming coffee instead, set `OWNER_NAME` and the times in `config.h`) and the ESP goes into deep sleep. It wakes every minute to redraw the clock and sleeps again. A pat wakes the cat.

On USB power it never deep-sleeps: after the nap it shows the same clock but stays awake, so the serial port stays up for flashing and `pio device monitor`. "USB power" means a computer on the Super Mini's USB-C, or the TP4056 charger if `CHRG`/`STDBY` are wired. A plain wall adapter on the Super Mini isn't detected. Unplug it and the next nap goes back to deep sleep.

**Internet time.** Hold the head 10 s. Join the Wi-Fi `KittenRover` (or `PuppyRover` / `WallERover`; password `testpass`, `AP_PASS` in `config.h`); the setup page opens by itself, or go to `http://192.168.4.1`. Pick your home Wi-Fi, time zone and 12/24 h, then Save. The rover syncs the time over NTP straight away and then once a day during a minute wake (a failed sync retries an hour later). Opening the page also sets the clock from the phone if it has never synced. The page also has the remote: hold an arrow to drive; it stops when you let go or the phone goes quiet for 0.4 s. Setup closes with **Done** or another 10 s hold. After 2 minutes with no phone joined it turns Wi-Fi off and the cat goes straight to its nap, then the clock. The Wi-Fi password is stored unencrypted in the ESP's flash.

**Battery.** With `PIN_VBAT` wired, a battery icon sits top right on the face and on the clock (with %). With `CHRG`/`STDBY` wired, a bolt shows while plugged in: the icon fills over and over while charging and stays full when done. Under 3.5 V the icon blinks and the moves get gentler. At 3.3 V (not plugged in) it shows "charge me", turns the screen off and sleeps, checking every 10 minutes.

**Still version (no motors).** Leave out the MX1508, both N20s and the wheels; keep the OLED, TTP223, piezo, TP4056 and cell. Flash `pio run -e cat_still` (or `dog_still`, `walle_still`). Same faces, sounds, gestures, clock and Wi-Fi setup; moods play without moving, and the setup page shows the mood buttons without the remote. Battery sensing is on by default in these builds, so wire all three. Full schematic: [`docs/rover_still_schematic.html`](docs/rover_still_schematic.html).

| Signal | GPIO | Wiring |
|---|---|---|
| Battery level | 3 | BAT+ (after the switch) → 100k → GPIO3 → 100k → GND. 100 nF from GPIO3 to GND steadies the reading. Draws about 20 µA |
| Charging | 0 | TP4056 `CHRG` pad (red LED cathode) straight to GPIO0. Internal pull-up; low = charging |
| Charged | 20 | TP4056 `STDBY` pad (green/blue LED cathode) straight to GPIO20. Low = full |

Without motors, GPIO5–8 are free. The cell feeds only the Super Mini's 5V pin through the switch.

**Tuning** (`include/config.h`):
- `INVERT_LEFT` / `INVERT_RIGHT`: flip one if a wheel turns the wrong way.
- `TRIM`: makes it drive straight.
- `MIN_PWM`: the lowest PWM at which your N20s still turn.
- `SPIN_MS`: makes the zoomies spin one full turn (it then turns the same amount back).
- `SLEEPY_AFTER_MS`, `SLEEPY_MS`, `TAP_GAP_MS`, `HOLD_MS`, `SETUP_HOLD_MS`: the timings above.

## Enclosure (FDM, PLA, 0.2 mm layers, 0.4 mm nozzle)

The source is `cad/enclosure.py` (text-to-cad / build123d). The STL files in `cad/STL/` are already oriented for printing:

| File | Print | Colour idea |
|---|---|---|
| `shell.stl` | Front face on the bed, no supports | cream |
| `back_plate.stl` | Outer face on the bed | grey |
| `tail.stl` | Flat side down | orange |
| `paw.stl` ×2 | Toe side down, pegs up | pink |

Rebuild after changing a dimension:

```bash
cad run cad/enclosure.py
```

**Measure your display module first.** Board sizes differ between sellers. Set `DISP_BOARD_W`, `DISP_BOARD_H` and `DISP_BOARD_DY` (how far the board's centre sits above the glass's centre) in `cad/enclosure.py`.

## Assembly

1. Flash the firmware and test everything on a breadboard first.
2. Solder short wires to the TFT, TTP223 and piezo.
3. Drop the TFT face-down into the pocket behind the window. Add a dot of hot glue at each corner.
4. Slide the TTP223 into the channel under the roof, pad side up against the roof. Push it in from the back until it hits the stop.
5. Slide the Super Mini into the floor cradle, USB-C facing the back.
6. Press the piezo into the cup on the back plate.
7. Push each paw's two split pegs into the holes at the bottom of the front face until they click.
8. Solder the wires to the Super Mini. Close the back plate top first: tilt it, slide the tongue on its top edge into the pocket under the roof, swing the bottom in, then drive the one ST2.9 screw. Glue the tail on.

---

# Battery version: chubby loaf tabby

![loaf](docs/loaf_front.png)

This version is a wider "loaf" body with an 800 mAh LiPo inside, so the cat runs without a cable. The Super Mini's USB-C port is still the only port: it programs the board, powers it, and charges the battery. The enclosure is `cad/loaf.py` and the firmware env is `esp32s3_supermini_battery`.

## Extra parts

| Qty | Part | Notes |
|---|---|---|
| 1 | 3.7 V 800 mAh LiPo, **802540** (8 × 25 × 40 mm), with protection PCB | **Measure yours.** Set `BAT_T/H/L` in `cad/loaf.py` |
| 1 | TP4056 charger module, USB-C, *with* DW01 protection (the 6-pin one: IN±, B±, OUT±) | Mini module, about 12.5 × 8.8 mm. Its own USB-C port goes unused |
| 1 | SS14 / 1N5817 Schottky diode | Stops the USB 5 V from feeding back into the battery |
| 1 | SS12D00 mini slide switch | Battery on/off |
| 4 | 100 kΩ resistors | Two voltage dividers |

## Power wiring

```
                 Super Mini 5V pin ──────────────┬──────────── TP4056 IN+
                        ▲                        │
                        │  SS14 (cathode → 5V)   └─ 100k ─┬─ 100k ─ GND
 LiPo+ ── TP4056 B+     │                                 └──────── GPIO2 (USB present)
 LiPo− ── TP4056 B−     │
          TP4056 OUT+ ──┴── switch ── SS14 anode
          TP4056 OUT− ───────────────────────────── GND
          TP4056 IN−  ───────────────────────────── GND

 LiPo+ (TP4056 B+) ── 100k ─┬─ 100k ─ GND
                            └──────── GPIO1 (battery voltage)
```

- **When USB is plugged in**, the board runs from USB. The TP4056 takes 5 V from the 5V pin and charges the cell, and the diode keeps USB power from flowing back into the battery. Charging still works with the switch off.
- **When USB is unplugged**, the battery powers the board through the switch and the diode, into the 5V pin and then the board's 3.3 V regulator. The TP4056's input then sits below the battery voltage, so the chip goes to sleep (about 2 µA).
- **Change the charge current.** TP4056 modules ship set to 1 A, which is too much for an 800 mAh cell. Replace the PROG resistor (R3, marked `122`) with **2.4 kΩ**, which gives about 500 mA.
- **Cutoff:** at 3.4 V on the battery, the diode drop plus the regulator's dropout put the 3.3 V rail at its lower limit. The firmware goes into deep sleep below 3.4 V.

## What the battery firmware adds

- A battery icon in the top-right corner. It shows only while charging (with a bolt and a filling animation) or when the battery is under 20 %, and it blinks under 10 %.
- After 5 minutes in the asleep mood on battery, the screen and ESP go into deep sleep. A pat on the head wakes the cat with a startled chirp.
- A hard deep sleep at 3.4 V to protect the cell. Plug in USB, then pat the cat to wake it.
- Rough runtime: about 6–8 h awake with the backlight full, and weeks in deep sleep.

```bash
cd firmware && pio run -e esp32s3_supermini_battery -t upload
```

## Loaf enclosure

| File | Print | Colour idea |
|---|---|---|
| `loaf_shell.stl` | Front face on the bed, no supports | light grey tabby |
| `loaf_back_plate.stl` | Outer face on the bed | grey |
| `loaf_tail.stl` | Flat side down. Its two pegs press into the back plate, with a drop of glue | black |
| `paw.stl` ×2 | Same paws as the cube cat | pink or light grey |

**Inside, seen from the back:**
- **Left:** battery bay. The cell slides in from the back.
- **Middle:** Super Mini cradle on the floor.
- **Right wall:** TP4056 slot. The board slides in with its PCB against the wall.
- **Roof:** TTP223 channel.
- **Back plate:** piezo cup, power switch frame (glue the switch in), the USB-C hole, and two peg holes for the curled tail.

The three grooves on top are tabby stripes. On a multi-colour printer, print `3MF/loaf_shell_multicolour.3mf` and set the three stripe parts to black: they print inside the grooves, no glue. On a single-colour printer, fill the grooves with dark paint or leave them plain.

The paws snap in the same way as on the cube cat: two split pegs per paw, pushed through the front wall until they click.

---

# Rolling version: Kitten Rover

![rover](docs/rover_front.png)

A two-wheeled cat that lives on your desk. Its face is a 1.3" OLED, two N20 gear motors drive it, and a LiPo inside powers it. Pat its head and it wiggles and meows. Pat it 5 times quickly and it purrs, spins round once and is a bit dizzy afterwards. When idle it looks around and sometimes turns to look too. Join its Wi-Fi to drive it from your phone.

The rover moves on its own only by turning on the spot or by short hops that end where they started, so it won't drive off the desk by itself. When you drive it from the phone, it can.

## Parts (BOM)

| Qty | Part | Notes |
|---|---|---|
| 1 | ESP32-C3 Super Mini | 22.5 × 18 mm, no header pins. No charger on board: the TP4056 charges the cell |
| 1 | 1.3" OLED, SH1106, 128×64, I2C, 4-pin (GND VCC SCL SDA) | PCB about 35.4 × 33.5 mm. **Measure yours.** If it's an SSD1306, set `OLED_SSD1306` |
| 1 | MX1508 dual H-bridge module | About 24.7 × 21.5 mm |
| 2 | N20 gear motor, 3–6 V, 100–300 rpm | 3 mm D shaft, gearbox face with two M1.6 holes |
| 1 | 3.7 V LiPo **602035**, measured 6 × 22 × 39 mm with its protection PCB | **Measure yours.** Must be ≤ 22 mm front to back and ≤ 39 mm long. Set `BAT_T/W/L` in `cad/rover.py` |
| 1 | TTP223 touch module, passive 12 mm piezo, SS12D00 slide switch | Same as the cat |
| 2 | 100 kΩ resistors | Battery voltage divider |
| 4 | M1.6 × 4 screws | Gearbox to side wall |
| 4 | ST2.9 × 9.5 self-tapping screws, countersunk | Base to shell, up through the floor |
| 1 | M2 × 8 self-tapping screw + M2 washer | Tail |
| 2 | M2 × 4 grub (set) screws + 2 M2 hex nuts | Wheels to motor shafts (0.9 mm hex key) |
| 1 | TP4056 USB-C mini charger module (about 12.5 × 8.8 mm), with protection | **Measure yours.** Set `TP_L/W` and `TP_OVERHANG` (how far the socket sticks out past the board edge) in `cad/rover.py` |
| 1 | JST-PH 2.0 2-pin plug + socket | The LiPo's lead from the base to the TP4056 in the shell, so the base unplugs |
| — | 15 mm of 1.75 mm filament | Front wheel axle |

## Wiring

| Signal | Super Mini GPIO | Goes to |
|---|---|---|
| Touch | 4 | TTP223 `I/O` (GPIO0–5 can wake the chip from deep sleep) |
| Piezo | 1 | Piezo + (piezo − to GND) |
| Battery sense | 3 (optional) | Middle of the 100k/100k divider from the switched BAT+ to GND. Set `PIN_VBAT` in `include/pins.h`; `-1` = not fitted |
| Charging | 0 (optional) | TP4056 `CHRG` pad (red LED cathode). Set `PIN_CHRG` |
| Charged | 20 (optional) | TP4056 `STDBY` pad (green/blue LED cathode). Set `PIN_STDBY` |
| Left motor | 5, 6 | MX1508 `IN1`, `IN2` |
| Right motor | 7, 8 | MX1508 `IN3`, `IN4` |
| OLED SCL | 9 | `SCL` / `SCK` |
| OLED SDA | 10 | `SDA` |
| 3V3 / GND | 3V3 / GND | OLED VCC, TTP223 VCC, all GNDs |

```
 LiPo+ ── TP4056 B+    TP4056 OUT+ ── switch ──┬── Super Mini 5V pin
 LiPo− ── TP4056 B−                           ├── MX1508 VCC (+)
                                              └── 100k ─┬─ 100k ─ GND
                                                        └──────── battery sense pin
 TP4056 OUT− ──┬── Super Mini GND
               └── MX1508 GND (−)
```

- **Charging.** Plug USB-C into the TP4056 in the +X wall. It charges the cell whether the switch is on or off; its red LED is on while it charges and turns blue/green when full. The Super Mini's own USB-C is for flashing only.
- **Motors.** The MX1508 runs straight from the cell (3.0–4.2 V), so the motors never pull on the 3.3 V regulator. Solder a 100 nF capacitor across each motor's terminals to cut noise.
- **Pin notes.** GPIO2, 8 and 9 are strapping pins. GPIO2 is left free. GPIO9 (OLED SCL) is held high by the OLED's I2C pull-up, so the chip boots normally; don't put anything on it that pulls it low, or the board boots into download mode. GPIO8 also drives the Super Mini's blue LED, so the LED flickers while the right motor runs.

## Firmware

```bash
cd firmware_rover
pio run -t upload && pio device monitor
```

- **Remote.** Join the Wi-Fi `KittenRover` (password `testpass`) and open `http://192.168.4.1`. Hold an arrow to drive. Let go and it stops; it also stops if the phone goes quiet for 0.4 s.
- **Tuning** is at the top of `src/main.cpp`:
  - `INVERT_LEFT` / `INVERT_RIGHT`: flip one if a wheel turns the wrong way.
  - `TRIM`: makes it drive straight.
  - `MIN_PWM`: the lowest PWM at which your N20s still turn.
  - `SPIN_MS`: makes the love spin one full turn.
- **Battery.** Under 3.5 V a battery icon blinks and the moves get gentler. At 3.3 V it goes into deep sleep. After 5 minutes asleep it also goes into deep sleep. A pat wakes it up.

## Enclosure (FDM, PLA, 0.2 mm layers; tyres TPU 95A)

The source is `cad/rover.py`. To rebuild: `cad run cad/rover.py`. The STL files in `cad/STL/` are already oriented for printing:

| File | Print | Colour idea |
|---|---|---|
| `rover_shell.stl` | Top + front + sides. Top face on the bed, open bottom up, no supports | orange |
| `rover_base.stl` | L piece (floor + back wall + skid). Floor on the bed, back wall standing up, no supports | cream |
| `rover_tray.stl` | Flat | grey |
| `rover_wheel.stl` ×2 | Outer face on the bed | grey |
| `rover_tyre.stl` ×2 | Flat, TPU | black |
| `rover_ear.stl`, `rover_ear_right.stl` | Back face on the bed | pink |
| `rover_tail.stl` | Flat side down | orange |
| `rover_caster_wheel.stl` | Flat | black (TPU grips, PLA rolls smoother) |

https://claude.ai/artifact/RwTnrBHe5tXGAWB177fgFh?sk=Qwwy0uciRj8BTIa4d1P3tA

**Measure first:** the OLED module (`DISP_BOARD_W/H`, `DISP_BOARD_DZ`), the N20's gearbox hole pitch (`N20_HOLE_PITCH`) and the battery. Then rebuild.

**Two main parts. Only one wire runs between them: the LiPo's lead to the TP4056 charger in the shell. Put a small plug (JST-PH 2.0) in it so the base comes off.**

- **Shell (top + front + both sides, one print):** open underneath and at the back. Everything electrical hangs in it:
  - **Under the top:** the TTP223 between the ears (pad against a 1.2 mm thin spot: pat the cat's head),.
  - **Front wall:** OLED window and a channel the board slides up into until it meets a stop.
  - **Side walls:** each N20 gearbox screwed on with two M1.6 screws, shaft out through the wall. Power switch on the +X side. The **TP4056 charger** sits just in front of the switch, under the top, in a channel like the TTP223's: slide it in from inside towards the wall until its USB-C is in the hole in the side wall (above the wheel), then a dab of hot glue. Piezo in a cup on the -X side, behind a small grille (the cat talks from its cheek).
  - **Tray (drawer):** slides in from the back along a rail on each side wall until it meets the front stops. The base's back wall closes it in, so it can't move once the base is on, and it slides out again whenever the base is off. ESP32-C3 at the back on +X, MX1508 on -X. There's no hole for the ESP32's USB-C: take the base off and slide the drawer out to program it.
  - Four screw bosses low in the corners take the base.
  - **Back edge of the top:** tabs inside and a thin lip outside form a groove. The base's back wall has a matching step along its top edge, so it sits in the groove (lap joint) and can't bow in or out. The outside stays flush.
- **Base (L piece: floor + back wall, one print):** the floor sits inside the shell's walls and the back wall closes the back up to the top. It carries the **LiPo** glued flat on the floor (a snap lip at each end also clicks over the cell) and the front wheel with its holder arms. The underside of the floor is a flat plinth 1.5 mm off the desk, set in from the walls: it is the skid (it stops the cat rocking back when it brakes), it prints with the base, and it is the face on the print bed. One short U holder under each motor (gearbox and can end, just past the battery's end wall) closes round it as the base goes on: the middle post pushes the motor up and the two side walls stop it twisting. Two posts hold the OLED board up. 4× ST2.9 × 9.5 up through the floor into the shell.
- **Front wheel:** 10 mm wheel on a 1.75 mm filament axle between two arms in the floor pocket. The rover stands on the two drive wheels and this wheel. The base's plinth sits 1.5 mm off the desk and stops it rocking back when it brakes.

## Child safety

Designed so no small part comes off a closed rover without a screwdriver:

- **Ears:** pushed up through the top from inside. A flange under the top stops them pulling out.
- **Tail:** held by an M2 screw from inside the top.
- **Front wheel:** its axle is threaded in from inside the base through closed holes in the pocket wall and arms (no snap slot).
- **Skid:** part of the base, nothing to come off.
- **Charging hole:** no plug or cap on purpose (it would be a loose small part). The hole is in the +X side wall, 9.5 × 3.9 mm, too small for a finger, and only the 5 V USB-C socket sits in it.
- **Inside parts:** the LiPo, charger, boards and wires are all inside the base and shell, behind the four ST2.9 screws.
- **Wheels:** a solid web on the outer face, so no finger reaches between the spokes and the side wall.
- **LiPo and boards:** reachable only after removing four ST2.9 screws. Outside bottom edge chamfered.

Not covered by the print: use a LiPo with a protection circuit (PCM), charge only with a protected charger and never unattended. The drive wheels are held by a set screw on each shaft, hidden under the tyre. This is not a certified toy (EN 71 / ASTM F963 / EN 62115) and is not for children under 3.

## Assembly

The shell goes top-down on the bench for steps 3–7; everything goes in from the open bottom and back. The order matters, because each part blocks the way to the one before it.

1. Flash the firmware and test everything on a breadboard first. Set `INVERT_*` so both wheels turn forward.
2. **Base: front wheel and skid.** Hold the 10 mm wheel between the two arms in the pocket. From inside, push the 1.75 mm filament along the floor groove, through the pocket wall, the first arm, the wheel, the second arm and the far pocket wall. Trim both ends flush with the pocket wall. The arms grip the filament; the wheel must spin freely. Drop the two rear skids through their floor holes from inside so their flanges sit in the counterbores. Then the TP4056: parts facing forward, socket at the bottom, slide it down between the two side guides against the back wall until the socket drops into the floor hole. Hot glue the PCB to the back wall: nothing else holds it up.
3. **Under the top.** Slide the TTP223 into its channel from the back, pad side against the top, until it meets the front stop. Push each ear up through its slot from inside until its flange sits under the top. Stand the tail's stem in its slot and drive an M2 × 8 screw with a washer up into it from inside.
4. **Motors.** Solder the capacitors and wires. Put each motor in from below, shaft out through its wall, and screw the gearbox on (M1.6 × 4).
5. **OLED.** Slide the board up its channel, glass toward the window, until it meets the stop.
6. **Switch and piezo.** Glue the switch into its frame (lever out through the +X wall). Press the piezo into its cup on the -X wall with a drop of glue.
7. **Tray.** Put the ESP32-C3 and MX1508 on the tray (a dab of glue or foam tape) and slide it in from the back along the side rails until it meets the front stops. Wire everything up. The wires pass through the two slots near the tray's front corners and the gap at its front centre.
8. **Battery.** Solder the LiPo to the TP4056's B+/B−, then glue it flat on the floor in its bay (in front of the charger) and press until both end lips click over it. The TP4056's OUT+/OUT− lead (with the JST plug) is the one cable to the shell: plug it into the ESP32 side.
9. **Close.** Lower the shell onto the base (or push the base up into the shell): the floor fits inside the walls and the back wall's top edge goes into the groove under the top. Drive 4× ST2.9 × 9.5 up through the floor into the corner bosses.
10. **Wheels.** Drop an M2 nut into the slot on each wheel's hub (inner face) and start the grub screw into it from the rim hole. Press the wheel onto the shaft (D bore) with the screw facing the shaft's flat. Tighten through the rim hole with a 0.9 mm hex key, then stretch the tyre on: it covers the hole.


