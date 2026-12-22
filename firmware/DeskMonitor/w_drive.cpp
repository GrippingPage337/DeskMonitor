// Drive: the Suburban crossing a parallax Tempe desert. The sky follows the real
// sunrise and sunset; clouds and rain follow the current weather.
#include <math.h>
#include <stdio.h>

#include "art.h"
#include "config.h"
#include "widgets.h"
#include "extras.h"

using namespace pal;

namespace {

enum Phase { NIGHT, DAWN, DAY, DUSK };

struct Band {
  int y;
  uint8_t c;
};

const int HORIZON = 150, ROAD_TOP = 196, ROAD_BOT = 236;
const int TRUCK_X = (SCREEN_W - art::SUBURBAN_W) / 2;
int truckX(uint32_t ms) { return TRUCK_X + (int)(14 * sinf(ms * 0.00065f)); }
const int TRUCK_Y = ROAD_BOT - 6 - art::SUBURBAN_H;

uint32_t hash32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}

int wrap(int v, int m) { return ((v % m) + m) % m; }

struct Scene {
  Phase phase;
  bool overcast, wet, cloudy;
  int rise, set;
};

Scene sceneFor(const Context& c) {
  Scene s{DAY, false, false, false, 7 * 60, 17 * 60 + 30};
  const AppData& d = *c.data;
  if (d.valid) {
    const WeatherDay* w = weatherOn(d, c.now.day);
    if (w && w->rise > 0 && w->set > w->rise) {
      s.rise = w->rise;
      s.set = w->set;
    }
    if (d.hasWeather && w) {
      s.wet = art::isWet(d.nowCode);
      s.cloudy = art::isCloudy(d.nowCode);
      s.overcast = d.nowCode == 3 || s.wet || d.nowCode == 45 || d.nowCode == 48;
    }
  }
  int m = c.now.minute;
  if (m < s.rise - 40 || m > s.set + 40) s.phase = NIGHT;
  else if (m < s.rise + 30) s.phase = DAWN;
  else if (m > s.set - 30) s.phase = DUSK;
  else s.phase = DAY;
  return s;
}

int skyBands(const Scene& s, Band* b) {
  int n = 0;
  auto add = [&](int y, uint8_t c) { b[n++] = Band{y, c}; };
  switch (s.phase) {
    case NIGHT:
      add(0, BLACK); add(55, X_DARKBLUE); add(115, NAVY);
      break;
    case DAWN:
    case DUSK:
      if (s.overcast) { add(0, X_DARKPURPLE); add(60, X_MAUVE); add(115, X_DARKPEACH); }
      else { add(0, X_DARKBLUE); add(35, X_DARKPURPLE); add(70, PLUM); add(98, X_DARKRED);
             add(114, X_DARKORANGE); add(128, ORANGE); add(140, PEACH); }
      break;
    case DAY:
      if (s.overcast) { add(0, DGREY); add(55, X_LIGHTGREY); add(110, LGREY); }
      else { add(0, X_TRUEBLUE); add(60, BLUE); add(120, X_LIGHTPEACH); }
      break;
  }
  add(HORIZON, 0);  // terminator
  return n - 1;
}

uint8_t skyAt(const Band* b, int n, int y) {
  uint8_t c = b[0].c;
  for (int i = 0; i < n; i++)
    if (y >= b[i].y) c = b[i].c;
  return c;
}

void drawSky(LovyanGFX& g, const Band* b, int n) {
  for (int i = 0; i < n; i++) {
    g.fillRect(0, b[i].y, SCREEN_W, b[i + 1].y - b[i].y, C(b[i].c));
    if (i > 0) ui::dither(g, 0, b[i].y - 3, SCREEN_W, 6, b[i - 1].c, b[i].c);
  }
}

void drawStars(LovyanGFX& g, uint32_t ms) {
  for (uint32_t i = 0; i < 46; i++) {
    uint32_t h = hash32(i * 2654435761U + 17);
    int x = h % SCREEN_W, y = (h >> 9) % 110;
    bool twinkle = (hash32(i + (ms / 350)) & 7) == 0;
    if (twinkle) continue;
    g.drawPixel(x, y, C((h >> 20) & 1 ? WHITE : LGREY));
    if (((h >> 22) & 7) == 0) {  // a few bigger ones
      g.drawPixel(x + 1, y, C(LGREY));
      g.drawPixel(x, y + 1, C(LGREY));
    }
  }
}

