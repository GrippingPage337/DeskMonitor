#include "net.h"

#include <ArduinoOTA.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include "certs.h"
#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy secrets.example.h to secrets.h (same folder) and fill in your Wi-Fi and backend details."
#endif

namespace net {

void (*onOtaProgress)(int percent) = nullptr;

namespace {

SemaphoreHandle_t lock = nullptr;
TaskHandle_t fetchTask = nullptr;

String pending;
bool havePending = false;
char problem[40] = "";
volatile bool wantFresh = false;
volatile bool fetching = false;
uint32_t lastGoodMs = 0;
bool everGood = false;

bool otaStarted = false;
volatile bool otaRunning = false;
volatile int otaPercent = 0;
uint32_t lastReconnect = 0;

void setProblem(const char* msg) {
  xSemaphoreTake(lock, portMAX_DELAY);
  strncpy(problem, msg, sizeof(problem) - 1);
  problem[sizeof(problem) - 1] = 0;
  xSemaphoreGive(lock);
}

String urlEncode(const char* s) {
  static const char* hex = "0123456789ABCDEF";
  String out;
  for (; *s; s++) {
    char ch = *s;
    if (isalnum((unsigned char)ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~') {
      out += ch;
    } else {
      out += '%';
      out += hex[(ch >> 4) & 0xF];
      out += hex[ch & 0xF];
    }
  }
  return out;
}

bool doFetch(bool fresh, String& body, char* err, size_t n) {
  WiFiClientSecure client;
  client.setCACert(GOOGLE_ROOT_CAS);  // verify; never setInsecure()
  HTTPClient http;
  // script.google.com answers with a 302 to script.googleusercontent.com.
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(20000);
  http.setUserAgent("DeskMonitor");
  String url = String(BACKEND_URL) + "?key=" + urlEncode(BACKEND_KEY);
  if (fresh) url += "&fresh=1";
  if (!http.begin(client, url)) {
    snprintf(err, n, "Bad backend URL");
    return false;
  }
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    if (code < 0) snprintf(err, n, "Fetch failed (%d)", code);
    else snprintf(err, n, "Backend HTTP %d", code);
    http.end();
    return false;
  }
  body = http.getString();
  http.end();
  if (body.length() == 0) {
    snprintf(err, n, "Empty reply");
    return false;
  }
  return true;
}

void fetchLoop(void*) {
  uint32_t waitMs = 2000;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitMs));
    if (WiFi.status() != WL_CONNECTED) {
      waitMs = 3000;
      continue;
    }
    bool fresh = wantFresh;
    wantFresh = false;
    fetching = true;
    String body;
    char err[40] = "";
    bool ok = doFetch(fresh, body, err, sizeof(err));
    fetching = false;
    if (ok) {
      xSemaphoreTake(lock, portMAX_DELAY);
      pending = body;
      havePending = true;
      xSemaphoreGive(lock);
      waitMs = FETCH_INTERVAL_MS;
    } else {
      Serial.printf("[net] %s\n", err);
      setProblem(err);
      waitMs = FETCH_RETRY_MS;
    }
  }
}

void startOta() {
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    otaRunning = true;
    otaPercent = 0;
    if (onOtaProgress) onOtaProgress(0);
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    int p = total ? (int)(done * 100ULL / total) : 0;
    if (p != otaPercent) {
      otaPercent = p;
      if (onOtaProgress) onOtaProgress(p);
    }
  });
  ArduinoOTA.onEnd([]() { otaRunning = false; });
  ArduinoOTA.onError([](ota_error_t e) {
    otaRunning = false;
    char m[32];
    snprintf(m, sizeof(m), "OTA failed (%d)", (int)e);
    setProblem(m);
  });
  ArduinoOTA.begin();
  otaStarted = true;
  Serial.printf("[net] OTA ready at %s.local (%s)\n", HOSTNAME, WiFi.localIP().toString().c_str());
}

}  // namespace

void begin() {
  lock = xSemaphoreCreateMutex();
#if defined(DESK_AP_NAME) && defined(DESK_AP_PASSWORD)
  static_assert(sizeof(DESK_AP_PASSWORD)-1 >= 12 && sizeof(DESK_AP_PASSWORD)-1 <= 63,
                "Choose a private hotspot password of 12 to 63 characters");
  WiFi.mode(WIFI_AP_STA);
  if (!WiFi.softAP(DESK_AP_NAME, DESK_AP_PASSWORD,1,0,5)) Serial.println("[net] hotspot failed");
#else
  WiFi.mode(WIFI_STA);
#endif
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  if (strlen(WIFI_SSID) && strcmp(WIFI_SSID,"your-wifi-name")) WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTzTime(TZ_POSIX, NTP_SERVER_1, NTP_SERVER_2);
  if (strlen(BACKEND_URL) && !strstr(BACKEND_URL,"XXXXXXXX"))
    xTaskCreatePinnedToCore(fetchLoop, "fetch", 12288, nullptr, 1, &fetchTask, 0);
}

void loop() {
  bool up = WiFi.status() == WL_CONNECTED;
  if (!PHONE_DISPLAY && up && !otaStarted && strlen(OTA_PASSWORD)>=12 && strcmp(OTA_PASSWORD,"choose-an-ota-password")) startOta();
  if (otaStarted) ArduinoOTA.handle();
  if (!up && strlen(WIFI_SSID) && strcmp(WIFI_SSID,"your-wifi-name") && millis() - lastReconnect > 30000) {
    lastReconnect = millis();
    WiFi.reconnect();
  }
}

void requestFetch(bool fresh) {
  if (fresh) wantFresh = true;
  if (fetchTask) xTaskNotifyGive(fetchTask);
}

bool takePayload(String& out) {
  bool got = false;
  xSemaphoreTake(lock, portMAX_DELAY);
  if (havePending) {
    out = pending;
    pending = String();
    havePending = false;
    got = true;
  }
  xSemaphoreGive(lock);
  return got;
}

void reportProblem(const char* msg) { setProblem(msg); }

void reportGood() {
  lastGoodMs = millis();
  everGood = true;
  setProblem("");
}

NetStatus status() {
  NetStatus s;
  s.wifi = WiFi.status() == WL_CONNECTED;
  s.fetching = fetching;
  s.ageMinutes = everGood ? (int)((millis() - lastGoodMs) / 60000UL) : -1;
  xSemaphoreTake(lock, portMAX_DELAY);
  strncpy(s.problem, problem, sizeof(s.problem) - 1);
  s.problem[sizeof(s.problem) - 1] = 0;
  xSemaphoreGive(lock);
  return s;
}

bool timeValid() { return time(nullptr) > 1700000000; }

bool otaActive(int* percent) {
  if (percent) *percent = otaPercent;
  return otaRunning;
}

bool loadCachedPayload(String& out) {
  Preferences p;
  if (!p.begin("deskmon", true)) return false;
  size_t len = p.getBytesLength("json");
  bool ok = false;
  if (len > 0 && len < 16384) {
    char* buf = (char*)malloc(len + 1);
    if (buf) {
      p.getBytes("json", buf, len);
      buf[len] = 0;
      out = buf;
      free(buf);
      ok = true;
    }
  }
  p.end();
  return ok;
}

void saveCachedPayload(const String& json) {
  Preferences p;
  if (!p.begin("deskmon", false)) return;
  p.putBytes("json", json.c_str(), json.length());
  p.end();
}

}  // namespace net
