// What the backend sends, and the schedule questions the widgets ask.
// No Arduino dependencies (ArduinoJson is header-only), so the host build tests it.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "timeutil.h"

struct Shift {
  int32_t day;    // day number
  int16_t s, e;   // minutes after local midnight; e > 1440 ends after midnight
  bool off;
  char note[24];
};

struct Meeting {
  int32_t day;
  int16_t t;
  char label[20];
};

struct WeatherDay {
  int32_t day;
  int16_t hi, lo;
  uint8_t code, rain;
  int16_t rise, set;  // minutes after midnight, -1 if unknown
};

struct AppData {
  bool valid = false;
  int32_t weeks[6];  // Mondays of the weeks the schedule covers
  uint8_t nWeeks = 0;
  Shift shifts[28];
  uint8_t nShifts = 0;
  Meeting meetings[8];
  uint8_t nMeetings = 0;
  bool hasWeather = false;
  int16_t nowTemp = 0;
  uint8_t nowCode = 0;
  bool isDay = true;
  WeatherDay days[7];
  uint8_t nDays = 0;
  char error[48] = "";  // first error the backend reported, if any
};

// Fills out from the backend JSON. Returns false (and writes err) if it can't be used.
bool parsePayload(const char* json, size_t len, AppData& out, char* err, size_t errLen);

// The record for a day (possibly a day off), or nullptr if no schedule covers it.
const Shift* shiftOn(const AppData& d, int32_t day);
bool weekPublished(const AppData& d, int32_t monday);
inline bool weekReady(const AppData& d, int32_t monday) {
  unsigned seen = 0;
  for (uint8_t i = 0; i < d.nShifts; ++i) {
    const Shift& s = d.shifts[i];
    int day = s.day - monday;
    if (day < 0 || day > 6) continue;
    if (seen & (1u << day)) return false;
    if (!s.off && (s.s < 0 || s.s >= 1440 || s.e <= s.s || s.e >= s.s + 1440)) return false;
    seen |= 1u << day;
  }
  return d.valid && seen == 127;
}
const WeatherDay* weatherOn(const AppData& d, int32_t day);
// Hours worked in the week starting at monday, in minutes.
int weekMinutes(const AppData& d, int32_t monday);

// The day the planner thinks it is: until 3 AM, it's still yesterday.
int32_t plannerDay(const LocalTime& now);

enum class WorkState : uint8_t { Unknown, OnShift, Later, Done, Off };

struct WorkStatus {
  WorkState state = WorkState::Unknown;
  const Shift* current = nullptr;  // OnShift
  const Shift* next = nullptr;     // next shift that hasn't started, any day
  int minutesLeft = 0;             // OnShift: until it ends
  int minutesUntil = 0;            // until next starts
};

WorkStatus workStatus(const AppData& d, const LocalTime& now);
