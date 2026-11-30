# Testing guide

Build one block on the breadboard, upload its test, check that it passes, then add the next
block. Don't skip ahead. When something breaks, you'll know it's the last thing you added.

Pin numbers, part numbers (R9, Q1...) and colors match `hardware/wiring/WIRING_revC.pdf`.
Wire colors: **red = 5V, orange = 3V3, black = GND.** Anything else = a signal.

---

## 0. One-time setup

1. Install **VS Code**, then the **PlatformIO IDE** extension from the Extensions tab.
2. Open the `firmware` folder (the one with `platformio.ini`) in VS Code.
3. Plug in the ESP32 with a USB cable that does data, not just charging.
   - No port shows up? Your board's USB chip is probably a **CH340**. Install the CH340 driver
     and plug it in again.
4. Open a PlatformIO terminal (the PlatformIO icon, then *New Terminal*). Every command below
   goes there.

The first ESP32 build downloads the toolchain. That takes a few minutes, once.

**Running a test:**

```
pio run -e t01_hello -t upload -t monitor
```

That builds, uploads and opens the serial monitor at 115200. **Ctrl+C** closes the monitor.
Swap `t01_hello` for any test name.

- **Upload says "Failed to connect"?** Hold the **BOOT** button on the ESP32 while it says
  `Connecting...`, then let go.
- **A few garbage characters right after a reset are normal.** That's the chip's boot message
  at a different speed. Steady garbage means the monitor speed is wrong. It should be 115200,
  and `platformio.ini` already sets that.

---

## 1. Laptop tests (no hardware)

You can do this today. It tests the brain: tempo, tap tempo, quantize, rolls, snare, filter.

You need a C++ compiler on your laptop:

- **Mac:** `xcode-select --install`
- **Windows:** install MSYS2 and its `mingw-w64-ucrt-x86_64-gcc` package, then add its `bin`
  folder to PATH.

```
pio test -e native
```

**Pass:** it ends with 22 test cases passing and no failures.

Then listen to the engine:

```
pio run -e render
.pio/build/render/program        (Windows: .pio\build\render\program.exe)
```

That writes `roll_demo.wav`. Bar 1 rolls 1/4 notes, bar 2 1/8, bar 3 1/16 and bar 4 1/32 with
a high-pass sweep. There's a click on every beat.

**Pass:** every snare hit sits on the click grid, and nothing crackles or clips.

---

## 2. Breadboard base

- The ESP32 is too wide for one breadboard. **Push two breadboards together** and put one pin
  row in each.
- Run the ESP32 **3.3V** pin to one long rail. That's the **3V3 rail**.
- Run the **5V** pin (find it in test t01) to another rail. That's the **5V rail**.
- Connect every blue rail to an ESP32 **GND** pin.
- **C1 (100 uF)** goes across 5V and GND. The stripe side goes to GND.
- **C2** (104) goes across 5V and GND. **C3** and **C4** (104) go across 3V3 and GND.

> **Never connect 5V to a GPIO pin.** The LCD and display only ever connect through the 2N7000s.

---

## 3. t01_hello: is it alive, and where's 5V?

**Wire:** nothing. Just USB.

```
pio run -e t01_hello -t upload -t monitor
```

**Pass:** a line every second, like
`[3] ESP32-D0WD-V3 rev 3, 2 cores, 240 MHz, flash 4096 KB, free RAM ...`.

**Then:** set the multimeter to DC volts. Put black on a GND pin. Touch red to each of pins
16-20 on the 3V3 side of the board. The one reading about 5 V is your **5V pin**. 4.6 to 5.1 is
fine. Write it down. The 5V rail and the PCB's 5V jumper both use it.

---

## 4. t02_leds: step LEDs

**Wire:**

