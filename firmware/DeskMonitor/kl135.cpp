#include "kl135.h"
#include "secrets.h"
#ifdef KL135_BULBS
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_netif.h>
#include "kl135_wire.h"

namespace kl135 {
namespace {
constexpr Bulb bulbs[]={KL135_BULBS};
constexpr int count=sizeof(bulbs)/sizeof(Bulb);
static_assert(count>=1 && count<=4,"Configure one to four KL135 bulbs");
constexpr uint32_t MAX_AGE=2500;
struct Report {
  uint32_t ticket=0;
  desk::Light lamp;
};
QueueHandle_t commands[count]={}, reports[count]={};
TaskHandle_t worker=nullptr;
Command latest[count];  // foreground only
uint8_t body[MAX_REPLY+1]; // network worker only

bool resolve(const Bulb& b,IPAddress& ip) {
  if (!strcmp(b.host,"ap")) {
#if defined(DESK_AP_NAME) && defined(DESK_AP_PASSWORD)
    // Only resolve configured MACs in our own access point's DHCP table.
    esp_netif_t* ap=esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    esp_netif_pair_mac_ip_t pair{};
    if (!ap || !parseMac(b.mac,pair.mac) ||
        esp_netif_dhcps_get_clients_by_mac(ap,1,&pair)!=ESP_OK || !pair.ip.addr) return false;
    ip=IPAddress(pair.ip.addr);
    return true;
#else
    return false;
#endif
  }
  if (WiFi.status()!=WL_CONNECTED || !ip.fromString(b.host)) return false;
  return ip[0]==10 || (ip[0]==192 && ip[1]==168) || (ip[0]==172 && ip[1]>=16 && ip[1]<32);
}

bool readAll(WiFiClient& client,uint8_t* dst,size_t n,uint32_t start) {
  size_t offset=0;
  while (offset<n && millis()-start<1100) {
    int got=client.read(dst+offset,n-offset);
    if (got>0) offset+=got;
    else if (!client.connected()) return false;
    else delay(3);
  }
  return offset==n;
}

bool exchange(const IPAddress& ip,const char* request,JsonDocument& reply) {
  uint8_t packet[224], header[4];
  size_t n=frame(request,packet,sizeof(packet));
  WiFiClient client;
  if (!n || !client.connect(ip,9999,600)) return false;
  uint32_t start=millis();
  if (client.write(packet,n)!=n || !readAll(client,header,4,start)) return false;
  n=payloadSize(header);
  if (!n || !readAll(client,body,n,start)) return false;
  client.stop();
  unpack(body,n);
  body[n]=0;
  return !deserializeJson(reply,reinterpret_cast<char*>(body),n);
}

bool readBulb(const Bulb& b,const IPAddress& ip,desk::Light& lamp) {
  JsonDocument doc;
  if (!exchange(ip,statusRequest,doc)) return false;
  JsonObjectConst info=doc["system"]["get_sysinfo"].as<JsonObjectConst>();
  if ((info["err_code"] | -1)!=0 ||
      !correctBulb(info["model"] | "",info["mic_mac"] | "",b.mac)) return false;
  JsonObjectConst light=info["light_state"].as<JsonObjectConst>();
  int on=light["on_off"] | -1;
  if (on!=0 && on!=1) return false;
  int level=light["brightness"] | -1;
  if (!on && level<=0) level=light["dft_on_state"]["brightness"] | -1;
  lamp.level=level>=1 && level<=100?level:-1;
  lamp.on=on==1;
  int dbm=info["rssi"] | 0;
  lamp.rssi=dbm<0 && dbm>=-127?dbm:0;
  lamp.mark(millis());
  return true;
}

bool send(const IPAddress& ip,const Command& cmd) {
  JsonDocument doc;
  char message[192];
  return makeRequest(message,sizeof(message),cmd.power,cmd.level) &&
         exchange(ip,message,doc) && (doc[service][transition]["err_code"] | -1)==0;
}

void run(void*) {
  uint32_t pollAt[count]={}, ticket[count]={};
  int cursor=0;
  for (;;) {
    if (ulTaskNotifyTake(pdTRUE,0)) memset(pollAt,0,sizeof(pollAt));
    int i=-1;
    Command cmd;
    // Prioritize the user's actions over polling. Only the newest target per bulb is kept.
    for (int n=0;n<count;n++) {
      int k=(cursor+n)%count;
      if (xQueueReceive(commands[k],&cmd,0)==pdTRUE) { i=k; ticket[k]=cmd.ticket; break; }
    }
    if (i<0) {
      for (int n=0;n<count;n++) {
        int k=(cursor+n)%count;
        if (!pollAt[k] || int32_t(millis()-pollAt[k])>=0) { i=k; break; }
      }
    }
    if (i<0) { delay(25); continue; }
    cursor=(i+1)%count;
    const Bulb& b=bulbs[i];
    Report r;
    r.ticket=ticket[i];
    snprintf(r.lamp.name,sizeof(r.lamp.name),"%.16s",b.name);
    IPAddress ip;
    if (resolve(b,ip) && readBulb(b,ip,r.lamp) && cmd.ticket) {
      // Confirm identity before writing. Never replay stale requests after a dropout.
      if (millis()-cmd.sent<MAX_AGE && !uxQueueMessagesWaiting(commands[i])) {
        bool ack=send(ip,cmd);
        if (ack) delay(85);
        r.lamp.live=false;
        if (readBulb(b,ip,r.lamp)) {
          r.lamp.failed=!ack || r.lamp.on!=bool(cmd.power) ||
                        (cmd.level>0 && abs(r.lamp.level-cmd.level)>1);
        }
      } else r.lamp.failed=true;
    }
    xQueueOverwrite(reports[i],&r);
    pollAt[i]=millis()+(r.lamp.live?6000:4000);
  }
}

void submit(int i,bool on,int level) {
  if (!worker || i<0 || i>=count || !desk::state.lamps[i].live) return;
  Command& cmd=latest[i];
  if (!++cmd.ticket) ++cmd.ticket;
  cmd.sent=millis(); cmd.power=on; cmd.level=level;
  desk::state.lamps[i].pending=true;
  xQueueOverwrite(commands[i],&cmd);
}
}  // namespace

void begin() {
  desk::state.direct=true;
  desk::state.count=count;
  for (int i=0;i<count;i++) {
    snprintf(desk::state.lamps[i].name,sizeof(desk::state.lamps[i].name),"%.16s",bulbs[i].name);
    commands[i]=xQueueCreate(1,sizeof(Command));
    reports[i]=xQueueCreate(1,sizeof(Report));
    if (!commands[i] || !reports[i]) { Serial.println("[lights] queue unavailable"); return; }
  }
  if (xTaskCreatePinnedToCore(run,"kl135",8192,nullptr,1,&worker,0)!=pdPASS)
    Serial.println("[lights] task unavailable");
}
void update() {
  if (!worker) return;
  for (int i=0;i<count;i++) {
    Report r;
    if (xQueueReceive(reports[i],&r,0)==pdTRUE && r.ticket==latest[i].ticket)
      desk::state.lamps[i]=r.lamp;
  }
}
void power(int i,bool on) { submit(i,on,-1); }
void adjust(int i,int delta) {
  if (i<0 || i>=count) return;
  const auto& lamp=desk::state.lamps[i];
  int old=lamp.pending && latest[i].level>=1 ? latest[i].level : lamp.level;
  if (old>0) submit(i,true,desk::bounded(old+delta,1,100));
}
void refresh() { if (worker) xTaskNotifyGive(worker); }
}  // namespace kl135
#else
namespace kl135 {
void begin() {}
void update() {}
void power(int,bool) {}
void adjust(int,int) {}
void refresh() {}
}
#endif
