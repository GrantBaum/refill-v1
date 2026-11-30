// Laptop tests for the core logic. No ESP32 needed.
// Run:  pio test -e native
#include <unity.h>
#include <cmath>
#include <vector>
#include "AudioEngine.h"
#include "DjFilter.h"
#include "RollEngine.h"
#include "SnareSynth.h"
#include "TapTempo.h"
#include "TempoClock.h"

static const double SR = 44100.0;

void setUp(void) {}
void tearDown(void) {}

// ---------- TempoClock ----------
void test_clock_counts_beats(void) {
  TempoClock c(SR, 120.0);  // 120 BPM = 2 beats per second
  c.advance(44100);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 2.0, c.beatPos());
}

void test_clock_clamps_bpm(void) {
  TempoClock c(SR, 500.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 200.0, c.bpm());
  c.setBpm(10.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 60.0, c.bpm());
}

void test_clock_bpm_change_keeps_position(void) {
  TempoClock c(SR, 120.0);
  c.advance(22050);  // 1 beat
  c.setBpm(60.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 1.0, c.beatPos());
  c.advance(44100);  // 1 more beat at 60 BPM
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 2.0, c.beatPos());
}

void test_clock_align_beat(void) {
  TempoClock c(SR, 120.0);
  c.advance(44100 * 3);
  // Say a beat was really at sample 1000 past a beat line. Align to it.
  int64_t s = c.samplePos() - 5000;
  c.alignBeatAt(s, false);
  double b = c.beatAt(s);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, std::round(b), b);
}

void test_clock_align_downbeat(void) {
  TempoClock c(SR, 128.0);
  c.advance(123457);
  int64_t s = c.samplePos() - 777;
  c.alignBeatAt(s, true);
  double b = c.beatAt(s);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.0, b - std::round(b / 4.0) * 4.0);  // a whole bar
}

void test_clock_nudge_later(void) {
  TempoClock c(SR, 120.0);
  c.advance(44100);
  double before = c.beatPos();
  c.nudgeMs(10.0);  // 10 ms at 120 BPM = 0.02 beats
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, before - 0.02, c.beatPos());
}

// ---------- TapTempo ----------
void test_tap_needs_three_taps(void) {
  TapTempo t(SR);
  TEST_ASSERT_FALSE(t.tap(0).hasBpm);
  TEST_ASSERT_FALSE(t.tap(22050).hasBpm);
  TapTempo::Result r = t.tap(44100);
  TEST_ASSERT_TRUE(r.hasBpm);
  TEST_ASSERT_EQUAL_INT(3, r.count);
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 120.0, r.bpm);
}

void test_tap_averages_jitter(void) {
  TapTempo t(SR);
  double period = SR * 60.0 / 128.0;
  int jitter[] = {0, 300, -250, 180, -400, 220, -100, 350};  // up to +-9 ms
  TapTempo::Result r{};
  for (int i = 0; i < 8; i++) r = t.tap((int64_t)(i * period) + jitter[i]);
  TEST_ASSERT_TRUE(r.hasBpm);
  TEST_ASSERT_DOUBLE_WITHIN(0.6, 128.0, r.bpm);
}

void test_tap_ignores_one_bad_interval(void) {
  TapTempo t(SR);
  double p = SR * 60.0 / 125.0;
  int64_t times[] = {0, (int64_t)p, (int64_t)(2 * p), (int64_t)(3 * p + p * 0.4), (int64_t)(5 * p),
                     (int64_t)(6 * p)};
  TapTempo::Result r{};
  for (int64_t s : times) r = t.tap(s);
  TEST_ASSERT_TRUE(r.hasBpm);
  TEST_ASSERT_DOUBLE_WITHIN(0.5, 125.0, r.bpm);
}

void test_tap_restarts_after_pause(void) {
  TapTempo t(SR);
  t.tap(0);
  t.tap(22050);
  TapTempo::Result r = t.tap(22050 + 44100 * 3);  // 3 s later
  TEST_ASSERT_EQUAL_INT(1, r.count);
  TEST_ASSERT_FALSE(r.hasBpm);
}

void test_tap_ignores_bounce(void) {
  TapTempo t(SR);
  t.tap(0);
  TapTempo::Result r = t.tap(300);  // 7 ms later: a switch bounce
  TEST_ASSERT_EQUAL_INT(1, r.count);
}

