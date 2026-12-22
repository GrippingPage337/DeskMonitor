// EC11 encoder (interrupt-driven) and three buttons (polled, debounced).
#pragma once
#include <stdint.h>

namespace input {

enum class Event : uint8_t { None, KnobPress, K0Press, K0Hold, TopPress, TopHold };

void begin();
// Whole detents turned since the last call: + clockwise, - counter-clockwise.
int takeSteps();
// The next button event, if any. Call every loop.
Event poll(uint32_t nowMs);

}  // namespace input
