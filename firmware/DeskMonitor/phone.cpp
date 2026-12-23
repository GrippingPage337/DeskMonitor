#include "phone.h"
#if PHONE_DISPLAY
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiUdp.h>
#include <sys/time.h>
#include "frame.h"
#include "phone_page.h"

namespace phone {
static WebServer server(80);
static WiFiUDP udp;
static LGFX_Sprite* panel;
static uint8_t* packet;
static uint32_t last, seq, heap, clicks, confirmed;
static int rssi, page, brightness;
static String command;
static bool peerUp() { return seq && millis()-last<4200; }
static bool local() {
  auto ap=WiFi.softAPIP();
  auto client=server.client();
  String host=server.hostHeader();
  if (client.localIP()!=ap || (host!=ap.toString() && host!=ap.toString()+":80")) {
    server.send(403,"text/plain","Use the desk hotspot");
    return false;
  }
  server.sendHeader("Cache-Control","no-store");
  server.sendHeader("X-Frame-Options","DENY");
  return true;
}
static void frame() {
  if (!local()) return;
  char info[128];
  snprintf(info,sizeof(info),"%d,%d,%d,%d,%lu,%lu,%lu,%lu,%d,%d",page,brightness,
    WiFi.status()==WL_CONNECTED,peerUp(),(unsigned long)seq,(unsigned long)heap,
    (unsigned long)clicks,(unsigned long)ESP.getFreeHeap(),rssi,peerUp() && confirmed && seq-confirmed<=3);
  server.sendHeader("X-Desk",info);
  size_t n=0;
  if (brightness) {
    static uint8_t line[320*3];
    for (int y=0;y<240;y++) {
      panel->readRectRGB(0,y,320,1,line);
      n+=packLine(line,320,packet+n);
    }
  }
  server.setContentLength(n);
  server.send(200,"application/octet-stream","");
  if (n) server.sendContent((const char*)packet,n);
}
bool begin(LGFX_Sprite& screen) {
  panel=&screen;
  packet=(uint8_t*)ps_malloc(320*240*4);
  if (!packet || !udp.begin(43821)) return false;
  server.on("/",HTTP_GET,[](){
    if (local()) server.send_P(200,"text/html; charset=utf-8",PHONE_PAGE);
  });
  server.on("/frame",HTTP_GET,frame);
  server.on("/key",HTTP_POST,[](){
    if (!local()) return;
    if (server.header("X-Desk-Key")!="1") { server.send(403); return; }
    command=server.arg("plain");
    if (command.startsWith("time=") && time(nullptr)<1700000000) {
      long t=command.substring(5).toInt();
      if (t>1700000000) { timeval v={t,0}; settimeofday(&v,nullptr); }
    }
    server.send(204);
  });
  const char* headers[]={"X-Desk-Key"};
  server.collectHeaders(headers,1);
  server.begin();
  Serial.println("Desk display http://192.168.4.1/");
  return true;
}
void poll(int visible,int level,int& steps,input::Event& ev) {
  page=visible;
  brightness=level;
  if (udp.parsePacket()) {
    char buf[96];
    auto ip=udp.remoteIP();
    auto ap=WiFi.softAPIP();
    int n=udp.read((uint8_t*)buf,sizeof(buf)-1);
    if (n>0 && ip[0]==ap[0] && ip[1]==ap[1] && ip[2]==ap[2] && udp.remotePort()==43822) {
      buf[n]=0;
      unsigned long s,up,h,b,ack;
      int db;
      if (sscanf(buf,"DM1 %lu %lu %d %lu %lu %lu",&s,&up,&db,&h,&b,&ack)==6 && s) {
        if (peerUp() && s>seq && b!=clicks) steps=1;
        last=millis(); seq=s; clicks=b; confirmed=ack; heap=h; rssi=db;
        if (udp.beginPacket(ip,43822)) { udp.printf("ACK %lu %d",s,page); udp.endPacket(); }
      }
    }
  }
  server.handleClient();
  if (command=="left") steps=-1;
  if (command=="right") steps=1;
  if (command=="press") ev=input::Event::KnobPress;
  if (command=="k0") ev=input::Event::K0Press;
  if (command=="top") ev=input::Event::TopPress;
  if (command=="settings") ev=input::Event::TopHold;
  command="";
}
}
#endif
