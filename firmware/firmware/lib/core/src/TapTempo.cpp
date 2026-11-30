#include "TapTempo.h"
#include <algorithm>
#include <cmath>

TapTempo::Result TapTempo::tap(int64_t sample) {
  const double minGap = sr_ * 60.0 / 200.0;  // 200 BPM
  const double maxGap = sr_ * 60.0 / 60.0;   // 60 BPM

  if (n_ > 0) {
    double gap = (double)(sample - times_[n_ - 1]);
    if (gap < minGap * 0.5) {
      // Way too fast to be a beat. Probably a bounce. Ignore it.
      return {count_, false, 0.0};
    }
    if (gap > maxGap * 2.0 || gap < minGap * 0.8) {
      n_ = 0;  // too slow or a stray tap: start a new run with this tap
      count_ = 0;
    }
  }

  if (n_ == kMax) {  // drop the oldest tap
    for (int i = 1; i < kMax; i++) times_[i - 1] = times_[i];
    n_--;
  }
  times_[n_++] = sample;
  count_++;

  int nInt = n_ - 1;
  if (nInt < 2) return {count_, false, 0.0};

  double iv[kMax];
  for (int i = 0; i < nInt; i++) iv[i] = (double)(times_[i + 1] - times_[i]);
  double sorted[kMax];
  std::copy(iv, iv + nInt, sorted);
  std::sort(sorted, sorted + nInt);
  double median = sorted[nInt / 2];

  double sum = 0.0;
  int used = 0;
  for (int i = 0; i < nInt; i++) {
    if (std::fabs(iv[i] - median) <= median * 0.12) {
      sum += iv[i];
      used++;
    }
  }
  if (used < 2) return {count_, false, 0.0};

  double avg = sum / used;
  double bpm = 60.0 * sr_ / avg;
  if (bpm < 60.0 || bpm > 200.0) return {count_, false, 0.0};
  return {count_, true, bpm};
}
