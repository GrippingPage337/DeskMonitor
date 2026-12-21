// DeskMonitor: an ESP32-S3 desk gadget with watch-style widgets and printed day strips.
//
// Board: "ESP32S3 Dev Module" (esp32 core 3.x or 4.0). See README.md for the
// IDE settings, libraries, wiring and first-boot checklist.
//
// Controls: turn = next/previous widget, press knob = Today,
//           K0 = this widget's action, hold K0 = screen off/on.

#include <Arduino.h>
#include <time.h>

#include "carousel.h"
#include "config.h"
#include "display.h"
#include "input.h"
#include "model.h"
#include "net.h"
#include "printer_ble.h"
#include "widgets.h"

static LGFX lcd;
static Carousel carousel;

static TodayWidget today;
static WeekWidget week;
static WeatherWidget weather;
static DriveWidget drive;
static PrintWidget printW;
static Widget* widgets[] = {&today, &week, &weather, &drive, &printW};
static const int WIDGET_COUNT = sizeof(widgets) / sizeof(widgets[0]);

static AppData data;
static uint32_t lastActivity = 0;
static uint32_t lastCacheSave = 0;
static bool screenOn = true;
static bool dimmed = false;
static bool wentHome = true;

static void applyBacklight() {
  setBacklight(!screenOn ? 0 : (dimmed ? BACKLIGHT_DIM : BACKLIGHT_FULL));
}

static void drawOtaProgress(int percent) {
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
  setBacklight(BACKLIGHT_FULL);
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
      if (!printer::start(data, PrintWidget::weekToPrint(c))) snprintf(toast, sizeof(toast), "Printer busy");
      break;
    default:
      break;
  }
  if (toast[0]) carousel.toast(toast, c.ms);
  carousel.invalidate();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TFT_BLK, OUTPUT);
  setBacklight(0);

  lcd.init();
  lcd.setRotation(TFT_ROTATION);
  lcd.fillScreen(TFT_BLACK);

  bool psram = psramFound();
  Serial.printf("[main] PSRAM: %s, free heap %u\n", psram ? "yes" : "no", (unsigned)ESP.getFreeHeap());
  if (!carousel.begin(&lcd, widgets, WIDGET_COUNT, psram)) {
    lcd.setTextColor(TFT_RED);
    lcd.drawString("Not enough memory for sprites", 10, 10);
    Serial.println("[main] sprite allocation failed");
  }

  input::begin();
  printer::begin();

  String cached;
  if (net::loadCachedPayload(cached)) acceptPayload(cached, false);

  net::onOtaProgress = drawOtaProgress;
  net::begin();

  lastActivity = millis();
  applyBacklight();
}

void loop() {
  net::loop();
  uint32_t now = millis();

  String json;
  if (net::takePayload(json)) acceptPayload(json, true);

  int steps = input::takeSteps();
  input::Event ev = input::poll(now);
  bool activity = steps != 0 || ev != input::Event::None;

  if (activity) {
    lastActivity = now;
    wentHome = false;
    if (!screenOn) {
      // Screen off: only a button press (or holding K0) turns it back on.
      if (ev != input::Event::None) {
        screenOn = true;
        dimmed = false;
        lcd.wakeup();
        applyBacklight();
        carousel.invalidate();
      }
      steps = 0;
      ev = input::Event::None;
    } else if (dimmed) {
      // The first touch after dimming only wakes the screen.
      dimmed = false;
      applyBacklight();
      steps = 0;
      ev = input::Event::None;
    }
  }

  Context c = makeContext(now);

  if (steps) carousel.scroll(steps);
  switch (ev) {
    case input::Event::KnobPress:
      carousel.goTo(0);
      break;
    case input::Event::K0Press:
      handleAction(c);
      break;
    case input::Event::K0Hold:
      screenOn = false;
      applyBacklight();
      lcd.sleep();
      break;
    default:
      break;
  }

  // Idle behaviour.
  uint32_t idle = now - lastActivity;
  if (!wentHome && idle > IDLE_HOME_MS) {
    wentHome = true;
    if (carousel.index() != 0) carousel.goTo(0);
  }
  if (screenOn && !dimmed && idle > IDLE_DIM_MS) {
    dimmed = true;
    applyBacklight();
  }

  if (screenOn) carousel.tick(c);
  delay(1);
}
