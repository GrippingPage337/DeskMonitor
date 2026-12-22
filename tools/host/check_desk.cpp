// No Arduino dependencies. See the test commands in tools/bridge/README.md.
#include "desk.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
  desk::Desk d;
  auto& click=d.ctrl.click;
  assert(!click.press(100) && !click.due(419));
  assert(click.due(420) && !click.due(421));
  assert(!click.press(515) && click.press(827) && !click.due(900));
  assert(!click.press(UINT32_MAX-100) && click.press(100));
  assert(!click.press(200));
  d.ctrl.reset();
  assert(!click.due(600));

  const int32_t mon=daysFromCivil(2026,12,21);
  assert(d.log.roll(mon) && d.log.monday==mon);
  for (int h=0;h<4;h++) assert(d.log.toggle(mon+3,h));
  assert(d.log.total()==170);
  assert(d.log.toggle(mon+3,2) && d.log.total()==70);
  assert(d.log.toggle(mon+3,2) && d.log.total()==170);
  assert(!d.log.roll(mon+6));
  assert(!d.log.toggle(mon+7,1));
  assert(d.log.roll(mon+7));
  assert(d.log.total()==170 && d.log.weekXP()==0);
  assert(!d.log.roll(mon) && !d.log.toggle(mon,3));
  assert(d.log.toggle(mon+8,1) && d.log.total()==185);
  assert(d.log.roll(mon+28) && d.log.total()==185);
  d.prefs.adjust(0,-90);
  assert(d.prefs.bright==5);
  d.prefs.adjust(0,42); d.prefs.adjust(1,-42); d.prefs.adjust(2,40);
  assert(d.prefs.bright==100 && d.prefs.dimMin==0 && d.prefs.homeMin==30);
  d.prefs.adjust(3,-1);
  assert(!d.prefs.pinDrive && d.prefs.valid());
  assert(desk::wrap(-1,4)==3 && desk::wrap(31,4)==3);

  const double zero=947182440.0, period=86400*29.53059;
  assert(desk::moon(zero).name==0 && desk::moon(zero).light<.001);
  assert(desk::moon(zero+period*.5).name==4 && desk::moon(zero+period*.5).light>.999);
  assert(desk::moon(zero-period*.25).name==6 && desk::moon(zero+period*.25).name==2);

  auto rx=[&](const char* s){
    char line[160]; snprintf(line,sizeof(line),"%s",s); return d.receive(line,100);
  };
  assert(rx("DM\tM\t2\t42\tDesert Static\tNight Drive Club"));
  assert(d.music.state==2 && d.music.volume==42 && !strcmp(d.music.artist,"Night Drive Club"));
  assert(!rx("DM\tM\t2\t101\tSong\tBand") && d.music.volume==42);
  assert(!d.music.expire(8099,8000) && d.music.expire(8100,8000) && !d.music.live);
  assert(rx("DM\tM\t0\t-1\t\t") && !d.music.state && d.music.live);
  assert(rx("DM\tL\t2\t1\t1\t45\tBedside"));
  assert(d.count==2 && d.lamps[1].live && d.lamps[1].level==45 && d.lamps[1].on);
  assert(rx("DM\tL\t2\t1\t-1\t-1\tBedside") && !d.lamps[1].live);
  assert(!rx("DM\tL\t2\t2\t0\t45\tDesk") && !rx("DM\tL\t9\t0\t1\t0\tDesk"));
  assert(!rx("DM\tL\t4\t0\t1\t-5\tDesk"));
  assert(!rx("DM\tM\tbad\t99\tSong\tBand") && !rx("DM\tM\t2\t40\tSong\tBand\textra"));
  assert(!rx("DM\tPRINT") && !rx("PAGE 4"));
  assert(rx("DM\tL\t0\t0\t-1\t-1\t") && d.count==0);
  puts("Controls, XP, lunar phases, settings and USB state passed.");
}
