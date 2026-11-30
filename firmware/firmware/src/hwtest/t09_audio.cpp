// t09_audio: the DAC and the RCA jacks.
// Wire: DAC label to label (SCK -> GND, BCK -> 18, DIN -> 23, LCK -> 19,
//       VIN -> 5V, GND -> GND). DAC L/G/R pads -> the RCA jacks.
// Listen through a Prime 4 channel (or headphones on the DAC's jack for a
// quick check). Start with the channel turned DOWN.
// Pass, in a loop of 5 parts, 2.5 s each:
//   1. tone in the LEFT (white) jack only
//   2. tone in the RIGHT (red) jack only
//   3. tone in both
//   4. snare hits on quarter notes at 120 BPM
//   5. a 1/16 snare roll
// If parts 1 and 2 are swapped, set AUDIO_SWAP_LR=1.
#include <Arduino.h>
#include <cmath>
#include "AudioOut.h"
#include "SnareSynth.h"
#include "config.h"
#include "pins.h"

static AudioOut out;
static SnareSynth snare(SAMPLE_RATE);
static uint32_t frame = 0;
static float phase = 0.f;
static int lastPart = -1;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== t09_audio ===");
  if (!out.begin(PIN_I2S_BCK, PIN_I2S_LRCK, PIN_I2S_DIN, SAMPLE_RATE, DMA_BUFFERS, DMA_BUFFER_LEN,
                 AUDIO_SWAP_LR)) {
    Serial.println("I2S failed to start");
  }
}

void loop() {
  const uint32_t partLen = (uint32_t)(SAMPLE_RATE * 2.5);
  const char *names[5] = {"1. LEFT only (white jack)", "2. RIGHT only (red jack)", "3. both",
                          "4. snare, quarter notes", "5. snare, 1/16 roll"};
  float L[AUDIO_BLOCK], R[AUDIO_BLOCK], s[AUDIO_BLOCK];
  int part = (int)((frame / partLen) % 5);
  if (part != lastPart) {
    lastPart = part;
    Serial.println(names[part]);
  }
  if (part < 3) {
    for (int i = 0; i < AUDIO_BLOCK; i++) {
      phase += 440.f / SAMPLE_RATE;
      if (phase >= 1.f) phase -= 1.f;
      float v = 0.3f * sinf(6.2831853f * phase);
      L[i] = (part == 0 || part == 2) ? v : 0.f;
      R[i] = (part == 1 || part == 2) ? v : 0.f;
    }
  } else {
    // Snare hits: quarter = every 22050 samples at 120 BPM, 1/16 = every 5512.5
    double every = (part == 3) ? SAMPLE_RATE * 0.5 : SAMPLE_RATE * 0.125;
    for (int i = 0; i < AUDIO_BLOCK; i++) s[i] = 0.f;
    int pos = 0;
    for (int i = 0; i < AUDIO_BLOCK; i++) {
      double f = (double)(frame % partLen) + i;
      if (std::fmod(f, every) < 1.0) {
        snare.render(s + pos, i - pos);
        pos = i;
        snare.trigger(0.8f);
      }
    }
    snare.render(s + pos, AUDIO_BLOCK - pos);
    for (int i = 0; i < AUDIO_BLOCK; i++) L[i] = R[i] = s[i];
  }
  out.writeStereo(L, R, AUDIO_BLOCK);
  frame += AUDIO_BLOCK;
}
