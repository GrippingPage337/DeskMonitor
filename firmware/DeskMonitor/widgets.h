// Planner, forecast and Drive. See extras.h for the five additional pages.
#pragma once
#include "ui.h"

class TodayWidget : public Widget {
 public:
  const char* title() const override { return "Today"; }
  void draw(LovyanGFX& g, const Context& c) override;
  uint32_t frameMs(const Context&) const override { return 500; }  // blinking colon
  Action action(const Context& c, char* toast, size_t n) override;
};

class WeekWidget : public Widget {
 public:
  const char* title() const override { return "Week"; }
  void draw(LovyanGFX& g, const Context& c) override;
  uint32_t frameMs(const Context&) const override { return 5000; }
  Action action(const Context& c, char* toast, size_t n) override;
  void enter(const Context&) override { showNext_ = false; }
  int32_t shownMonday(const Context& c) const {
    return mondayOf(plannerDay(c.now)) + (showNext_ ? 7 : 0);
  }

 private:
  bool showNext_ = false;
};

class WeatherWidget : public Widget {
 public:
  const char* title() const override { return "Weather"; }
  void draw(LovyanGFX& g, const Context& c) override;
  uint32_t frameMs(const Context&) const override { return 5000; }
  Action action(const Context& c, char* toast, size_t n) override;
};

class DriveWidget : public Widget {
 public:
  const char* title() const override { return "Drive"; }
  void draw(LovyanGFX& g, const Context& c) override;
  uint32_t frameMs(const Context&) const override { return 40; }
  Action action(const Context& c, char* toast, size_t n) override;

 private:
  uint32_t honkUntil_ = 0;
};

class PrintWidget : public Widget {
 public:
  const char* title() const override { return "Print"; }
  void draw(LovyanGFX& g, const Context& c) override;
  uint32_t frameMs(const Context& c) const override;
  Action action(const Context& c, char* toast, size_t n) override;

  explicit PrintWidget(const WeekWidget* source=nullptr) : source_(source) {}
  int32_t weekToPrint(const Context& c) const {
    return source_ ? source_->shownMonday(c) : mondayOf(plannerDay(c.now));
  }
  // Forget the cached preview (call when new data arrives).
  void invalidate() { cachedWeek_ = INT32_MIN; }

 private:
  const WeekWidget* source_;
  void buildPreview(const AppData& d, int32_t monday);
  static constexpr int PV_W = 128, PV_H = 141;  // one print, ~1/3 scale
  uint8_t preview_[2][(PV_W * PV_H + 7) / 8];
  int32_t cachedWeek_ = INT32_MIN;
};

// Shared helpers.
void formatNext(const Shift* next, const LocalTime& now, char* out, int n);
