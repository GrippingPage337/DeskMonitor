// Run with "make sections" in tools/host. No device or printer required.
#include <cassert>
#include <cstdio>
#include "extras.h"
#include "sections.h"
#include "widgets.h"

int main() {
  // PAGE numbers remain stable even though only eight tabs can be dialed.
  constexpr int tabs[] = {0,1,2,3,1,4,2,5,6,7};
  static_assert(navigation::tabCount == 8);
  static_assert(navigation::PageCount == sizeof(tabs) / sizeof(tabs[0]));
  for (int i=0; i<navigation::PageCount; ++i) assert(navigation::tabFor(i)==tabs[i]);

  const auto monday = daysFromCivil(2026,12,21);
  AppData data{};
  data.valid = true;
  data.nShifts = 14;
  for (int i=0; i<14; ++i) {
    data.shifts[i].day = monday+i;
    data.shifts[i].off = true;
  }
  Context c{};
  c.data = &data;
  c.timeValid = true;
  c.now.day = monday+1;
  c.now.minute = 720;
  c.print.state = PrintState::Idle;
  char message[64]{};
  LGFX_Sprite screen;
  screen.setColorDepth(16);
  if (!screen.createSprite(SCREEN_W,SCREEN_H)) return 1;

  WeekWidget week;
  PrintWidget preview(&week);
  SectionWidget schedule(week,preview);
  auto k0 = [&]() { return schedule.action(c,message,sizeof(message)); };
  schedule.enter(c);
  assert(&schedule.visible()==&week && preview.weekToPrint(c)==monday);
  assert(k0()==Action::None);  // Next week posted, select it.
  schedule.toggle();
  assert(&schedule.visible()==&preview && preview.weekToPrint(c)==monday+7);
  assert(k0()==Action::None);  // Can't print until reviewed.
  schedule.draw(screen,c);
  assert(k0()==Action::Print);
  schedule.toggle();
  assert(week.shownMonday(c)==monday+7);
  assert(k0()==Action::None);
  schedule.toggle();
  assert(preview.weekToPrint(c)==monday && k0()==Action::None);
  schedule.draw(screen,c);
  assert(k0()==Action::Print);
  preview.invalidate();
  assert(k0()==Action::None);  // A new email invalidates the old preview.
  schedule.draw(screen,c);
  c.now.day = monday+7;
  c.now.minute = 179;
  assert(k0()==Action::Print);
  c.now.minute = 180;
  assert(k0()==Action::None);  // At 3 AM Monday, preview no longer matches.
  schedule.enter(c);
  assert(&schedule.visible()==&week);

  WeatherWidget forecast;
  ExtraWidget moon(ExtraWidget::Moon);
  SectionWidget weather(forecast,moon);
  weather.enter(c);
  assert(weather.action(c,message,sizeof(message))==Action::Refresh);
  weather.toggle();
  assert(&weather.visible()==&moon);
  assert(weather.action(c,message,sizeof(message))==Action::None);
  weather.toggle();
  assert(&weather.visible()==&forecast);
  weather.select(true,false);  // USB jump from another tab.
  weather.enter(c);
  assert(&weather.visible()==&moon);
  weather.enter(c);
  assert(&weather.visible()==&forecast);
  weather.select(true,true);   // USB jump while already on Weather.
  assert(&weather.visible()==&moon);
  weather.select(false,true);
  assert(&weather.visible()==&forecast);
  screen.deleteSprite();
  puts("Tab navigation and selected-week print checks passed.");
}
