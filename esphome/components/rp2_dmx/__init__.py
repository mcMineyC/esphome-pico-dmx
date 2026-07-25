import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.pins as pins

from esphome.const import CONF_ID

from .const import CONF_TX_PIN

AUTO_LOAD = ["light"]

CODEOWNERS = ["@mcMineyC"]

dmx_ns = cg.esphome_ns.namespace("dmx")

DmxController = dmx_ns.class_(
    "DmxController",
    cg.Component,
)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(DmxController),
        cv.Required(CONF_TX_PIN): pins.internal_gpio_output_pin_schema,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])

    await cg.register_component(var, config)

    pin = await cg.gpio_pin_expression(config[CONF_TX_PIN])

    cg.add(var.set_tx_pin(pin))

    cg.add_platformio_option("lib_deps", ["jostlowe/Pico-DMX"])
