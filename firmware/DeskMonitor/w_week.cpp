// Week: Mon-Sun rows with shift bars on a 6 AM - 6 AM axis, like the week sticker.
#include <stdio.h>

#include "widgets.h"

using namespace pal;

static const int LX = 10, BX = 66, BW = 244, ROW0 = 46, ROW_H = 23, BAR_H = 17;

void WeekWidget::draw(LovyanGFX& g, const Context& c) {
  g.fillScreen(C(CARD_BG));
  const AppData& d = *c.data;
  int32_t monday = shownMonday(c);

  int y0, y1;
  unsigned m0, d0, m1, d1;
  civilFromDays(monday, &y0, &m0, &d0);
  civilFromDays(monday + 6, &y1, &m1, &d1);
  char title[32];
  snprintf(title, sizeof(title), "%s %u/%u-%u/%u", showNext_ ? "Next" : "Week", m0, d0, m1, d1);
  ui::header(g, c, title);
  ui::small(g,"Knob: print preview   K0: switch week",160,228,PEACH,1,textdatum_t::top_center);

  if (!d.valid || !weekPublished(d, monday)) {
    ui::text(g, showNext_ ? "Not posted yet" : "No schedule yet", SCREEN_W / 2, 110, LGREY, 2,
             textdatum_t::top_center);
    return;
  }

  // Axis labels, as on the sticker.
  static const char* const AX[5] = {"6A", "NOON", "6P", "12A", "6A"};
  for (int i = 0; i < 5; i++) {
    textdatum_t dt = i == 0 ? textdatum_t::top_left : (i == 4 ? textdatum_t::top_right : textdatum_t::top_center);
    ui::small(g, AX[i], BX + i * BW / 4, 32, LGREY, 1, dt);
  }

  int32_t today = plannerDay(c.now);
  int shifts = 0, offs = 0;
  for (int i = 0; i < 7; i++) {
    int32_t day = monday + i;
    int y = ROW0 + i * ROW_H;
    bool isToday = day == today;
    bool past = day < today;
    const Shift* s = shiftOn(d, day);

    if (isToday) g.fillRect(4, y - 3, SCREEN_W - 8, BAR_H + 6, C(NAVY));
    ui::text(g, WEEKDAY_SHORT[i], LX, y + 1, isToday ? YELLOW : (past ? DGREY : WHITE), 2);

    g.fillRect(BX, y, BW, BAR_H, C(BLACK));
    for (int k = 0; k < BAR_H; k += 2) g.drawPixel(BX + BW / 2, y + k, C(DGREY));  // dotted 6 PM line

    if (s && !s->off) {
      shifts++;
      int x0 = BX + (s->s - 360) * BW / 1440;
      int x1 = BX + (s->e - 360) * BW / 1440;
      if (x0 < BX) x0 = BX;
      if (x1 > BX + BW) x1 = BX + BW;
      g.fillRect(x0, y + 2, x1 - x0, BAR_H - 4, C(past ? BROWN : ORANGE));
    } else if (s && s->off) {
      offs++;
      ui::text(g, "OFF", BX + BW / 2, y + 5, past ? DGREY : LIME, 1, textdatum_t::top_center);
    } else {
      ui::text(g, "CHECK EMAIL", BX + BW / 2, y + 5, RED, 1, textdatum_t::top_center);
    }
    g.drawRect(BX - 1, y - 1, BW + 2, BAR_H + 2, C(isToday ? YELLOW : DGREY));

    // NOW tick on today's bar.
    if (isToday) {
      int nowM = c.now.minute + (int)(c.now.day - today) * 1440;
      if (nowM >= 360 && nowM < 1800) {
        int xn = BX + (nowM - 360) * BW / 1440;
        g.fillRect(xn - 1, y - 3, 2, BAR_H + 6, C(WHITE));
      }
    }
  }

  // Footer.
  int fy = ROW0 + 7 * ROW_H + 2;
  for (int x = 8; x < SCREEN_W - 8; x += 6) g.drawFastHLine(x, fy, 3, C(DGREY));
  char left[48], right[24], dur[16];
  snprintf(left, sizeof(left), "%d shifts | %d off", shifts, offs);
  formatDuration(weekMinutes(d, monday), dur, sizeof(dur));
  snprintf(right, sizeof(right), "%s", weekReady(d, monday) ? dur : "INCOMPLETE");
  ui::text(g, left, 10, fy + 6, LGREY, 1);
  ui::text(g, right, SCREEN_W - 10, fy + 6, PEACH, 1, textdatum_t::top_right);
}

Action WeekWidget::action(const Context& c, char* toast, size_t n) {
  int32_t next = mondayOf(plannerDay(c.now)) + 7;
  if (showNext_) {
    showNext_ = false;
  } else if (c.data->valid && weekPublished(*c.data, next)) {
    showNext_ = true;
  } else {
    snprintf(toast, n, "Next week isn't posted yet");
  }
  return Action::None;
}
