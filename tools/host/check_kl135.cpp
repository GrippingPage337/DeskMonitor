// No radio or network needed. Check request construction, framing and target identity.
#include "kl135_wire.h"
#include "desk.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
  using namespace kl135;
  uint8_t bytes[256];
  char message[192];
  assert(makeRequest(message,sizeof(message),1,70));
  assert(!strcmp(message,R"({"smartlife.iot.smartbulb.lightingservice":{"transition_light_state":{"on_off":1,"ignore_default":1,"transition_period":0,"brightness":70}}})"));
  size_t n=frame(message,bytes,sizeof(bytes));
  assert(n==4+strlen(message) && payloadSize(bytes)==strlen(message));
  unpack(bytes+4,n-4);
  assert(!memcmp(message,bytes+4,n-4));
  assert(makeRequest(message,sizeof(message),0,-1));
  assert(!strstr(message,"brightness") && strstr(message,"\"on_off\":0"));
  assert(makeRequest(message,sizeof(message),1,-1) && strstr(message,"\"ignore_default\":0"));
  assert(!makeRequest(message,sizeof(message),0,5));
  assert(!makeRequest(message,sizeof(message),1,0));
  assert(!makeRequest(message,sizeof(message),1,101));
  assert(!makeRequest(message,10,1,100));
  assert(!frame(statusRequest,bytes,4));
  unsigned char tooBig[]={0,0,16,1};
  assert(!payloadSize(tooBig));
  assert(correctBulb("KL135(US)","AABBCCDDEE01","aa:bb:cc:dd:ee:01"));
  assert(!correctBulb("KL135(US)","AABBCCDDEE02","aa:bb:cc:dd:ee:01"));
  assert(!correctBulb("KL1350",nullptr,"") && !correctBulb("HS220",nullptr,""));
  assert(!correctBulb("KL135","aa","aa"));
  desk::Desk d;
  d.direct=true; d.count=2;
  char usb[]="DM\tL\t0\t0\t-1\t-1\t";
  assert(!d.receive(usb,123) && d.count==2);
  char music[]="DM\tM\t2\t42\tRoad\tArtist";
  assert(d.receive(music,123) && d.music.live && d.count==2);
  puts("KL135 messages, bounds, model, MAC and USB isolation passed.");
}
