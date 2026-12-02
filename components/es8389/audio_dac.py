# The ES8389 audio codec (Everest Semiconductor) as ESPHome's audio_dac, its ADC with it: one chip, one I2C address,
# one I2S bus for its DAC and its ADC. Register sequences from Espressif's esp_codec_dev driver (README.md).
import esphome.codegen as cg
from esphome.components import i2c
from esphome.components.audio_adc import AudioAdc
from esphome.components.audio_dac import AudioDac
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_MIC_GAIN, CONF_SAMPLE_RATE

DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["audio_adc"]

es8389_ns = cg.esphome_ns.namespace("es8389")
ES8389 = es8389_ns.class_("ES8389", AudioDac, AudioAdc, cg.Component, i2c.I2CDevice)

CONF_USE_MICROPHONE = "use_microphone"

# The rates the clock table below the driver holds for a bus without MCLK: 16-bit stereo I2S, BCLK = 32 x the rate.
SAMPLE_RATES = [8000, 16000, 44100, 48000]
# The PGA's steps in decibels (es8389_mic_gain_t).
MIC_GAINS = [0, 3.5, 6.5, 9.5, 12.5, 15.5, 18.5, 21.5, 24.5, 27.5, 30.5, 33.5, 36.5]

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(ES8389),
            cv.Optional(CONF_SAMPLE_RATE, default=16000): cv.one_of(*SAMPLE_RATES, int=True),
            cv.Optional(CONF_MIC_GAIN, default="24.5dB"): cv.All(cv.decibel, cv.one_of(*MIC_GAINS)),
            cv.Optional(CONF_USE_MICROPHONE, default=True): cv.boolean,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(i2c.i2c_device_schema(0x20))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)
    cg.add(var.set_sample_rate(config[CONF_SAMPLE_RATE]))
    cg.add(var.set_mic_gain(config[CONF_MIC_GAIN]))
    cg.add(var.set_use_microphone(config[CONF_USE_MICROPHONE]))
