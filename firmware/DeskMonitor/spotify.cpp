#include "spotify.h"
#if __has_include("spotify_private.h")
#include "spotify_private.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_http_client.h>
#include "music_ca.h"
#include <atomic>

namespace spotify {
struct Request { Action action; int delta; uint32_t at; };
static QueueHandle_t commands, reports;
static std::atomic<bool> shown{false};
static String bearer, refresh, body;
static uint32_t expires, backoff;
static int retry;
static desk::Music current;
static esp_err_t event(esp_http_client_event_t* e) {
  if (e->event_id==HTTP_EVENT_ON_HEADER && !strcasecmp(e->header_key,"Retry-After"))
    retry=desk::bounded(atoi(e->header_value),1,86400);
  if (e->event_id==HTTP_EVENT_ON_DATA && e->data_len>0) {
    if (body.length()+e->data_len>65536 || !body.concat((const char*)e->data,e->data_len)) return ESP_FAIL;
  }
  return ESP_OK;
}
static int http(esp_http_client_method_t method,const String& url,const char* form=nullptr) {
  body=""; retry=60;
  esp_http_client_config_t cfg{};
  cfg.url=url.c_str(); cfg.timeout_ms=6500; cfg.disable_auto_redirect=true;
  cfg.cert_pem=MUSIC_CA; cfg.event_handler=event;
  cfg.buffer_size_tx=2048;
  auto h=esp_http_client_init(&cfg);
  if (!h) return -1;
  esp_http_client_set_method(h,method);
  if (form) {
    esp_http_client_set_header(h,"Content-Type","application/x-www-form-urlencoded");
    esp_http_client_set_post_field(h,form,strlen(form));
  } else {
    esp_http_client_set_header(h,"Authorization",bearer.c_str());
    if (method!=HTTP_METHOD_GET) esp_http_client_set_header(h,"Content-Length","0");
  }
  int code=esp_http_client_perform(h)==ESP_OK ? esp_http_client_get_status_code(h) : -1;
  esp_http_client_cleanup(h);
  if (code==429) backoff=millis()+retry*1000UL;
  return code;
}
static String encode(const String& token) {
  String out;
  for (size_t i=0;i<token.length();i++) {
    unsigned char c=token[i];
    if (isalnum(c)||c=='-'||c=='_') out+=(char)c;
    else { char s[4]; snprintf(s,sizeof(s),"%%%02X",c); out+=s; }
  }
  return out;
}
static void report(const char* status) {
  current=desk::Music{};
  snprintf(current.info,sizeof(current.info),"%s",status);
  xQueueOverwrite(reports,&current);
}
static bool token() {
  if (bearer.length() && int32_t(expires-millis())>0) return true;
  String form=String("grant_type=refresh_token&client_id=")+SPOTIFY_CLIENT+"&refresh_token="+encode(refresh);
  int code=http(HTTP_METHOD_POST,"https://accounts.spotify.com/api/token",form.c_str());
  JsonDocument d;
  if (code!=200 || deserializeJson(d,body) || !d["access_token"].is<const char*>()) {
    report(code==400?"Pair Spotify again":code==429?"Rate limited":"Login unavailable");
    if (code==400) backoff=millis()+300000;
    return false;
  }
  bearer=String("Bearer ")+d["access_token"].as<const char*>();
  expires=millis()+1000UL*desk::bounded((d["expires_in"]|3600)-90,30,3600);
  if (d["refresh_token"].is<const char*>()) {
    refresh=d["refresh_token"].as<const char*>();
    Preferences p;
    if (p.begin("dm-spotify",false)) { p.putString(SPOTIFY_KEY,refresh); p.end(); }
  }
  return true;
}
static bool player(const Request* cmd) {
  String url="https://api.spotify.com/v1/me/player";
  auto method=HTTP_METHOD_GET;
  if (cmd) {
    if (!current.live || !current.state || millis()-current.stamp>15000) return false;
    method=HTTP_METHOD_PUT;
    if (cmd->action==Next) { method=HTTP_METHOD_POST; url+="/next"; }
    else if (cmd->action==Toggle) url+=(current.state==2?"/pause":"/play");
    else {
      if (current.volume<0) return false;
      url+="/volume?volume_percent=";
      url+=String(desk::bounded(current.volume+cmd->delta,0,100));
    }
  }
  if (!token()) return false;
  int code=http(method,url);
  if (code==401) {
    bearer="";
    if (!token()) return false;
    code=http(method,url);
  }
  if (cmd && code>=200 && code<300) return true;
  if (code!=200) {
    report(code==204||code==404?"Start Spotify on a device":code==403?"Check Premium or device":
      code==429?"Rate limited":code==401?"Pair Spotify again":"Connection failed");
    return false;
  }
  JsonDocument d, f;
  f["is_playing"]=f["progress_ms"]=true;
  f["device"]["volume_percent"]=f["device"]["supports_volume"]=f["device"]["is_restricted"]=true;
  f["item"]["duration_ms"]=f["item"]["name"]=f["item"]["artists"][0]["name"]=true;
  if (deserializeJson(d,body,DeserializationOption::Filter(f)) || d["item"].isNull()) {
    report("Start a song in Spotify"); return false;
  }
  if (d["device"]["is_restricted"]|false) { report("Restricted device"); return false; }
  current=desk::Music{};
  current.state=(d["is_playing"]|false)?2:1;
  if (d["device"]["supports_volume"]|false) current.volume=d["device"]["volume_percent"]|-1;
  current.progress=d["progress_ms"]|0u; current.duration=d["item"]["duration_ms"]|0u;
  snprintf(current.title,sizeof(current.title),"%.48s",d["item"]["name"]|"Track");
  snprintf(current.artist,sizeof(current.artist),"%.40s",d["item"]["artists"][0]["name"]|"Spotify");
  current.mark(millis());
  strcpy(current.info,"Refreshing...");
  xQueueOverwrite(reports,&current);
  return true;
}
static void task(void*) {
  Preferences p;
  refresh=SPOTIFY_REFRESH;
  if (p.begin("dm-spotify",true)) { refresh=p.getString(SPOTIFY_KEY,refresh); p.end(); }
  uint32_t due=0;
  bool last=false;
  for (;;) {
    Request cmd{};
    bool have=xQueueReceive(commands,&cmd,pdMS_TO_TICKS(100))==pdTRUE;
    if (!shown.load()) { last=false; continue; }
    uint32_t now=millis();
    if (backoff && int32_t(backoff-now)>0) continue;
    backoff=0;
    if (!have && last && int32_t(due-now)>0) continue;
    last=true;
    due=now+4000;
    if (WiFi.status()!=WL_CONNECTED) { report("Connect home Wi-Fi"); continue; }
    if (time(nullptr)<1700000000) { report("Waiting for clock"); continue; }
    if (have && cmd.action==Volume) {
      delay(120);
      Request more;
      while (xQueuePeek(commands,&more,0)==pdTRUE && more.action==Volume) {
        xQueueReceive(commands,&more,0); cmd.delta+=more.delta;
      }
      cmd.delta=desk::bounded(cmd.delta,-20,20);
    }
    if (have && millis()-cmd.at<2500) {
      if (!player(&cmd)) continue;
      delay(300);
    }
    bool ok=player(nullptr);
    due=millis()+(ok?4000:9000);
  }
}
void begin() {
  commands=xQueueCreate(12,sizeof(Request)); reports=xQueueCreate(1,sizeof(desk::Music));
  if (commands && reports && xTaskCreatePinnedToCore(task,"spotify",12288,nullptr,1,nullptr,0)==pdPASS)
    strcpy(desk::state.music.info,"Connecting...");
  else strcpy(desk::state.music.info,"Not enough memory");
}
bool update(bool visible,desk::Music& music) {
  shown.store(visible);
  return reports && xQueueReceive(reports,&music,0)==pdTRUE;
}
void send(Action a,int delta) {
  Request r{a,delta,millis()};
  if (commands) xQueueSend(commands,&r,0);
}
}
#else
namespace spotify {
void begin() {}
bool update(bool,desk::Music&) { return false; }
void send(Action,int) {}
}
#endif
