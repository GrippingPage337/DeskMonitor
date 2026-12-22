// Read-only Moonraker. No movement, upload or print commands.
#include "qidi.h"
#include "secrets.h"
#ifdef QIDI_URL
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <HTTPClient.h>

namespace qidi {
namespace {
TaskHandle_t worker=nullptr;
QueueHandle_t reports=nullptr;

bool fetch(desk::Job& j) {
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(2400);
  http.setTimeout(3000);
  http.useHTTP10(true);
  if (!http.begin(client, QIDI_URL "/printer/objects/query?print_stats&display_status&virtual_sdcard&extruder=temperature&heater_bed=temperature")) return false;
  if (http.GET()!=HTTP_CODE_OK || http.getSize()>16384) { http.end(); return false; }
  JsonDocument doc;
  auto err=deserializeJson(doc,http.getStream());
  http.end();
  if (err) return false;
  JsonObjectConst st=doc["result"]["status"].as<JsonObjectConst>();
  JsonObjectConst stats=st["print_stats"].as<JsonObjectConst>();
  if (!stats["state"].is<const char*>()) return false;
  snprintf(j.state,sizeof(j.state),"%.17s",stats["state"].as<const char*>());
  const char* file=stats["filename"] | "";
  const char* tail=strrchr(file,'/');
  snprintf(j.file,sizeof(j.file),"%.45s",tail ? tail+1 : file);
  float frac=st["display_status"]["progress"] | -1.0f;
  if (frac<=0) frac=st["virtual_sdcard"]["progress"] | frac;
  if (frac>=0 && frac<=1) j.progress=int(roundf(100*frac));
  if (!strcmp(j.state,"complete")) j.progress=100;
  j.nozzle=int(roundf(st["extruder"]["temperature"] | -1.0f));
  j.bed=int(roundf(st["heater_bed"]["temperature"] | -1.0f));
  float elapsed=stats["print_duration"] | 0.0f;
  if (!strcmp(j.state,"printing") && frac>=.02f && frac<1 && elapsed>0) {
    j.remaining=int(ceilf(elapsed*(1-frac)/(60*frac)));
  }
  return true;
}
void poll(void*) {
  for (;;) {
    desk::Job j;
    j.configured=true;
    if (WiFi.status()==WL_CONNECTED && fetch(j)) j.mark(millis());
    xQueueOverwrite(reports,&j);
    ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(10000));
  }
}
}  // namespace
void begin(desk::Job& j) {
  j.configured=true;
  reports=xQueueCreate(1,sizeof(desk::Job));
  if (reports) xTaskCreatePinnedToCore(poll,"qidi",8192,nullptr,1,&worker,0);
}
void refresh() { if (worker) xTaskNotifyGive(worker); }
bool take(desk::Job& j) { return reports && xQueueReceive(reports,&j,0)==pdTRUE; }
}  // namespace qidi
#else
namespace qidi {
void begin(desk::Job&) {}
void refresh() {}
bool take(desk::Job&) { return false; }
}
#endif
