// Renders a 4-bar demo to a .wav file on your laptop, using the exact same
// engine code the ESP32 runs. Listen to it to hear the rolls and the filter
// before any hardware shows up.
//
//   pio run -e render
//   .pio/build/render/program            (Windows: program.exe)
//   -> writes roll_demo.wav in the current folder
//
// Bar 1: 1/4 roll   Bar 2: 1/8 roll   Bar 3: 1/16 roll   Bar 4: 1/32 roll with a
// high-pass sweep, like a build-up. The click is on so you can hear the beat.
#include <cstdint>
#include <cstdio>
#include <vector>
#include "AudioEngine.h"

static void writeWav(const char *path, const std::vector<int16_t> &pcm, int sr) {
  FILE *f = std::fopen(path, "wb");
  if (!f) { std::perror(path); return; }
  uint32_t dataBytes = (uint32_t)pcm.size() * 2;
  uint32_t riff = 36 + dataBytes;
  uint16_t fmt = 1, ch = 1, bits = 16, align = 2;
  uint32_t fmtLen = 16, rate = (uint32_t)sr, byteRate = (uint32_t)sr * 2;
  std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVE", 1, 4, f);
  std::fwrite("fmt ", 1, 4, f); std::fwrite(&fmtLen, 4, 1, f); std::fwrite(&fmt, 2, 1, f);
  std::fwrite(&ch, 2, 1, f); std::fwrite(&rate, 4, 1, f); std::fwrite(&byteRate, 4, 1, f);
  std::fwrite(&align, 2, 1, f); std::fwrite(&bits, 2, 1, f);
  std::fwrite("data", 1, 4, f); std::fwrite(&dataBytes, 4, 1, f);
  std::fwrite(pcm.data(), 2, pcm.size(), f);
  std::fclose(f);
}

int main() {
  const int SR = 44100, BLOCK = 64;
  const double BPM = 128.0;
  AudioEngine eng((float)SR, 0);
  eng.handle({EngineEvent::SetBpm, 0, 0, (float)BPM});
  eng.handle({EngineEvent::ToggleClick, 0, 0, 0.f});
  eng.setVolume(0.9f);

  const double framesPerBeat = SR * 60.0 / BPM;
  const int64_t total = (int64_t)(framesPerBeat * 4 * 5);  // 4 bars + 1 bar of tail
  std::vector<int16_t> pcm;
  pcm.reserve((size_t)total);
  float buf[BLOCK];
  int held = -1;

  for (int64_t f = 0; f < total; f += BLOCK) {
    double beat = f / framesPerBeat;
    int bar = (int)(beat / 4.0);
    int want = (bar < 4) ? bar : -1;  // bar 0 -> pad 0 (1/4) ... bar 3 -> pad 3 (1/32)
    if (want != held) {
      if (held >= 0) eng.handle({EngineEvent::PadUp, (int8_t)held, f, 0.f});
      if (want >= 0) eng.handle({EngineEvent::PadDown, (int8_t)want, f, 0.f});
      held = want;
    }
    // High-pass sweep across bar 4
    float knob = (bar == 3) ? (float)((beat - 12.0) / 4.0) : 0.f;
    eng.setFilter(knob);
    eng.render(buf, BLOCK);
    for (float s : buf) pcm.push_back((int16_t)(s * 32767.f));
  }
  writeWav("roll_demo.wav", pcm, SR);
  std::printf("wrote roll_demo.wav: %.1f s, %u snare hits\n", pcm.size() / (double)SR,
              (unsigned)eng.status().hits);
  return 0;
}