void drawSunMoon(LovyanGFX& g, const Context& c, const Scene& s, const Band* b, int n) {
  int m = c.now.minute;
  if (s.phase != NIGHT) {
    if (s.overcast) return;
    float f = (float)(m - s.rise) / (float)(s.set - s.rise);
    if (f < -0.05f) f = -0.05f;
    if (f > 1.05f) f = 1.05f;
    int x = 24 + (int)(f * 272), y = HORIZON - 12 - (int)(sinf(f * 3.14159f) * 100);
    if (s.phase != DAY) g.fillCircle(x, y, 13, C(ORANGE));
    g.fillCircle(x, y, 10, C(YELLOW));
    g.fillRect(x - 4, y - 6, 3, 3, C(X_LIGHTYELLOW));
  } else {
    // Fraction of the night that has passed.
    int nightLen = 1440 - (s.set - s.rise) - 80;
    int since = m > s.set ? m - s.set - 40 : m + 1440 - s.set - 40;
    float f = nightLen > 0 ? (float)since / nightLen : 0.5f;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    int x = 24 + (int)(f * 272), y = HORIZON - 24 - (int)(sinf(f * 3.14159f) * 90);
    drawMoon(g,x,y,9,desk::moon(desk::state.epoch),skyAt(b,n,y));
  }
}

void drawClouds(LovyanGFX& g, const Scene& s, uint32_t ms) {
  if (!s.cloudy) return;
  int count = s.overcast ? 5 : 3;
  int hi = WHITE, lo = LGREY;
  if (s.phase == NIGHT) { hi = DGREY; lo = X_DARKGREY; }
  else if (s.wet) { hi = LGREY; lo = DGREY; }
  else if (s.phase != DAY) { hi = X_DARKPEACH; lo = X_MAUVE; }
  for (int i = 0; i < count; i++) {
    uint32_t h = hash32(i + 99);
    int span = SCREEN_W + 60;
    int x = wrap((int)(h % span) - (int)(ms / (120 + i * 30)), span) - 50;
    int y = 10 + (int)((h >> 12) % 70);
    // Two-colour art: draw with remaps for the tint.
    ui::art(g, art::CLOUD, art::CLOUD_H, x, y, 3, false, 7, hi);
    // Re-tint the shaded rows.
    for (int r = 5; r < art::CLOUD_H; r++) {
      const char* row = art::CLOUD[r];
      for (int k = 0; row[k]; k++)
        if (row[k] == '6') g.fillRect(x + k * 3, y + r * 3, 3, 3, C(lo));
    }
  }
}

float ridge(float x) { return 26 + 16 * sinf(x * 0.013f) + 9 * sinf(x * 0.031f + 1.0f) + 5 * sinf(x * 0.071f + 2.0f); }

void drawMountains(LovyanGFX& g, const Scene& s, uint32_t ms) {
  uint8_t far = s.phase == NIGHT ? X_DARKPURPLE : (s.phase == DAY ? LAVENDER : X_MAUVE);
  uint8_t mid = s.phase == NIGHT ? X_BROWNBLACK : (s.phase == DAY ? BROWN : X_DARKBROWN);
  uint8_t midTop = s.phase == NIGHT ? X_DARKBROWN : (s.phase == DAY ? X_DARKPEACH : BROWN);
  float off = ms * 0.004f;
  for (int x = 0; x < SCREEN_W; x++) {
    int h = (int)ridge(x + off);
    g.drawFastVLine(x, HORIZON - 10 - h, h + 10, C(far));
  }
  // Mesas (flat-topped buttes), period 420 px.
  static const int MESAS[][3] = {{40, 80, 22}, {190, 50, 32}, {300, 100, 15}};
  int off2 = (int)(ms * 0.012f);
  for (int x = 0; x < SCREEN_W; x++) {
    int wx = wrap(x + off2, 420), h = 0;
    for (auto& m : MESAS) {
      int d = wx < m[0] ? m[0] - wx : (wx > m[0] + m[1] ? wx - m[0] - m[1] : 0);
      int hh = m[2] - d;
      if (hh > h) h = hh;
    }
    if (h > 0) {
      g.drawFastVLine(x, HORIZON - h, h, C(mid));
      g.drawPixel(x, HORIZON - h, C(midTop));
    }
  }
}

