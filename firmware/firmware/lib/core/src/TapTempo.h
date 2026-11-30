#pragma once
#include <cstdint>

// Tap tempo.
//
// Feed it the sample time of each tap. After 3 taps it can tell you the BPM.
// It keeps the last 8 taps, throws out any interval that's way off from the
// rest (a missed or doubled tap) and averages what's left.
// A gap longer than 2 seconds starts a new run of taps.
class TapTempo {
public:
  struct Result {
    int count;    // taps in this run so far. 1 = first tap of a new run.
    bool hasBpm;  // true when bpm below is good to use
    double bpm;
  };

  explicit TapTempo(double sampleRate) : sr_(sampleRate) {}
  Result tap(int64_t sample);
  void reset() { n_ = 0; count_ = 0; }

private:
  static constexpr int kMax = 8;
  double sr_;
  int64_t times_[kMax] = {};
  int n_ = 0;      // taps stored, oldest first
  int count_ = 0;  // taps in this run
};
