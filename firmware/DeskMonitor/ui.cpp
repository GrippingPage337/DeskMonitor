#include "ui.h"

#include <stdio.h>
#include <string.h>

namespace ui {

void text(LovyanGFX& g, const char* s, int x, int y, uint8_t color, int scale, textdatum_t datum) {
  g.setFont(&fonts::Font8x8C64);
  g.setTextSize(scale);
  g.setTextDatum(datum);
  g.setTextColor(C(color));
  g.drawString(s, x, y);
}

void small(LovyanGFX& g, const char* s, int x, int y, uint8_t color, int scale, textdatum_t datum) {
  g.setFont(&fonts::Font0);
  g.setTextSize(scale);
  g.setTextDatum(datum);
  g.setTextColor(C(color));
  g.drawString(s, x, y);
}

int textWidth(LovyanGFX& g, const char* s, int scale) {
  g.setFont(&fonts::Font8x8C64);
  g.setTextSize(scale);
  return g.textWidth(s);
}

void header(LovyanGFX& g, const Context& c, const char* title) {
  g.fillRect(0, 0, SCREEN_W, 24, C(pal::NAVY));
  g.drawFastHLine(0, 24, SCREEN_W, C(pal::BLACK));
  text(g, title, 8, 4, pal::WHITE, 2);
  if (c.timeValid) {
    char t[12];
    formatClock12(c.now.minute, t, sizeof(t), false);
    text(g, t, SCREEN_W - 8, 8, pal::LGREY, 1, textdatum_t::top_right);
  }
  if (!c.net.wifi) {
    // A small red cross where the Wi-Fi would be fine.
    int x = SCREEN_W - 8 - textWidth(g, "12:00p", 1) - 12;
    g.drawLine(x, 8, x + 6, 14, C(pal::RED));
    g.drawLine(x + 6, 8, x, 14, C(pal::RED));
  }
}

void degree(LovyanGFX& g, int x, int y, uint8_t color, int scale) {
  int r = scale + 1;
  g.drawCircle(x + r + 1, y + r, r, C(color));
  if (scale > 2) g.drawCircle(x + r + 1, y + r, r - 1, C(color));
}

static int hexval(char ch) {
  if (ch >= '0' && ch <= '9') return ch - '0';
  if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
  if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
  if (ch >= 'g' && ch <= 'v') return ch - 'g' + 16;  // extended palette
  return -1;
}

int artWidth(const char* const* rows) { return (int)strlen(rows[0]); }

void art(LovyanGFX& g, const char* const* rows, int h, int x, int y, int scale, bool flipX,
         int remapFrom, int remapTo) {
  for (int r = 0; r < h; r++) {
    const char* row = rows[r];
    int w = (int)strlen(row);
    // Draw runs of the same colour as one rect.
    int i = 0;
    while (i < w) {
      int v = hexval(row[i]);
      int j = i + 1;
      while (j < w && row[j] == row[i]) j++;
      if (v >= 0) {
        if (v == remapFrom) v = remapTo;
        int px = flipX ? x + (w - j) * scale : x + i * scale;
        g.fillRect(px, y + r * scale, (j - i) * scale, scale, C((uint8_t)v));
      }
      i = j;
    }
  }
}

void dither(LovyanGFX& g, int x, int y, int w, int h, uint8_t a, uint8_t b) {
  g.fillRect(x, y, w, h, C(a));
  uint16_t cb = C(b);
  for (int yy = 0; yy < h; yy++)
    for (int xx = (yy & 1); xx < w; xx += 2) g.drawPixel(x + xx, y + yy, cb);
}

void pageDots(LovyanGFX& g, int cx, int cy, int count, int active) {
  const int gap = 12;
  int x0 = cx - (count - 1) * gap / 2;
  for (int i = 0; i < count; i++) {
    if (i == active) g.fillRect(x0 + i * gap - 3, cy - 3, 6, 6, C(pal::WHITE));
    else g.fillRect(x0 + i * gap - 2, cy - 2, 4, 4, C(pal::DGREY));
  }
}

void toast(LovyanGFX& g, const char* msg) {
  int w = textWidth(g, msg, 1) + 20;
  if (w > SCREEN_W - 16) w = SCREEN_W - 16;
  int x = (SCREEN_W - w) / 2, y = SCREEN_H - 34;
  g.fillRect(x, y, w, 22, C(pal::BLACK));
  g.drawRect(x, y, w, 22, C(pal::YELLOW));
  text(g, msg, SCREEN_W / 2, y + 7, pal::YELLOW, 1, textdatum_t::top_center);
}

}  // namespace ui
