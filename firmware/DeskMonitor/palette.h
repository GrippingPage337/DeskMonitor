// PICO-8 palette, plus a few extra shades for skies.
//
// Widgets draw with C(index). The carousel decides what that means:
//  - 16-bit sprites (PSRAM): C() returns RGB565.
//  - 8-bit palette sprites (no PSRAM): C() returns the palette index, and the
//    sprite's palette holds the exact colours, so both modes look the same.
#pragma once
#include <stdint.h>

namespace pal {

enum : uint8_t {
  BLACK = 0, NAVY, PLUM, GREEN, BROWN, DGREY, LGREY, WHITE,
  RED, ORANGE, YELLOW, LIME, BLUE, LAVENDER, PINK, PEACH,
  // Extended (PICO-8 "secret" palette)
  X_BROWNBLACK, X_DARKBLUE, X_DARKPURPLE, X_BLUEGREEN, X_DARKBROWN, X_DARKGREY,
  X_LIGHTGREY, X_LIGHTYELLOW, X_DARKRED, X_DARKORANGE, X_LIMEGREEN, X_MEDIUMGREEN,
  X_TRUEBLUE, X_MAUVE, X_DARKPEACH, X_LIGHTPEACH,
  COUNT
};

extern const uint32_t RGB888[COUNT];
extern bool indexed;  // set by whoever owns the target sprite

uint16_t rgb565(uint8_t i);

inline uint16_t C(uint8_t i) { return indexed ? i : rgb565(i); }

}  // namespace pal

using pal::C;
