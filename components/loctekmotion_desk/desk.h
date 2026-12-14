#pragma once
#include "esphome/components/loctekmotion_protocol/reader.h"
#include "esphome/components/number/number.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/gpio.h"
#include "motion.h"

namespace esphome::loctekmotion_desk {
class Desk : public number::Number, public Component, public uart::UARTDevice {
public:
  void set_direction_interval(uint32_t ms) {
    motion_.set_direction_interval(ms);
  }
  void set_screen(InternalGPIOPin *pin, bool retry, bool idle_release) {
    idle_release_ = idle_release;
    motion_.set_idle_release(idle_release);
    screen_ = pin;
    motion_.set_screen_retry(retry);
  }
  void set_height(sensor::Sensor *height) { height_ = height; }
  void set_motion(text_sensor::TextSensor *status) { status_ = status; }
  void set_keypad(uart::UARTComponent *bus) {
    keypad_.set_uart_parent(bus);
    has_keypad_ = true;
  }
  void setup() override;
  void loop() override;
  void on_shutdown() override {
    config_mask_ = 0;
    stop();
  }
  void set_config_active(uint8_t mask, bool active) {
    if (!idle_release_)
      return;
    if (active)
      config_mask_ |= mask;
    else
      config_mask_ &= ~mask;
    send_(0);
  }
  void config_press() {
    if (!idle_release_)
      return;
    set_config_active(4, true);
    set_timeout("config_press", 250, [this]() { set_config_active(4, false); });
  }
  bool lock_active() const { return motion_.lock_active(); }
  void child_lock() {
    if (!config_mask_)
      begin_request_(motion_.child_lock(millis()));
  }
  void cancel_child_lock() {
    if (lock_active())
      stop();
  }
  void stop() { send_(motion_.stop()); }
  void preset(uint8_t code) { begin_request_(motion_.preset(code, millis())); }
  void wake() { begin_request_(motion_.probe(millis())); }

protected:
  void begin_request_(uint8_t code) {
    if (!code)
      return;
    // Do not accept buffered bytes or a partial frame as a new reply.
    discard_available();
    desk_frames_ = {};
    send_(code);
  }
  void control(float target) override;
  void send_(uint8_t code);
  void set_released_(bool release);
  uint8_t config_mask_{0};
  Motion motion_;
  InternalGPIOPin *screen_{nullptr};
  bool released_{false}, idle_release_{false};
  sensor::Sensor *height_{nullptr};
  text_sensor::TextSensor *status_{nullptr};
  uart::UARTDevice keypad_;
  bool has_keypad_{false};
  loctekmotion_protocol::FrameReader desk_frames_, key_frames_;
  const char *last_status_{nullptr};
};
} // namespace esphome::loctekmotion_desk
