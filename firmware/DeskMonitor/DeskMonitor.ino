// DeskMonitor: an ESP32-S3 desk gadget with watch-style widgets and printed day strips.
//
// Board: "ESP32S3 Dev Module" (esp32 core 3.x or 4.0). See README.md for the
// IDE settings, libraries, wiring and first-boot checklist.
//
// Controls: turn = next/previous widget, press knob = Today,
//           K0 = action or lock, top = blackout, hold top = settings.

#include <Arduino.h>
#include <time.h>
#include <Preferences.h>

#include "carousel.h"
#include "config.h"
#include "display.h"
#include "input.h"
#include "model.h"
#include "net.h"
#include "printer_ble.h"
#include "widgets.h"
#include "sections.h"
#include "extras.h"
#include "qidi.h"
#include "kl135.h"

#include "phone.h"
#include "spotify.h"
#if PHONE_DISPLAY
static LGFX_Sprite lcd;
#else
static LGFX lcd;
#endif
static bool ready=false;
static Carousel carousel;

static TodayWidget today;
static WeekWidget week;
static WeatherWidget weather;
static DriveWidget drive;
static PrintWidget printW(&week);
static ExtraWidget audioPage(ExtraWidget::Music), lunarPage(ExtraWidget::Moon),
    jobPage(ExtraWidget::Qidi), habitPage(ExtraWidget::Habits), lightPage(ExtraWidget::Lights);
static SectionWidget weekTab(week,printW), weatherTab(weather,lunarPage);
static Widget* widgets[] = {&today, &weekTab, &weatherTab, &drive, &audioPage,
                            &jobPage, &habitPage, &lightPage};
static desk::Desk& ds=desk::state;
static desk::Controls& ctl=ds.ctrl;
static bool settingsDirty=false;

static bool saveBlock(const char* key, const void* bytes, size_t len) {
  Preferences prefs;
  if (!prefs.begin("desk-ui",false)) return false;
  bool ok=prefs.putBytes(key,bytes,len)==len;
  prefs.end();
  return ok;
}

static void leaveMode() {
  if (ctl.settings && !saveBlock("prefs1",&ds.prefs,sizeof(ds.prefs)))
    carousel.toast("Settings not saved",millis());
  ctl.reset();
  carousel.invalidate();
}
static const int WIDGET_COUNT = sizeof(widgets) / sizeof(widgets[0]);

static_assert(WIDGET_COUNT==navigation::tabCount,"Check carousel order and USB mapping");

static int visiblePage() {
  if (carousel.current()==&weekTab && &weekTab.visible()==&printW) return navigation::Print;
  if (carousel.current()==&weatherTab && &weatherTab.visible()==&lunarPage) return navigation::Moon;
  static const int overview[]={navigation::Today,navigation::Week,navigation::Weather,navigation::Drive,
                               navigation::Music,navigation::Qidi,navigation::Habits,navigation::Lights};
  return overview[carousel.index()];
}

static void usbPage(int page) {
  int tab=navigation::tabFor(page);
  bool here=tab==carousel.index() && !carousel.transitioning();
  weekTab.select(page==navigation::Print,here && widgets[tab]==&weekTab);
  weatherTab.select(page==navigation::Moon,here && widgets[tab]==&weatherTab);
  if (page==navigation::Moon) ds.moonNext=false;
  carousel.goTo(tab);
  carousel.invalidate();
}

static void browsePress() {
  if (carousel.transitioning()) return;
  if (carousel.current()==&weekTab) weekTab.toggle();
  else if (carousel.current()==&weatherTab) {
    ds.moonNext=false;
    weatherTab.toggle();
  } else carousel.goTo(0);
  carousel.toast("",0,0);
  carousel.invalidate();
}

static AppData data;
static uint32_t lastActivity = 0;
static uint32_t lastCacheSave = 0;
static bool screenOn = true;
static bool dimmed = false;
static bool wentHome = true;

static void applyBacklight() {
  #if !PHONE_DISPLAY
  int level=(ds.prefs.bright*255+50)/100;
  int low=level/3 < BACKLIGHT_DIM ? level/3 : BACKLIGHT_DIM;
  setBacklight(!screenOn ? 0 : (dimmed ? low : level));
  #endif
}

static void setAwake(bool awake) {
  bool changed = screenOn != awake;
  if (!awake) leaveMode();
  screenOn = awake;
  dimmed = false;
  if (awake) {
#if !PHONE_DISPLAY
    lcd.wakeup();
#endif
    lastActivity = millis();
    wentHome = false;
    carousel.invalidate();
  }
  applyBacklight();
#if !PHONE_DISPLAY
  if (!awake) lcd.sleep();
#endif
  if (changed && REMEMBER_DARK) {
    Preferences prefs;
    if (prefs.begin("desk-ui", false)) {
      prefs.putBool("dark", !awake);
      prefs.end();
    }
  }
}

