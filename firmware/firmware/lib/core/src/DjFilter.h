#pragma once

// A DJ-style filter on one knob.
//   knob at the middle: off
//   turn left:  low-pass, sweeps down from 20 kHz to 200 Hz (gets darker)
//   turn right: high-pass, sweeps up from 20 Hz to 4 kHz (gets thinner)
//
// Under the hood it's one biquad (the "RBJ cookbook" recipe). The knob value
// is smoothed so fast turns don't make zipper noise.
class DjFilter {
public:
  explicit DjFilter(float sampleRate) : sr_(sampleRate) {}
  void setKnob(float k);            // -1..1
  void process(float *buf, int n);  // filter in place
  float knob() const { return knob_; }

private:
  void design(float k);
  float sr_;
  float target_ = 0.f, knob_ = 0.f;
  bool bypass_ = true;
  float b0_ = 1, b1_ = 0, b2_ = 0, a1_ = 0, a2_ = 0;
  float x1_ = 0, x2_ = 0, y1_ = 0, y2_ = 0;
};
