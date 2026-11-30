#pragma once
#include <cstdint>

// A snare drum made from math, so there's no sample file to store.
//
// A snare is two things at once:
//   body:   a short low "thump" (two sine waves that drop in pitch)
//   rattle: a burst of noise from the snare wires, high-passed
// Both fade out fast. Play with the numbers in SnareSynth.cpp to change the sound.
//
// Up to 6 hits can ring at once. A new hit steals the oldest one.
class SnareSynth {
public:
  explicit SnareSynth(float sampleRate);
  void trigger(float gain);            // start a hit right now
  void render(float *out, int n);      // ADD n samples of sound into out (mono)
  int activeVoices() const;

private:
  struct Voice {
    bool on = false;
    float gain = 0.f;
    float t = 0.f;                          // seconds since the hit
    float ph1 = 0.f, ph2 = 0.f;             // sine phases, 0..1
    float envTone = 0.f, envNoise = 0.f, envPitch = 0.f;
    float hp = 0.f, prevNoise = 0.f, lp = 0.f;  // noise filters
    uint32_t age = 0;
  };
  static constexpr int kVoices = 6;
  static constexpr int kTable = 1024;

  float sine(float phase) const;  // fast table lookup, phase 0..1
  float noise();                  // white noise -1..1

  float sr_, dt_;
  float kTone_, kNoise_, kPitch_;  // per-sample decay multipliers
  float hpA_, lpA_;                // filter coefficients
  Voice v_[kVoices];
  uint32_t ageCounter_ = 0;
  uint32_t rng_ = 0x12345678u;
  float table_[kTable + 1];
};
