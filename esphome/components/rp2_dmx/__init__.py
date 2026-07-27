import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.pins as pins

from esphome.const import CONF_ID

from .const import CONF_TX_PIN, CONF_PIO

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
        # Which of the RP2040's 2 PIO blocks (8 state machines total, 4 each,
        # 32 shared program-memory slots each) to run the DMX PIO program on.
        # Give this its own block if other PIO consumers (e.g. a future
        # NeoPixel-style addressable LED driver) are also in use, so their PIO
        # programs/state-machines don't compete for the same block's slots.
        cv.Optional(CONF_PIO, default="pio0"): cv.enum(
            {"pio0": 0, "pio1": 1}, lower=True
        ),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])

    await cg.register_component(var, config)

    pin = await cg.gpio_pin_expression(config[CONF_TX_PIN])

    cg.add(var.set_tx_pin(pin))
    cg.add(var.set_pio_number(config[CONF_PIO]))

    cg.add_platformio_option("lib_deps", ["jostlowe/Pico-DMX"])
