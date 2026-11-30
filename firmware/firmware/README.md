# refill Snare Roll FX firmware

ESP32 firmware for the snare roll box. Classic ESP32 (Freenove WROOM-32E), PCM5102A DAC,
16x4 I2C LCD, 8-digit 7-segment display, 74HC595 step LEDs, 4 MX pads, EC11 encoder, 2 pots.

**Start with [TESTING.md](TESTING.md).** It walks you through every breadboard test, in order.

## Folder map

```
firmware/
  platformio.ini        one env per program (the app, 9 hardware tests, laptop tests)
  include/pins.h        the rev C pin map
  include/config.h      settings: display chip, LCD address, encoder, audio
  lib/core/             the brain: tempo, tap tempo, rolls, snare sound, filter.
                        Plain C++, no Arduino, so it runs on your laptop too.
  lib/drivers/          hardware: LCD, 8-digit display, LEDs, pads, encoder, pots, I2S
  src/app/main.cpp      the real firmware
  src/hwtest/           t01 to t09, one small program per breadboard block
  src/render/           laptop tool that renders a demo .wav with the real engine
  test/test_core/       laptop tests for lib/core
```

## Controls

| Control | Does |
|---|---|
| Hold PAD 1 / 2 / 3 / 4 | Roll at 1/4, 1/8, 1/16, 1/32. Hits always land on the grid. |
| Turn TEMPO | BPM up or down 0.1 per click. Spin fast for 1.0 steps. |
| Tap TEMPO | Tap tempo. Every tap also lines up the beat. First tap after a 2 s pause = beat 1. |
| Hold TEMPO + turn | Nudge the beat 2 ms later (right) or earlier (left) per click. |
| Hold TEMPO about 1 s | Metronome click on or off. Cue the channel to check sync. |
| FILTER | Left = low-pass, right = high-pass, middle = off. |
| VOLUME | Roll volume. |

LCD: BPM, beat in the bar, roll rate, filter and volume. 8-digit: BPM and beat (`128.00  3`).
Step LEDs: one per 1/8 note across the bar. All 8 flash with each roll hit.

## How the timing works

The audio task renders 64 samples at a time. A beat clock counts in beats and moves forward
with every sample, so timing comes from the DAC's clock, not `millis()`. Rendering runs about
10 ms ahead of what you hear (the DMA buffer). Pad presses and taps are stamped with the
sample you were *hearing*, so quantize and tap tempo line up with the music, not with the buffer.

Pads, encoder and pots are read every 1 ms in their own task. They send events through a queue.
Only the audio task changes the engine. The screens update in `loop()`, the slowest task, so a
slow LCD write can never delay a pad.

## Change the sound

All the snare numbers are at the top of `lib/core/src/SnareSynth.cpp`: body pitch, decay times,
noise brightness and mix. Change one, run `pio run -e render`, run the program and listen to
`roll_demo.wav`. No hardware needed.

## Commands

```
pio test -e native                          laptop tests (22 of them)
pio run -e render                           build the demo renderer, then run .pio/build/render/program
pio run -e t01_hello -t upload -t monitor   any hardware test: build, upload, open serial
pio run -e app -t upload -t monitor         the real firmware
```
