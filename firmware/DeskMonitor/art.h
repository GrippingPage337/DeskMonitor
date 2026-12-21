// Pixel art: rows of palette indices (0-9, a-f = 0..15, g-v = 16..31), '.' transparent.
#pragma once
#include <stdint.h>

namespace art {

// 2001 Chevy Suburban, side view, facing right. 'd' is the body colour (remapped).
extern const char* const SUBURBAN[];
constexpr int SUBURBAN_H = 25;
constexpr int SUBURBAN_BODY = 0xd;
// Wheel centres in art pixels (for spinning hub caps).
constexpr int SUBURBAN_WHEEL_Y = 19;
constexpr int SUBURBAN_WHEEL_X1 = 11;
constexpr int SUBURBAN_WHEEL_X2 = 46;

extern const char* const SAGUARO[];
constexpr int SAGUARO_H = 20;

extern const char* const CLOUD[];
constexpr int CLOUD_H = 7;

// 12x12 weather icons.
enum Icon : uint8_t { SUN, MOON, PARTLY, CLOUDY, FOG, DRIZZLE, RAIN, SNOW, THUNDER, ICON_COUNT };
extern const char* const* const ICONS[ICON_COUNT];
constexpr int ICON_SIZE = 12;

// WMO weather code -> icon and a short label.
Icon iconFor(uint8_t wmo, bool isDay);
const char* labelFor(uint8_t wmo);
// Rain/snow/storm codes, for the Drive scene.
bool isWet(uint8_t wmo);
bool isCloudy(uint8_t wmo);

}  // namespace art
