#pragma once
#include <cstdint>

// Roll rates. Pad 1-4 = 1/4, 1/8, 1/16, 1/32 notes.
enum RollRate : int { RATE_4 = 0, RATE_8, RATE_16, RATE_32, RATE_COUNT };
double rateBeats(int rate);       // 1.0, 0.5, 0.25, 0.125 beats per hit
const char *rateName(int rate);   // "1/4" ...

// Decides WHEN snare hits happen. It doesn't make sound.
//
// Hold a pad and it rolls at that pad's rate. Hits always land on that
// rate's grid (that's the quantize). Press a pad a little late, within
// `forgiveBeats` of a grid point, and the first hit plays right away
// instead of waiting a whole step. Hold two pads and the one pressed last wins.
//
// Two beat positions come in with every press:
//   heardBeat  = where the music is that you're hearing right now
//   renderBeat = where the audio code is rendering (a few ms ahead,
//                because of the DMA buffer). We can't play in the past,
//                so nothing is scheduled before renderBeat.
class RollEngine {
public:
  void press(int pad, double heardBeat, double renderBeat, double forgiveBeats);
  void release(int pad, double heardBeat, double renderBeat, double forgiveBeats);

  bool active() const { return active_ >= 0; }
  int rate() const { return lastRate_; }        // rate of the current or last roll
  double rollStart() const { return rollStart_; }

  // Write the beat positions of hits in [b0, b1) into out, in order.
  int hitsIn(double b0, double b1, double *out, int maxOut);

private:
  void schedule(int pad, double heardBeat, double renderBeat, double forgiveBeats);

  bool held_[4] = {false, false, false, false};
  uint32_t seq_[4] = {0, 0, 0, 0};
  uint32_t seqCounter_ = 0;
  int active_ = -1;
  int lastRate_ = RATE_16;
  bool asap_ = false;     // play one hit at the start of the next block
  double next_ = 0.0;     // next on-grid hit
  double step_ = 0.25;
  double rollStart_ = 0.0;
  double lastHit_ = -1e9;  // beat of the last hit we played (stops double hits)
};
