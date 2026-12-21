// Calendar helpers. Dates are "day numbers": days since 1970-01-01.
// No Arduino dependencies, so the host build can test them.
#pragma once
#include <stdint.h>
#include <time.h>

struct LocalTime {
  int32_t day;      // day number
  int16_t minute;   // 0..1439
  uint8_t second;   // 0..59
  int16_t year;
  uint8_t month;    // 1..12
  uint8_t mday;     // 1..31
  uint8_t weekday;  // 0 = Monday .. 6 = Sunday
};

int32_t daysFromCivil(int y, unsigned m, unsigned d);
void civilFromDays(int32_t z, int* y, unsigned* m, unsigned* d);
inline uint8_t weekdayOf(int32_t day) { return (uint8_t)(((day % 7) + 7 + 3) % 7); }  // 1970-01-01 was a Thursday
inline int32_t mondayOf(int32_t day) { return day - weekdayOf(day); }

// Parses "YYYY-MM-DD". Returns INT32_MIN on error.
int32_t parseDate(const char* s);

// Broken-down local time from struct tm (as filled by localtime_r).
LocalTime localFromTm(const struct tm& t);
// Local time from epoch seconds using the process TZ (set with setenv/tzset or configTzTime).
LocalTime localFromEpoch(time_t t);

extern const char* const WEEKDAY_SHORT[7];  // "MON".."SUN"
extern const char* const MONTH_SHORT[12];   // "JAN".."DEC"
extern const char* const WEEKDAY_TITLE[7];  // "Mon".."Sun"
extern const char* const MONTH_TITLE[12];   // "Jan".."Dec"

// 1050 -> "5:30p", 1440 -> "12a", 1545 -> "1:45a". compact drops ":00".
void formatClock12(int minutes, char* out, int outLen, bool compact);
// 192 -> "3h 12m", 45 -> "45m"
void formatDuration(int minutes, char* out, int outLen);
