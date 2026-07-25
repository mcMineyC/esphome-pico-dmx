from esphome import config_validation as cv

from .const import CONF_START_ADDRESS, CONF_TYPE

MAX_ADDRESSES = {
    "dimmer": 512,
    "cct": 511,
    "rgb": 510,
    "rgbw": 509,
    "rgbww": 508,
}


def validate_address(config):
    if CONF_TYPE in config and CONF_START_ADDRESS in config:
        fixture_type = config[CONF_TYPE]
        if isinstance(fixture_type, str):
            max_address = MAX_ADDRESSES.get(fixture_type)
            if max_address is not None and config[CONF_START_ADDRESS] > max_address:
                raise cv.Invalid(f"start address must be less than or equal to {max_address}")
    return config
