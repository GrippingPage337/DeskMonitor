// Today: big clock, the 6 AM - 3 AM day bar with a NOW marker, and what's next.
#include <stdio.h>
#include <string.h>

#include "art.h"
#include "config.h"
#include "widgets.h"

using namespace pal;

static const int AXIS_START = 360, AXIS_END = 1620;  // 6 AM .. 3 AM next day
static const int BX = 16, BY = 104, BW = 288, BH = 22;

static int xOf(int m) {
  if (m < AXIS_START) m = AXIS_START;
  if (m > AXIS_END) m = AXIS_END;
  return BX + (m - AXIS_START) * BW / (AXIS_END - AXIS_START);
}

void formatNext(const Shift* next, const LocalTime& now, char* out, int n) {
  if (!next) {
    snprintf(out, n, "Next shift not posted");
    return;
  }
  char t[12];
  formatClock12(next->s, t, sizeof(t), false);
  int32_t delta = next->day - now.day;
  if (delta == 0) snprintf(out, n, "Next: today %s", t);
  else if (delta == 1) snprintf(out, n, "Next: tomorrow %s", t);
  else snprintf(out, n, "Next: %s %s", WEEKDAY_TITLE[weekdayOf(next->day)], t);
}

static void drawClock(LovyanGFX& g, const Context& c) {
  int h = c.now.minute / 60, m = c.now.minute % 60;
  int h12 = h % 12 == 0 ? 12 : h % 12;
  bool colon = (c.ms / 500) % 2 == 0;
  char t[8];
  snprintf(t, sizeof(t), "%d%c%02d", h12, colon ? ':' : ' ', m);
  const int big = 6, ampmScale = 2;
  int wt = ui::textWidth(g, t, big);
  int wa = ui::textWidth(g, "PM", ampmScale);
  int x = (SCREEN_W - (wt + 6 + wa)) / 2;
  ui::text(g, t, x, 36, WHITE, big);
  ui::text(g, h < 12 ? "AM" : "PM", x + wt + 6, 36 + 8 * big - 8 * ampmScale, LGREY, ampmScale);
}

static void drawDayBar(LovyanGFX& g, const Context& c) {
  const AppData& d = *c.data;
  int32_t pd = plannerDay(c.now);
  int nowM = c.now.minute + (int)(c.now.day - pd) * 1440;
  int xn = xOf(nowM);

  // Elapsed part of the day, dimmed; the rest in navy.
  g.fillRect(BX, BY, BW, BH, C(NAVY));
  if (nowM > AXIS_START) ui::dither(g, BX, BY, xn - BX, BH, X_DARKBLUE, BLACK);

  const Shift* s = d.valid ? shiftOn(d, pd) : nullptr;
  if (s && !s->off) {
    int x0 = xOf(s->s), x1 = xOf(s->e);
    g.fillRect(x0, BY + 3, x1 - x0, BH - 6, C(ORANGE));
    if (xn > x0) g.fillRect(x0, BY + 3, (xn < x1 ? xn : x1) - x0, BH - 6, C(X_DARKBROWN));
  }

  // Hour ticks under the bar; labels every 3 h.
  for (int t = 6; t <= 27; t++) {
    int x = xOf(t * 60);
    if (x >= BX + BW) x = BX + BW - 1;
    bool major = t % 3 == 0;
    g.drawFastVLine(x, BY + BH + 1, major ? 4 : 2, C(major ? LGREY : DGREY));
    if (major) {
      char lab[6];
      int hh = t % 24, h12 = hh % 12 == 0 ? 12 : hh % 12;
      snprintf(lab, sizeof(lab), "%d%c", h12, hh < 12 ? 'a' : 'p');
      textdatum_t dt = t == 6 ? textdatum_t::top_left : (t == 27 ? textdatum_t::top_right : textdatum_t::top_center);
      ui::small(g, lab, x, BY + BH + 7, LGREY, 1, dt);
    }
  }
  g.drawRect(BX - 1, BY - 1, BW + 2, BH + 2, C(LGREY));

  // Meetings: a pink diamond on top of the bar.
  for (uint8_t i = 0; d.valid && i < d.nMeetings; i++) {
    const Meeting& mt = d.meetings[i];
    if (mt.day != pd) continue;
    int x = xOf(mt.t);
    g.fillTriangle(x - 4, BY - 5, x + 4, BY - 5, x, BY + 2, C(PINK));
  }

  // NOW marker (only while the day bar covers the current time).
  if (nowM >= AXIS_START && nowM <= AXIS_END) {
    g.fillRect(xn - 1, BY - 4, 2, BH + 8, C(WHITE));
    g.fillTriangle(xn - 4, BY - 9, xn + 3, BY - 9, xn - 1, BY - 4, C(WHITE));
  }
}

