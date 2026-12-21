// Wi-Fi, clock (NTP), backend fetches (in a background task) and OTA updates.
#pragma once
#include <Arduino.h>

#include "ui.h"

namespace net {

void begin();
void loop();

// Ask for a fetch now. fresh bypasses the backend's 10-minute cache.
void requestFetch(bool fresh);
// Takes the newest JSON from the backend, if a fetch finished since the last call.
bool takePayload(String& out);
// Records that a payload could not be used (shown on screen).
void reportProblem(const char* msg);
// Records that a payload was accepted (resets the "last updated" age).
void reportGood();

NetStatus status();
bool timeValid();

// Over-the-air update in progress? percent is 0..100.
bool otaActive(int* percent);
// Called during an OTA update (the main loop is blocked while it runs).
extern void (*onOtaProgress)(int percent);

// Last good payload, kept in flash so the schedule survives a reboot without Wi-Fi.
bool loadCachedPayload(String& out);
void saveCachedPayload(const String& json);

}  // namespace net
