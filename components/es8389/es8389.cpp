// The ES8389's start, clock, volume, mute and microphone gain. The register values are Espressif's, from the ES8389
// driver of esp_codec_dev (Apache-2.0, README.md), in the order that driver writes them: es8389_open() for the start,
// es8389_config_sample() for the clock, es8389_set_bias_on() to power it, as for a slave without MCLK and without the
// DAC's reference on the ADC (Guition's configuration of the JC1060F570C: no_mclk, I2S in its plain form).

#include "es8389.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include <cinttypes>

namespace esphome::es8389 {

static const char *const TAG = "es8389";

// Analogue input of each ADC (PGA registers 0x72 and 0x73, bits 6:4): differential, MIC1P-MIC1N on the left and
// MIC2 on the right (ES8389_ADCL_InputSel, ES8389_ADCR_InputSel).
static constexpr uint8_t INSEL_LEFT = 1;
static constexpr uint8_t INSEL_RIGHT = 1;

// The clock table of Espressif's driver, the rows with a ratio of 32: BCLK as the codec's clock, 16-bit stereo I2S,
// which is 32 bit clocks a frame. Registers 0x04 to 0x0A, 0x0F, 0x11, 0x21, 0x22, 0x26, 0x30, 0x41, 0x42, 0x43, 0xF0,
// 0xF1, 0x16, 0x18, 0x19.
struct Coefficient {
  uint32_t rate;
  uint8_t r04, r05, r06, r07, r08, r09, r0a, r0f, r11, r21, r22, r26, r30, r41, r42, r43, rf0, rf1, r16, r18, r19;
};

static const Coefficient COEFFICIENTS[] = {
    {8000, 0x00, 0x57, 0x84, 0xD0, 0x03, 0xC1, 0xB0, 0x00, 0x00, 0x1F, 0x7F, 0xBF, 0xC0, 0xFF, 0x7F, 0x01, 0x12, 0x00,
     0x09, 0x19, 0x07},
    {16000, 0x00, 0x55, 0x84, 0xD0, 0x01, 0xC1, 0x90, 0x00, 0x00, 0x1F, 0x7F, 0xBF, 0xC0, 0xFF, 0x7F, 0x00, 0x12, 0x00,
     0x12, 0x31, 0x0E},
    {44100, 0x00, 0x45, 0xA4, 0xD0, 0x10, 0xD1, 0x80, 0x00, 0x00, 0x1F, 0x7F, 0xBF, 0xC0, 0x7F, 0x7F, 0x00, 0x12, 0x00,
     0x35, 0x91, 0x28},
    {48000, 0x00, 0x45, 0xA4, 0xD0, 0x10, 0xD1, 0x80, 0x00, 0x00, 0x1F, 0x7F, 0xBF, 0xC0, 0x7F, 0x7F, 0x00, 0x12, 0x00,
     0x35, 0x91, 0x28},
};

// The PGA's steps (es8389_mic_gain_t): decibels and the register's code.
struct GainStep {
  float db;
  uint8_t code;
};
static const GainStep GAINS[] = {{0.0f, 0x0},   {3.5f, 0x1},   {6.5f, 0x2},   {9.5f, 0x3},  {12.5f, 0x6},
                                 {15.5f, 0x7},  {18.5f, 0x8},  {21.5f, 0x9},  {24.5f, 0xA}, {27.5f, 0xB},
                                 {30.5f, 0xC},  {33.5f, 0xD},  {36.5f, 0xE}};

static constexpr uint8_t S16_LE = 3 << 5;
static constexpr uint8_t MASK_DATALEN = 7 << 5;
static constexpr uint8_t MASK_DAIFMT = 7 << 2;

#define ES8389_ERROR_FAILED(func) \
  if (!(func)) { \
    this->mark_failed(LOG_STR("Failed to initialize")); \
    return; \
  }
#define ES8389_CHECK(func) \
  if (!(func)) { \
    return false; \
  }

bool ES8389::write_(uint8_t reg, uint8_t value) { return this->write_byte(reg, value); }

bool ES8389::update_bits_(uint8_t reg, uint8_t mask, uint8_t value) {
  uint8_t current = 0;
  if (!this->read_byte(reg, &current))
    return false;
  return this->write_byte(reg, (current & ~mask) | (value & mask));
}

void ES8389::setup() {
  ES8389_ERROR_FAILED(this->init_());
  this->started_ = true;
  ES8389_ERROR_FAILED(this->configure_clock_());
  ES8389_ERROR_FAILED(this->power_on_());
  ES8389_ERROR_FAILED(this->set_mic_gain(this->mic_gain_));
  ES8389_ERROR_FAILED(this->set_adc_mute_(!this->use_microphone_));
  ES8389_ERROR_FAILED(this->set_volume(this->volume_));
  ES8389_ERROR_FAILED(this->set_dac_mute_(false));
}

void ES8389::dump_config() {
  uint8_t id1 = 0, id2 = 0;
  this->read_byte(0xFD, &id1);
  this->read_byte(0xFE, &id2);
  ESP_LOGCONFIG(TAG,
                "ES8389 Audio Codec:\n"
                "  Chip ID: 0x%02X%02X\n"
                "  Sample Rate: %" PRIu32 "\n"
                "  Microphone: %s, gain %.1f dB",
                id1, id2, this->sample_rate_, YESNO(this->use_microphone_), this->mic_gain_);
  LOG_I2C_DEVICE(this);
  if (this->is_failed()) {
    ESP_LOGE(TAG, "  Communication failed");
  }
}

// es8389_open(): every register to its start value, then slave mode, BCLK as the clock, no DAC reference.
bool ES8389::init_() {
  static const uint8_t SEQUENCE[][2] = {
      {0xF3, 0x00}, {0x00, 0x7E}, {0xF3, 0x38}, {0x24, 0x64}, {0x25, 0x04}, {0x45, 0x03}, {0x60, 0x2A},
      {0x61, 0xC9}, {0x62, 0x4F}, {0x63, 0x06}, {0x6B, 0x00}, {0x6D, 0x16}, {0x6E, 0xAA}, {0x6F, 0x66},
      {0x70, 0x99}, {0x23, 0x00}, {0x72, INSEL_LEFT << 4}, {0x73, INSEL_RIGHT << 4},  //
      {0x10, 0xC4}, {0x01, 0x08}, {0xF1, 0x00}, {0x12, 0x01}, {0x13, 0x01}, {0x14, 0x01}, {0x15, 0x01},
      {0x16, 0x35}, {0x17, 0x09}, {0x18, 0x91}, {0x19, 0x28}, {0x1A, 0x01}, {0x1B, 0x01}, {0x1C, 0x11},
      {0x2A, 0x00}, {0x20, S16_LE}, {0x40, S16_LE}, {0xF0, 0x01}, {0x02, 0x00}, {0x04, 0x00}, {0x05, 0x10},
      {0x06, 0x00}, {0x07, 0xC0}, {0x08, 0x00}, {0x09, 0xC0}, {0x0A, 0x80}, {0x0B, 0x04}, {0x0C, 0x01},
      {0x0D, 0x00}, {0x0F, 0x10}, {0x21, 0x1F}, {0x22, 0x7F}, {0x2F, 0xC0}, {0x30, 0xF4}, {0x31, 0x00},
      {0x44, 0x00}, {0x41, 0x7F}, {0x42, 0x7F}, {0x43, 0x10}, {0x49, 0x0F}, {0x4C, 0xC0}, {0x00, 0x00},
      {0x03, 0xC1}, {0x00, 0x01}, {0x4D, 0x00}, {0x26, 0xBF}, {0x27, 0xBF}, {0x28, 0xBF}, {0x46, 0xBF},
      {0x47, 0xBF}, {0x48, 95 << 1},
  };
  for (const auto &pair : SEQUENCE) {
    ES8389_CHECK(this->write_(pair[0], pair[1]));
  }
  ES8389_CHECK(this->update_bits_(0x01, 0x01, 0x00));  // slave: the ESP32 drives BCLK and LRCK
  ES8389_CHECK(this->update_bits_(0x02, 0xC0, 0x40));  // the internal clock from BCLK, there is no MCLK
  ES8389_CHECK(this->update_bits_(0x02, 0x02, 0x00));  // MCLK not inverted
  ES8389_CHECK(this->write_(0xF0, 0x12));              // no DAC reference on the ADC
  ES8389_CHECK(this->update_bits_(0x02, 0x01, 0x00));  // BCLK not inverted
  return true;
}

// es8389_config_sample() for the rate, then es8389_set_bits_per_sample(16) and es8389_config_fmt(I2S).
bool ES8389::configure_clock_() {
  const Coefficient *c = nullptr;
  for (const auto &row : COEFFICIENTS) {
    if (row.rate == this->sample_rate_)
      c = &row;
  }
  if (c == nullptr) {
    ESP_LOGE(TAG, "No clock settings for %" PRIu32 " Hz", this->sample_rate_);
    return false;
  }
  ES8389_CHECK(this->write_(0x04, c->r04));
  ES8389_CHECK(this->write_(0x05, c->r05));
  ES8389_CHECK(this->write_(0x06, c->r06));
  ES8389_CHECK(this->write_(0x07, c->r07));
  ES8389_CHECK(this->write_(0x08, c->r08));
  ES8389_CHECK(this->write_(0x09, c->r09));
  ES8389_CHECK(this->write_(0x0A, c->r0a));
  ES8389_CHECK(this->update_bits_(0x0F, 0xC0, c->r0f));
  ES8389_CHECK(this->write_(0x11, c->r11));
  ES8389_CHECK(this->write_(0x21, c->r21));
  ES8389_CHECK(this->write_(0x22, c->r22));
  ES8389_CHECK(this->write_(0x26, c->r26));
  ES8389_CHECK(this->update_bits_(0x30, 0xC0, c->r30));
  ES8389_CHECK(this->write_(0x41, c->r41));
  ES8389_CHECK(this->write_(0x42, c->r42));
  ES8389_CHECK(this->update_bits_(0x43, 0x81, c->r43));
  ES8389_CHECK(this->update_bits_(0xF0, 0x73, c->rf0));
  ES8389_CHECK(this->write_(0xF1, c->rf1));
  ES8389_CHECK(this->write_(0x16, c->r16));
  ES8389_CHECK(this->write_(0x18, c->r18));
  ES8389_CHECK(this->write_(0x19, c->r19));

  ES8389_CHECK(this->update_bits_(0x20, MASK_DATALEN, S16_LE));
  ES8389_CHECK(this->update_bits_(0x40, MASK_DATALEN, S16_LE));
  ES8389_CHECK(this->update_bits_(0x0C, 0xE0, 0x00));
  ES8389_CHECK(this->update_bits_(0x20, MASK_DAIFMT, 0x00));
  ES8389_CHECK(this->update_bits_(0x40, MASK_DAIFMT, 0x00));
  return true;
}

// es8389_set_bias_on(): the analogue part and the converters on.
bool ES8389::power_on_() {
  ES8389_CHECK(this->write_(0x4D, 0x00));
  ES8389_CHECK(this->update_bits_(0x69, 0x20, 0x20));
  ES8389_CHECK(this->write_(0x61, 0xD9));
  ES8389_CHECK(this->write_(0x64, 0x8F));
  ES8389_CHECK(this->write_(0x10, 0xE4));
  ES8389_CHECK(this->write_(0x00, 0x01));
  ES8389_CHECK(this->write_(0x03, 0xC3));
  ES8389_CHECK(this->write_(0x24, 0x6A));
  ES8389_CHECK(this->write_(0x25, 0x0A));
  return true;
}

// The DAC's volume, both channels: 0x00 is -95.5 dB, 0xFF +32 dB, half a decibel a step (0xBF is 0 dB).
bool ES8389::set_volume(float volume) {
  this->volume_ = clamp(volume, 0.0f, 1.0f);
  const uint8_t reg = remap<uint8_t, float>(this->volume_, 0.0f, 1.0f, 0, 255);
  ES8389_CHECK(this->write_(0x46, reg));
  ES8389_CHECK(this->write_(0x47, reg));
  return true;
}

float ES8389::volume() {
  uint8_t reg = 0;
  if (!this->read_byte(0x46, &reg))
    return this->volume_;
  return remap<float, uint8_t>(reg, 0, 255, 0.0f, 1.0f);
}

// The DAC's soft mute, both channels (register 0x40, bits 1:0), as the driver mutes it before it stops.
bool ES8389::set_dac_mute_(bool mute) {
  ES8389_CHECK(this->update_bits_(0x40, 0x03, mute ? 0x03 : 0x00));
  this->is_muted_ = mute;
  return true;
}

// The ADC's mute, both channels (register 0x20, bits 1:0), es8389_set_mute().
bool ES8389::set_adc_mute_(bool mute) { return this->update_bits_(0x20, 0x03, mute ? 0x03 : 0x00); }

// The microphones' PGA, both inputs: the nearest step at or below the gain asked.
bool ES8389::set_mic_gain(float mic_gain) {
  uint8_t code = GAINS[0].code;
  float db = GAINS[0].db;
  for (const auto &step : GAINS) {
    if (step.db <= mic_gain + 0.01f) {
      code = step.code;
      db = step.db;
    }
  }
  this->mic_gain_ = db;
  if (!this->started_)  // a setter before setup() only keeps the value
    return true;
  ES8389_CHECK(this->write_(0x72, (INSEL_LEFT << 4) | code));
  ES8389_CHECK(this->write_(0x73, (INSEL_RIGHT << 4) | code));
  return true;
}

}  // namespace esphome::es8389
