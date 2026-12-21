// Watch-style carousel: one full-screen card per widget, with a short
// zoom-out / slide / zoom-in transition between them.
//
// Cards are 320x240 sprites: 16-bit in PSRAM when there is PSRAM, otherwise
// 8-bit with the PICO-8 palette (exact colours, half the memory). Frames are
// composed with pushRotateZoom into two small 16-bit band buffers, so a band
// can be drawn while the previous one is still going out over SPI.
#pragma once
#include "ui.h"

class Carousel {
 public:
  bool begin(LovyanGFX* out, Widget** widgets, int count, bool psram);

  void scroll(int steps);         // queue steps (+ next, - previous)
  void goTo(int index);           // jump with a transition
  int index() const { return index_; }
  int count() const { return count_; }
  Widget* current() const { return widgets_[index_]; }
  bool transitioning() const { return trans_; }

  void toast(const char* msg, uint32_t nowMs, uint32_t durationMs = 1800);
  void invalidate() { lastDraw_ = 0; dirty_ = true; }

  // Draw whatever is due. Call often from loop().
  void tick(const Context& c);

  // Draws one transition frame at progress t (0..1) into out. Exposed for host previews.
  void renderTransitionFrame(const Context& c, int from, int to, int dir, float t);

  bool indexed() const { return indexed_; }

 private:
  void startTransition(const Context& c, int to, int dir, uint32_t duration);
  // Draws the frame at progress t of a transition from cardA_ (index `from`) to cardB_.
  void transitionFrame(float t, int from, int to, int dir);
  void composeFrame(LGFX_Sprite* a, float zA, float xA, LGFX_Sprite* b, float zB, float xB, int dotIndex,
                    bool showDots);
  void drawCard(const Context& c, int which, LGFX_Sprite& spr);

  LovyanGFX* out_ = nullptr;
  Widget** widgets_ = nullptr;
  int count_ = 0, index_ = 0;
  bool indexed_ = false;
  LGFX_Sprite cardA_, cardB_;
  LGFX_Sprite band_[2];
  int bandH_ = 30;

  bool trans_ = false;
  int transTo_ = 0, transDir_ = 1;
  uint32_t transStart_ = 0, transDur_ = 250;
  int pending_ = 0;

  uint32_t lastDraw_ = 0;
  bool dirty_ = true;
  char toast_[48] = "";
  uint32_t toastUntil_ = 0;
};
