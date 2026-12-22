#pragma once
#include "ui.h"

// Stable serial IDs. Each detail page shares its parent's carousel position.
namespace navigation {
enum Page { Today, Week, Weather, Drive, Print, Music, Moon, Qidi, Habits, Lights, PageCount };
constexpr int tabFor(int page) {
  return page==Print ? 1 : page==Moon ? 2 : page-(page>Print)-(page>Moon);
}
constexpr int tabCount=PageCount-2;
}  // namespace navigation

class SectionWidget : public Widget {
 public:
  SectionWidget(Widget& main, Widget& detail) : main_(main), detail_(detail) {}
  Widget& visible() const { return detailOpen_ ? detail_ : main_; }
  const char* title() const override { return visible().title(); }
  void draw(LovyanGFX& g, const Context& c) override { visible().draw(g,c); }
  uint32_t frameMs(const Context& c) const override { return visible().frameMs(c); }
  Action action(const Context& c, char* toast, size_t n) override {
    return visible().action(c,toast,n);
  }
  // A knob click preserves the parent selection. Arriving from another tab
  // resets the parent and opens its overview unless USB requested the detail.
  void toggle() { detailOpen_=!detailOpen_; }
  void select(bool detail, bool alreadyHere) {
    onArrival_=detail && !alreadyHere;
    if (alreadyHere) detailOpen_=detail;
  }
  void enter(const Context& c) override {
    main_.enter(c);
    detailOpen_=onArrival_;
    onArrival_=false;
  }

 private:
  Widget& main_;
  Widget& detail_;
  bool detailOpen_=false;
  bool onArrival_=false;
};
