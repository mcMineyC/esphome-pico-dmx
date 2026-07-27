#pragma once

#include <DmxOutput.h>

#include "esphome/core/component.h"
#include "esphome/core/gpio.h"

namespace esphome {
namespace dmx {

class DmxController : public Component {
 public:
  void setup() override;
  void loop() override;

  void set_tx_pin(InternalGPIOPin *pin);

  // 0 = pio0, 1 = pio1. Picked in Python via the `pio` config option.
  void set_pio_number(uint8_t pio_number) { this->pio_number_ = pio_number; }

  void set_channel(uint16_t channel, uint8_t value);

  uint8_t get_channel(uint16_t channel);

 protected:
  static constexpr uint16_t UNIVERSE_SIZE = 512;

  DmxOutput dmx_;

  uint8_t tx_pin_{0};

  uint8_t pio_number_{0};

  uint8_t universe_[513];

  bool dirty_{false};

  uint32_t last_frame_ms_{0};
};

}  // namespace dmx
}  // namespace esphome
