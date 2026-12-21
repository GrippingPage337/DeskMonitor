// Printed day strips, laid out exactly as the "Day strips" design:
// two prints per week on 384-dot paper, 866 rows in all.
//   Print 1: MON | TUE | WED
//   Print 2: THU | FRI | SAT over SUN
#pragma once
#include <stdint.h>

#include "model.h"
#include "ui.h"

namespace strips {

constexpr int PAPER_W = 384;
constexpr int DOTS_PER_MM = 8;
constexpr int TALL = 394;   // Mon-Fri planner box, 49.2 mm
constexpr int SHORT = 165;  // Sat-Sun planner box, 20.6 mm
constexpr int CUT_H = 18;   // cut line with scissors
constexpr int PAD = 6;
constexpr int PRINT_H = CUT_H + PAD + TALL + PAD;  // 424
constexpr int JOB_H = 2 * PRINT_H + CUT_H;         // 866

// Draws the whole job for the week starting at monday into g, which must be
// at least PAPER_W x JOB_H. Ink is colour 1, paper colour 0 (a 1-bit sprite).
void renderWeek(LovyanGFX& g, const AppData& d, int32_t monday);

// One strip, top-left at (x, y): exposed for previews and tests.
void renderStrip(LovyanGFX& g, int x, int y, int h, const AppData& d, int32_t day);

}  // namespace strips
