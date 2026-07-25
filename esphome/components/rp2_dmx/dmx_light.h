#pragma once

#include "esphome/components/light/light_output.h"

#include "dmx_controller.h"

namespace esphome {
namespace dmx {

enum DmxLightType {
  DIMMER,
  RGB,
  RGBW,
  RGBWW,
  CCT,
};

class DmxLight : public light::LightOutput, public Component {
 public:
  void set_controller(DmxController *controller);

  void set_type(DmxLightType type);

  void set_address(uint16_t address);
  void set_cold_white_mireds(float mireds) { cold_white_mireds_ = mireds; }
  void set_warm_white_mireds(float mireds) { warm_white_mireds_ = mireds; }
  float cold_white_mireds_{153.0f}; // Default ~6500K
  float warm_white_mireds_{370.0f}; // Default ~2700K

 protected:
  light::LightTraits get_traits() override;

  // No update_state() override -- LightState::loop() always calls write_state()
  // right after any transformer step anyway (via next_write_), so overriding
  // update_state() to also call write_state() would just double the DMX writes.
  void write_state(light::LightState *state) override;

 private:
  void write_dimmer_(light::LightState *state);

  void write_rgb_(light::LightState *state);

  void write_rgbw_(light::LightState *state);

  void write_rgbww_(light::LightState *state);

  void write_cct_(light::LightState *state);

  DmxController *controller_{nullptr};

  DmxLightType type_{DIMMER};

  uint16_t address_{0};
};

}  // namespace dmx
}  // namespace esphome
