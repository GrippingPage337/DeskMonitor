#pragma once
#include "desk.h"
namespace spotify {
enum Action { Toggle, Next, Volume };
void begin();
bool update(bool visible, desk::Music& music);
void send(Action action,int delta=0);
}