| 74HC595 pin | Goes to |
|---|---|
| 16 (VCC) | 3V3 rail |
| 10 (MR) | 3V3 rail |
| 8 (GND) | GND |
| 14 (DS) | GPIO16 |
| 11 (SHCP) | GPIO17 |
| 12 (STCP) | GPIO4 |
| 13 (OE) | GPIO15, **plus R19 (10k) from pin 13 to 3V3** |
| 15, 1-7 (QA-QH) | 330 ohm, then LED long leg. LED short leg to GND. QA = LED 1 ... QH = LED 8 |

The notch on the chip marks the pin 1 end. Pin 1 is left of the notch when the notch points up.

```
pio run -e t02_leds -t upload -t monitor
```

**Pass:**

- All LEDs stay off for the first 1.5 s.
- Then LED 1 to 8 light one at a time, in order.
- Then all of them light, then a binary count runs.

**If not:**

- **Random LEDs at power-up:** R19 is missing.
- **Order scrambled:** check QA-QH. QA is pin 15, on the other side of the chip from QB-QH.
- **One LED dead:** it's in backwards. The long leg goes to the resistor.

---

## 5. t03_pads: the 4 pads

**Wire:** use 4 kit buttons for now. Each one goes between its GPIO and GND, with a **10k from
the GPIO to 3V3**. Use two legs that are **diagonally opposite** on the button. That pair always
works, whichever way the button sits.

| Pad | GPIO | Pull-up |
|---|---|---|
| PAD 1 | 34 | R23 |
| PAD 2 | 35 | R24 |
| PAD 3 | 32 | R25 |
| PAD 4 | 33 | R26 |

```
pio run -e t03_pads -t upload -t monitor
```

**Pass:**

- At startup all 4 read `1`.
- Each press prints its pad **once** with `down`, and each release prints `up` once.
- Nothing prints when you're not touching anything.

**If not:**

- **A pad reads 0 at idle:** its pull-up is missing, or the button is turned 90 degrees and
  always closed. Use diagonally opposite legs.
- **Random presses on 34 or 35:** these pins have no pull-up of their own, so R23 and R24 must
  be there.

---

## 6. t04_encoder: TEMPO

**Wire:** the side with 3 pins is A, C, B. C is the middle one.

| Encoder pin | Goes to |
|---|---|
| A | GPIO25, plus R20 (10k) to 3V3 |
| B | GPIO26, plus R21 (10k) to 3V3 |
| C (middle) | GND |
| push pin 1 | GPIO27, plus R22 (10k) to 3V3 |
| push pin 2 | GND |

```
pio run -e t04_encoder -t upload -t monitor
```

**Pass:**

- One click = `clicks +1` or `-1`, and clockwise says `CLOCKWISE`.
- Each push prints `DOWN` and `UP`.
- `raw steps since last` reads 4 per click.

**If not:**

- **Backwards:** add `-D ENC_REVERSE=1` under `build_flags` in `platformio.ini`.
- **Raw steps read 2 per click:** add `-D ENC_STEPS_PER_DETENT=2`.
- **Skips or double counts:** check the 10k pull-ups on A and B.

---

## 7. t05_pots: FILTER and VOLUME

**Wire:** hold the pot with the shaft pointing at you and the lugs down.

| Lug | Goes to |
|---|---|
| right | 3V3 |
| middle | GPIO36 (FILTER) or GPIO39 (VOLUME). Plus a 104 cap (C5 / C6) from the middle lug to GND |
| left | GND |

```
pio run -e t05_pots -t upload -t monitor
```

**Pass:**

- Fully left reads 0%, fully right reads 100%, and clockwise goes up.
- With your hand off, the number moves less than about 1%.
- FILTER reads about `+0.00` in the middle.

**If not:**

- **Backwards:** swap the two outer lugs.
- **Jumpy:** the 104 cap on the middle lug is missing.
- **Stuck at 0 or 4095:** the middle lug isn't wired to the GPIO.

---

## 8. The LCD

### 8a. Build two level shifters

The LCD runs on 5V. The ESP32 runs on 3.3V and 5V would damage it. A **2N7000 level shifter**
sits between them. You'll build this "cell" 2 times here and 3 more times for the display.

**One level shifter cell:**