void drawGround(LovyanGFX& g, const Scene& s, uint32_t ms) {
  uint8_t sand = s.phase == NIGHT ? X_BROWNBLACK : (s.phase == DAY ? PEACH : X_DARKPEACH);
  uint8_t speck = s.phase == NIGHT ? X_DARKBROWN : (s.phase == DAY ? X_DARKPEACH : X_DARKBROWN);
  uint8_t bush = s.phase == NIGHT ? X_BLUEGREEN : GREEN;
  g.fillRect(0, HORIZON, SCREEN_W, ROAD_TOP - HORIZON, C(sand));
  g.fillRect(0, ROAD_BOT, SCREEN_W, SCREEN_H - ROAD_BOT, C(sand));
  // Pebbles and creosote, moving faster lower down.
  for (uint32_t i = 0; i < 40; i++) {
    uint32_t h = hash32(i + 5);
    int y = HORIZON + 2 + (int)(h % (ROAD_TOP - HORIZON - 4));
    float speed = 0.02f + 0.05f * (float)(y - HORIZON) / (ROAD_TOP - HORIZON);
    int x = wrap((int)((h >> 8) % 400) - (int)(ms * speed), 400) - 40;
    if (i % 5 == 0) {
      g.fillRect(x, y - 3, 6, 3, C(bush));
      g.fillRect(x + 1, y - 5, 4, 2, C(bush));
    } else {
      g.fillRect(x, y, 2, 1, C(speck));
    }
  }
}

void drawSaguaros(LovyanGFX& g, const Scene& s, uint32_t ms) {
  int remapTo = s.phase == NIGHT ? X_BLUEGREEN : 3;
  // Far ones (scale 1, slower), then near ones (scale 2).
  for (int layer = 0; layer < 2; layer++) {
    int scale = layer + 1;
    float speed = layer ? 0.06f : 0.035f;
    int period = layer ? 520 : 380;
    int baseY = layer ? ROAD_TOP - 4 : HORIZON + 14;
    static const int XS[2][3] = {{30, 170, 300}, {60, 330, 450}};
    for (int k = 0; k < 3; k++) {
      int x = wrap(XS[layer][k] - (int)(ms * speed), period) - 30;
      int y = baseY - art::SAGUARO_H * scale;
      ui::art(g, art::SAGUARO, art::SAGUARO_H, x, y, scale, k == 1, 3, remapTo);
    }
  }
}

void drawRoad(LovyanGFX& g, const Scene& s, uint32_t ms) {
  uint8_t asphalt = s.phase == NIGHT ? X_DARKGREY : DGREY;
  g.fillRect(0, ROAD_TOP, SCREEN_W, ROAD_BOT - ROAD_TOP, C(asphalt));
  g.fillRect(0, ROAD_TOP + 2, SCREEN_W, 2, C(LGREY));
  g.fillRect(0, ROAD_BOT - 4, SCREEN_W, 2, C(LGREY));
  int off = (int)(ms * 0.12f);
  for (int x = -wrap(off, 40); x < SCREEN_W; x += 40) g.fillRect(x, (ROAD_TOP + ROAD_BOT) / 2 - 1, 20, 3, C(YELLOW));
}

void drawHeadlights(LovyanGFX& g, const Scene& s, int truck) {
  if (s.phase == DAY && !s.wet) return;
  int hx = truck + art::SUBURBAN_W - 4, hy = TRUCK_Y + 22;
  uint16_t col = C(X_LIGHTYELLOW);
  for (int x = hx + 2; x < SCREEN_W; x++) {
    int spread = (x - hx) / 4;
    int y0 = hy - spread / 3, y1 = hy + spread;
    if (y1 > ROAD_BOT - 2) y1 = ROAD_BOT - 2;
    for (int y = y0 + ((x + y0) & 1); y <= y1; y += 2) g.drawPixel(x, y, col);
  }
}

