# ES8389 audio codec

An ESPHome driver for the Everest Semiconductor ES8389, the codec of the Guition JC1060F570C: one chip with a DAC for
the speakers and an ADC for two microphones. ESPHome 2026.11 has no driver for it (it has the ES8311, ES8388, ES8156,
ES7210 and ES7243E), so this one fills the gap until it does.

It is ESPHome's `audio_dac` platform `es8389` (the speaker's `audio_dac:` takes it for its volume and mute), and the
same object is an `audio_adc` for the microphones' gain:

```yaml
audio_dac:
  - platform: es8389
    id: ts_audio_dac
    i2c_id: touch_bus
    address: 0x20          # the default
    sample_rate: 16000     # 8000, 16000, 44100 or 48000; the I2S bus must run at the same rate
    mic_gain: 24.5dB       # the microphones' PGA: 0, 3.5, 6.5, ... 36.5 dB
    use_microphone: true   # false keeps the ADC muted
```

What it does at start: the codec's whole start sequence, then its clock for the rate, 16-bit I2S, power on, the PGA
gain, the ADC unmuted, the DAC at 0 dB and unmuted. The chip runs as an I2S slave and clocks itself from BCLK (there
is no MCLK line on this board), so the bus must be 16-bit stereo I2S (32 bit clocks a frame) at the configured rate,
which is what ESPHome's I2S speaker and microphone send at 16 bits. A speaker and a microphone on the one bus take it
in turns in ESPHome, and both run at the same rate.

Where the values come from: every register value is Espressif's, from the ES8389 driver of `esp_codec_dev`
(github.com/espressif/esp-adf, `components/esp_codec_dev/device/es8389/es8389.c` and `es8389_reg.h`, Copyright 2025
Espressif Systems (Shanghai) CO LTD, Apache License 2.0, LICENSE in this folder). This port keeps those sequences and
their order and leaves out what the board does not use: MCLK, master mode, the DAC's reference on the ADC (for echo
cancellation) and the clock rows of other ratios. The DAC's mute is the same bits the driver sets before it powers down.

Not tried on the hardware yet. If the sound is silent or noisy, the first things to check are the I2S pins and that
the bus's rate matches `sample_rate`; the codec's chip ID is in the log at start (`dump_config`).
