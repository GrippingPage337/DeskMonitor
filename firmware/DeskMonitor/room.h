#pragma once
#include <stdint.h>

namespace room {
struct Reading {
  bool enabled = false;
  bool valid = false;
  float celsius = 0;
  float humidity = 0;
  float fahrenheit() const { return celsius * 1.8f + 32; }
};

// Sensirion SHT4x CRC-8 (initial 0xff, polynomial 0x31).
inline uint8_t crc(const uint8_t* bytes) {
  uint8_t v=0xff;
  for (int n=0;n<2;++n) {
    v^=bytes[n];
    for(int i=0;i<8;++i) v=(v & 0x80) ? uint8_t((v<<1)^0x31) : uint8_t(v<<1);
  }
  return v;
}
inline bool decode(const uint8_t* b, Reading& out) {
  if (crc(b)!=b[2] || crc(b+3)!=b[5]) return false;
  unsigned t=(unsigned(b[0])<<8)|b[1], h=(unsigned(b[3])<<8)|b[4];
  out.celsius=-45+175*t/65535.0f;
  float rh=-6+125*h/65535.0f;
  out.humidity=rh<0?0:rh>100?100:rh;
  out.valid=true;
  return true;
}

void begin();
void poll(uint32_t now);
Reading reading();
}
