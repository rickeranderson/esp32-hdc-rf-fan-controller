import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import esp32
from esphome.const import CONF_ID

Processor = cg.esphome_ns.namespace("array_dsp").class_("Processor",cg.Component)
CONFIG_SCHEMA = cv.COMPONENT_SCHEMA.extend({cv.GenerateID():cv.declare_id(Processor)})

async def to_code(config):
    for driver in ("esp_driver_spi","esp_driver_i2s"):
        esp32.include_builtin_idf_component(driver)
    await cg.register_component(cg.new_Pvariable(config[CONF_ID]),config)
AUTO_LOAD = ["array_bus"]
