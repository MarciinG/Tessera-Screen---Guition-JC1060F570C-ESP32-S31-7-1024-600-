#pragma once

// The ES8389 audio codec: its DAC as ESPHome's AudioDac (the speaker's volume and mute) and its ADC as an AudioAdc
// (the microphones' gain). The chip is an I2S slave clocked from BCLK alone (no MCLK), 16-bit I2S. README.md says
// where the register sequences come from.

#include "esphome/components/audio_adc/audio_adc.h"
#include "esphome/components/audio_dac/audio_dac.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/core/component.h"

namespace esphome::es8389 {

class ES8389 final : public audio_dac::AudioDac,
                     public audio_adc::AudioAdc,
                     public Component,
                     public i2c::I2CDevice {
 public:
  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // AudioDac
  bool set_volume(float volume) override;
  float volume() override;
  bool set_mute_off() override { return this->set_dac_mute_(false); }
  bool set_mute_on() override { return this->set_dac_mute_(true); }
  bool is_muted() override { return this->is_muted_; }

  // AudioAdc
  bool set_mic_gain(float mic_gain) override;
  float mic_gain() override { return this->mic_gain_; }

  void set_sample_rate(uint32_t sample_rate) { this->sample_rate_ = sample_rate; }
  void set_use_microphone(bool use_microphone) { this->use_microphone_ = use_microphone; }

 protected:
  bool write_(uint8_t reg, uint8_t value);
  bool update_bits_(uint8_t reg, uint8_t mask, uint8_t value);
  bool init_();
  bool configure_clock_();
  bool power_on_();
  bool set_dac_mute_(bool mute);
  bool set_adc_mute_(bool mute);

  uint32_t sample_rate_{16000};
  float mic_gain_{24.5f};
  bool use_microphone_{true};
  float volume_{0.75f};
  bool started_{false};
};

}  // namespace esphome::es8389
