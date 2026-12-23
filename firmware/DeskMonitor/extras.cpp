#include "extras.h"
#include <stdio.h>

desk::Desk desk::state;
using namespace pal;
using desk::state;

void drawMoon(LovyanGFX& g,int x,int y,int r,const desk::Moon& m,uint8_t shade) {
  // A projected terminator is an ellipse. Waxing illuminates the right edge.
  for (int j=-r;j<=r;j++) {
    int half=(int)sqrt(r*r-j*j);
    int w=round((2*half+1)*m.light);
    g.drawFastHLine(x-half,y+j,2*half+1,C(shade));
    if (w) g.drawFastHLine(m.phase<.5?x+half-w+1:x-half,y+j,w,C(X_LIGHTYELLOW));
  }
}

namespace {
void bar(LovyanGFX& g,int x,int y,int width,int percent,int color) {
  g.fillRect(x,y,width,8,C(DGREY));
  if (percent>0) g.fillRect(x,y,width*percent/100,8,C(color));
}
void hint(LovyanGFX& g,const char* label) {
  g.fillRect(0,213,320,27,C(NAVY));
  ui::small(g,label,160,222,PEACH,1,textdatum_t::top_center);
}
void missing(LovyanGFX& g,const char* title,const char* note) {
  ui::text(g,title,160,92,LGREY,2,textdatum_t::top_center);
  ui::small(g,note,160,126,PEACH,1,textdatum_t::top_center);
}
void music(LovyanGFX& g,const Context& c) {
  auto& a=state.music;
  if (!a.live) { missing(g,"Spotify",a.info); return; }
  char s[60];
  const bool active=a.state==2;
  ui::text(g,active?"PLAYING":a.state?"PAUSED":"NO SESSION",12,44,active?LIME:PEACH,1);
  ui::text(g,state.ctrl.locked?"LOCKED":"BROWSE",308,44,LAVENDER,1,textdatum_t::top_right);
  for (int j=0;j<37;j++) {
    int h=active ? 4+int(24*fabs(sin(c.ms*.006+j*.41)*cos(c.ms*.002+j*.3))) : 3;
    g.fillRect(13+j*8,93-h,5,h,C(j%4==0?PINK:LAVENDER));
  }
  int len=strlen(a.title), start=0;
  if (len>18) { start=int((c.ms/370)%(len-18+8))-4; start=desk::bounded(start,0,len-18); }
  snprintf(s,sizeof(s),"%.18s",a.state?a.title+start:"Open a player");
  ui::text(g,s,12,106,WHITE,2);
  snprintf(s,sizeof(s),"%.36s",a.state?a.artist:"Spotify");
  ui::text(g,s,12,134,LGREY,1);
  if (a.duration) {
    uint64_t pos=a.progress+(active?uint32_t(c.ms-a.stamp):0u);
    bar(g,12,149,296,desk::bounded(int(pos*100/a.duration),0,100),LAVENDER);
  }
  if (a.volume>=0) {
    snprintf(s,sizeof(s),"VOLUME  %d%%",a.volume);
    ui::text(g,s,12,165,LIME,1);
    bar(g,12,184,296,a.volume,LIME);
  } else ui::text(g,"Volume unavailable",12,172,LGREY,1);
  hint(g,state.ctrl.locked?"Turn volume   1x play/pause   2x next   K0 exit":"K0 locks the knob to audio");
}
void lunar(LovyanGFX& g,const Context& c) {
  if (!c.timeValid) { missing(g,"No clock","Waiting for a time sync"); return; }
  static const char* labels[]={"New moon","Waxing crescent","First quarter","Waxing gibbous",
                               "Full moon","Waning gibbous","Last quarter","Waning crescent"};
  desk::Moon m=desk::moon(state.epoch+(state.moonNext?7*86400:0));
  for (int j=0;j<41;j++) g.drawPixel(8+j*83%298,32+j*53%111,C(j%3?LGREY:LAVENDER));
  drawMoon(g,160,87,49,m,NAVY);
  ui::text(g,labels[m.name],160,148,WHITE,2,textdatum_t::top_center);
  char s[50];
  snprintf(s,sizeof(s),"%d%% lit   /   Full in ~%.1f days",int(round(m.light*100)),m.untilFull);
  ui::text(g,s,160,182,LAVENDER,1,textdatum_t::top_center);
  hint(g,state.moonNext?"In 7 days   K0: today   Knob: Weather":"Today   K0: in 7 days   Knob: Weather");
}
void printerPage(LovyanGFX& g) {
  auto& j=state.job;
  if (!j.configured) { missing(g,"Q2 not set up","Set QIDI_URL in secrets.h"); return; }
  if (!j.live) { missing(g,"Q2 offline","Check Moonraker on your LAN"); hint(g,"K0 retries"); return; }
  char s[56];
  ui::text(g,j.state,12,40,LIME,2);
  snprintf(s,sizeof(s),"%.36s",j.file);
  ui::text(g,s,12,71,LGREY,1);
  if (j.progress>=0) snprintf(s,sizeof(s),"%d%%",j.progress);
  else snprintf(s,sizeof(s),"--");
  ui::text(g,s,12,94,WHITE,3);
  char t[20]="";
  if (j.remaining>=0) {
    formatDuration(j.remaining,t,sizeof(t));
    snprintf(s,sizeof(s),"~%s left",t);
    ui::text(g,s,306,105,PEACH,1,textdatum_t::top_right);
  }
  bar(g,12,133,296,j.progress,LIME);
  char a[10]="--", b[10]="--";
  if (j.nozzle>=0) snprintf(a,sizeof(a),"%dC",j.nozzle);
  if (j.bed>=0) snprintf(b,sizeof(b),"%dC",j.bed);
  snprintf(s,sizeof(s),"Nozzle %s   Bed %s",a,b);
  ui::small(g,s,12,170,LGREY,2);
  hint(g,"Read only   /   K0 refreshes");
}
void weekLog(LovyanGFX& g,const Context& c) {
  int32_t day=plannerDay(c.now);
  if (!c.timeValid || state.log.monday!=mondayOf(day)) {
    missing(g,"Check clock","A valid local week is required"); return;
  }
  int d=weekdayOf(day);
  char s[48];
  snprintf(s,sizeof(s),"%d XP this week",state.log.weekXP());
  ui::text(g,s,12,36,PEACH,1);
  for (int i=0;i<7;i++) {
    char label[]={WEEKDAY_SHORT[i][0],0};
    ui::text(g,label,146+i*24,36,i==d?YELLOW:LGREY,1);
  }
  for (int h=0;h<4;h++) {
    int y=56+h*28;
    bool select=state.ctrl.locked && state.ctrl.row==h;
    if (select) g.fillRect(5,y-4,310,26,C(NAVY));
    ui::small(g,desk::habits[h],10,y+2,select?YELLOW:WHITE,2);
    snprintf(s,sizeof(s),"+%d",desk::points[h]);
    ui::small(g,s,115,y+5,PEACH);
    for (int i=0;i<7;i++) {
      int x=141+i*24;
      bool done=state.log.days[i] & (1u<<h);
      g.fillRect(x,y,17,17,C(done?LIME:DGREY));
      if (i==d) g.drawRect(x-2,y-2,21,21,C(YELLOW));
      if (done) {
        g.drawLine(x+3,y+8,x+7,y+12,C(NAVY));
        g.drawLine(x+7,y+12,x+14,y+4,C(NAVY));
      }
    }
  }
  unsigned long total=state.log.total();
  snprintf(s,sizeof(s),"Trip %lu mi   %lu/100 XP",total/100,total%100);
  ui::text(g,s,12,175,WHITE,1);
  bar(g,12,193,296,total%100,LAVENDER);
  hint(g,state.ctrl.locked?"Turn to select   Press to check   K0 exit":"K0 checks in   /   All four earn +50 XP");
}
void lights(LovyanGFX& g) {
  auto& ctl=state.ctrl;
  if (!state.count) { missing(g,"No lights","Set KL135_BULBS in secrets.h"); return; }
  char s[32];
  for (int i=0;i<state.count;i++) {
    auto& a=state.lamps[i];
    int y=42+42*i;
    bool select=ctl.locked && ctl.row==i;
    if (select) g.fillRect(6,y-8,308,39,C(NAVY));
    g.fillCircle(20,y+7,6,C(!a.live?DGREY:a.on?YELLOW:LGREY));
    ui::small(g,a.name,36,y,select?YELLOW:WHITE,2);
    if (a.live && a.rssi) {
      snprintf(s,sizeof(s),"%d",a.rssi);
      ui::small(g,s,232,y+4,a.rssi< -70?ORANGE:LGREY,1);
    }
    if (a.live && a.pending) snprintf(s,sizeof(s),"...");
    else if (a.live && a.failed) snprintf(s,sizeof(s),"ERR");
    else if (a.live && a.on && a.level>=0) snprintf(s,sizeof(s),"%d%%",a.level);
    else snprintf(s,sizeof(s),"%s",a.live?(a.on?"ON":"OFF"):"N/A");
    ui::small(g,s,304,y,a.live?LIME:LGREY,2,textdatum_t::top_right);
    if (a.live && a.level>=0) bar(g,36,y+20,266,a.on?a.level:0,select&&ctl.leveling?LIME:ORANGE);
  }
  hint(g,!ctl.locked?(state.direct?"Local   /   Signal in dBm   /   K0 selects":"USB   /   K0 selects a light"):ctl.leveling?"Turn for brightness   Press back   K0 exit":
         "Turn select   1x power   2x dim   K0 exit");
}
}  // namespace

