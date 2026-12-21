#include "carousel.h"

#include <math.h>
#include <string.h>

#include "config.h"

namespace {
const float CARD_ZOOM = 0.86f;
const int CORNER_R = 10;
const int SPACING = (int)(SCREEN_W * CARD_ZOOM) + 14;

float easeInOut(float t) {
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2;
}

float mixf(float a, float b, float t) { return a + (b - a) * t; }
}  // namespace

bool Carousel::begin(LovyanGFX* out, Widget** widgets, int count, bool psram) {
  out_ = out;
  widgets_ = widgets;
  count_ = count;
  index_ = 0;

  bool ok = true;
  for (LGFX_Sprite* s : {&cardA_, &cardB_}) {
    if (psram) {
      s->setPsram(true);
      s->setColorDepth(16);
      ok &= s->createSprite(SCREEN_W, SCREEN_H) != nullptr;
    } else {
      s->setPsram(false);
      s->setColorDepth(8);
      ok &= s->createSprite(SCREEN_W, SCREEN_H) != nullptr;
      ok &= s->createPalette(pal::RGB888, pal::COUNT);
    }
    s->setPivot(SCREEN_W / 2.0f, SCREEN_H / 2.0f);
  }
  indexed_ = !psram;
  pal::indexed = indexed_;

  for (auto& b : band_) {
    b.setPsram(false);
    b.setColorDepth(16);
    ok &= b.createSprite(SCREEN_W, bandH_) != nullptr;
  }
  return ok;
}

void Carousel::scroll(int steps) { pending_ += steps; }

void Carousel::goTo(int index) {
  pending_ = 0;
  if (index == index_ && !trans_) return;
  transTo_ = index;
  transDir_ = index < index_ ? -1 : 1;
  transStart_ = 0;  // started on the next tick
  trans_ = true;
}

void Carousel::toast(const char* msg, uint32_t nowMs, uint32_t durationMs) {
  strncpy(toast_, msg, sizeof(toast_) - 1);
  toast_[sizeof(toast_) - 1] = 0;
  toastUntil_ = nowMs + durationMs;
  dirty_ = true;
}

void Carousel::drawCard(const Context& c, int which, LGFX_Sprite& spr) {
  pal::indexed = indexed_;
  widgets_[which]->draw(spr, c);
}

void Carousel::startTransition(const Context& c, int to, int dir, uint32_t duration) {
  drawCard(c, index_, cardA_);
  widgets_[to]->enter(c);
  drawCard(c, to, cardB_);
  transTo_ = to;
  transDir_ = dir;
  transStart_ = c.ms;
  transDur_ = duration;
  trans_ = true;
}

void Carousel::composeFrame(LGFX_Sprite* a, float zA, float xA, LGFX_Sprite* b, float zB, float xB,
                            int dotIndex, bool showDots) {
  const uint16_t bg = pal::rgb565(pal::BLACK);
  const float cy = SCREEN_H / 2.0f;
  struct Card {
    LGFX_Sprite* s;
    float z, x;
  } cards[2] = {{a, zA, xA}, {b, zB, xB}};

  out_->startWrite();
  for (int by = 0, i = 0; by < SCREEN_H; by += bandH_, i++) {
    LGFX_Sprite& band = band_[i & 1];
    band.fillScreen(bg);

    for (const Card& cd : cards) {
      if (!cd.s) continue;
      float w = SCREEN_W * cd.z, h = SCREEN_H * cd.z;
      float left = cd.x - w / 2, top = cy - h / 2 - by;
      if (left > SCREEN_W || left + w < 0 || top > bandH_ || top + h < 0) continue;
      if (cd.z > 0.999f && fabsf(cd.x - SCREEN_W / 2.0f) < 0.5f) {
        cd.s->pushSprite(&band, 0, -by);
        continue;
      }
      cd.s->pushRotateZoom(&band, cd.x, cy - by, 0.0f, cd.z, cd.z);
      // Round the corners by painting the background over them.
      int x0 = (int)lroundf(left), y0 = (int)lroundf(top);
      int x1 = (int)lroundf(left + w), y1 = (int)lroundf(top + h);
      for (int dy = 0; dy < CORNER_R; dy++) {
        float yy = CORNER_R - dy - 0.5f;
        int inset = (int)ceilf(CORNER_R - sqrtf(CORNER_R * CORNER_R - yy * yy));
        if (inset <= 0) continue;
        band.drawFastHLine(x0, y0 + dy, inset, bg);
        band.drawFastHLine(x1 - inset, y0 + dy, inset, bg);
        band.drawFastHLine(x0, y1 - 1 - dy, inset, bg);
        band.drawFastHLine(x1 - inset, y1 - 1 - dy, inset, bg);
      }
    }

    if (showDots) {
      int dy = SCREEN_H - 8 - by;
      if (dy > -6 && dy < bandH_ + 6) {
        pal::indexed = false;  // the band is 16-bit
        ui::pageDots(band, SCREEN_W / 2, dy, count_, dotIndex);
        pal::indexed = indexed_;
      }
    }
    band.pushSprite(out_, 0, by);
  }
  out_->endWrite();
}

