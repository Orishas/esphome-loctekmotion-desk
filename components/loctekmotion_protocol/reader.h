#pragma once
#include "esphome/core/version.h"
#include "frame.h"

namespace esphome::loctekmotion_protocol {

template <typename Device, typename Callback>
void read_frames(Device &device, FrameReader &reader, Callback on_frame) {
  auto consume = [&](uint8_t byte) { reader.feed(byte, on_frame); };
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 11, 0)
  device.read_available(consume);
#else
  uint8_t byte;
  for (auto remaining = device.available();
       remaining && device.read_byte(&byte); --remaining)
    consume(byte);
#endif
}

} // namespace esphome::loctekmotion_protocol
