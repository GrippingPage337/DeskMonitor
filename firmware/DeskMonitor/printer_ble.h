// Bluetooth client for the X6 sticker printer. Compiled out unless
// ENABLE_PRINTER is 1 in config.h (it hasn't been tested on hardware yet).
#pragma once
#include "model.h"
#include "ui.h"

namespace printer {

void begin();
// Starts printing the strips for the week beginning `monday` in the background.
// Returns false if printing is disabled or a job is already running.
bool start(const AppData& d, int32_t monday);
PrintStatus status();

}  // namespace printer
