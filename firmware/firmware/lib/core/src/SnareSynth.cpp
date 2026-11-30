#include "SnareSynth.h"
#include <cmath>

namespace {
// The sound. Tweak these.
constexpr float kBodyHz1 = 180.f;      // low body tone
constexpr float kBodyHz2 = 330.f;      // second body tone
constexpr float kPitchDrop = 0.6f;     // how far the body pitch falls at the start
constexpr float kToneDecay = 0.055f;   // seconds for the body to fade (to 37%)
constexpr float kNoiseDecay = 0.13f;   // seconds for the rattle to fade
constexpr float kPitchDecay = 0.012f;  // seconds for the pitch drop
constexpr float kNoiseHpHz = 1400.f;   // rattle high-pass, lower = fatter
constexpr float kNoiseLpHz = 9000.f;   // rattle low-pass, lower = darker
constexpr float kToneMix = 0.45f;
constexpr float kNoiseMix = 0.75f;
constexpr float kMaxSeconds = 0.6f;    // a hit is dead after this
constexpr float kTwoPi = 6.283185307f;
}  // namespace

SnareSynth::SnareSynth(float sampleRate) : sr_(sampleRate), dt_(1.f / sampleRate) {
  kTone_ = std::exp(-dt_ / kToneDecay);
  kNoise_ = std::exp(-dt_ / kNoiseDecay);
  kPitch_ = std::exp(-dt_ / kPitchDecay);
  // One-pole filter coefficients
  float rc = 1.f / (kTwoPi * kNoiseHpHz);
  hpA_ = rc / (rc + dt_);
  lpA_ = 1.f - std::exp(-kTwoPi * kNoiseLpHz * dt_);
  for (int i = 0; i <= kTable; i++) table_[i] = std::sin(kTwoPi * i / kTable);
}

float SnareSynth::sine(float phase) const {
  float x = phase * kTable;
  int i = (int)x;
  float f = x - i;
  return table_[i] + (table_[i + 1] - table_[i]) * f;
}

float SnareSynth::noise() {
  // xorshift32: a tiny, fast random number generator
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return (float)(int32_t)rng_ * (1.f / 2147483648.f);
}

void SnareSynth::trigger(float gain) {
  // Use a free voice, or steal the oldest one.
  int pick = 0;
  for (int i = 0; i < kVoices; i++) {
    if (!v_[i].on) { pick = i; break; }
    if (v_[i].age < v_[pick].age) pick = i;
  }
  Voice &v = v_[pick];
  v = Voice();
  v.on = true;
  v.gain = gain;
  v.envTone = 1.f;
  v.envNoise = 1.f;
  v.envPitch = 1.f;
  v.age = ++ageCounter_;
}

void SnareSynth::render(float *out, int n) {
  for (int k = 0; k < kVoices; k++) {
    Voice &v = v_[k];
    if (!v.on) continue;
    for (int i = 0; i < n; i++) {
      float drop = 1.f + kPitchDrop * v.envPitch;
      v.ph1 += kBodyHz1 * drop * dt_;
      if (v.ph1 >= 1.f) v.ph1 -= 1.f;
      v.ph2 += kBodyHz2 * drop * dt_;
      if (v.ph2 >= 1.f) v.ph2 -= 1.f;
      float tone = 0.6f * sine(v.ph1) + 0.4f * sine(v.ph2);

      float nz = noise();
      v.hp = hpA_ * (v.hp + nz - v.prevNoise);  // high-pass
      v.prevNoise = nz;
      v.lp += lpA_ * (v.hp - v.lp);             // low-pass

      out[i] += v.gain * (kToneMix * tone * v.envTone + kNoiseMix * v.lp * v.envNoise);

      v.envTone *= kTone_;
      v.envNoise *= kNoise_;
      v.envPitch *= kPitch_;
    }
    v.t += n * dt_;
    if (v.t > kMaxSeconds) v.on = false;
  }
}

int SnareSynth::activeVoices() const {
  int c = 0;
  for (const Voice &v : v_) c += v.on ? 1 : 0;
  return c;
}
