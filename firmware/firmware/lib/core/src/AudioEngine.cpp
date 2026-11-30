#include "AudioEngine.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr double kForgiveMs = 30.0;  // press this late and it still counts as on time
constexpr float kClickGain = 0.35f;
constexpr float kClickDecay = 0.012f;  // seconds
}  // namespace

AudioEngine::AudioEngine(float sampleRate, int latencyFrames)
    : sr_(sampleRate), latency_(latencyFrames), clock_(sampleRate), tap_(sampleRate),
      snare_(sampleRate), filter_(sampleRate) {}

void AudioEngine::handle(const EngineEvent &e) {
  double forgive = kForgiveMs / 1000.0 * clock_.bpm() / 60.0;
  double heard = clock_.beatAt(e.sample);
  double render = clock_.beatPos();
  switch (e.type) {
    case EngineEvent::PadDown:
      roll_.press(e.pad, heard, render, forgive);
      break;
    case EngineEvent::PadUp:
      roll_.release(e.pad, heard, render, forgive);
      break;
    case EngineEvent::Tap: {
      TapTempo::Result r = tap_.tap(e.sample);
      if (r.hasBpm) clock_.setBpm(r.bpm);
      // First tap of a run = beat 1 of the bar. Later taps just line up the beat.
      clock_.alignBeatAt(e.sample, r.count == 1);
      break;
    }
    case EngineEvent::Nudge:
      clock_.nudgeMs(e.value);
      break;
    case EngineEvent::AddBpm:
      // Snap to 0.1 first so turning gives clean numbers like 128.0, 128.1
      clock_.setBpm(std::round(clock_.bpm() * 10.0) / 10.0 + e.value);
      break;
    case EngineEvent::SetBpm:
      clock_.setBpm(e.value);
      break;
    case EngineEvent::ToggleClick:
      click_ = !click_;
      break;
  }
}

void AudioEngine::renderClick(float *out, int n) {
  if (clickEnv_ < 0.0005f) { clickEnv_ = 0.f; return; }
  float k = std::exp(-1.f / (kClickDecay * sr_));
  for (int i = 0; i < n; i++) {
    clickPh_ += clickHz_ / sr_;
    if (clickPh_ >= 1.f) clickPh_ -= 1.f;
    out[i] += kClickGain * clickEnv_ * (clickPh_ < 0.5f ? 1.f : -1.f) * 0.5f;
    clickEnv_ *= k;
  }
}

void AudioEngine::render(float *out, int n) {
  if (n > kMaxBlock) n = kMaxBlock;
  double bps = clock_.beatsPerSample();
  double b0 = clock_.beatPos();
  double b1 = b0 + n * bps;

  // 1. Work out every trigger inside this block and its exact sample offset.
  Trigger trig[48];
  int nt = 0;
  double hitBeats[32];
  int nh = roll_.hitsIn(b0, b1, hitBeats, 32);
  for (int i = 0; i < nh; i++) {
    // Crescendo: a roll starts a bit soft and builds over one bar.
    double into = hitBeats[i] - roll_.rollStart();
    float g = 0.62f + 0.38f * (float)std::min(1.0, std::max(0.0, into / 4.0));
    int f = (int)((hitBeats[i] - b0) / bps);
    trig[nt++] = {std::min(std::max(f, 0), n - 1), g, false, false};
  }
  if (click_) {
    for (double b = std::ceil(b0); b < b1 && nt < 48; b += 1.0) {
      int f = (int)((b - b0) / bps);
      bool accent = ((long long)std::llround(b) % 4) == 0;
      trig[nt++] = {std::min(std::max(f, 0), n - 1), 1.f, true, accent};
    }
  }
  std::sort(trig, trig + nt, [](const Trigger &a, const Trigger &b) { return a.frame < b.frame; });

  // 2. Render in pieces, starting each new hit at its exact sample.
  std::fill(snareBuf_, snareBuf_ + n, 0.f);
  std::fill(clickBuf_, clickBuf_ + n, 0.f);
  int pos = 0;
  for (int i = 0; i <= nt; i++) {
    int end = (i < nt) ? trig[i].frame : n;
    if (end > pos) {
      snare_.render(snareBuf_ + pos, end - pos);
      renderClick(clickBuf_ + pos, end - pos);
      pos = end;
    }
    if (i < nt) {
      if (trig[i].click) {
        clickEnv_ = 1.f;
        clickHz_ = trig[i].accent ? 2000.f : 1500.f;
        clickPh_ = 0.f;
      } else {
        snare_.trigger(trig[i].gain);
        hits_++;
      }
    }
  }

  // 3. Filter the snare (not the click, so it stays easy to hear), then volume.
  filter_.process(snareBuf_, n);
  for (int i = 0; i < n; i++) {
    vol_ += (volTarget_ * volTarget_ - vol_) * 0.002f;  // squared = feels even on a pot
    float s = snareBuf_[i] * vol_ + clickBuf_[i];
    // Soft clip (a cheap tanh). Busy 1/32 rolls stack up hits; this rounds
    // off the peaks instead of hard clipping them.
    if (s > 3.f) s = 3.f;
    if (s < -3.f) s = -3.f;
    out[i] = s * (27.f + s * s) / (27.f + 9.f * s * s);
  }

  clock_.advance(n);
}

EngineStatus AudioEngine::status() const {
  EngineStatus s;
  s.bpm = clock_.bpm();
  s.beat = clock_.beatAt(clock_.samplePos() - latency_);
  s.rolling = roll_.active();
  s.rate = roll_.rate();
  s.click = click_;
  s.hits = hits_;
  s.filter = filterKnob_;
  s.volume = volTarget_;
  s.sample = clock_.samplePos();
  return s;
}
