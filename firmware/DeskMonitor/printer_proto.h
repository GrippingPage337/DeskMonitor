// Cat-printer ("X6") packet format. Pure functions; no Bluetooth here.
//   51 78 | cmd | 00 | len_lo len_hi | payload | crc8(payload) | FF
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace catprinter {

enum Cmd : uint8_t {
  FEED = 0xA1,
  RAW_LINE = 0xA2,
  DEVICE_STATE = 0xA3,
  QUALITY = 0xA4,
  LATTICE = 0xA6,
  FLOW = 0xAE,  // from the printer: 0x10 pause, 0x00 resume
  ENERGY = 0xAF,
  SPEED = 0xBD,
  PRINT_TYPE = 0xBE,
  RLE_LINE = 0xBF,
};

constexpr size_t LINE_BYTES = 48;  // 384 dots
constexpr size_t MAX_PACKET = 8 + LINE_BYTES;

extern const uint8_t LATTICE_START[11];
extern const uint8_t LATTICE_END[11];

// CRC-8, polynomial 0x07, init 0x00, over the payload only.
uint8_t crc8(const uint8_t* data, size_t len);

// Writes one packet into out (at least 8 + len bytes). Returns its length.
size_t packet(uint8_t cmd, const uint8_t* payload, size_t len, uint8_t* out);
size_t packetU8(uint8_t cmd, uint8_t v, uint8_t* out);
size_t packetU16(uint8_t cmd, uint16_t v, uint8_t* out);

// Packs 384 pixels (true = black, index 0 = leftmost) into 48 bytes,
// leftmost pixel in the least significant bit, as the printer expects.
void packLine(const bool* pixels, uint8_t* out48);

// Parses a notification. Returns true and sets paused if it's a flow-control packet.
bool parseFlow(const uint8_t* data, size_t len, bool* paused);

}  // namespace catprinter
