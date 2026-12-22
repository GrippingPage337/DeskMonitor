#include "model.h"

#include <ArduinoJson.h>
#include <string.h>

static void copyStr(char* dst, size_t n, const char* src) {
  if (!src) src = "";
  strncpy(dst, src, n - 1);
  dst[n - 1] = 0;
}

bool parsePayload(const char* json, size_t len, AppData& out, char* err, size_t errLen) {
  JsonDocument doc;
  DeserializationError de = deserializeJson(doc, json, len);
  if (de) {
    copyStr(err, errLen, de.c_str());
    return false;
  }
  if (doc["error"].is<const char*>()) {
    copyStr(err, errLen, doc["error"].as<const char*>());
    return false;
  }
  if ((doc["v"] | 0) != 1) {
    copyStr(err, errLen, "unknown payload version");
    return false;
  }

  AppData d;

  JsonArray weeks = doc["weeks"];
  for (JsonVariant w : weeks) {
    if (d.nWeeks >= sizeof(d.weeks) / sizeof(d.weeks[0])) break;
    int32_t day = parseDate(w.as<const char*>());
    if (day != INT32_MIN) d.weeks[d.nWeeks++] = day;
  }

  JsonArray shifts = doc["shifts"];
  for (JsonObject s : shifts) {
    if (d.nShifts >= sizeof(d.shifts) / sizeof(d.shifts[0])) break;
    int32_t day = parseDate(s["d"] | "");
    if (day == INT32_MIN) continue;
    // Unknown or malformed rows stay missing. Only an explicit off flag
    // may appear as OFF, and a partial week cannot be printed.
    const bool off = s["off"] | false;
    if (!off && (!s["s"].is<int>() || !s["e"].is<int>())) continue;
    int start = s["s"] | 0, end = s["e"] | 0;
    if (!off && (start < 0 || start >= 1440 || end <= start || end >= start + 1440)) continue;
    Shift& sh = d.shifts[d.nShifts++];
    sh.day = day;
    sh.off = off;
    sh.s = start;
    sh.e = end;
    copyStr(sh.note, sizeof(sh.note), s["note"] | "");
  }

  JsonArray meetings = doc["meetings"];
  for (JsonObject m : meetings) {
    if (d.nMeetings >= sizeof(d.meetings) / sizeof(d.meetings[0])) break;
    int32_t day = parseDate(m["d"] | "");
    if (day == INT32_MIN) continue;
    Meeting& mt = d.meetings[d.nMeetings++];
    mt.day = day;
    mt.t = m["t"] | 0;
    copyStr(mt.label, sizeof(mt.label), m["label"] | "Meeting");
  }

  JsonObject w = doc["weather"];
  if (!w.isNull()) {
    d.hasWeather = true;
    d.nowTemp = w["now"]["t"] | 0;
    d.nowCode = w["now"]["code"] | 0;
    d.isDay = (w["now"]["day"] | 1) != 0;
    JsonArray days = w["days"];
    for (JsonObject wd : days) {
      if (d.nDays >= sizeof(d.days) / sizeof(d.days[0])) break;
      int32_t day = parseDate(wd["d"] | "");
      if (day == INT32_MIN) continue;
      WeatherDay& x = d.days[d.nDays++];
      x.day = day;
      x.hi = wd["hi"] | 0;
      x.lo = wd["lo"] | 0;
      x.code = wd["code"] | 0;
      x.rain = wd["rain"] | 0;
      x.rise = wd["rise"] | -1;
      x.set = wd["set"] | -1;
    }
  }

  JsonArray errors = doc["errors"];
  if (errors.size() > 0) copyStr(d.error, sizeof(d.error), errors[0] | "");

  d.valid = true;
  out = d;
  return true;
}

const Shift* shiftOn(const AppData& d, int32_t day) {
  for (uint8_t i = 0; i < d.nShifts; i++)
    if (d.shifts[i].day == day) return &d.shifts[i];
  return nullptr;
}

bool weekPublished(const AppData& d, int32_t monday) {
  for (uint8_t i = 0; i < d.nWeeks; i++)
    if (d.weeks[i] == monday) return true;
  // Older payloads without "weeks": any shift in that week counts.
  for (uint8_t i = 0; i < d.nShifts; i++)
    if (mondayOf(d.shifts[i].day) == monday) return true;
  return false;
}

const WeatherDay* weatherOn(const AppData& d, int32_t day) {
  for (uint8_t i = 0; i < d.nDays; i++)
    if (d.days[i].day == day) return &d.days[i];
  return nullptr;
}

int weekMinutes(const AppData& d, int32_t monday) {
  int total = 0;
  for (uint8_t i = 0; i < d.nShifts; i++) {
    const Shift& s = d.shifts[i];
    if (!s.off && s.day >= monday && s.day < monday + 7) total += s.e - s.s;
  }
  return total;
}

int32_t plannerDay(const LocalTime& now) {
  return now.minute < 180 ? now.day - 1 : now.day;
}

WorkStatus workStatus(const AppData& d, const LocalTime& now) {
  WorkStatus ws;
  const int64_t nowAbs = (int64_t)now.day * 1440 + now.minute;

  int64_t bestNext = INT64_MAX;
  for (uint8_t i = 0; i < d.nShifts; i++) {
    const Shift& s = d.shifts[i];
    if (s.off) continue;
    int64_t a = (int64_t)s.day * 1440 + s.s;
    int64_t b = (int64_t)s.day * 1440 + s.e;
    if (nowAbs >= a && nowAbs < b) {
      ws.current = &s;
      ws.minutesLeft = (int)(b - nowAbs);
    } else if (a > nowAbs && a < bestNext) {
      bestNext = a;
      ws.next = &s;
      ws.minutesUntil = (int)(a - nowAbs);
    }
  }

  if (ws.current) {
    ws.state = WorkState::OnShift;
    return ws;
  }
  const Shift* today = shiftOn(d, plannerDay(now));
  if (!today) ws.state = WorkState::Unknown;
  else if (today->off) ws.state = WorkState::Off;
  else if (ws.next == today) ws.state = WorkState::Later;
  else ws.state = WorkState::Done;
  return ws;
}
