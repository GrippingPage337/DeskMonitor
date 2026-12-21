// Renders every frame the web simulator needs, using the firmware's own drawing code.
// Usage: ./simframes fixtures/payload.json <outdir>
// Then tools/sim/pack.py turns the PNGs into sprite sheets for the page.
#include <string.h>
#include <sys/stat.h>

#include "host.h"
#include "widgets.h"

static std::string outDir;

static void savePng(LovyanGFX& g, const std::string& name) {
  size_t len = 0;
  void* png = g.createPng(&len, 0, 0, g.width(), g.height());
  std::string path = outDir + "/" + name + ".png";
  FILE* f = fopen(path.c_str(), "wb");
  fwrite(png, 1, len, f);
  fclose(f);
  free(png);
}

struct Screen : public LGFX_Sprite {
  Screen() {
    setColorDepth(16);
    createSprite(SCREEN_W, SCREEN_H);
  }
};

static Context ctx(const AppData& d, const LocalTime& t, uint32_t ms) {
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

static void shot(Widget& w, const Context& c, const std::string& name) {
  Screen s;
  pal::indexed = false;
  w.draw(s, c);
  savePng(s, name);
}

struct Scenario {
  const char* id;
  LocalTime t;
  AppData d;
};

int main(int argc, char** argv) {
  if (argc < 3) {
    fprintf(stderr, "usage: simframes payload.json outdir\n");
    return 1;
  }
  outDir = argv[2];
  mkdir(outDir.c_str(), 0755);
  AppData base = loadFixture(argv[1]);

  Scenario sc[3] = {
    {"wed-before", at(2026, 12, 16, 15, 12), base},
    {"wed-shift", at(2026, 12, 16, 19, 40), base},
    {"sat-off", at(2026, 12, 19, 11, 5), base},
  };
  sc[1].d.nowCode = 0;  // clear night
  sc[1].d.isDay = false;
  sc[1].d.nowTemp = 58;
  sc[2].d.nowCode = 61;  // the forecast's rainy Saturday
  sc[2].d.nowTemp = 55;

  const int DRIVE_FRAMES = 600;  // 24 s at 25 fps; the layers never line up, so the clip just loops
  for (Scenario& s : sc) {
    std::string p = std::string(s.id) + "_";
    TodayWidget today;
    WeekWidget week;
    WeatherWidget weather;
    DriveWidget drive;
    PrintWidget printW;

    shot(today, ctx(s.d, s.t, 0), p + "today_0");
    shot(today, ctx(s.d, s.t, 500), p + "today_1");
    shot(week, ctx(s.d, s.t, 0), p + "week");
    shot(weather, ctx(s.d, s.t, 0), p + "weather");

    shot(printW, ctx(s.d, s.t, 0), p + "print_idle_0");
    shot(printW, ctx(s.d, s.t, 600), p + "print_idle_1");
    Context c = ctx(s.d, s.t, 0);
    c.print.state = PrintState::Connecting;
    shot(printW, c, p + "print_connecting");
    for (int pct = 0; pct <= 100; pct += 10) {
      c.print.state = PrintState::Printing;
      c.print.percent = (uint8_t)pct;
      shot(printW, c, p + "print_" + std::to_string(pct));
    }
    c.print.state = PrintState::Done;
    shot(printW, c, p + "print_done");

    for (int f = 0; f < DRIVE_FRAMES; f++) {
      char name[64];
      snprintf(name, sizeof(name), "%sdrive_%03d", p.c_str(), f);
      shot(drive, ctx(s.d, s.t, 100000 + f * 40), name);
    }
    // One frame with the honk bubble, to cut the bubble out.
    DriveWidget honk;
    char tmp[8];
    honk.action(ctx(s.d, s.t, 100000), tmp, sizeof(tmp));
    shot(honk, ctx(s.d, s.t, 100000), p + "drive_honk");
    printf("%s done\n", s.id);
  }

  // Toasts, drawn on magenta so the packer can make the rest transparent.
  const char* toasts[][2] = {
    {"refresh", "Refreshing..."},
    {"nextweek", "Next week isn't posted yet"},
    {"printing", "Printing..."},
    {"already", "Already printing"},
  };
  for (auto& t : toasts) {
    Screen s;
    pal::indexed = false;
    s.fillScreen(0xF81F);
    ui::toast(s, t[1]);
    savePng(s, std::string("toast_") + t[0]);
  }
  return 0;
}
