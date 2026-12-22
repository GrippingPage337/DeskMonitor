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
  ui::small(g,"OUTSIDE",10,32,LAVENDER);
  g.drawFastVLine(164,32,83,C(DGREY));
  ui::small(g,"MY ROOM",174,32,LIME);
  if (c.indoor.valid) {
    char inside[24];
    snprintf(inside,sizeof(inside),"%.1f F",c.indoor.fahrenheit());
    ui::text(g,inside,174,47,WHITE,2);
    snprintf(inside,sizeof(inside),"%.0f%% RH",c.indoor.humidity);
    ui::text(g,inside,174,75,LIME,2);
  } else {
    ui::text(g,c.indoor.enabled?"No sensor":"Sensor off",174,51,LGREY,1);
    ui::small(g,c.indoor.enabled?"Check SHT40":"Enable in config",174,74,PEACH);
  }
  ui::small(g,"Local / offline OK",174,104,LGREY);

  if (!d.valid || !d.hasWeather) {
    ui::text(g,"Forecast unavailable",160,149,LGREY,1,textdatum_t::top_center);
    return;
  }
  ui::art(g, art::ICONS[art::iconFor(d.nowCode,d.isDay)], art::ICON_SIZE,10,46,3);
  char t[16];
  snprintf(t,sizeof(t),"%d F",d.nowTemp);
  ui::text(g,t,58,47,WHITE,2);
  ui::small(g,art::labelFor(d.nowCode),58,74,PEACH);
  const WeatherDay* today=weatherOn(d,c.now.day);
  if (today) {
    char line[32];
    snprintf(line,sizeof(line),"H%d L%d Rain %u%%",today->hi,today->lo,today->rain);
    ui::small(g,line,10,104,LGREY);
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