// ---------- RollEngine ----------
void test_roll_waits_for_next_grid_point(void) {
  RollEngine r;
  r.press(RATE_16, 10.10, 10.12, 0.02);  // heard 10.10, 1/16 grid = 0.25
  double hits[8];
  int n = r.hitsIn(10.12, 11.0, hits, 8);
  TEST_ASSERT_EQUAL_INT(3, n);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.25, hits[0]);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.50, hits[1]);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.75, hits[2]);
}

void test_roll_forgives_a_late_press(void) {
  RollEngine r;
  // Heard 10.01: just after grid point 10.0. Render is already at 10.03.
  r.press(RATE_16, 10.01, 10.03, 0.05);
  double hits[8];
  int n = r.hitsIn(10.03, 10.6, hits, 8);
  TEST_ASSERT_EQUAL_INT(3, n);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.03, hits[0]);  // right away
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.25, hits[1]);  // then back on the grid
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.50, hits[2]);
}

void test_roll_stops_on_release(void) {
  RollEngine r;
  r.press(RATE_8, 0.0, 0.0, 0.0);
  double hits[8];
  TEST_ASSERT_EQUAL_INT(2, r.hitsIn(0.0, 1.0, hits, 8));
  r.release(RATE_8, 1.0, 1.0, 0.0);
  TEST_ASSERT_FALSE(r.active());
  TEST_ASSERT_EQUAL_INT(0, r.hitsIn(1.0, 2.0, hits, 8));
}

void test_roll_last_pad_wins_and_falls_back(void) {
  RollEngine r;
  double hits[16];
  r.press(RATE_4, 0.0, 0.0, 0.0);
  r.hitsIn(0.0, 1.0, hits, 16);
  r.press(RATE_32, 1.0, 1.0, 0.0);
  TEST_ASSERT_EQUAL_INT(RATE_32, r.rate());
  TEST_ASSERT_EQUAL_INT(8, r.hitsIn(1.0, 2.0, hits, 16));
  r.release(RATE_32, 2.0, 2.0, 0.0);  // back to the 1/4 pad still held
  TEST_ASSERT_TRUE(r.active());
  TEST_ASSERT_EQUAL_INT(RATE_4, r.rate());
  TEST_ASSERT_EQUAL_INT(1, r.hitsIn(2.0, 3.0, hits, 16));
}

void test_roll_switch_does_not_double_hit(void) {
  RollEngine r;
  double hits[16];
  r.press(RATE_4, 0.0, 0.0, 0.05);
  TEST_ASSERT_EQUAL_INT(2, r.hitsIn(0.0, 1.001, hits, 16));  // hits at 0 and 1.0
  // Switch to 1/8 just after beat 1.0, inside the forgive window.
  r.press(RATE_8, 1.01, 1.02, 0.05);
  int n = r.hitsIn(1.02, 2.0, hits, 16);
  TEST_ASSERT_EQUAL_INT(1, n);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 1.5, hits[0]);  // not a second hit at 1.0
}

void test_rate_names(void) {
  TEST_ASSERT_EQUAL_STRING("1/4", rateName(RATE_4));
  TEST_ASSERT_EQUAL_STRING("1/32", rateName(RATE_32));
  TEST_ASSERT_DOUBLE_WITHIN(1e-12, 0.125, rateBeats(RATE_32));
}

// ---------- Sound ----------
void test_snare_is_loud_then_quiet(void) {
  SnareSynth s(SR);
  std::vector<float> buf(44100, 0.f);
  s.trigger(1.f);
  s.render(buf.data(), (int)buf.size());
  float early = 0, late = 0;
  for (int i = 0; i < 2000; i++) early = std::fmax(early, std::fabs(buf[i]));
  for (int i = 30000; i < 44100; i++) late = std::fmax(late, std::fabs(buf[i]));
  TEST_ASSERT_TRUE(early > 0.2f);
  TEST_ASSERT_TRUE(early < 1.5f);
  TEST_ASSERT_TRUE(late < 0.01f);
  TEST_ASSERT_EQUAL_INT(0, s.activeVoices());
}

