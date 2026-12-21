// Host-side tests for the firmware's pure code: time maths, the backend payload,
// schedule status, and the printer packet format.
#include <string.h>

#include "host.h"
#include "printer_proto.h"

static int failures = 0, checks = 0;
#define CHECK(cond)                                                    \
  do {                                                                 \
    checks++;                                                          \
    if (!(cond)) {                                                     \
      failures++;                                                      \
      fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
    }                                                                  \
  } while (0)
#define CHECK_STR(a, b) CHECK(strcmp((a), (b)) == 0)

static void testTime() {
  CHECK(daysFromCivil(1970, 1, 1) == 0);
  int32_t d = daysFromCivil(2026, 12, 21);
  int y;
  unsigned m, dd;
  civilFromDays(d, &y, &m, &dd);
  CHECK(y == 2026 && m == 12 && dd == 21);
  CHECK(weekdayOf(d) == 0);                       // Monday
  CHECK(weekdayOf(daysFromCivil(2027, 1, 19)) == 1);  // classes start on a Tuesday
  CHECK(mondayOf(daysFromCivil(2026, 12, 20)) == daysFromCivil(2026, 12, 14));
  CHECK(parseDate("2027-01-01") == daysFromCivil(2027, 1, 1));
  CHECK(parseDate("nope") == INT32_MIN);

  char b[16];
  formatClock12(1050, b, sizeof(b), false); CHECK_STR(b, "5:30p");
  formatClock12(1440, b, sizeof(b), true);  CHECK_STR(b, "12a");
  formatClock12(1545, b, sizeof(b), false); CHECK_STR(b, "1:45a");
  formatClock12(720, b, sizeof(b), false);  CHECK_STR(b, "12:00p");
  formatDuration(192, b, sizeof(b)); CHECK_STR(b, "3h 12m");
  formatDuration(45, b, sizeof(b));  CHECK_STR(b, "45m");
  formatDuration(120, b, sizeof(b)); CHECK_STR(b, "2h");

  LocalTime t = at(2026, 12, 16, 15, 12);
  CHECK(t.weekday == 2 && t.minute == 912 && t.mday == 16);
  CHECK(plannerDay(at(2026, 12, 15, 1, 0)) == daysFromCivil(2026, 12, 14));
  CHECK(plannerDay(at(2026, 12, 15, 3, 0)) == daysFromCivil(2026, 12, 15));
}

static void testPayload(const AppData& d) {
  CHECK(d.valid);
  CHECK(d.nWeeks == 2);
  CHECK(d.nShifts == 8);
  CHECK(d.hasWeather && d.nowTemp == 67 && d.nDays == 7);
  const Shift* mon = shiftOn(d, daysFromCivil(2026, 12, 14));
  CHECK(mon && !mon->off && mon->s == 1050 && mon->e == 1545);
  const Shift* sat = shiftOn(d, daysFromCivil(2026, 12, 19));
  CHECK(sat && sat->off);
  CHECK(shiftOn(d, daysFromCivil(2026, 12, 21)) == nullptr);
  CHECK(weekPublished(d, daysFromCivil(2026, 12, 14)));
  CHECK(!weekPublished(d, daysFromCivil(2026, 12, 21)));
  // Matches the week sticker design: 40h 05m for Dec 14-20.
  CHECK(weekMinutes(d, daysFromCivil(2026, 12, 14)) == 2405);

  AppData bad;
  char err[48];
  CHECK(!parsePayload("{\"v\":1,\"error\":\"unauthorized\"}", 31, bad, err, sizeof(err)));
  CHECK_STR(err, "unauthorized");
  CHECK(!parsePayload("{oops", 5, bad, err, sizeof(err)));
  CHECK(!parsePayload("{\"v\":2}", 7, bad, err, sizeof(err)));
}

static void testStatus(const AppData& d) {
  WorkStatus w = workStatus(d, at(2026, 12, 16, 15, 12));
  CHECK(w.state == WorkState::Later && w.minutesUntil == 108);

  w = workStatus(d, at(2026, 12, 16, 19, 40));
  CHECK(w.state == WorkState::OnShift && w.minutesLeft == 170);

  w = workStatus(d, at(2026, 12, 16, 23, 0));
  CHECK(w.state == WorkState::Done && w.next && w.next->day == daysFromCivil(2026, 12, 17));

  // Monday's 5:30p-1:45a shift is still on at 1 AM Tuesday.
  w = workStatus(d, at(2026, 12, 15, 1, 0));
  CHECK(w.state == WorkState::OnShift && w.minutesLeft == 45);

  w = workStatus(d, at(2026, 12, 19, 11, 0));
  CHECK(w.state == WorkState::Off && w.next == nullptr);

  w = workStatus(d, at(2026, 12, 22, 12, 0));
  CHECK(w.state == WorkState::Unknown);
}

static void testPrinterProto() {
  using namespace catprinter;
  const uint8_t a[] = {0x33}, b[] = {0x32}, c[] = {0x19}, e[] = {0x30, 0x00};
  CHECK(crc8(a, 1) == 0x99);
  CHECK(crc8(b, 1) == 0x9E);
  CHECK(crc8(c, 1) == 0x4F);
  CHECK(crc8(e, 2) == 0xF9);
  CHECK(crc8(LATTICE_START, sizeof(LATTICE_START)) == 0xA1);
  CHECK(crc8(LATTICE_END, sizeof(LATTICE_END)) == 0x11);

  uint8_t pkt[MAX_PACKET];
  size_t n = packetU8(QUALITY, 0x33, pkt);
  const uint8_t want[] = {0x51, 0x78, 0xA4, 0x00, 0x01, 0x00, 0x33, 0x99, 0xFF};
  CHECK(n == sizeof(want) && memcmp(pkt, want, n) == 0);

  n = packetU16(FEED, 0x30, pkt);
  const uint8_t feed[] = {0x51, 0x78, 0xA1, 0x00, 0x02, 0x00, 0x30, 0x00, 0xF9, 0xFF};
  CHECK(n == sizeof(feed) && memcmp(pkt, feed, n) == 0);

  bool px[384] = {};
  px[0] = true;    // leftmost pixel -> LSB of byte 0
  px[7] = true;    // -> MSB of byte 0
  px[383] = true;  // -> MSB of byte 47
  uint8_t line[48];
  packLine(px, line);
  CHECK(line[0] == 0x81 && line[47] == 0x80 && line[1] == 0);

  bool paused = false;
  const uint8_t pause[] = {0x51, 0x78, 0xAE, 0x01, 0x01, 0x00, 0x10, 0x70, 0xFF};
  CHECK(parseFlow(pause, sizeof(pause), &paused) && paused);
  const uint8_t resume[] = {0x12, 0x51, 0x78, 0xAE, 0x01, 0x01, 0x00, 0x00, 0x00, 0xFF};
  CHECK(parseFlow(resume, sizeof(resume), &paused) && !paused);
  const uint8_t other[] = {0x51, 0x78, 0xA3, 0x01, 0x03, 0x00, 0x00, 0x0C, 0x00, 0x00, 0xFF};
  CHECK(!parseFlow(other, sizeof(other), &paused));
}

int main(int argc, char** argv) {
  const char* fixture = argc > 1 ? argv[1] : "fixtures/payload.json";
  AppData d = loadFixture(fixture);
  testTime();
  testPayload(d);
  testStatus(d);
  testPrinterProto();
  printf("%d checks, %d failed\n", checks, failures);
  return failures ? 1 : 0;
}
