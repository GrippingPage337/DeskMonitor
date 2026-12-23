// Original ESP32. Only the S3 receives home network and Spotify credentials.
#include <WiFi.h>
#include <WiFiUdp.h>
#include "bench_private.h"

WiFiUDP linkUdp;
uint32_t sequenceNo, lastSend, lastJoin, bootCount, confirmed;
bool bound, held;
void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(DESK_AP_NAME, DESK_AP_PASSWORD);
}
void loop() {
  uint32_t now=millis();
  if (WiFi.status()!=WL_CONNECTED) {
    if (bound) { linkUdp.stop(); bound=false; }
    if (now-lastJoin>15000) { lastJoin=now; WiFi.reconnect(); }
    delay(50);
    return;
  }
  if (!bound) {
    bound=linkUdp.begin(43822);
    if (!bound) { delay(500); return; }
    Serial.println("Joined DeskMonitor");
  }
  bool down=digitalRead(0)==LOW;
  if (down && !held) { ++bootCount; delay(40); }
  if (now-lastSend>=1000 || (down && !held)) {
    lastSend=now;
    if (linkUdp.beginPacket(WiFi.gatewayIP(),43821)) {
      linkUdp.printf("DM1 %lu %lu %d %lu %lu %lu", (unsigned long)++sequenceNo,
        (unsigned long)now,int(WiFi.RSSI()),(unsigned long)ESP.getFreeHeap(),(unsigned long)bootCount,(unsigned long)confirmed);
      linkUdp.endPacket();
    }
  }
  held=down;
  if (linkUdp.parsePacket() && linkUdp.remoteIP()==WiFi.gatewayIP() && linkUdp.remotePort()==43821) {
    char msg[80];
    int len=linkUdp.read((uint8_t*)msg,sizeof(msg)-1);
    if (len>0) {
      msg[len]=0;
      unsigned long ack;
      int page;
      if (sscanf(msg,"ACK %lu %d",&ack,&page)==2 && ack==sequenceNo) {
        confirmed=sequenceNo;
        Serial.printf("S3 page %d, round trip %lu ms\n",page,(unsigned long)(millis()-lastSend));
      }
    }
  }
  delay(10);
}
