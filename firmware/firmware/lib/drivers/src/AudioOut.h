#pragma once
#include <Arduino.h>

// Sends audio to the PCM5102A over I2S.
//
// I2S is 3 wires: BCK (bit clock), LRCK (left/right clock, aka WS or LCK)
// and DIN (the data). The ESP32 is the clock master. The PCM5102A builds
// its own master clock from BCK because its SCK pin is tied to GND.
//
// We send 32-bit slots with the 16-bit sample in the top half. 64 bit clocks
// per frame is the format the PCM5102A likes best.
//
// write() blocks until the DMA has room. That's what paces the audio task:
// it can never run ahead of the DAC.
class AudioOut {
public:
  bool begin(int bck, int lrck, int din, int sampleRate, int dmaBuffers, int dmaLen,
             bool swapLR = false);
  void write(const float *mono, int n);                         // same on L and R
  void writeStereo(const float *left, const float *right, int n);

private:
  static int32_t toSlot(float x);
  int32_t buf_[2 * 256];
  bool swap_ = false;
};
