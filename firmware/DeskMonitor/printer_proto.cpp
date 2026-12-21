#include "printer_proto.h"

#include <string.h>

namespace catprinter {

const uint8_t LATTICE_START[11] = {0xAA, 0x55, 0x17, 0x38, 0x44, 0x5F, 0x5F, 0x5F, 0x44, 0x38, 0x2C};
const uint8_t LATTICE_END[11] = {0xAA, 0x55, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x17};

uint8_t crc8(const uint8_t* data, size_t len) {
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07) : (uint8_t)(crc << 1);
  }
  return crc;
}

size_t packet(uint8_t cmd, const uint8_t* payload, size_t len, uint8_t* out) {
  out[0] = 0x51;
  out[1] = 0x78;
  out[2] = cmd;
  out[3] = 0x00;
  out[4] = (uint8_t)(len & 0xFF);
  out[5] = (uint8_t)(len >> 8);
  if (len) memcpy(out + 6, payload, len);
  out[6 + len] = crc8(payload, len);
  out[7 + len] = 0xFF;
  return 8 + len;
}

size_t packetU8(uint8_t cmd, uint8_t v, uint8_t* out) { return packet(cmd, &v, 1, out); }

size_t packetU16(uint8_t cmd, uint16_t v, uint8_t* out) {
  uint8_t p[2] = {(uint8_t)(v & 0xFF), (uint8_t)(v >> 8)};
  return packet(cmd, p, 2, out);
}

void packLine(const bool* pixels, uint8_t* out48) {
  for (size_t i = 0; i < LINE_BYTES; i++) {
    uint8_t b = 0;
    for (int bit = 0; bit < 8; bit++)
      if (pixels[i * 8 + bit]) b |= (uint8_t)(1 << bit);
    out48[i] = b;
  }
}

bool parseFlow(const uint8_t* data, size_t len, bool* paused) {
  // Some firmwares prefix notifications with 0x12; skip to the 51 78 header.
  for (size_t i = 0; i + 7 <= len; i++) {
    if (data[i] == 0x51 && data[i + 1] == 0x78 && data[i + 2] == FLOW && data[i + 4] >= 1) {
      *paused = data[i + 6] == 0x10;
      return true;
    }
  }
  return false;
}

}  // namespace catprinter
