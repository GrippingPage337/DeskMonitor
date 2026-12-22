#pragma once
#include "desk.h"
#include "ui.h"

class ExtraWidget : public Widget {
 public:
  enum Kind { Music, Moon, Qidi, Habits, Lights };
  explicit ExtraWidget(Kind k) : kind(k) {}
  const char* title() const override {
    static const char* labels[]={"Now Playing","Weather / Moon","QIDI Q2","Habits","Kasa Lights"};
    return labels[kind];
  }
  void draw(LovyanGFX& g, const Context& c) override;
  uint32_t frameMs(const Context&) const override { return kind==Music ? 125 : (kind==Lights ? 200 : 1000); }
  const Kind kind;
};

void drawSettings(LovyanGFX& g, const Context& c);
void drawMoon(LovyanGFX& g,int x,int y,int r,const desk::Moon& m,uint8_t shade);