1. Put a 2N7000 in the breadboard with the **flat face toward you, legs down**. From left to
   right the legs are **S G D**. Each leg goes in its own column.
2. **G** column: jumper to the **3V3 rail**.
3. **S** column: jumper to the **ESP32 GPIO**. Also put a **5.1k from S to the 3V3 rail**.
4. **D** column: jumper to the **LCD or display pin**. Also put a **5.1k from D to the 5V rail**.

That's it: 1 MOSFET + 2 resistors per signal. Either side can pull the line low, and each side
only ever sees its own voltage.

### 8b. Wire the LCD

| Cell | ESP32 side (S) | S pull-up | Part side (D) | D pull-up |
|---|---|---|---|---|
| Q1 | GPIO21 | R9 5.1k to 3V3 | backpack **SDA** | R10 5.1k to 5V |
| Q2 | GPIO22 | R11 5.1k to 3V3 | backpack **SCL** | R12 5.1k to 5V |

Then backpack **VCC to the 5V rail** and **GND to GND**.

### 8c. t06_i2c_scan

```
pio run -e t06_i2c_scan -t upload -t monitor
```

**Pass:** one address shows up, usually `0x27` or `0x3F`.

**If nothing shows up:**

- SDA and SCL are swapped. Swap the two wires at the backpack.
- A 2N7000 is in backwards. Flat face toward you = S G D.
- A gate isn't on 3V3.
- The backpack has no 5V.

### 8d. t07_lcd

```
pio run -e t07_lcd -t upload -t monitor
```

**Pass:**

- 4 rows show `ROW1` to `ROW4`, each starting at the far left with all 16 columns used.
- The backlight blinks 3 times.
- Then `t07 LCD OK` shows with a moving bar on row 4.

**If not:**

- **Backlight on but no text:** turn the **contrast screw** on the blue backpack slowly with a
  small screwdriver. This is the most common one.
- **Rows 3 and 4 shifted sideways:** your screen is really 20 wide. Set `LCD_COLS` to 20 in
  `include/config.h`.
- **Random characters:** a loose wire on SDA or SCL.

---

## 9. The 8-digit display

### 9a. Find your chip

Read the chip name on the display board, then set it in `platformio.ini`, under
`[esp32]` in `build_flags`:

| Chip on the board | Setting |
|---|---|
| MAX7219 | `-D DISPLAY_CHIP=1` |
| TM1638 (usually has 8 buttons and 8 LEDs too) | `-D DISPLAY_CHIP=2` |
| TM1637 (usually 4 or 6 digits) | `-D DISPLAY_CHIP=3` |

### 9b. Build three level shifters

Same cell as 8a, 3 times. Here the D-side pull-ups go to **5V**. That's DISP VCC, and on the PCB
it's set by the DISP VCC jumper.

| Cell | ESP32 side (S) | S pull-up | Part side (D) | D pull-up |
|---|---|---|---|---|
| Q3 | GPIO14 | R13 5.1k to 3V3 | display **D1** | R14 5.1k to 5V |
| Q4 | GPIO13 | R15 5.1k to 3V3 | display **D2** | R16 5.1k to 5V |
| Q5 | GPIO5 | R17 5.1k to 3V3 | display **D3** | R18 5.1k to 5V |

### 9c. Wire D1-D3 to your chip's pins

| | MAX7219 board | TM1638 board | TM1637 board |
|---|---|---|---|
| D1 (from Q3) | DIN | STB | CLK |
| D2 (from Q4) | CS (or LOAD) | CLK | DIO |
| D3 (from Q5) | CLK | DIO | not used |
| VCC | 5V rail | 5V rail | 5V rail |
| GND | GND | GND | GND |

MAX7219 boards have a header on each end. Use the **IN** end, the one with **DIN**. The other
end says DOUT.

### 9d. t08_display

```
pio run -e t08_display -t upload -t monitor
```

**Pass, in order:**

1. Every segment and dot lights: `8.8.8.8.8.8.8.8.`
2. Digits fill in `1`, `12`, `123` ... from the **left**.
3. It dims, then brightens.
4. `rEFiLL`, then `128.00  1` counting beats 1 to 4.

