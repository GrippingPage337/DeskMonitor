// Portable logic shared by the sketch, widget renderers and host tests.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "timeutil.h"

namespace desk {
inline int bounded(int v, int lo, int hi) { return v<lo ? lo : v>hi ? hi : v; }
inline int wrap(int v, int size) { return (v%size+size)%size; }

struct Click {
  bool waiting = false;
  uint32_t first = 0;
  // Fire exactly one transport action, even when millis() wraps.
  bool press(uint32_t now) {
    if (waiting && now-first < 320) { waiting=false; return true; }
    waiting=true; first=now;
    return false;
  }
  bool due(uint32_t now) {
    if (!waiting || now-first < 320) return false;
    waiting=false;
    return true;
  }
};

constexpr const char* habits[] = {"Workout", "Read 20m", "Fusion", "Study"};
constexpr uint8_t points[] = {25,15,50,30};
struct Log {
  int32_t monday = INT32_MIN;
  uint32_t bank = 0;
  uint8_t days[7] = {};
  int weekXP() const {
    int total=0;
    for (auto mask : days) {
      for (int h=0; h<4; ++h) if (mask & (1<<h)) total += points[h];
      if (mask==15) total+=50;
    }
    return total;
  }
  uint32_t total() const { return bank+weekXP(); }
  bool roll(int32_t day) {
    int32_t week=mondayOf(day);
    if (week<=monday) return false;
    bank=total();
    monday=week;
    memset(days,0,sizeof(days));
    return true;
  }
  bool toggle(int32_t day,int h) {
    if (monday!=mondayOf(day) || h<0 || h>=4) return false;
    days[weekdayOf(day)] ^= 1u<<h;
    return true;
  }
};

struct Settings {
  uint8_t bright = (BACKLIGHT_FULL*100+127)/255;
  uint8_t dimMin = IDLE_DIM_MS / 60000;
  uint8_t homeMin = IDLE_HOME_MS / 60000;
  uint8_t pinDrive = KEEP_DRIVE_IDLE;
  uint8_t odometer = 1;
  bool valid() const {
    return bright>=5 && bright<=100 && dimMin<=30 && homeMin<=30 && pinDrive<=1 && odometer<=1;
  }
  void adjust(int row, int step) {
    switch (row) {
      case 0: bright=bounded(bright+5*step,5,100); break;
      case 1: dimMin=bounded(dimMin+step,0,30); break;
      case 2: homeMin=bounded(homeMin+step,0,30); break;
      case 3: pinDrive=step>0; break;
      case 4: odometer=step>0; break;
    }
  }
};

// Mean lunation based on the new moon of Jan 6 2000 at 18:14 UTC.
struct Moon {
  double phase, light, untilFull;
  int name;
};
inline Moon moon(double epochSeconds) {
  const double period=29.53059;
  double p=(epochSeconds-947182440.0)/(86400.0*period);
  p-=floor(p);
  return {p, (1-cos(p*6.28318530718))/2, (p<=.5?.5-p:1.5-p)*period, int(p*8+.5)%8};
}

struct Fresh {
  bool live=false;
  uint32_t stamp=0;
  void mark(uint32_t now) { live=true; stamp=now; }
  bool expire(uint32_t now,uint32_t ttl) {
    if (!live || now-stamp<ttl) return false;
    live=false;
    return true;
  }
};
struct Music : Fresh {
  int volume=-1, state=0; // 0 no session, 1 paused, 2 playing
  char info[40]="Pair Spotify on your PC";
  uint32_t duration=0,progress=0;
  char title[49]="", artist[41]="";
};
struct Light : Fresh {
  bool on=false;
  int level=-1; // -1 if brightness is unavailable
  int rssi=0;
  bool pending=false,failed=false;
  char name[17]="";
};
struct Job : Fresh {
  bool configured=false;
  char state[18]="", file[46]="";
  int progress=-1, nozzle=-1, bed=-1, remaining=-1;
};
struct Controls {
  bool locked=false, settings=false, editing=false, leveling=false;
  int row=0;
  Click click;
  void reset() { *this=Controls{}; }
};

struct Desk {
  Settings prefs;
  Log log;
  Controls ctrl;
  Music music;
  Light lamps[4];
  int count=0;
  bool direct=false;
  Job job;
  double epoch=0;
  bool moonNext=false;

  // USB state updates only. Text fields contain printable ASCII, never commands.
  bool receive(char* line,uint32_t now) {
    if (strncmp(line,"DM\t",3)) return false;
    char* f[6]={line+3};
    int n=1;
    for (char* p=f[0];*p;++p) {
      if (*p=='\t') {
        if (n>=6) return false;
        *p=0; f[n++]=p+1;
      } else if (*p<32 || *p>126) return false;
    }
    auto number=[](const char* s) {
      char* end=nullptr;
      if (!*s || strlen(s)>4) return -1000;
      int i=strtol(s,&end,10);
      return *end ? -1000 : i;
    };
    if (!strcmp(f[0],"M") && n==5) {
      int state=number(f[1]), vol=number(f[2]);
      if (state<0 || state>2 || vol< -1 || vol>100) return false;
      music.state=state; music.volume=vol;
      snprintf(music.title,sizeof(music.title),"%.48s",f[3]);
      snprintf(music.artist,sizeof(music.artist),"%.40s",f[4]);
      music.mark(now);
      return true;
    }
    if (!direct && !strcmp(f[0],"L") && n==6) {
      int size=number(f[1]), i=number(f[2]), power=number(f[3]), level=number(f[4]);
      if (size<0 || size>4 || i<0 || (size==0 ? i!=0 : i>=size) ||
          power< -1 || power>1 || level< -1 || level>100) return false;
      if (size!=count) {
        for (Light& lamp:lamps) lamp=Light{};
        count=size;
        ctrl.leveling=false;
      }
      if (!count) return true;
      Light& lamp=lamps[i];
      lamp.on=power==1; lamp.level=level;
      snprintf(lamp.name,sizeof(lamp.name),"%.16s",f[5]);
      lamp.mark(now);
      if (power<0) lamp.live=false;
      return true;
    }
    return false;
  }
};

extern Desk state;
}  // namespace desk
