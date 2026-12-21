// Renders the widgets, transition frames and printed strips to PNG files on a PC,
// using the same drawing code as the firmware.
// Usage: ./preview [fixtures/payload.json] [outdir]
#include <string.h>
#include <sys/stat.h>

#include "carousel.h"
#include "host.h"
#include "strips.h"
#include "widgets.h"

static std::string outDir = "previews";

static void savePng(LovyanGFX& g, const std::string& name) {
  size_t len = 0;
  void* png = g.createPng(&len, 0, 0, g.width(), g.height());
  if (!png) {
    fprintf(stderr, "createPng failed for %s\n", name.c_str());
    return;
  }
  std::string path = outDir + "/" + name + ".png";
  FILE* f = fopen(path.c_str(), "wb");
  fwrite(png, 1, len, f);
  fclose(f);
  free(png);
  printf("  %s\n", path.c_str());
}

// A 16-bit sprite standing in for the panel.
struct Screen : public LGFX_Sprite {
  Screen() {
    setColorDepth(16);
    createSprite(SCREEN_W, SCREEN_H);
  }
};

static Context ctx(const AppData& d, const LocalTime& t, uint32_t ms = 0) {
  Context c;
  c.now = t;
  c.timeValid = true;
  c.data = &d;
  c.ms = ms;
  c.net.wifi = true;
  c.net.ageMinutes = 3;
  c.print.state = PrintState::Idle;
  return c;
}

// Draws one widget straight into a card-format sprite, then copies it to a 16-bit one for the PNG.
static void renderWidget(Widget& w, const Context& c, bool indexed, const std::string& name) {
  LGFX_Sprite card;
  if (indexed) {
    card.setColorDepth(8);
    card.createSprite(SCREEN_W, SCREEN_H);
    card.createPalette(pal::RGB888, pal::COUNT);
  } else {
    card.setColorDepth(16);
    card.createSprite(SCREEN_W, SCREEN_H);
  }
  pal::indexed = indexed;
  w.enter(c);
  w.draw(card, c);
  Screen out;
  card.pushSprite(&out, 0, 0);
  savePng(out, name);
}

int main(int argc, char** argv) {
  const char* fixture = argc > 1 ? argv[1] : "fixtures/payload.json";
  if (argc > 2) outDir = argv[2];
  mkdir(outDir.c_str(), 0755);
  AppData d = loadFixture(fixture);

  TodayWidget today;
  WeekWidget week;
  WeatherWidget weather;
  DriveWidget drive;
  PrintWidget printW;
  Widget* all[] = {&today, &week, &weather, &drive, &printW};

  const LocalTime wed1512 = at(2026, 12, 16, 15, 12);
  printf("widgets:\n");
  renderWidget(today, ctx(d, wed1512), false, "today-before-work");
  renderWidget(today, ctx(d, wed1512), true, "today-before-work-8bit");
  renderWidget(today, ctx(d, at(2026, 12, 16, 19, 40)), false, "today-on-shift");
  renderWidget(today, ctx(d, at(2026, 12, 19, 11, 5)), false, "today-off");
  {
    AppData empty;
    Context c = ctx(empty, wed1512);
    c.net.wifi = false;
    renderWidget(today, c, false, "today-no-data");
  }
  renderWidget(week, ctx(d, wed1512), false, "week");
  renderWidget(weather, ctx(d, wed1512), false, "weather");
  renderWidget(drive, ctx(d, wed1512, 4000), false, "drive-day");
  renderWidget(drive, ctx(d, at(2026, 12, 16, 17, 20), 9000), false, "drive-dusk");
  renderWidget(drive, ctx(d, at(2026, 12, 16, 21, 30), 15000), true, "drive-night-8bit");
  {
    AppData wet = d;
    wet.nowCode = 61;
    renderWidget(drive, ctx(wet, at(2026, 12, 19, 13, 0), 20000), false, "drive-rain");
  }
  renderWidget(printW, ctx(d, wed1512), false, "print");

  printf("transition (Today -> Week):\n");
  for (int mode = 0; mode < 2; mode++) {
    Screen screen;
    Carousel car;
    car.begin(&screen, all, 5, mode == 0);
    const float ts[] = {0.15f, 0.5f, 0.85f};
    for (float t : ts) {
      car.renderTransitionFrame(ctx(d, wed1512), 0, 1, 1, t);
      char name[64];
      snprintf(name, sizeof(name), "transition-%s-%02d", mode == 0 ? "16bit" : "8bit", (int)(t * 100));
      savePng(screen, name);
    }
  }

  printf("printed strips (week of Dec 14):\n");
  {
    LGFX_Sprite paper;
    paper.setColorDepth(1);
    paper.createSprite(strips::PAPER_W, strips::JOB_H);
    strips::renderWeek(paper, d, daysFromCivil(2026, 12, 14));
    // Copy to 16-bit, ink black on white, for viewing.
    LGFX_Sprite view;
    view.setColorDepth(16);
    view.createSprite(strips::PAPER_W, strips::JOB_H);
    for (int y = 0; y < strips::JOB_H; y++)
      for (int x = 0; x < strips::PAPER_W; x++)
        view.drawPixel(x, y, paper.readPixelValue(x, y) ? 0x0000 : 0xFFFF);
    savePng(view, "strips-2026-12-14");
  }
  return 0;
}
