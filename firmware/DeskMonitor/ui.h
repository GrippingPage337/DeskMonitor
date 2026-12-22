// Widget interface and shared drawing helpers.
// Widgets draw a full 320x240 frame into whatever LovyanGFX target they're given
// (a sprite on the device, a sprite saved as PNG on the host).
#pragma once
#ifndef LGFX_USE_V1
#define LGFX_USE_V1
#endif
#include <LovyanGFX.hpp>
#include <stddef.h>
#include <stdint.h>

#include "model.h"
#include "room.h"
#include "palette.h"
#include "timeutil.h"

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

// Card background (screen background behind zoomed cards is pal::BLACK).
constexpr uint8_t CARD_BG = pal::X_DARKBLUE;

struct NetStatus {
  bool wifi = false;
  bool fetching = false;
  int ageMinutes = -1;  // since the last good fetch; -1 = never
  char problem[40] = "";  // short text when something's wrong
};

enum class PrintState : uint8_t { Disabled, Idle, Connecting, Printing, Done, Failed };

struct PrintStatus {
  PrintState state = PrintState::Disabled;
  uint8_t percent = 0;
  char message[40] = "";
};

struct Context {
  LocalTime now{};
  bool timeValid = false;
  const AppData* data = nullptr;
  uint32_t ms = 0;  // monotonic milliseconds, for animation
  NetStatus net;
  PrintStatus print;
  room::Reading indoor;
};

enum class Action : uint8_t { None, Refresh, Print };

class Widget {
 public:
  virtual ~Widget() {}
  virtual const char* title() const = 0;
  virtual void draw(LovyanGFX& g, const Context& c) = 0;
  // How often to redraw while on screen.
  virtual uint32_t frameMs(const Context&) const { return 500; }
  // K0 pressed. May write a short message to show as a toast.
  virtual Action action(const Context&, char* toast, size_t toastLen) {
    (void)toast; (void)toastLen;
    return Action::None;
  }
  virtual void enter(const Context&) {}
};

namespace ui {

// Text in the C64 pixel font, scaled. datum is a LovyanGFX textdatum_t.
void text(LovyanGFX& g, const char* s, int x, int y, uint8_t color, int scale,
          textdatum_t datum = textdatum_t::top_left);
// Text in the small 6x8 font.
void small(LovyanGFX& g, const char* s, int x, int y, uint8_t color, int scale = 1,
           textdatum_t datum = textdatum_t::top_left);
int textWidth(LovyanGFX& g, const char* s, int scale);

// The strip along the top of every card except Today: title left, clock right.
void header(LovyanGFX& g, const Context& c, const char* title);

// A tiny degree sign after text that ends at (x, y).
void degree(LovyanGFX& g, int x, int y, uint8_t color, int scale);

// Pixel art. rows[] are strings of hex digits (palette indices), '.' is transparent.
// remapFrom/remapTo swap one colour (for the truck's body colour).
void art(LovyanGFX& g, const char* const* rows, int h, int x, int y, int scale,
         bool flipX = false, int remapFrom = -1, int remapTo = 0);
int artWidth(const char* const* rows);

// 50% checkerboard fill, for "elapsed" shading.
void dither(LovyanGFX& g, int x, int y, int w, int h, uint8_t a, uint8_t b);

// Page dots, centred on (cx, cy).
void pageDots(LovyanGFX& g, int cx, int cy, int count, int active);

// Toast box at the bottom of the screen.
void toast(LovyanGFX& g, const char* msg);

}  // namespace ui
