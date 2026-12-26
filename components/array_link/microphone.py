import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import microphone, audio, esp32
from esphome.const import CONF_ID

Link = cg.esphome_ns.namespace("array_link").class_("Link", microphone.Microphone, cg.Component)
def limits(config):
    audio.set_stream_limits(min_bits_per_sample=16,max_bits_per_sample=16,
                            min_channels=1,max_channels=1,min_sample_rate=16000,max_sample_rate=16000)(config)
    return config

CONFIG_SCHEMA = cv.All(
    microphone.MICROPHONE_SCHEMA.extend(cv.COMPONENT_SCHEMA).extend({
        cv.GenerateID(): cv.declare_id(Link),
        cv.Optional("num_channels",default=1): cv.one_of(1),
        cv.Optional("bits_per_sample",default=16): cv.one_of(16),
        cv.Optional("sample_rate",default=16000): cv.one_of(16000),
    }),
    limits,
)

async def to_code(config):
    esp32.include_builtin_idf_component("esp_driver_spi")
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var,config)
    await microphone.register_microphone(var,config)

AUTO_LOAD = ["array_bus"]
