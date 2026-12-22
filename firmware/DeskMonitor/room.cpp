#include "room.h"
#include "config.h"

#if ENABLE_ROOM_SENSOR
#include <Wire.h>
#endif

namespace room {
namespace {
Reading sample;
#if ENABLE_ROOM_SENSOR
bool waiting=false, started=false;
uint32_t next=0, requested=0;
bool ready=false;
#endif
}
void begin() {
#if ENABLE_ROOM_SENSOR
  sample.enabled=true;
  ready=Wire.begin(PIN_ROOM_SDA,PIN_ROOM_SCL,100000);
  if (ready) Wire.setTimeOut(20);
#endif
}
void poll(uint32_t now) {
#if ENABLE_ROOM_SENSOR
  if (!ready) return;
  if (waiting) {
    if (now-requested<12) return;
    waiting=false;
    uint8_t raw[6];
    if (Wire.requestFrom(uint8_t(0x44),uint8_t(6))!=6) {
      while (Wire.available()) Wire.read();
      sample.valid=false;
      return;
    }
    for (auto& b:raw) b=Wire.read();
    if (!decode(raw,sample)) sample.valid=false;
  } else if (!started || int32_t(now-next)>=0) {
    started=true;
    next=now+10000;
    Wire.beginTransmission(0x44);
    Wire.write(uint8_t(0xfd)); // high precision, heater disabled
    if (Wire.endTransmission()!=0) {
      sample.valid=false;
      return;
    }
    requested=now;
    waiting=true;
  }
#else
  (void)now;
#endif
}
Reading reading() { return sample; }
}
