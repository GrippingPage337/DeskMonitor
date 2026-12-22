#pragma once
#include "desk.h"

// KL135 local IoT client, only for individually configured bulbs.
namespace kl135 {
struct Bulb {
  const char* name;
  const char* host;  // reserved IPv4 address, or "ap" for our own DHCP lease
  const char* mac;   // six hex pairs from Device Info (required for "ap")
};
struct Command {
  uint32_t ticket=0, sent=0;
  int power=-1, level=-1;  // -1 leaves brightness alone
};
void begin();
void update();
void power(int index,bool on);
void adjust(int index,int delta);
void refresh();
}  // namespace kl135
