#include "dmx_light.h"

#include <cmath>
#include <algorithm>

#include "esphome/core/log.h"

namespace esphome {
namespace dmx {

static const char *const TAG = "dmx";

static void mireds_to_rgb(float mireds, float *red, float *green, float *blue) {
  float kelvin = 1000000.0f / std::max(mireds, 1.0f);
  float temp = kelvin / 100.0f;

  // Red
  if (temp <= 66.0f) {
    *red = 1.0f;
  } else {
    *red = (329.698727446f * std::pow(temp - 60.0f, -0.1332047592f)) / 255.0f;
  }

  // Green
  if (temp <= 66.0f) {
    *green = (99.4708025861f * std::log(temp) - 161.1195681661f) / 255.0f;
  } else {
    *green = (288.1221695283f * std::pow(temp - 60.0f, -0.0755148492f)) / 255.0f;
  }

  // Blue
  if (temp >= 66.0f) {
    *blue = 1.0f;
  } else if (temp <= 19.0f) {
    *blue = 0.0f;
  } else {
    *blue = (138.5177312231f * std::log(temp - 10.0f) - 305.0447927307f) / 255.0f;
  }

  // Clamp output range strictly between 0.0 and 1.0
  *red = std::clamp(*red, 0.0f, 1.0f);
  *green = std::clamp(*green, 0.0f, 1.0f);
  *blue = std::clamp(*blue, 0.0f, 1.0f);
}

void DmxLight::set_controller(DmxController *controller) { this->controller_ = controller; }

void DmxLight::set_type(DmxLightType type) {
  this->type_ = type;
  ESP_LOGCONFIG(TAG, "Fixture type: %s", type == RGB ? "RGB" : type == RGBW ? "RGBW" : type == RGBWW ? "RGBWW" : type == CCT ? "CCT" : "DIMMER");
}

void DmxLight::set_address(uint16_t address) {
  this->address_ = address;
  ESP_LOGCONFIG(TAG, "Address: %u", address);
}

light::LightTraits DmxLight::get_traits() {
  light::LightTraits traits;

  switch (this->type_) {
    case DIMMER:
      traits.set_supported_color_modes({light::ColorMode::BRIGHTNESS});
      break;
    case RGB:
      traits.set_supported_color_modes({light::ColorMode::RGB, light::ColorMode::COLOR_TEMPERATURE});
      traits.set_min_mireds(153.0f); // 6500K Cool White
      traits.set_max_mireds(500.0f); // 2000K Warm White
      break;
    case RGBW:
      traits.set_supported_color_modes({light::ColorMode::RGB_WHITE});
      break;
    case RGBWW:
      traits.set_supported_color_modes({light::ColorMode::RGB_COLD_WARM_WHITE, light::ColorMode::COLOR_TEMPERATURE});
      traits.set_min_mireds(this->cold_white_mireds_);
      traits.set_max_mireds(this->warm_white_mireds_);
      break;
    case CCT:
      traits.set_supported_color_modes({light::ColorMode::COLD_WARM_WHITE, light::ColorMode::COLOR_TEMPERATURE});
      traits.set_min_mireds(this->cold_white_mireds_);
      traits.set_max_mireds(this->warm_white_mireds_);
      break;
  }

  return traits;
}

void DmxLight::write_state(light::LightState *state) {
  switch (this->type_) {
    case DIMMER:
      this->write_dimmer_(state);
      break;
    case RGB:
      this->write_rgb_(state);
      break;
    case RGBW:
      this->write_rgbw_(state);
      break;
    case RGBWW:
      this->write_rgbww_(state);
      break;
    case CCT:
      this->write_cct_(state);
      break;
  }
}

void DmxLight::write_dimmer_(light::LightState *state) {
  float brightness;
  state->current_values_as_brightness(&brightness);
  this->controller_->set_channel(this->address_, brightness * 255.0f);
}

void DmxLight::write_rgb_(light::LightState *state) {
  auto mode = state->current_values.get_color_mode();

  float red = 0.0f;
  float green = 0.0f;
  float blue = 0.0f;

  if (mode == light::ColorMode::COLOR_TEMPERATURE) {
    float mireds = state->current_values.get_color_temperature();
    
    // MULTIPLY BRIGHTNESS BY GET_STATE() SO IT IS 0.0 WHEN TURNED OFF!
    float brightness = state->current_values.get_brightness() * state->current_values.get_state();

    // 1. Convert mireds to raw RGB color spectrum
    mireds_to_rgb(mireds, &red, &green, &blue);

    // 2. Scale by master brightness & on/off state, then gamma-correct so this
    // branch matches the perceptual brightness curve of current_values_as_rgb()
    // used below (important for smooth-looking transitions/effects in CT mode).
    red = state->gamma_correct_lut(red * brightness);
    green = state->gamma_correct_lut(green * brightness);
    blue = state->gamma_correct_lut(blue * brightness);

  } else {
    // Standard RGB Color Wheel mode
    state->current_values_as_rgb(&red, &green, &blue);
  }

  // Output to DMX Channels
  this->controller_->set_channel(this->address_,     red * 255.0f);
  this->controller_->set_channel(this->address_ + 1, green * 255.0f);
  this->controller_->set_channel(this->address_ + 2, blue * 255.0f);
}

void DmxLight::write_rgbw_(light::LightState *state) {
  float red, green, blue, white;
  state->current_values_as_rgbw(&red, &green, &blue, &white);
  this->controller_->set_channel(this->address_, red * 255.0f);
  this->controller_->set_channel(this->address_ + 1, green * 255.0f);
  this->controller_->set_channel(this->address_ + 2, blue * 255.0f);
  this->controller_->set_channel(this->address_ + 3, white * 255.0f);
}

void DmxLight::write_rgbww_(light::LightState *state) {
  auto mode = state->current_values.get_color_mode();

  float red = 0.0f;
  float green = 0.0f;
  float blue = 0.0f;
  float cold_white = 0.0f;
  float warm_white = 0.0f;

  if (mode == light::ColorMode::COLOR_TEMPERATURE || mode == light::ColorMode::RGB_COLOR_TEMPERATURE) {
    // --- 1. Color Temperature Mode (Slider) ---
    float mireds = state->current_values.get_color_temperature();
    float brightness = state->current_values.get_brightness();

    // Prevent division by zero if mired bounds are invalid/equal
    float mired_range = this->warm_white_mireds_ - this->cold_white_mireds_;
    if (mired_range <= 0.001f) {
      mired_range = 1.0f; // Safety fallback
    }

    // Blend between Cold White (0.0) and Warm White (1.0)
    float ct_factor = (mireds - this->cold_white_mireds_) / mired_range;
    ct_factor = std::clamp(ct_factor, 0.0f, 1.0f);

    // Gamma-correct here to match current_values_as_rgbww()'s curve below,
    // used in the direct-RGBWW branch (matters for transitions/effects).
    warm_white = state->gamma_correct_lut(ct_factor * brightness);
    cold_white = state->gamma_correct_lut((1.0f - ct_factor) * brightness);
    
    // RGB channels remain off during pure CT mode
    red = 0.0f;
    green = 0.0f;
    blue = 0.0f;

  } else {
    // --- 2. Direct RGBWW Mode (Color Wheel / Individual Sliders) ---
    state->current_values_as_rgbww(&red, &green, &blue, &cold_white, &warm_white);
  }

  // Debug logging to verify output values in the ESPHome terminal
  ESP_LOGV(TAG, "RGBWW Out -> R:%.0f G:%.0f B:%.0f WW:%.0f CW:%.0f", 
           red * 255.0f, green * 255.0f, blue * 255.0f, warm_white * 255.0f, cold_white * 255.0f);

  // Send to DMX Channels (Adjust channel offsets as required by your fixture manual)
  this->controller_->set_channel(this->address_,     red * 255.0f);
  this->controller_->set_channel(this->address_ + 1, green * 255.0f);
  this->controller_->set_channel(this->address_ + 2, blue * 255.0f);
  this->controller_->set_channel(this->address_ + 3, warm_white * 255.0f);
  this->controller_->set_channel(this->address_ + 4, cold_white * 255.0f);
}

void DmxLight::write_cct_(light::LightState *state) {
  auto mode = state->current_values.get_color_mode();

  float cold_white = 0.0f;
  float warm_white = 0.0f;

  if (mode == light::ColorMode::COLOR_TEMPERATURE) {
    float mireds = state->current_values.get_color_temperature();
    float brightness = state->current_values.get_brightness();

    // Prevent division by zero
    float mired_range = this->warm_white_mireds_ - this->cold_white_mireds_;
    if (mired_range <= 0.001f) {
      mired_range = 1.0f; // Fallback safety
    }

    // Calculate factor: 0.0 = 100% Cold White, 1.0 = 100% Warm White
    float ct_factor = (mireds - this->cold_white_mireds_) / mired_range;
    ct_factor = std::clamp(ct_factor, 0.0f, 1.0f);

    // Gamma-correct here to match current_values_as_cwww()'s curve below,
    // used in the direct-slider branch (matters for transitions/effects).
    warm_white = state->gamma_correct_lut(ct_factor * brightness);
    cold_white = state->gamma_correct_lut((1.0f - ct_factor) * brightness);

  } else {
    // Standard CCT slider extraction
    state->current_values_as_cwww(&cold_white, &warm_white);
  }

  // Debug log to confirm exact channel outputs in ESPHome logs
  ESP_LOGV("dmx", "CCT Output -> WW: %.2f, CW: %.2f", warm_white * 255.0f, cold_white * 255.0f);

  this->controller_->set_channel(this->address_,     warm_white * 255.0f);
  this->controller_->set_channel(this->address_ + 1, cold_white * 255.0f);
}

}  // namespace dmx
}  // namespace esphome
