import esphome.codegen as cg
from esphome.components import light
import esphome.config_validation as cv

from esphome.const import CONF_OUTPUT_ID

from . import dmx_ns
from .const import CONF_START_ADDRESS, CONF_DMX_ID, CONF_TYPE, CONF_COLD_WHITE_COLOR_TEMPERATURE, CONF_WARM_WHITE_COLOR_TEMPERATURE
from .validation import validate_address

from .__init__ import DmxController

DmxLightType = dmx_ns.enum("DmxLightType", is_class=True)
DmxLight = dmx_ns.class_("DmxLight", light.LightOutput, cg.Component)


LIGHT_TYPES = {
    "dimmer": DmxLightType.DIMMER,
    "rgb": DmxLightType.RGB,
    "rgbw": DmxLightType.RGBW,
    "rgbww": DmxLightType.RGBWW,
    "cct": DmxLightType.CCT,
}

# RGB_LIGHT_SCHEMA (superset of BRIGHTNESS_ONLY_LIGHT_SCHEMA) used for every fixture
# type here, not just rgb/rgbw/rgbww. This is what unlocks default_transition_length,
# flash_transition_length, gamma_correct, and effects: in light.LIGHT_SCHEMA (base)
# alone. Effects that target color capabilities a given fixture type doesn't have
# (e.g. RGB channels on a dimmer) are no-ops, gated internally by each effect's own
# color-mode check (see RandomLightEffect::apply()), so allowing the full RGB effect
# list across all types is safe.
CONFIG_SCHEMA = cv.All(
    light.RGB_LIGHT_SCHEMA.extend(
        {
            cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(DmxLight),
            cv.GenerateID(CONF_DMX_ID): cv.use_id(DmxController),
            cv.Required(CONF_TYPE): cv.enum(LIGHT_TYPES),
            cv.Required(CONF_START_ADDRESS): cv.int_range(min=1, max=512),
            cv.Optional(CONF_COLD_WHITE_COLOR_TEMPERATURE): cv.color_temperature,
            cv.Optional(CONF_WARM_WHITE_COLOR_TEMPERATURE): cv.color_temperature,
        }
    ),
    validate_address,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID])
    await light.register_light(var, config)

    controller = await cg.get_variable(config[CONF_DMX_ID])
    cg.add(var.set_controller(controller))
    cg.add(var.set_type(config[CONF_TYPE]))
    cg.add(var.set_address(config[CONF_START_ADDRESS]))
    if CONF_COLD_WHITE_COLOR_TEMPERATURE in config:
        cg.add(var.set_cold_white_mireds(config[CONF_COLD_WHITE_COLOR_TEMPERATURE]))
    if CONF_WARM_WHITE_COLOR_TEMPERATURE in config:
        cg.add(var.set_warm_white_mireds(config[CONF_WARM_WHITE_COLOR_TEMPERATURE]))
    return var
