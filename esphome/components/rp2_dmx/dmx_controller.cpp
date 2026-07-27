#include "dmx_controller.h"

#include <cstring>

namespace esphome {
namespace dmx {

void DmxController::set_tx_pin(InternalGPIOPin *pin) {
  if (pin != nullptr) {
    this->tx_pin_ = pin->get_pin();
  }
}

void DmxController::setup() {
  memset(this->universe_, 0, sizeof(this->universe_));

  this->universe_[0] = 0;

  // pio0/pio1 are globals from the pico-sdk (hardware/pio.h), selected at
  // runtime based on the `pio` config option (0 = pio0, 1 = pio1).
  PIO pio_instance = this->pio_number_ == 1 ? pio1 : pio0;
  this->dmx_.begin(this->tx_pin_, pio_instance);

  this->dirty_ = true;
}

void DmxController::loop() {
  constexpr uint32_t FRAME_INTERVAL_MS = 1000 / 44;  // DMX frame rate is 44Hz

  const uint32_t now = millis();

  if (this->dmx_.busy())
    return;

  const bool time_to_send = (now - this->last_frame_ms_) >= FRAME_INTERVAL_MS;
  if (!time_to_send && !this->dirty_)
    return;

  this->dmx_.write(this->universe_, 513);

  this->last_frame_ms_ = now;
  this->dirty_ = false;
}

void DmxController::set_channel(uint16_t channel, uint8_t value) {
  if (channel < 1 || channel > 512)
    return;

  this->universe_[channel] = value;
  this->dirty_ = true;
}

uint8_t DmxController::get_channel(uint16_t channel) {
  return this->universe_[channel];
}

}  // namespace dmx
}  // namespace esphome
