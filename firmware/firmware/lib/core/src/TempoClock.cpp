#include "TempoClock.h"
#include <cmath>

TempoClock::TempoClock(double sampleRate, double bpm) : sampleRate_(sampleRate), bpm_(kMinBpm) {
  setBpm(bpm);
}

void TempoClock::setBpm(double bpm) {
  if (bpm < kMinBpm) bpm = kMinBpm;
  if (bpm > kMaxBpm) bpm = kMaxBpm;
  bpm_ = bpm;
}

void TempoClock::advance(uint32_t frames) {
  samplePos_ += frames;
  beatPos_ += frames * beatsPerSample();
}

double TempoClock::beatAt(int64_t sample) const {
  return beatPos_ + (double)(sample - samplePos_) * beatsPerSample();
}

int64_t TempoClock::sampleAt(double beat) const {
  return samplePos_ + (int64_t)std::llround((beat - beatPos_) / beatsPerSample());
}

void TempoClock::alignBeatAt(int64_t sample, bool downbeat) {
  double b = beatAt(sample);
  // Snap to the closest beat (or the closest bar start for a downbeat),
  // then shift the whole grid by the difference.
  double target = downbeat ? std::round(b / 4.0) * 4.0 : std::round(b);
  beatPos_ += target - b;
}

void TempoClock::nudgeMs(double ms) {
  // Beats landing later means the beat count at "now" is a little smaller.
  beatPos_ -= ms / 1000.0 * (bpm_ / 60.0);
}