void test_filter_bypass_and_lowpass(void) {
  DjFilter f(SR);
  float buf[256];
  for (int i = 0; i < 256; i++) buf[i] = (i % 2) ? 1.f : -1.f;  // the highest pitch there is
  f.setKnob(0.f);
  f.process(buf, 256);
  TEST_ASSERT_FLOAT_WITHIN(1e-6, 1.f, buf[255]);  // middle = untouched
  DjFilter lp(SR);
  for (int k = 0; k < 40; k++) {                  // let the knob glide all the way left
    for (int i = 0; i < 256; i++) buf[i] = (i % 2) ? 1.f : -1.f;
    lp.setKnob(-1.f);
    lp.process(buf, 256);
  }
  TEST_ASSERT_TRUE(std::fabs(buf[255]) < 0.01f);  // full low-pass kills it
}

// ---------- Whole engine ----------
static int64_t firstHitFrame(AudioEngine &e, int64_t maxFrames) {
  float buf[64];
  uint32_t start = e.status().hits;
  for (int64_t f = 0; f < maxFrames; f += 64) {
    e.render(buf, 64);
    if (e.status().hits != start) return e.renderPos() - 64;
  }
  return -1;
}

void test_engine_roll_lands_on_grid(void) {
  AudioEngine e(SR, 0);
  e.handle({EngineEvent::SetBpm, 0, 0, 120.f});
  float buf[64];
  for (int i = 0; i < 100; i++) e.render(buf, 64);  // 6400 frames in
  e.handle({EngineEvent::PadDown, RATE_4, e.renderPos(), 0.f});
  int64_t blockStart = firstHitFrame(e, 44100);
  // At 120 BPM the next quarter note after 6400 frames is at 22050.
  TEST_ASSERT_TRUE(blockStart <= 22050 && 22050 < blockStart + 64);
}

void test_engine_output_stays_in_range(void) {
  AudioEngine e(SR, 0);
  e.setVolume(1.f);
  e.handle({EngineEvent::PadDown, RATE_32, 0, 0.f});
  e.handle({EngineEvent::ToggleClick, 0, 0, 0.f});
  float buf[128];
  float peak = 0.f;
  for (int i = 0; i < 2000; i++) {
    e.render(buf, 128);
    for (float v : buf) {
      TEST_ASSERT_FALSE(std::isnan(v));
      peak = std::fmax(peak, std::fabs(v));
    }
  }
  TEST_ASSERT_TRUE(peak <= 1.f);
  TEST_ASSERT_TRUE(peak > 0.3f);
}

void test_engine_add_bpm_snaps(void) {
  AudioEngine e(SR, 0);
  e.handle({EngineEvent::SetBpm, 0, 0, 127.93f});
  e.handle({EngineEvent::AddBpm, 0, 0, 0.1f});
  TEST_ASSERT_DOUBLE_WITHIN(1e-4, 128.0, e.status().bpm);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_clock_counts_beats);
  RUN_TEST(test_clock_clamps_bpm);
  RUN_TEST(test_clock_bpm_change_keeps_position);
  RUN_TEST(test_clock_align_beat);
  RUN_TEST(test_clock_align_downbeat);
  RUN_TEST(test_clock_nudge_later);
  RUN_TEST(test_tap_needs_three_taps);
  RUN_TEST(test_tap_averages_jitter);
  RUN_TEST(test_tap_ignores_one_bad_interval);
  RUN_TEST(test_tap_restarts_after_pause);
  RUN_TEST(test_tap_ignores_bounce);
  RUN_TEST(test_roll_waits_for_next_grid_point);
  RUN_TEST(test_roll_forgives_a_late_press);
  RUN_TEST(test_roll_stops_on_release);
  RUN_TEST(test_roll_last_pad_wins_and_falls_back);
  RUN_TEST(test_roll_switch_does_not_double_hit);
  RUN_TEST(test_rate_names);
  RUN_TEST(test_snare_is_loud_then_quiet);
  RUN_TEST(test_filter_bypass_and_lowpass);
  RUN_TEST(test_engine_roll_lands_on_grid);
  RUN_TEST(test_engine_output_stays_in_range);
  RUN_TEST(test_engine_add_bpm_snaps);
  return UNITY_END();
}
