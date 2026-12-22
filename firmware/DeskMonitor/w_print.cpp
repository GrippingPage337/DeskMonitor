// Print: a preview of the selected week's strips. K0 prints them (never automatic).
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "strips.h"
#include "widgets.h"

using namespace pal;

void PrintWidget::buildPreview(const AppData& d, int32_t monday) {
  memset(preview_, 0, sizeof(preview_));
  LGFX_Sprite paper;
  paper.setColorDepth(1);
  paper.setPsram(true);
  if (!paper.createSprite(strips::PAPER_W, strips::JOB_H)) return;  // out of memory: blank preview
  strips::renderWeek(paper, d, monday);
  // 3x3 box filter; a block is ink if 2+ of its 9 dots are, so thin lines survive.
  for (int p = 0; p < 2; p++) {
    for (int py = 0; py < PV_H; py++) {
      for (int px = 0; px < PV_W; px++) {
        int ink = 0;
        for (int dy = 0; dy < 3; dy++)
          for (int dx = 0; dx < 3; dx++)
            ink += paper.readPixelValue(px * 3 + dx, p * strips::PRINT_H + py * 3 + dy) ? 1 : 0;
        if (ink >= 2) {
          int bit = py * PV_W + px;
          preview_[p][bit >> 3] |= (uint8_t)(0x80 >> (bit & 7));
        }
      }
    }
  }
  paper.deleteSprite();
  cachedWeek_ = monday;
}

uint32_t PrintWidget::frameMs(const Context& c) const {
  return (c.print.state == PrintState::Connecting || c.print.state == PrintState::Printing) ? 250 : 1000;
}

void PrintWidget::draw(LovyanGFX& g, const Context& c) {
  g.fillScreen(C(CARD_BG));
  ui::header(g, c, "Week / Print");
  ui::small(g, "Press knob to return to Week",160,228,PEACH,1,textdatum_t::top_center);
  const AppData& d = *c.data;
  if (!d.valid) {
    ui::text(g, "No schedule yet", SCREEN_W / 2, 110, LGREY, 2, textdatum_t::top_center);
    return;
  }

  int32_t monday = weekToPrint(c);
  if (!c.timeValid || !weekReady(d, monday)) {
    ui::text(g, "Week incomplete", 160, 95, PEACH, 2, textdatum_t::top_center);
    ui::text(g, "Check email and refresh Today", 160, 128, LGREY, 1, textdatum_t::top_center);
    return;
  }
  if (monday != cachedWeek_) buildPreview(d, monday);
  if (monday != cachedWeek_) {
    ui::text(g, "Preview unavailable",160,108,PEACH,1,textdatum_t::top_center);
    return;
  }

  int y0, y1;
  unsigned m0, d0, m1, d1;
  civilFromDays(monday, &y0, &m0, &d0);
  civilFromDays(monday + 6, &y1, &m1, &d1);
  char sub[40];
  bool next = monday != mondayOf(plannerDay(c.now));
  snprintf(sub, sizeof(sub), "%s %u/%u - %u/%u", next ? "Next week" : "This week", m0, d0, m1, d1);
  ui::text(g, sub, SCREEN_W / 2, 30, PEACH, 1, textdatum_t::top_center);

  // The two prints, side by side, on "paper".
  const int px0[2] = {22, SCREEN_W - 22 - PV_W};
  const int py0 = 42;
  for (int p = 0; p < 2; p++) {
    g.fillRect(px0[p] + 3, py0 + 3, PV_W, PV_H, C(BLACK));  // shadow
    g.fillRect(px0[p], py0, PV_W, PV_H, C(WHITE));
    uint16_t ink = C(BLACK);
    for (int y = 0; y < PV_H; y++) {
      int x = 0;
      while (x < PV_W) {
        int bit = y * PV_W + x;
        if (preview_[p][bit >> 3] & (0x80 >> (bit & 7))) {
          int x1 = x;
          while (x1 < PV_W) {
            int b2 = y * PV_W + x1;
            if (!(preview_[p][b2 >> 3] & (0x80 >> (b2 & 7)))) break;
            x1++;
          }
          g.drawFastHLine(px0[p] + x, py0 + y, x1 - x, ink);
          x = x1;
        } else {
          x++;
        }
      }
    }
  }

  // Status.
  const int sy = py0 + PV_H + 12;
  char line[48];
  switch (c.print.state) {
    case PrintState::Disabled:
      ui::text(g, "Printer not set up yet", SCREEN_W / 2, sy, DGREY, 1, textdatum_t::top_center);
      ui::small(g, "(ENABLE_PRINTER in config.h)", SCREEN_W / 2, sy + 14, DGREY, 1, textdatum_t::top_center);
      break;
    case PrintState::Connecting:
      ui::text(g, "Connecting to printer...", SCREEN_W / 2, sy, YELLOW, 1, textdatum_t::top_center);
      break;
    case PrintState::Printing:
      snprintf(line, sizeof(line), "Printing %u%%", c.print.percent);
      ui::text(g, line, SCREEN_W / 2, sy, YELLOW, 1, textdatum_t::top_center);
      g.drawRect(60, sy + 14, 200, 8, C(LGREY));
      g.fillRect(62, sy + 16, 196 * c.print.percent / 100, 4, C(YELLOW));
      break;
    case PrintState::Done:
      ui::text(g, "Sent - check paper before retry", SCREEN_W / 2, sy, LIME, 1, textdatum_t::top_center);
      break;
    case PrintState::Failed:
      ui::text(g, c.print.message[0] ? c.print.message : "Print failed", SCREEN_W / 2, sy, RED, 1,
               textdatum_t::top_center);
      ui::small(g, "K0 to try again", SCREEN_W / 2, sy + 14, LGREY, 1, textdatum_t::top_center);
      break;
    case PrintState::Idle:
    default:
      ui::text(g, "Press K0 to print", SCREEN_W / 2, sy, (c.ms / 600) % 2 ? YELLOW : ORANGE, 1,
               textdatum_t::top_center);
      break;
  }
}

Action PrintWidget::action(const Context& c, char* toast, size_t n) {
  if (!c.data->valid) {
    snprintf(toast, n, "No schedule to print");
    return Action::None;
  }
  if (!c.timeValid || !weekReady(*c.data, weekToPrint(c))) {
    snprintf(toast, n, "Check schedule first");
    return Action::None;
  }
  // Do not print an unseen week after a clock rollover or payload refresh.
  if (cachedWeek_ != weekToPrint(c)) {
    snprintf(toast, n, "Review the updated preview");
    return Action::None;
  }
  switch (c.print.state) {
    case PrintState::Disabled:
      snprintf(toast, n, "Printer is off in config.h");
      return Action::None;
    case PrintState::Connecting:
    case PrintState::Printing:
      snprintf(toast, n, "Already printing");
      return Action::None;
    default:
      snprintf(toast, n, "Printing...");
      return Action::Print;
  }
}
