#pragma once
// Settings you might change. Most can also be set in platformio.ini with
// build_flags = -D NAME=value

// ---- 8-digit display chip -------------------------------------------------
// Read the chip name on your display board, then set DISPLAY_CHIP in
// platformio.ini (it's in the [esp32] section).
#define CHIP_MAX7219 1
#define CHIP_TM1638 2
#define CHIP_TM1637 3
#ifndef DISPLAY_CHIP
#define DISPLAY_CHIP CHIP_MAX7219
#endif

// 1 if the digits come out in reverse order (MAX7219 boards differ)
#ifndef DISPLAY_REVERSE
#define DISPLAY_REVERSE 0
#endif

// Half a clock period for the display wires, in microseconds. The level
// shifters slow the edges down a little, so we don't rush. Raise to 10 if
// you see random segments.
#ifndef DISPLAY_BIT_US
#define DISPLAY_BIT_US 4
#endif

// ---- LCD -------------------------------------------------------------------
#define LCD_COLS 16
#define LCD_ROWS 4
// 0 = find the backpack automatically. Or set it, like 0x27 or 0x3F.
#ifndef LCD_ADDR
#define LCD_ADDR 0
#endif

// ---- Encoder ---------------------------------------------------------------
// Raw steps per click. Most EC11s are 4. If one click moves 2 or more
// numbers, try 2. Test t04_encoder shows you the raw count.
#ifndef ENC_STEPS_PER_DETENT
#define ENC_STEPS_PER_DETENT 4
#endif
// 1 if turning clockwise makes the BPM go DOWN
#ifndef ENC_REVERSE
#define ENC_REVERSE 0
#endif

// ---- Audio -----------------------------------------------------------------
#define SAMPLE_RATE 44100
#define AUDIO_BLOCK 64     // samples per render block (1.45 ms)
#define DMA_BUFFERS 6
#define DMA_BUFFER_LEN 64
// How far rendering runs ahead of what you hear. Taps and pad presses are
// corrected by this much so they line up with the music.
#define LATENCY_FRAMES (DMA_BUFFERS * DMA_BUFFER_LEN + AUDIO_BLOCK)
// 1 if test t09 plays "left" out of the RIGHT jack
#ifndef AUDIO_SWAP_LR
#define AUDIO_SWAP_LR 0
#endif

// ---- Controls --------------------------------------------------------------
#define BPM_STEP_SLOW 0.1f   // one encoder click
#define BPM_STEP_FAST 1.0f   // clicks less than FAST_TURN_MS apart
#define FAST_TURN_MS 35
#define NUDGE_MS_PER_CLICK 2.0f  // hold the encoder down and turn
#define LONG_PRESS_MS 900        // hold the encoder this long = click on/off
#define PAD_LOCKOUT_MS 8         // ignore switch bounce for this long

// Serial debug prints (115200 baud). 0 = off.
#ifndef DEBUG_PRINTS
#define DEBUG_PRINTS 1
#endif