void drawTruck(LovyanGFX& g, uint32_t ms, int x) {
  int y = TRUCK_Y - (sinf(ms * 0.011f) > 0.72f ? 1 : 0);
  ui::art(g, art::SUBURBAN, art::SUBURBAN_H, x, y, 1, false, art::SUBURBAN_BODY, SUBURBAN_COLOR);
  // Five dark slots around a bright centre, like the factory wheels.
  for (int wx : {art::SUBURBAN_WHEEL_X1, art::SUBURBAN_WHEEL_X2}) {
    int cx = x + wx, cy = y + art::SUBURBAN_WHEEL_Y;
    g.fillCircle(cx, cy, 5, C(LGREY));
    for (int k = 0; k < 5; ++k) {
      float a = ms * 0.007f + k * 1.256637f;
      g.fillRect(cx + (int)roundf(3.6f*cosf(a)) - 1, cy + (int)roundf(3.6f*sinf(a)) - 1, 2, 2, C(X_DARKBLUE));
    }
    g.fillRect(cx - 1, cy - 1, 3, 3, C(WHITE));
  }
}

void drawRain(LovyanGFX& g, const Scene& s, uint32_t ms) {
  if (!s.wet) return;
  uint16_t col = C(s.phase == NIGHT ? DGREY : LGREY);
  for (uint32_t i = 0; i < 70; i++) {
    uint32_t h = hash32(i * 7 + 3);
    int x = wrap((int)(h % 360) - (int)(ms * 0.18f), 360) - 20;
    int y = wrap((int)((h >> 10) % 260) + (int)(ms * 0.45f), 260) - 10;
    g.drawLine(x, y, x - 2, y + 6, col);
  }
}

}  // namespace

void DriveWidget::draw(LovyanGFX& g, const Context& c) {
  Scene s = sceneFor(c);
  Band bands[10];
  int n = skyBands(s, bands);
  uint32_t ms = c.ms;

  drawSky(g, bands, n);
  if (s.phase == NIGHT && !s.overcast) drawStars(g, ms);
  drawSunMoon(g, c, s, bands, n);
  drawClouds(g, s, ms);
  drawMountains(g, s, ms);
  drawGround(g, s, ms);
  drawSaguaros(g, s, ms);
  drawRoad(g, s, ms);
  int truck = truckX(ms);
  drawHeadlights(g, s, truck);
  drawTruck(g, ms, truck);
  drawRain(g, s, ms);

  // Leave the landscape open. The clock, date and temperature still work
  // when Drive is pinned as the idle view.
  if (c.timeValid) {
    char timeText[12], dateText[20], temp[12];
    formatClock12(c.now.minute, timeText, sizeof(timeText), false);
    snprintf(dateText, sizeof(dateText), "%s %s %d", WEEKDAY_SHORT[c.now.weekday],
             MONTH_SHORT[c.now.month-1], c.now.mday);
    ui::text(g, timeText, 11, 11, BLACK, 3);
    ui::text(g, timeText, 9, 9, WHITE, 3);
    ui::text(g, dateText, 11, 42, BLACK, 1);
    ui::text(g, dateText, 10, 41, PEACH, 1);
    if (desk::state.prefs.odometer) {
      char trip[24];
      snprintf(trip,sizeof(trip),"TRIP %lu MI",(unsigned long)(desk::state.log.total()/100));
      ui::text(g,trip,11,56,BLACK,1);
      ui::text(g,trip,10,55,X_LIGHTYELLOW,1);
    }
    if (c.data->hasWeather && weatherOn(*c.data, c.now.day)) {
      snprintf(temp, sizeof(temp), "%d", c.data->nowTemp);
      ui::text(g, temp, 297, 11, BLACK, 3, textdatum_t::top_right);
      ui::text(g, temp, 295, 9, WHITE, 3, textdatum_t::top_right);
      ui::degree(g, 296, 9, WHITE, 2);
      auto label = art::labelFor(c.data->nowCode);
      ui::text(g, label, 309, 42, BLACK, 1, textdatum_t::top_right);
      ui::text(g, label, 308, 41, YELLOW, 1, textdatum_t::top_right);
    }
  } else {
    ui::text(g, "Setting clock...", 10, 10, WHITE, 1);
  }

  if (honkUntil_ && (int32_t)(honkUntil_ - ms) > 0) {
    int bx = truck + 70, by = TRUCK_Y - 26;
    g.fillRect(bx, by, 52, 16, C(WHITE));
    g.drawRect(bx, by, 52, 16, C(BLACK));
    g.fillTriangle(bx + 6, by + 15, bx + 14, by + 15, bx + 4, by + 22, C(WHITE));
    ui::text(g, "HONK!", bx + 26, by + 4, RED, 1, textdatum_t::top_center);
  }
}

Action DriveWidget::action(const Context& c, char*, size_t) {
  honkUntil_ = c.ms + 1200;
  return Action::None;
}