// USB serial commands never invoke the printer.
static void usbPoll() {
#if USB_CONTROLS
  static char line[160];
  static size_t n = 0;
  for (int i = 0; i < 256 && Serial.available(); ++i) {
    char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch != '\n') {
      if (n < sizeof(line)) line[n++] = ch;
      continue;
    }
    if (n < sizeof(line)) {
      line[n] = 0;
      if (strncmp(line,"DM\tM\t",5) && ds.receive(line,millis())) {
        if (carousel.current()==&audioPage || carousel.current()==&lightPage) carousel.invalidate();
      }
      else if (!strcmp(line, "OFF")) setAwake(false);
      else if (!strcmp(line, "WAKE")) setAwake(true);
      else if (!strcmp(line, "REFRESH")) net::requestFetch(true);
      else if (!strcmp(line, "STATUS")) Serial.printf("display=%s page=%d\n", !screenOn?"off":dimmed?"dim":"on", visiblePage());
      else if (screenOn && n == 6 && !strncmp(line, "PAGE ", 5) && line[5] >= '0' && line[5] < '0'+navigation::PageCount) {
        setAwake(true);
        leaveMode();
        usbPage(line[5] - '0');
      }
    }
    n = 0;
  }
#endif
}

static void drawOtaProgress(int percent) {
  if (!screenOn) return;
  pal::indexed = false;
  lcd.startWrite();
  if (percent == 0) {
    lcd.fillScreen(pal::rgb565(pal::NAVY));
    lcd.setFont(&fonts::Font8x8C64);
    lcd.setTextSize(2);
    lcd.setTextDatum(textdatum_t::top_center);
    lcd.setTextColor(pal::rgb565(pal::WHITE));
    lcd.drawString("Updating...", SCREEN_W / 2, 90);
    lcd.drawRect(40, 130, 240, 16, pal::rgb565(pal::WHITE));
  }
  lcd.fillRect(43, 133, 234 * percent / 100, 10, pal::rgb565(pal::LIME));
  lcd.endWrite();
  applyBacklight();
}

static void acceptPayload(const String& json, bool fromNetwork) {
  static AppData fresh;  // ~1.5 KB; keep it off the stack
  char err[48];
  if (!parsePayload(json.c_str(), json.length(), fresh, err, sizeof(err))) {
    Serial.printf("[main] payload rejected: %s\n", err);
    if (fromNetwork) net::reportProblem(err);
    return;
  }
  data = fresh;
  printW.invalidate();
  carousel.invalidate();
  if (fromNetwork) {
    net::reportGood();
    if (data.error[0]) net::reportProblem(data.error);
    // Keep the last good payload in flash, but don't wear it out: every 3 h at most.
    if (lastCacheSave == 0 || millis() - lastCacheSave > 3UL * 3600 * 1000) {
      net::saveCachedPayload(json);
      lastCacheSave = millis();
    }
  }
  Serial.printf("[main] data: %u shifts, %u weeks, weather %s\n", data.nShifts, data.nWeeks,
                data.hasWeather ? "yes" : "no");
}

static Context makeContext(uint32_t nowMs) {
  Context c;
  c.ms = nowMs;
  c.data = &data;
  c.timeValid = net::timeValid();
  if (c.timeValid) c.now = localFromEpoch(time(nullptr));
  c.net = net::status();
  c.print = printer::status();
  c.indoor = room::reading();
  return c;
}

static void handleAction(const Context& c) {
  char toast[48] = "";
  Action a = carousel.current()->action(c, toast, sizeof(toast));
  switch (a) {
    case Action::Refresh:
      net::requestFetch(true);
      break;
    case Action::Print:
      if (!printer::start(data, printW.weekToPrint(c))) snprintf(toast, sizeof(toast), "Printer busy");
      break;
    default:
      break;
  }
  if (toast[0]) carousel.toast(toast, c.ms);
  carousel.invalidate();
}

