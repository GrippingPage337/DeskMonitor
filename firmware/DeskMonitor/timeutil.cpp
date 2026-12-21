#include "timeutil.h"

#include <stdio.h>

const char* const WEEKDAY_SHORT[7] = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};
const char* const MONTH_SHORT[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                     "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
const char* const WEEKDAY_TITLE[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
const char* const MONTH_TITLE[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                     "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

// Howard Hinnant's civil date algorithms.
int32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}

void civilFromDays(int32_t z, int* y, unsigned* m, unsigned* d) {
  z += 719468;
  const int32_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  *d = doy - (153 * mp + 2) / 5 + 1;
  *m = mp < 10 ? mp + 3 : mp - 9;
  *y = (int)yoe + era * 400 + (*m <= 2);
}

int32_t parseDate(const char* s) {
  if (!s) return INT32_MIN;
  int y, m, d;
  if (sscanf(s, "%4d-%2d-%2d", &y, &m, &d) != 3) return INT32_MIN;
  if (m < 1 || m > 12 || d < 1 || d > 31) return INT32_MIN;
  return daysFromCivil(y, (unsigned)m, (unsigned)d);
}

LocalTime localFromTm(const struct tm& t) {
  LocalTime lt;
  lt.year = (int16_t)(t.tm_year + 1900);
  lt.month = (uint8_t)(t.tm_mon + 1);
  lt.mday = (uint8_t)t.tm_mday;
  lt.day = daysFromCivil(lt.year, lt.month, lt.mday);
  lt.minute = (int16_t)(t.tm_hour * 60 + t.tm_min);
  lt.second = (uint8_t)t.tm_sec;
  lt.weekday = weekdayOf(lt.day);
  return lt;
}

LocalTime localFromEpoch(time_t t) {
  struct tm tmv;
  localtime_r(&t, &tmv);
  return localFromTm(tmv);
}

void formatClock12(int minutes, char* out, int outLen, bool compact) {
  int m = ((minutes % 1440) + 1440) % 1440;
  int h = m / 60, mm = m % 60;
  char ap = h < 12 ? 'a' : 'p';
  int h12 = h % 12;
  if (h12 == 0) h12 = 12;
  if (compact && mm == 0) snprintf(out, outLen, "%d%c", h12, ap);
  else snprintf(out, outLen, "%d:%02d%c", h12, mm, ap);
}

void formatDuration(int minutes, char* out, int outLen) {
  if (minutes < 0) minutes = 0;
  if (minutes < 60) snprintf(out, outLen, "%dm", minutes);
  else if (minutes % 60 == 0) snprintf(out, outLen, "%dh", minutes / 60);
  else snprintf(out, outLen, "%dh %dm", minutes / 60, minutes % 60);
}
