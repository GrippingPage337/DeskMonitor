#include "strips.h"

#include <stdio.h>
#include <string.h>

namespace strips {

static const uint32_t INK = 1, PAPER = 0;

static const char* const SCISSORS[] = {
  "11........11",
  "111......111",
  "1.1.....11..",
  "111....11...",
  ".11...11....",
  "...1111.....",
  "...1111.....",
  ".11...11....",
  "111....11...",
  "1.1.....11..",
  "111......111",
  "11........11",
};

// Bold sans for the strips. 9pt FreeSansBold is ~13 dots tall; scaled for smaller labels.
static void font(LovyanGFX& g, float size) {
  g.setFont(&fonts::FreeSansBold9pt7b);
  g.setTextSize(size);
  g.setTextColor(INK);
}

static void dashedH(LovyanGFX& g, int x0, int x1, int y, int thick, int on, int off) {
  for (int x = x0; x < x1; x += on + off) g.fillRect(x, y, (x + on > x1 ? x1 - x : on), thick, INK);
}

static void dashedV(LovyanGFX& g, int x, int y0, int y1, int on, int off) {
  for (int y = y0; y < y1; y += on + off) g.drawFastVLine(x, y, (y + on > y1 ? y1 - y : on), INK);
}

static void cutLine(LovyanGFX& g, int y, const char* label) {
  for (int r = 0; r < 12; r++)
    for (int c = 0; c < 12; c++)
      if (SCISSORS[r][c] == '1') g.drawPixel(4 + c, y + 3 + r, INK);
  int x = 4 + 12 + 6;
  if (label && *label) {
    font(g, 1.0f);  // scaled-down FreeSans spaces some letters oddly ("PRIN T")
    g.setTextDatum(textdatum_t::middle_left);
    g.drawString(label, x, y + CUT_H / 2);
    x += g.textWidth(label) + 6;
  }
  dashedH(g, x, PAPER_W - 4, y + CUT_H / 2 - 1, 2, 6, 4);
}

// "5:30P" as the design writes times.
static void timeLabel(int minutes, char* out, int n) {
  formatClock12(minutes, out, n, false);
  for (char* p = out; *p; p++)
    if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
}

static void hourLabel(int hour, char* out, int n) {
  int x = hour % 24;
  int h12 = x % 12 == 0 ? 12 : x % 12;
  snprintf(out, n, "%d%c", h12, x < 12 ? 'A' : 'P');
}

void renderStrip(LovyanGFX& g, int x, int y, int h, const AppData& d, int32_t day) {
  const int AXIS_START = 6, AXIS_END = 27;  // 6 AM .. 3 AM
  const int axisTop = y + 20, axis = h - 22;
  const bool small = h < 200;
  const float ppx = (float)axis / (AXIS_END - AXIS_START);
  auto yOf = [&](int minutes) {  // minutes after midnight of `day`
    float v = (minutes / 60.0f - AXIS_START) * ppx;
    if (v < 0) v = 0;
    if (v > axis) v = (float)axis;
    return axisTop + (int)(v + 0.5f);
  };

  // Header: day left, date right.
  int yy;
  unsigned m, dd;
  civilFromDays(day, &yy, &m, &dd);
  char buf[16];
  font(g, 1.0f);
  g.setTextDatum(textdatum_t::baseline_left);
  g.drawString(WEEKDAY_SHORT[weekdayOf(day)], x, y + 14);
  snprintf(buf, sizeof(buf), "%u/%u", m, dd);
  font(g, 0.8f);
  g.setTextDatum(textdatum_t::baseline_right);
  g.drawString(buf, x + 116, y + 14);

  // Ticks and hour labels.
  font(g, 0.72f);
  for (int t = AXIS_START; t <= AXIS_END; t++) {
    bool major = t % 3 == 0;
    bool show = small ? t % 6 == 0 : major;
    int ty = axisTop + (int)((t - AXIS_START) * ppx + 0.5f);
    if (t == AXIS_END) ty = axisTop + axis - 2;
    int len = major ? 10 : 5;
    g.fillRect(x + 40 - len, ty, len, 2, INK);
    if (show) {
      hourLabel(t, buf, sizeof(buf));
      g.setTextDatum(t == AXIS_START ? textdatum_t::top_right
                             : (t == AXIS_END ? textdatum_t::bottom_right : textdatum_t::middle_right));
      g.drawString(buf, x + 26, t == AXIS_END ? axisTop + axis : ty + 1);
    }
  }

  // Mark a finish on the next calendar day without widening the label.
  const Shift* shift = shiftOn(d, day);
  if (shift && !shift->off && shift->e >= 1440) {
    font(g, 0.72f);
    g.setTextDatum(textdatum_t::baseline_left);
    g.drawString("+1", x + 47, y + 14);
  }
  // The box.
  const int bx = x + 40, bw = 30;
  g.drawRect(bx, axisTop, bw, axis, INK);
  g.drawRect(bx + 1, axisTop + 1, bw - 2, axis - 2, INK);

  const Shift* s = shiftOn(d, day);
  int labelTop = -100, labelBot = -100;  // where the start/end labels sit, to keep others clear
  if (s && !s->off) {
    int top = yOf(s->s), bot = yOf(s->e);
    g.fillRect(bx, top, bw, bot - top, INK);
    char a[12], b[12];
    timeLabel(s->s, a, sizeof(a));
    timeLabel(s->e, b, sizeof(b));
    font(g, 0.8f);
    g.setTextDatum(textdatum_t::top_left);
    g.drawString(a, x + 74, top);
    int endY = bot;
    if (bot - top < 28) endY = top + 28;  // keep the two labels apart on short shifts
    g.setTextDatum(textdatum_t::bottom_left);
    g.drawString(b, x + 74, endY);
    labelTop = top;
    labelBot = endY;
    if (s->note[0] && !small && bot - top > 50) {
      font(g, 0.6f);
      g.setTextDatum(textdatum_t::top_left);
      g.drawString(s->note, x + 74, top + 16);
    }
  } else if (s && s->off) {
    font(g, 1.0f);
    g.setTextDatum(textdatum_t::middle_left);
    g.drawString("OFF", x + 76, axisTop + axis / 2);
    if (s->note[0]) {
      font(g, 0.6f);
      g.drawString(s->note, x + 76, axisTop + axis / 2 + 16);
    }
  } else {
    font(g, 0.8f);
    g.setTextDatum(textdatum_t::middle_left);
    g.drawString("?", x + 76, axisTop + axis / 2);
  }

  // Meetings: a dotted line across the box and a label.
  for (uint8_t i = 0; i < d.nMeetings; i++) {
    const Meeting& mt = d.meetings[i];
    if (mt.day != day) continue;
    int my = yOf(mt.t);
    for (int k = 0; k < bw; k += 3) g.fillRect(bx + k, my - 1, 2, 2, (s && !s->off && my >= yOf(s->s) && my < yOf(s->e)) ? PAPER : INK);
    // "MTG" over the time: the label column is only 42 dots wide.
    // Keep the 24-dot block clear of the shift's start and end labels.
    timeLabel(mt.t, buf, sizeof(buf));
    int ly = my - 12;
    if (ly < labelTop + 16 && ly + 24 > labelTop) ly = labelTop + 16;
    if (ly + 24 > labelBot - 14 && ly < labelBot) ly = labelBot - 14 - 24;
    font(g, 0.72f);
    g.setTextDatum(textdatum_t::top_left);
    g.drawString("MTG", x + 74, ly);
    g.drawString(buf, x + 74, ly + 12);
  }
}

void renderWeek(LovyanGFX& g, const AppData& d, int32_t monday) {
  g.fillScreen(PAPER);
  // The design says "PRINT 1 · MON–WED"; FreeSans has no middle dot or en dash.
  static const char* const NAMES[2] = {"PRINT 1 - MON-WED", "PRINT 2 - THU-SUN"};
  for (int p = 0; p < 2; p++) {
    int y0 = p * PRINT_H;
    cutLine(g, y0, NAMES[p]);
    int top = y0 + CUT_H + PAD;
    for (int c = 0; c < 3; c++) {
      int cx = c * 132;
      dashedV(g, cx + 119, top, top + TALL, 4, 3);
      if (p == 0) {
        renderStrip(g, cx, top, TALL, d, monday + c);
      } else if (c < 2) {
        renderStrip(g, cx, top, TALL, d, monday + 3 + c);
      } else {
        renderStrip(g, cx, top, SHORT, d, monday + 5);
        renderStrip(g, cx, top + SHORT + 10, SHORT, d, monday + 6);
      }
    }
  }
  cutLine(g, 2 * PRINT_H, nullptr);
}

}  // namespace strips