void setup() {
  Serial.begin(115200);
#if !PHONE_DISPLAY
  pinMode(PIN_TFT_BLK, OUTPUT);
  setBacklight(0);
#endif

  {
    Preferences prefs;
    if (prefs.begin("desk-ui",true)) {
      if (prefs.getBytesLength("prefs1")==sizeof(ds.prefs))
        prefs.getBytes("prefs1",&ds.prefs,sizeof(ds.prefs));
      if (!ds.prefs.valid()) ds.prefs=desk::Settings{};
      if (prefs.getBytesLength("log1")==sizeof(ds.log))
        prefs.getBytes("log1",&ds.log,sizeof(ds.log));
      prefs.end();
    }
  }
  if (REMEMBER_DARK) {
    Preferences prefs;
    if (prefs.begin("desk-ui", true)) {
      screenOn = !prefs.getBool("dark", false);
      prefs.end();
    }
  }
#if PHONE_DISPLAY
  lcd.setPsram(true);
  lcd.setColorDepth(16);
  if (!psramFound() || !lcd.createSprite(SCREEN_W,SCREEN_H)) {
    Serial.println("Display requires S3 with OPI PSRAM enabled");
    return;
  }
#else
  lcd.init();
  lcd.setRotation(TFT_ROTATION);
#endif
  lcd.fillScreen(TFT_BLACK);

  bool psram = psramFound();
  Serial.printf("[main] PSRAM: %s, free heap %u\n", psram ? "yes" : "no", (unsigned)ESP.getFreeHeap());
  if (!carousel.begin(&lcd, widgets, WIDGET_COUNT, psram)) {
    lcd.setTextColor(TFT_RED);
    lcd.drawString("Not enough memory for sprites", 10, 10);
    Serial.println("[main] sprite allocation failed");
    return;
  }

#if !PHONE_DISPLAY
  input::begin();
#endif
  room::begin();
  printer::begin();

  String cached;
  if (net::loadCachedPayload(cached)) acceptPayload(cached, false);

  net::onOtaProgress = drawOtaProgress;
  net::begin();
  qidi::begin(ds.job);
  kl135::begin();
#if PHONE_DISPLAY
  if (!phone::begin(lcd)) { Serial.println("Phone display failed"); return; }
#else
  if (!screenOn) lcd.sleep();
#endif
  spotify::begin();
  ready=true;

  lastActivity = millis();
  applyBacklight();
}

static void specialKey(const Context& c) {
  Widget* page=carousel.current();
  if (page==&audioPage || page==&lightPage || page==&habitPage) {
    if (ctl.locked) leaveMode();
    else if ((page==&audioPage && !ds.music.live) || (page==&lightPage && !ds.count)) {
      carousel.toast(page==&audioPage?ds.music.info:"Set up lights",c.ms);
    }
    else {
      ctl.reset();
      ctl.locked=true;
      if (page==&lightPage && ds.direct) kl135::refresh();
    }
  } else if (page==&weatherTab && &weatherTab.visible()==&lunarPage) ds.moonNext=!ds.moonNext;
  else if (page==&jobPage) {
    if (ds.job.configured) {
      qidi::refresh();
      carousel.toast("Checking Q2...",c.ms,900);
    }
  } else handleAction(c);
  carousel.invalidate();
}

static void toggleLamp(const Context& c) {
  if (ctl.row<ds.count && ds.lamps[ctl.row].live) {
    const auto& a=ds.lamps[ctl.row];
    if (a.pending) carousel.toast("Checking light...",c.ms,600);
    else if (ds.direct) kl135::power(ctl.row,!a.on);
    else Serial.printf("DM\tPOWER\t%d\t%d\n",ctl.row,a.on?0:1);
  } else {
    if (ds.direct) kl135::refresh();
    carousel.toast("Light offline",c.ms);
  }
}

static void lockedInput(const Context& c,int steps,bool press) {
  Widget* page=carousel.current();
  if (page==&audioPage) {
    if (!ds.music.live) { ctl.click.waiting=false; return; }
    if (steps && ds.music.volume>=0) spotify::send(spotify::Volume,desk::bounded(2*steps,-20,20));
    if (ctl.click.due(c.ms) && ds.music.state) spotify::send(spotify::Toggle);
    if (press && ctl.click.press(c.ms) && ds.music.state) spotify::send(spotify::Next);
  } else if (page==&habitPage) {
    ctl.row=desk::wrap(ctl.row+steps,4);
    if (press && c.timeValid && ds.log.toggle(plannerDay(c.now),ctl.row)) {
      if (!saveBlock("log1",&ds.log,sizeof(ds.log))) carousel.toast("Check-in not saved",c.ms);
    }
  } else if (page==&lightPage && ds.count) {
    if (ctl.row>=ds.count) { ctl.row=0; ctl.leveling=false; ctl.click.waiting=false; }
    auto& a=ds.lamps[ctl.row];
    if (!a.live || a.level<0) ctl.leveling=false;
    if (ctl.click.due(c.ms)) toggleLamp(c);
    if (ctl.leveling) {
      if (steps && ds.direct) kl135::adjust(ctl.row,5*steps);
      else if (steps) Serial.printf("DM\tDIM\t%d\t%d\n",ctl.row,desk::bounded(5*steps,-50,50));
      if (press) ctl.leveling=false;
    } else {
      if (steps) {
        ctl.click.waiting=false;
        ctl.row=desk::wrap(ctl.row+steps,ds.count);
      }
      if (press && ctl.click.press(c.ms)) {
        auto& selected=ds.lamps[ctl.row];
        if (selected.live && selected.level>=0) ctl.leveling=true;
        else carousel.toast("No dimmer available",c.ms);
      }
    }
  }
  if (press || steps) carousel.invalidate();
}