static void drawStatus(LovyanGFX& g, const Context& c) {
  char line[48], detail[48];
  uint8_t color = LIME;
  detail[0] = 0;

  if (!c.data->valid) {
    snprintf(line, sizeof(line), "No schedule yet");
    color = LGREY;
    snprintf(detail, sizeof(detail), "%s", c.net.problem[0] ? c.net.problem : (c.net.wifi ? "Fetching..." : "Waiting for Wi-Fi"));
  } else {
    WorkStatus ws = workStatus(*c.data, c.now);
    char dur[16], a[12], b[12];
    switch (ws.state) {
      case WorkState::OnShift:
        formatDuration(ws.minutesLeft, dur, sizeof(dur));
        snprintf(line, sizeof(line), "Shift: %s left", dur);
        color = YELLOW;
        formatClock12(ws.current->s, a, sizeof(a), false);
        formatClock12(ws.current->e, b, sizeof(b), false);
        snprintf(detail, sizeof(detail), "%s - %s", a, b);
        break;
      case WorkState::Later: {
        formatDuration(ws.minutesUntil, dur, sizeof(dur));
        snprintf(line, sizeof(line), "Work in %s", dur);
        color = ws.minutesUntil <= PREP_MINUTES ? RED : (ws.minutesUntil < 120 ? ORANGE : LIME);
        formatClock12(ws.next->s, a, sizeof(a), false);
        formatClock12(ws.next->e, b, sizeof(b), false);
        int freeMin = ws.minutesUntil - PREP_MINUTES;
        if (freeMin > 0) {
          char f[16];
          formatDuration(freeMin, f, sizeof(f));
          snprintf(detail, sizeof(detail), "%s-%s | %s free", a, b, f);
        } else {
          snprintf(detail, sizeof(detail), "%s-%s | time to go", a, b);
        }
        break;
      }
      case WorkState::Done:
        snprintf(line, sizeof(line), "Done for today");
        formatNext(ws.next, c.now, detail, sizeof(detail));
        break;
      case WorkState::Off:
        snprintf(line, sizeof(line), "Off today");
        formatNext(ws.next, c.now, detail, sizeof(detail));
        break;
      default:
        snprintf(line, sizeof(line), "Not on the schedule");
        color = LGREY;
        formatNext(ws.next, c.now, detail, sizeof(detail));
        break;
    }
  }
  int scale = ui::textWidth(g, line, 2) <= SCREEN_W - 12 ? 2 : 1;
  ui::text(g, line, SCREEN_W / 2, scale == 2 ? 150 : 154, color, scale, textdatum_t::top_center);
  ui::text(g, detail, SCREEN_W / 2, 172, LGREY, 1, textdatum_t::top_center);

  // A meeting today gets its own line.
  if (c.data->valid) {
    int32_t pd = plannerDay(c.now);
    for (uint8_t i = 0; i < c.data->nMeetings; i++) {
      const Meeting& mt = c.data->meetings[i];
      if (mt.day != pd) continue;
      char t[12], ml[40];
      formatClock12(mt.t, t, sizeof(t), false);
      snprintf(ml, sizeof(ml), "%s %s", mt.label, t);
      ui::text(g, ml, SCREEN_W / 2, 186, PINK, 1, textdatum_t::top_center);
      break;
    }
  }
}

static void drawFooter(LovyanGFX& g, const Context& c) {
  char line[40];
  int32_t start = daysFromCivil(CLASSES_START_Y, CLASSES_START_M, CLASSES_START_D);
  int32_t diff = start - c.now.day;
  line[0] = 0;
  if (diff > 1) snprintf(line, sizeof(line), "Classes start in %ld days", (long)diff);
  else if (diff == 1) snprintf(line, sizeof(line), "Classes start tomorrow");
  else if (diff == 0) snprintf(line, sizeof(line), "Classes start today!");
  else {
    long week = (long)(-diff) / 7 + 1;
    if (week <= CLASSES_WEEKS) snprintf(line, sizeof(line), "School week %ld", week);
  }
  g.drawFastHLine(12, 206, SCREEN_W - 24, C(NAVY));
  if (line[0]) ui::text(g, line, 12, 216, LAVENDER, 1);

  if (c.net.problem[0] && c.data->valid) {
    ui::small(g, "!", SCREEN_W - 12, 216, RED, 1, textdatum_t::top_right);
  }
}

static void drawTopRow(LovyanGFX& g, const Context& c) {
  char date[24];
  snprintf(date, sizeof(date), "%s, %s %d", WEEKDAY_TITLE[c.now.weekday], MONTH_TITLE[c.now.month - 1],
           c.now.mday);
  ui::text(g, date, 12, 10, PEACH, 2);

  const AppData& d = *c.data;
  if (d.valid && d.hasWeather) {
    char t[8];
    snprintf(t, sizeof(t), "%d", d.nowTemp);
    int tw = ui::textWidth(g, t, 2);
    int x = SCREEN_W - 12 - 8;  // room for the degree sign
    ui::text(g, t, x, 10, WHITE, 2, textdatum_t::top_right);
    ui::degree(g, x, 9, WHITE, 1);
    ui::art(g, art::ICONS[art::iconFor(d.nowCode, d.isDay)], art::ICON_SIZE, x - tw - 28, 7, 2);
  }
}

void TodayWidget::draw(LovyanGFX& g, const Context& c) {
  g.fillScreen(C(CARD_BG));
  if (!c.timeValid) {
    ui::text(g, "DeskMonitor", SCREEN_W / 2, 80, PEACH, 3, textdatum_t::top_center);
    ui::text(g, c.net.wifi ? "Setting the clock..." : "Connecting to Wi-Fi...", SCREEN_W / 2, 130, LGREY, 1,
             textdatum_t::top_center);
    if (c.net.problem[0]) ui::text(g, c.net.problem, SCREEN_W / 2, 150, RED, 1, textdatum_t::top_center);
    return;
  }
  drawTopRow(g, c);
  drawClock(g, c);
  drawDayBar(g, c);
  drawStatus(g, c);
  drawFooter(g, c);
}

Action TodayWidget::action(const Context&, char* toast, size_t n) {
  snprintf(toast, n, "Refreshing...");
  return Action::Refresh;
}
