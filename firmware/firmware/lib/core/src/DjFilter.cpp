#include "DjFilter.h"
#include <cmath>

namespace {
constexpr float kDead = 0.06f;  // knob dead zone around the middle
constexpr float kQ = 0.85f;     // a little resonance, like a DJ mixer
constexpr float kPi = 3.14159265f;
}  // namespace

void DjFilter::setKnob(float k) {
  if (k < -1.f) k = -1.f;
  if (k > 1.f) k = 1.f;
  target_ = k;
}

void DjFilter::design(float k) {
  float a = std::fabs(k);
  if (a < kDead) {
    if (!bypass_) { x1_ = x2_ = y1_ = y2_ = 0.f; }
    bypass_ = true;
    return;
  }
  bool lowPass = k < 0.f;
  float amt = (a - kDead) / (1.f - kDead);  // 0..1
  float fc = lowPass ? 20000.f * std::pow(200.f / 20000.f, amt)
                     : 20.f * std::pow(4000.f / 20.f, amt);
  if (fc > 0.45f * sr_) fc = 0.45f * sr_;

  float w0 = 2.f * kPi * fc / sr_;
  float cw = std::cos(w0), sw = std::sin(w0);
  float alpha = sw / (2.f * kQ);
  float a0 = 1.f + alpha;
  float b0, b1, b2;
  if (lowPass) {
    b0 = (1.f - cw) / 2.f; b1 = 1.f - cw; b2 = (1.f - cw) / 2.f;
  } else {
    b0 = (1.f + cw) / 2.f; b1 = -(1.f + cw); b2 = (1.f + cw) / 2.f;
  }
  if (bypass_) { x1_ = x2_ = y1_ = y2_ = 0.f; }
  bypass_ = false;
  b0_ = b0 / a0; b1_ = b1 / a0; b2_ = b2 / a0;
  a1_ = (-2.f * cw) / a0; a2_ = (1.f - alpha) / a0;
}

void DjFilter::process(float *buf, int n) {
  // Glide the knob toward its target once per block, then redesign.
  knob_ += (target_ - knob_) * 0.25f;
  if (std::fabs(target_ - knob_) < 0.001f) knob_ = target_;
  design(knob_);
  if (bypass_) return;
  for (int i = 0; i < n; i++) {
    float x = buf[i];
    float y = b0_ * x + b1_ * x1_ + b2_ * x2_ - a1_ * y1_ - a2_ * y2_;
    x2_ = x1_; x1_ = x;
    y2_ = y1_; y1_ = y;
    buf[i] = y;
  }
}
