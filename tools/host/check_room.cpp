#include "room.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
  uint8_t b[]={0xbe,0xef,0x92,0x80,0,0};
  assert(room::crc(b)==0x92);
  b[5]=room::crc(b+3);
  room::Reading r;
  assert(room::decode(b,r) && r.valid);
  assert(std::fabs(r.celsius-(-45+175*48879/65535.0))<0.001);
  assert(std::fabs(r.humidity-56.5)<0.01);
  assert(std::fabs(r.fahrenheit()-(r.celsius*1.8+32))<0.01);
  b[2]^=1;
  assert(!room::decode(b,r));
  b[2]^=1;
  b[3]=b[4]=0; b[5]=room::crc(b+3);
  assert(room::decode(b,r) && r.humidity==0);
  b[3]=b[4]=255; b[5]=room::crc(b+3);
  assert(room::decode(b,r) && r.humidity==100);
  b[5]^=1;
  assert(!room::decode(b,r));
  puts("SHT40 CRC, conversion and humidity boundary checks passed.");
}
