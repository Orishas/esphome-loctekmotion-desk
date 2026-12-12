#pragma once
#include "esphome/components/loctekmotion_protocol/reader.h"
#include "esphome/components/number/number.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "motion.h"

namespace esphome::loctekmotion_desk {
class Desk : public number::Number, public Component, public uart::UARTDevice {
public:
  void set_height(sensor::Sensor *height) { height_ = height; }
  void set_motion(text_sensor::TextSensor *status) { status_ = status; }
  void set_keypad(uart::UARTComponent *bus) {
    keypad_.set_uart_parent(bus);
    has_keypad_ = true;
  }
  void setup() override;
  void loop() override;
  void on_shutdown() override { stop(); }
  void stop() { send_(motion_.stop()); }
  void preset(uint8_t code) { send_(motion_.preset(code, millis())); }
  void wake() {
    if (!motion_.active())
      send_(Motion::RELEASE);
  }

protected:
  void control(float target) override;
  void send_(uint8_t code);
  Motion motion_;
  sensor::Sensor *height_{nullptr};
  text_sensor::TextSensor *status_{nullptr};
  uart::UARTDevice keypad_;
  bool has_keypad_{false};
  loctekmotion_protocol::FrameReader desk_frames_, key_frames_;
  const char *last_status_{nullptr};
};
} // namespace esphome::loctekmotion_desk