On a TM1638, pressing a button also prints `S1`-`S8` and lights the LED above it.

**If not:**

- **Fills from the right:** add `-D DISPLAY_REVERSE=1` (replace the `=0` line).
- **Nothing at all:**
  - Check the chip setting first.
  - Check the D1/D2/D3 wiring against the 9c table.
  - Check that the 2N7000s are S G D with the flat face toward you.
  - On a MAX7219, make sure you used the IN header.
- **Random or flickering segments:** add `-D DISPLAY_BIT_US=10` to slow the clock down.
- **TM1637 shows digits in a strange order:** that's common on the 6-digit boards. It works
  fine on 4-digit boards.

---

## 10. t09_audio: DAC and RCA jacks

**Wire:**

| DAC pin | Goes to |
|---|---|
| SCK | GND |
| BCK | GPIO18 |
| DIN | GPIO23 |
| LCK | GPIO19 |
| GND | GND |
| VIN | 5V rail |
| L pad | white (left) RCA, center lug |
| R pad | red (right) RCA, center lug |
| G pad | both RCA ground lugs |

Plug the RCA jacks into a spare line input on the Prime 4. **Start with that channel all the
way down.** You can also do a quick check with headphones in the DAC's own jack.

```
pio run -e t09_audio -t upload -t monitor
```

**Pass:** it loops through 5 parts, 2.5 s each. The monitor prints which part is playing.

1. Tone in the **left** only.
2. Tone in the **right** only.
3. Tone in both.
4. Snare on quarter notes.
5. A 1/16 snare roll.

**If not:**

- **Left and right swapped:** add `-D AUDIO_SWAP_LR=1`.
- **Silent:**
  - Check the 4 solder pads on the back of the DAC: 1 = L, 2 = L, 3 = H, 4 = L.
    Pad 3 (XSMT) on L means muted.
  - Check that SCK goes to GND and VIN to 5V.
- **Loud buzz or hiss:** BCK and LCK are swapped, or the DAC's GND is missing.

---

## 11. Everything: the app

All blocks wired at once.

```
pio run -e app -t upload -t monitor
```

**Pass:**

1. The LCD shows `refill SNARE FX`, the display shows `rEFiLL`, and then both show `128.00`.
2. The step LEDs walk across all 8, one bar per lap. The beat number counts 1-4.
3. **Turn TEMPO:** the BPM moves 0.1 per click. Spin fast and it moves in 1.0 steps.
4. **Hold PAD 3:** a 1/16 roll plays. It starts on the next 1/16, so it's in time.
5. **Hold PAD 3, then also press PAD 4:** it switches to 1/32. Let go of PAD 4 and it goes back
   to 1/16.
6. **FILTER:** left gets darker, right gets thinner, the middle is clean.
7. **VOLUME** works.
8. **Hold TEMPO about 1 s:** the click turns on and the LCD says `CLICK`.
9. **Sync test:**
   - Play a track on the Prime 4.
   - Turn TEMPO to its BPM (shown on the Prime 4).
   - **Tap TEMPO on the beat** a few times. The first tap = beat 1.
   - Turn the click on and cue the effect channel in your headphones.
   - The click should sit on the kick. If it's a hair late or early, **hold TEMPO and turn** to
     nudge it 2 ms at a time.
10. Nothing glitches or resets with everything running.

---

## 12. Moving to the PCB

1. Before plugging in the ESP32, do the beep test from the wiring guide: 5V to GND, 3V3 to GND
   and 5V to 3V3 should not beep.
2. Bridge the 5V jumper next to the pin you found in t01, and nothing else.
3. Plug in the ESP32 alone. Run **t01**.
4. Add one header's parts at a time and rerun that block's test. LEDS = t02, PADS = t03,
   TEMPO = t04, FILTER + VOLUME = t05, LCD I2C = t06 + t07, DISPLAY = t08, DAC = t09.
5. Then the **app**.
