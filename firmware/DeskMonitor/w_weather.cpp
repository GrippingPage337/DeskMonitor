// Weather: now, plus 7 days of pixel icons with high, low and rain chance.
#include <stdio.h>

#include "art.h"
#include "widgets.h"

using namespace pal;

void WeatherWidget::draw(LovyanGFX& g, const Context& c) {
  g.fillScreen(C(CARD_BG));
  ui::header(g, c, "Weather");
  ui::small(g, "Knob: Moon    K0: refresh",160,228,PEACH,1,textdatum_t::top_center);
  const AppData& d = *c.data;
  if (!d.valid || !d.hasWeather) {
    ui::text(g, "No weather yet", SCREEN_W / 2, 110, LGREY, 2, textdatum_t::top_center);
    return;
  }

  // Now.
  ui::art(g, art::ICONS[art::iconFor(d.nowCode, d.isDay)], art::ICON_SIZE, 14, 36, 5);
  char t[8];
  snprintf(t, sizeof(t), "%d", d.nowTemp);
  ui::text(g, t, 92, 38, WHITE, 5);
  ui::degree(g, 92 + ui::textWidth(g, t, 5) + 2, 38, WHITE, 3);
  ui::text(g, art::labelFor(d.nowCode), 92, 84, PEACH, 2);

  const WeatherDay* today = weatherOn(d, c.now.day);
  if (today) {
    char line[40];
    snprintf(line, sizeof(line), "H %d  L %d  Rain %u%%", today->hi, today->lo, today->rain);
    ui::text(g, line, 92, 106, LGREY, 1);
  }

  // Seven days.
  const int colW = 44, x0 = (SCREEN_W - 7 * colW) / 2, y0 = 120;
  for (uint8_t i = 0; i < d.nDays && i < 7; i++) {
    const WeatherDay& w = d.days[i];
    int x = x0 + i * colW, cx = x + colW / 2;
    bool isToday = w.day == c.now.day;
    if (isToday) g.fillRect(x + 1, y0 - 2, colW - 2, 88, C(NAVY));
    ui::text(g, WEEKDAY_SHORT[weekdayOf(w.day)], cx, y0 + 2, isToday ? YELLOW : WHITE, 1, textdatum_t::top_center);
    ui::art(g, art::ICONS[art::iconFor(w.code, true)], art::ICON_SIZE, cx - 12, y0 + 16, 2);
    snprintf(t, sizeof(t), "%d", w.hi);
    ui::text(g, t, cx, y0 + 46, WHITE, 1, textdatum_t::top_center);
    snprintf(t, sizeof(t), "%d", w.lo);
    ui::text(g, t, cx, y0 + 58, LGREY, 1, textdatum_t::top_center);
    if (w.rain > 0) {
      snprintf(t, sizeof(t), "%u%%", w.rain);
      ui::small(g, t, cx, y0 + 74, w.rain >= 50 ? BLUE : LAVENDER, 1, textdatum_t::top_center);
    }
  }

  if (today && today->rise >= 0) {
    char a[12], b[12], line[48];
    formatClock12(today->rise, a, sizeof(a), false);
    formatClock12(today->set, b, sizeof(b), false);
    snprintf(line, sizeof(line), "Sunrise %s   Sunset %s", a, b);
    ui::small(g, line, SCREEN_W / 2, SCREEN_H - 28, LGREY, 1, textdatum_t::top_center);
  }
}

Action WeatherWidget::action(const Context&, char* toast, size_t n) {
  snprintf(toast, n, "Refreshing...");
  return Action::Refresh;
}