void ExtraWidget::draw(LovyanGFX& g,const Context& c) {
  g.fillScreen(C(CARD_BG));
  ui::header(g,c,title());
  switch (kind) {
    case Music: music(g,c); break;
    case Moon: lunar(g,c); break;
    case Qidi: printerPage(g); break;
    case Habits: weekLog(g,c); break;
    case Lights: lights(g); break;
  }
}

void drawSettings(LovyanGFX& g,const Context& c) {
  auto& p=state.prefs;
  auto& ctl=state.ctrl;
  const char* labels[]={"Brightness","Idle dim","Go home","Pin Drive","Trip miles","Save & exit"};
  g.fillScreen(C(CARD_BG));
  ui::header(g,c,"Settings");
  for (int i=0;i<6;i++) {
    char val[18]="";
    if (i==0) snprintf(val,sizeof(val),"%d%%",p.bright);
    if (i==1 || i==2) {
      int m=i==1?p.dimMin:p.homeMin;
      if (m) snprintf(val,sizeof(val),"%d min",m);
      else snprintf(val,sizeof(val),"Off");
    }
    if (i==3 || i==4) snprintf(val,sizeof(val),"%s",(i==3?p.pinDrive:p.odometer)?"On":"Off");
    int y=38+i*29;
    if (i==ctl.row) g.fillRect(5,y-5,310,26,C(ctl.editing?PLUM:NAVY));
    ui::text(g,labels[i],12,y,i==ctl.row?YELLOW:WHITE,2);
    ui::small(g,val,306,y,PEACH,2,textdatum_t::top_right);
  }
  hint(g,ctl.editing?"Turn to change   Press to finish":"Turn to select   Press to edit   K0 save");
}