// 0.0-0.3: A zooms out. 0.3-0.7: A slides away as B slides in. 0.7-1.0: B zooms in.
void Carousel::transitionFrame(float t, int from, int to, int dir) {
  const float mid = SCREEN_W / 2.0f;
  if (t < 0.3f) {
    float z = mixf(1, CARD_ZOOM, easeInOut(t / 0.3f));
    composeFrame(&cardA_, z, mid, nullptr, 0, 0, from, true);
  } else if (t < 0.7f) {
    float s = easeInOut((t - 0.3f) / 0.4f);
    composeFrame(&cardA_, CARD_ZOOM, mid - dir * s * SPACING, &cardB_, CARD_ZOOM, mid + dir * (1 - s) * SPACING,
                 s < 0.5f ? from : to, true);
  } else {
    float z = mixf(CARD_ZOOM, 1, easeInOut((t - 0.7f) / 0.3f));
    composeFrame(&cardB_, z, mid, nullptr, 0, 0, to, z < 0.999f);
  }
}

void Carousel::renderTransitionFrame(const Context& c, int from, int to, int dir, float t) {
  drawCard(c, from, cardA_);
  drawCard(c, to, cardB_);
  transitionFrame(t, from, to, dir);
}

void Carousel::tick(const Context& c) {
  // Start a queued transition.
  if (!trans_ && pending_ != 0) {
    int dir = pending_ > 0 ? 1 : -1;
    pending_ -= dir;
    int to = (index_ + dir + count_) % count_;
    startTransition(c, to, dir, pending_ != 0 ? TRANSITION_FAST_MS : TRANSITION_MS);
  } else if (trans_ && transStart_ == 0) {
    startTransition(c, transTo_, transDir_, TRANSITION_MS);
  }

  if (trans_) {
    float t = (float)(c.ms - transStart_) / (float)transDur_;
    if (t >= 1.0f) {
      trans_ = false;
      index_ = transTo_;
      dirty_ = true;
    } else {
      transitionFrame(t, index_, transTo_, transDir_);
      return;
    }
  }

  Widget* w = widgets_[index_];
  bool toastOn = toastUntil_ && (int32_t)(c.ms - toastUntil_) < 0;
  if (toastUntil_ && !toastOn) {
    toastUntil_ = 0;
    dirty_ = true;
  }
  if (!dirty_ && c.ms - lastDraw_ < w->frameMs(c)) return;
  dirty_ = false;
  lastDraw_ = c.ms;
  drawCard(c, index_, cardA_);
  if (toastOn) ui::toast(cardA_, toast_);
  out_->startWrite();
  cardA_.pushSprite(out_, 0, 0);
  out_->endWrite();
}
