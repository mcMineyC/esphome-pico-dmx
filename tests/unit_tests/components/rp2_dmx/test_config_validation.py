import importlib

import pytest

from esphome import config_validation as cv


dmx_validation = importlib.import_module("esphome.components.rp2_dmx.validation")


@pytest.mark.parametrize(
    ("fixture_type", "address", "expected_error"),
    [
        ("rgbww", 510, "address must be less than or equal to 508"),
        ("rgb", 511, "address must be less than or equal to 510"),
    ],
)
def test_dmx_address_validation(fixture_type, address, expected_error):
    with pytest.raises(cv.Invalid, match=expected_error):
        dmx_validation.validate_address({"type": fixture_type, "address": address})
