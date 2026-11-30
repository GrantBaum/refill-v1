#include "AudioOut.h"
#include <driver/i2s.h>

bool AudioOut::begin(int bck, int lrck, int din, int sampleRate, int dmaBuffers, int dmaLen,
                     bool swapLR) {
  swap_ = swapLR;

  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = sampleRate;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = 0;
  cfg.dma_buf_count = dmaBuffers;
  cfg.dma_buf_len = dmaLen;
  cfg.use_apll = true;          // the audio PLL hits 44.1 kHz much more exactly
  cfg.tx_desc_auto_clear = true;  // silence instead of a buzz if we ever fall behind
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;

  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;  // no master clock pin: the DAC makes its own
  pins.bck_io_num = bck;
  pins.ws_io_num = lrck;
  pins.data_out_num = din;
  pins.data_in_num = I2S_PIN_NO_CHANGE;
  if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) return false;

  i2s_zero_dma_buffer(I2S_NUM_0);
  return true;
}

int32_t AudioOut::toSlot(float x) {
  if (x > 1.f) x = 1.f;
  if (x < -1.f) x = -1.f;
  int32_t s16 = (int32_t)lrintf(x * 32767.f);
  return s16 * 65536;  // 16-bit sample in the top half of a 32-bit slot
}

void AudioOut::writeStereo(const float *left, const float *right, int n) {
  while (n > 0) {
    int chunk = n > 256 ? 256 : n;
    for (int i = 0; i < chunk; i++) {
      int32_t l = toSlot(left[i]), r = toSlot(right[i]);
      buf_[2 * i] = swap_ ? r : l;
      buf_[2 * i + 1] = swap_ ? l : r;
    }
    size_t written = 0;
    i2s_write(I2S_NUM_0, buf_, (size_t)chunk * 2 * sizeof(int32_t), &written, portMAX_DELAY);
    left += chunk;
    right += chunk;
    n -= chunk;
  }
}

void AudioOut::write(const float *mono, int n) { writeStereo(mono, mono, n); }