static void menuInput(int steps,input::Event ev) {
  if (steps) {
    if (ctl.editing) ds.prefs.adjust(ctl.row,steps);
    else ctl.row=desk::wrap(ctl.row+steps,6);
    applyBacklight();
  }
  if (ev==input::Event::K0Press || (ev==input::Event::KnobPress && ctl.row==5)) leaveMode();
  else if (ev==input::Event::KnobPress) ctl.editing=!ctl.editing;
  if (steps || ev!=input::Event::None) settingsDirty=true;
}

void loop() {
  if (!ready) { delay(500); return; }
  net::loop();
  usbPoll();
  String json;
  if (net::takePayload(json)) acceptPayload(json,true);
  bool report=qidi::take(ds.job);
  kl135::update();
  uint32_t now=millis();
  room::poll(now);
  Context c=makeContext(now);
  if (c.timeValid) {
    ds.epoch=double(time(nullptr));
    if (ds.log.roll(plannerDay(c.now))) {
      if (!saveBlock("log1",&ds.log,sizeof(ds.log))) carousel.toast("Week not saved",now);
    }
  }
  if (spotify::update(screenOn && !ctl.settings && carousel.current()==&audioPage,ds.music)) {
    if (!ds.music.live && carousel.current()==&audioPage && ctl.locked) leaveMode();
    carousel.invalidate();
  }
  if (ds.music.expire(now,16000)) {
    if (carousel.current()==&audioPage && ctl.locked) leaveMode();
    carousel.invalidate();
  }
  if (ds.job.expire(now,25000) || report) carousel.invalidate();
  for (auto& lamp:ds.lamps) if (lamp.expire(now,15000)) carousel.invalidate();

#if PHONE_DISPLAY
  int steps=0;
  input::Event ev=input::Event::None;
  phone::poll(visiblePage(),screenOn?(dimmed?ds.prefs.bright/3:ds.prefs.bright):0,steps,ev);
#else
  int steps=input::takeSteps();
  input::Event ev=input::poll(now);
#endif
  bool activity=steps!=0 || ev!=input::Event::None;
  if (activity) { lastActivity=now; wentHome=false; }

  if (ev==input::Event::TopHold) {
    if (!screenOn || dimmed) setAwake(true);
    bool open=!ctl.settings;
    leaveMode();
    ctl.settings=open;
    settingsDirty=true;
  } else if (ev==input::Event::TopPress || ev==input::Event::K0Hold) {
    setAwake(!screenOn);
  } else if (!screenOn) {
    if (ev!=input::Event::None) setAwake(true);
  } else if (dimmed && activity && !ctl.locked) {
    dimmed=false;
    applyBacklight();
  } else {
    if (dimmed && activity) { dimmed=false; applyBacklight(); }
    if (ctl.settings) menuInput(steps,ev);
    else if (ev==input::Event::K0Press && !carousel.transitioning()) specialKey(c);
    else if (ctl.locked) lockedInput(c,steps,ev==input::Event::KnobPress);
    else if (ev==input::Event::KnobPress) browsePress();
    else if (steps) carousel.scroll(steps);
  }

  uint32_t idle=now-lastActivity;
  if (screenOn && !ctl.locked && !ctl.settings && !wentHome && ds.prefs.homeMin &&
      idle>=ds.prefs.homeMin*60000UL) {
    wentHome=true;
    if (carousel.index()!=0 && !(ds.prefs.pinDrive && carousel.current()==&drive)) carousel.goTo(0);
  }
  if (screenOn && !dimmed && ds.prefs.dimMin && idle>=ds.prefs.dimMin*60000UL) {
    dimmed=true;
    applyBacklight();
  }

  if (screenOn && ctl.settings) {
    static uint32_t lastMenu=0;
    if (settingsDirty || now-lastMenu>=30000) {
      pal::indexed=false;
      lcd.startWrite();
      drawSettings(lcd,c);
      lcd.endWrite();
      settingsDirty=false;
      lastMenu=now;
    }
  } else if (screenOn) carousel.tick(c);
  delay(1);
}
