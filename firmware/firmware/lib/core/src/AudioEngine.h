#pragma once
#include <cstdint>
#include "DjFilter.h"
#include "RollEngine.h"
#include "SnareSynth.h"
#include "TapTempo.h"
#include "TempoClock.h"

// Things the controls ask the engine to do. The input code sends these
// through a queue. The audio task applies them between blocks, so the
// engine only ever runs on one core and needs no locks.
struct EngineEvent {
  enum Type : uint8_t { PadDown, PadUp, Tap, Nudge, AddBpm, SetBpm, ToggleClick };
  Type type;
  int8_t pad;      // PadDown / PadUp: 0..3
  int64_t sample;  // when it happened, in the "heard" sample clock
  float value;     // Nudge: ms. AddBpm / SetBpm: BPM.
};

// A snapshot for the screens and LEDs.
struct EngineStatus {
  double bpm;
  double beat;      // heard beat position
  bool rolling;
  int rate;
  bool click;
  uint32_t hits;    // total snare hits so far (LEDs flash when it changes)
  float filter;     // -1..1
  float volume;     // 0..1
  int64_t sample;   // render position
};

// The whole sound: clock + rolls + snare + filter + click + volume.
// No Arduino code in here, so it runs (and is tested) on your laptop too.
class AudioEngine {
public:
  // latencyFrames: how far rendering runs ahead of what you hear
  // (the DMA buffer). Taps and presses are corrected by this much.
  AudioEngine(float sampleRate, int latencyFrames);

  void handle(const EngineEvent &e);
  void setFilter(float knob) { filter_.setKnob(knob); filterKnob_ = knob; }
  void setVolume(float v) { volTarget_ = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

  // Render n mono samples, -1..1. n must be <= kMaxBlock.
  void render(float *out, int n);

  EngineStatus status() const;
  int64_t renderPos() const { return clock_.samplePos(); }
  int latencyFrames() const { return latency_; }

  static constexpr int kMaxBlock = 256;

private:
  struct Trigger { int frame; float gain; bool click; bool accent; };
  void renderClick(float *out, int n);

  float sr_;
  int latency_;
  TempoClock clock_;
  TapTempo tap_;
  RollEngine roll_;
  SnareSynth snare_;
  DjFilter filter_;
  float filterKnob_ = 0.f;
  float vol_ = 0.f, volTarget_ = 0.8f;
  bool click_ = false;
  uint32_t hits_ = 0;
  // click voice
  float clickEnv_ = 0.f, clickPh_ = 0.f, clickHz_ = 1500.f;
  float snareBuf_[kMaxBlock];
  float clickBuf_[kMaxBlock];
};
