#pragma once

#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace esphome::loctekmotion_protocol {

// Modbus CRC, transmitted most significant byte first on this bus.
inline uint16_t checksum(const uint8_t *data, unsigned size) {
  uint16_t crc = 0xffff;
  while (size--) {
    crc ^= *data++;
    for (int i = 0; i < 8; ++i)
      crc = (crc >> 1) ^ ((crc & 1) ? 0xa001 : 0);
  }
  return crc;
}

class FrameReader {
public:
  // Match a complete suffix so a truncated packet cannot swallow the
  // next one. Both delimiters can also occur inside a valid CRC.
  template <typename Callback> void feed(uint8_t byte, Callback on_frame) {
    std::memmove(bytes_, bytes_ + 1, sizeof(bytes_) - 1);
    bytes_[sizeof(bytes_) - 1] = byte;
    if (byte != 0x9d)
      return;
    for (unsigned length : {5u, 6u, 7u, 10u}) {
      const auto *frame = bytes_ + sizeof(bytes_) - length - 2;
      if (frame[0] != 0x9b || frame[1] != length)
        continue;
      const uint16_t expected = (frame[length - 1] << 8) | frame[length];
      if (checksum(frame + 1, length - 2) != expected)
        continue;
      on_frame(frame[2], frame + 3, length - 4);
      std::memset(bytes_, 0, sizeof(bytes_));
      return;
    }
  }

private:
  uint8_t bytes_[12]{};
};

inline int digit(uint8_t segments) {
  constexpr uint8_t patterns[] = {0x3f, 0x06, 0x5b, 0x4f, 0x66,
                                  0x6d, 0x7d, 0x07, 0x7f, 0x6f};
  for (int i = 0; i < 10; ++i)
    if ((segments & 0x7f) == patterns[i])
      return i;
  return -1;
}

inline float height(uint8_t type, const uint8_t *data, unsigned size) {
  if (type != 0x12 || (size != 3 && size != 6))
    return 0;
  const int a = digit(data[0]), b = digit(data[1]), c = digit(data[2]);
  if (a <= 0 || b < 0 || c < 0)
    return 0;
  const float value = 100 * a + 10 * b + c;
  return data[1] & 0x80 ? value / 10 : value;
}

inline int command(uint8_t type, const uint8_t *data, unsigned size) {
  if (type != 0x02 || (size != 1 && size != 2))
    return 0;
  unsigned buttons = data[0];
  if (size == 2)
    buttons |= unsigned(data[1]) << 8;
  if (!buttons)
    return 8; // Release
  if (buttons & (buttons - 1))
    return 0; // No mapping for simultaneous presses
  int code = 1;
  while (buttons >>= 1)
    ++code;
  return code;
}

} // namespace esphome::loctekmotion_protocol
