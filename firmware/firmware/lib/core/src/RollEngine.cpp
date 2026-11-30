#include "RollEngine.h"
#include <cmath>

double rateBeats(int rate) {
  static const double kBeats[RATE_COUNT] = {1.0, 0.5, 0.25, 0.125};
  return (rate >= 0 && rate < RATE_COUNT) ? kBeats[rate] : 0.25;
}

const char *rateName(int rate) {
  static const char *kNames[RATE_COUNT] = {"1/4", "1/8", "1/16", "1/32"};
  return (rate >= 0 && rate < RATE_COUNT) ? kNames[rate] : "?";
}

void RollEngine::schedule(int pad, double heardBeat, double renderBeat, double forgiveBeats) {
  active_ = pad;
  lastRate_ = pad;  // pad index = rate index
  step_ = rateBeats(pad);

  // Last grid point at or before what you're hearing.
  double g = std::floor(heardBeat / step_) * step_;
  // Just missed it? Snap back to it. Otherwise wait for the next one.
  double first = (heardBeat - g <= forgiveBeats) ? g : g + step_;
  // If a hit already played on (or after) that grid point, for example the
  // last hit of the pad you just switched from, don't play it twice.
  while (first <= lastHit_ + 1e-6) first += step_;
  rollStart_ = first;

  if (first < renderBeat) {
    // That grid point is already rendered. Play one hit as soon as possible,
    // then carry on from the next grid point that's still ahead.
    asap_ = true;
    next_ = first + step_;
    while (next_ < renderBeat) next_ += step_;
  } else {
    asap_ = false;
    next_ = first;
  }
}

void RollEngine::press(int pad, double heardBeat, double renderBeat, double forgiveBeats) {
  if (pad < 0 || pad > 3) return;
  held_[pad] = true;
  seq_[pad] = ++seqCounter_;
  schedule(pad, heardBeat, renderBeat, forgiveBeats);
}

void RollEngine::release(int pad, double heardBeat, double renderBeat, double forgiveBeats) {
  if (pad < 0 || pad > 3) return;
  held_[pad] = false;
  if (pad != active_) return;

  // Fall back to the most recent pad that's still held, if any.
  int best = -1;
  for (int i = 0; i < 4; i++)
    if (held_[i] && (best < 0 || seq_[i] > seq_[best])) best = i;
  if (best < 0) {
    active_ = -1;
    asap_ = false;
    return;
  }
  // Switching rate mid-roll: no "snap back", just join the new grid.
  schedule(best, heardBeat, renderBeat, 0.0);
  (void)forgiveBeats;
}

int RollEngine::hitsIn(double b0, double b1, double *out, int maxOut) {
  if (active_ < 0) return 0;
  int n = 0;
  if (asap_ && n < maxOut) {
    out[n++] = b0;
    asap_ = false;
  }
  while (next_ < b1 && n < maxOut) {
    if (next_ >= b0) out[n++] = next_;
    next_ += step_;
  }
  if (n > 0) lastHit_ = out[n - 1];
  return n;
}
