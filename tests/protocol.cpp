#include "loctekmotion_protocol/frame.h"
#include <cassert>
#include <vector>

using namespace esphome::loctekmotion_protocol;

int main() {
  FrameReader reader;
  std::vector<float> heights;
  std::vector<int> commands;
  auto receive = [&](uint8_t type, const uint8_t *data, unsigned size) {
    if (auto h = height(type, data, size))
      heights.push_back(h);
    if (auto c = command(type, data, size))
      commands.push_back(c);
  };
  auto send = [&](std::initializer_list<uint8_t> bytes) {
    for (auto byte : bytes)
      reader.feed(byte, receive);
  };

  // Garbage, a truncated command and a split height reading from the README.
  send({0, 0x9d, 0x9b, 6, 2, 1, 0, 0x9b, 7, 0x12, 7});
  assert(heights.empty() && commands.empty());
  send({0xcf, 0x6d, 0x64, 0xb1, 0x9d});
  send({0x9b, 7, 0x12, 6, 0x3f, 0x3f, 0x59, 0x25, 0x9d});
  // Extended frames with a delimiter in the CRC.
  send({0x9b, 10, 0x12, 6, 0x5b, 0x4f, 0, 0, 194, 0x9b, 0, 0x9d});
  send({0x9b, 10, 0x12, 6, 0x5b, 0x4f, 0, 0, 203, 0x9d, 0xc0, 0x9d});
  // Blank, hyphen and invalid last digit, each with a valid CRC.
  send({0x9b, 7, 0x12, 0, 0, 0, 0xb8, 0x94, 0x9d});
  send({0x9b, 7, 0x12, 7, 0x40, 0x6d, 0x54, 0xd5, 0x9d});
  send({0x9b, 7, 0x12, 7, 0xcf, 0, 0x89, 0x70, 0x9d});
  assert((heights == std::vector<float>{73.5f, 100, 123, 123}));
  assert(commands.empty());

  // A corrupt checksum, incorrect length and missing terminator.
  send({0x9b, 6, 2, 1, 0, 0xfc, 0xa1, 0x9d});
  send({0x9b, 5, 2, 1, 0, 0xfc, 0xa0, 0x9d});
  send({0x9b, 6, 2, 1, 0, 0xfc, 0xa0, 0, 0x9d});
  assert(commands.empty());

  // Up, release, M4, M5 and simultaneous buttons.
  send({0x9b, 6, 2, 1, 0, 0xfc, 0xa0, 0x9d});
  send({0x9b, 6, 2, 0, 0, 0x6c, 0xa1, 0x9d});
  send({0x9b, 6, 2, 0, 1, 0xac, 0x60, 0x9d});
  send({0x9b, 6, 2, 0, 2, 0xad, 0x20, 0x9d});
  send({0x9b, 6, 2, 3, 0, 0x9c, 0xa1, 0x9d});
  // Short keypad frames have no second button byte.
  send({0x9b, 5, 2, 1, 0x61, 0xa1, 0x9d});
  send({0x9b, 5, 2, 0, 0xa1, 0x60, 0x9d});
  assert((commands == std::vector<int>{1, 8, 9, 10, 1, 8}));
  assert(heights.size() == 4);
}
