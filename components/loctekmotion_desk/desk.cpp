#include "desk.h"
namespace esphome::loctekmotion_desk {
void Desk::setup() {
  motion_.limits(traits.get_min_value(), traits.get_max_value());
}

void Desk::send_(uint8_t code) {
  if (!code || code > 9)
    return;
  const uint16_t buttons = code == Motion::RELEASE ? 0 : 1u << (code - 1);
  uint8_t frame[] = {0x9b, 6, 2,   uint8_t(buttons), uint8_t(buttons >> 8),
                     0,    0, 0x9d};
  const auto crc = loctekmotion_protocol::checksum(frame + 1, 4);
  frame[5] = crc >> 8;
  frame[6] = crc & 0xff;
  write_array(frame, sizeof(frame));
}

void Desk::control(float target) {
  send_(motion_.request(target, millis()));
  if (motion_.targeting())
    publish_state(target);
}

void Desk::loop() {
  const uint32_t now = millis();
  send_(motion_.expire(now));
  loctekmotion_protocol::read_frames(
      *this, desk_frames_,
      [this, now](uint8_t type, const uint8_t *data, unsigned size) {
        const float x = loctekmotion_protocol::height(type, data, size);
        if (x == 0)
          return;
        send_(motion_.observe(x, now));
        if (!height_->has_state() || height_->state != x)
          height_->publish_state(x);
      });
  if (has_keypad_) {
    loctekmotion_protocol::read_frames(
        keypad_, key_frames_,
        [this, now](uint8_t type, const uint8_t *data, unsigned size) {
          if (type == 2 && (size == 1 || size == 2))
            send_(motion_.key(loctekmotion_protocol::command(type, data, size),
                              now));
        });
  }
  send_(motion_.tick(now));
  const char *status = motion_.status(now);
  if (status != last_status_) {
    last_status_ = status;
    status_->publish_state(status);
  }
  const float x = motion_.position();
  if (!motion_.targeting() && motion_.in_range(x) &&
      (!has_state() || state != x))
    publish_state(x);
}
} // namespace esphome::loctekmotion_desk
