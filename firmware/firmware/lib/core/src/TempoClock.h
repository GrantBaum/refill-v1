#pragma once
#include <cstdint>

// The beat clock.
//
// Everything musical in this project is measured in beats. 1.0 beat = one
// quarter note. A bar is 4 beats.
//
// The audio task moves this clock forward one block of samples at a time.
// That means timing comes from the DAC's sample clock, not from millis().
// Sample clocks don't jitter, so rolls stay tight.
class TempoClock {
public:
  static constexpr double kMinBpm = 60.0;
  static constexpr double kMaxBpm = 200.0;

  explicit TempoClock(double sampleRate, double bpm = 128.0);

  void setBpm(double bpm);  // clamps to 60..200, keeps the current beat position
  double bpm() const { return bpm_; }
  double sampleRate() const { return sampleRate_; }
  double beatsPerSample() const { return bpm_ / 60.0 / sampleRate_; }

  void advance(uint32_t frames);  // move time forward by some samples
  int64_t samplePos() const { return samplePos_; }
  double beatPos() const { return beatPos_; }

  double beatAt(int64_t sample) const;  // beat position at any sample time
  int64_t sampleAt(double beat) const;  // sample time of any beat position

  // Slide the grid so a beat lands exactly at `sample`.
  // downbeat = true makes that beat the first beat of a bar.
  void alignBeatAt(int64_t sample, bool downbeat);

  // Slide the grid by a few ms. Positive = beats land later.
  void nudgeMs(double ms);

private:
  double sampleRate_;
  double bpm_;
  int64_t samplePos_ = 0;
  double beatPos_ = 0.0;
};
