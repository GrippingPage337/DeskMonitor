#include "printer_ble.h"

#include <Arduino.h>

#include "config.h"

#if !ENABLE_PRINTER

namespace printer {
void begin() {}
bool start(const AppData&, int32_t) { return false; }
PrintStatus status() { return PrintStatus{}; }  // Disabled
}  // namespace printer

#else

#include <NimBLEDevice.h>

#include "printer_proto.h"
#include "strips.h"

namespace printer {
namespace {

using namespace catprinter;

const NimBLEUUID SERVICE_UUID("0000ae30-0000-1000-8000-00805f9b34fb");
const NimBLEUUID WRITE_UUID("0000ae01-0000-1000-8000-00805f9b34fb");
const NimBLEUUID NOTIFY_UUID("0000ae02-0000-1000-8000-00805f9b34fb");

SemaphoreHandle_t lock = nullptr;
PrintStatus st;
AppData jobData;
int32_t jobMonday = 0;
volatile bool running = false;
volatile bool paused = false;

void setState(PrintState s, uint8_t pct, const char* msg) {
  xSemaphoreTake(lock, portMAX_DELAY);
  st.state = s;
  st.percent = pct;
  strncpy(st.message, msg ? msg : "", sizeof(st.message) - 1);
  st.message[sizeof(st.message) - 1] = 0;
  xSemaphoreGive(lock);
}

// Collects packets and writes them in MTU-sized chunks.
class Sender {
 public:
  Sender(NimBLERemoteCharacteristic* ch, size_t chunk) : ch_(ch), chunk_(chunk > sizeof(buf_) ? sizeof(buf_) : chunk) {}

  bool add(const uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; i++) {
      buf_[len_++] = p[i];
      if (len_ == chunk_ && !flush()) return false;
    }
    return true;
  }

  bool flush() {
    if (!len_) return true;
    // Respect the printer's flow control (AE 10 = pause).
    uint32_t t0 = millis();
    while (paused) {
      if (millis() - t0 > 10000) return false;
      vTaskDelay(pdMS_TO_TICKS(5));
    }
    for (int attempt = 0; attempt < 20; attempt++) {
      if (ch_->writeValue(buf_, len_, false)) {
        len_ = 0;
        vTaskDelay(pdMS_TO_TICKS(4));
        return true;
      }
      vTaskDelay(pdMS_TO_TICKS(10));
    }
    return false;
  }

 private:
  NimBLERemoteCharacteristic* ch_;
  size_t chunk_;
  uint8_t buf_[244];
  size_t len_ = 0;
};

const NimBLEAdvertisedDevice* findPrinter() {
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  NimBLEScanResults res = scan->getResults(6000, false);
  for (int i = 0; i < res.getCount(); i++) {
    const NimBLEAdvertisedDevice* d = res.getDevice(i);
    // A nearby printer with the same service may belong to somebody else.
    if (d && d->getName() == PRINTER_NAME) return d;
  }
  return nullptr;
}

bool sendJob(Sender& tx, LGFX_Sprite& paper) {
  uint8_t pkt[MAX_PACKET];
  size_t n;
  uint8_t zero = 0, line[LINE_BYTES];
  static bool px[384];

  n = packet(DEVICE_STATE, &zero, 1, pkt); if (!tx.add(pkt, n)) return false;
  n = packetU8(QUALITY, 0x33, pkt);        if (!tx.add(pkt, n)) return false;
  n = packet(LATTICE, LATTICE_START, sizeof(LATTICE_START), pkt); if (!tx.add(pkt, n)) return false;
  n = packetU16(ENERGY, PRINTER_ENERGY, pkt); if (!tx.add(pkt, n)) return false;
  n = packetU8(PRINT_TYPE, 0x00, pkt);       if (!tx.add(pkt, n)) return false;
  n = packetU8(SPEED, PRINTER_SPEED_IMAGE, pkt); if (!tx.add(pkt, n)) return false;

  // An all-white first line, then the image.
  memset(line, 0, sizeof(line));
  n = packet(RAW_LINE, line, LINE_BYTES, pkt);
  if (!tx.add(pkt, n)) return false;
  const int rows = paper.height();
  for (int y = 0; y < rows; y++) {
    for (int x = 0; x < 384; x++) px[x] = paper.readPixelValue(x, y) != 0;
    packLine(px, line);
    n = packet(RAW_LINE, line, LINE_BYTES, pkt);
    if (!tx.add(pkt, n)) return false;
    if ((y & 15) == 0) setState(PrintState::Printing, (uint8_t)(y * 100 / rows), "");
  }

  n = packetU8(SPEED, PRINTER_SPEED_FEED, pkt); if (!tx.add(pkt, n)) return false;
  n = packetU16(FEED, 0x30, pkt);              if (!tx.add(pkt, n)) return false;
  n = packetU16(FEED, 0x30, pkt);              if (!tx.add(pkt, n)) return false;
  n = packet(LATTICE, LATTICE_END, sizeof(LATTICE_END), pkt); if (!tx.add(pkt, n)) return false;
  n = packet(DEVICE_STATE, &zero, 1, pkt);     if (!tx.add(pkt, n)) return false;
  return tx.flush();
}

void job(void*) {
  setState(PrintState::Connecting, 0, "");

  LGFX_Sprite paper;
  paper.setColorDepth(1);
  paper.setPsram(true);
  if (!paper.createSprite(strips::PAPER_W, strips::JOB_H)) {
    setState(PrintState::Failed, 0, "Not enough memory");
    running = false;
    vTaskDelete(nullptr);
    return;
  }
  strips::renderWeek(paper, jobData, jobMonday);

  const char* fail = nullptr;
  NimBLEDevice::init("");
  NimBLEClient* client = nullptr;
  const NimBLEAdvertisedDevice* dev = findPrinter();
  if (!dev) fail = "Printer not found (on?)";

  if (!fail) {
    client = NimBLEDevice::createClient();
    if (!client) fail = "No BLE client";
    else {
      client->setConnectTimeout(8000);
      if (!client->connect(dev)) fail = "Couldn't connect";
    }
  }
  NimBLERemoteCharacteristic* wr = nullptr;
  if (!fail) {
    NimBLERemoteService* svc = client->getService(SERVICE_UUID);
    if (svc) {
      wr = svc->getCharacteristic(WRITE_UUID);
      NimBLERemoteCharacteristic* nt = svc->getCharacteristic(NOTIFY_UUID);
      if (nt && nt->canNotify()) {
        nt->subscribe(true, [](NimBLERemoteCharacteristic*, uint8_t* data, size_t len, bool) {
          bool p;
          if (parseFlow(data, len, &p)) paused = p;
        });
      }
    }
    if (!wr) fail = "Printer service missing";
  }
  if (!fail) {
    paused = false;
    size_t mtu = client->getMTU();
    size_t chunk = mtu > 23 ? mtu - 3 : 20;
    Sender tx(wr, chunk);
    setState(PrintState::Printing, 0, "");
    if (!sendJob(tx, paper)) fail = "Lost the printer";
    vTaskDelay(pdMS_TO_TICKS(1500));  // let the last lines print before disconnecting
  }

  if (client) {
    if (client->isConnected()) client->disconnect();
    NimBLEDevice::deleteClient(client);
  }
  NimBLEDevice::deinit(true);
  paper.deleteSprite();

  if (fail) setState(PrintState::Failed, 0, fail);
  else setState(PrintState::Done, 100, "");
  running = false;
  vTaskDelete(nullptr);
}

}  // namespace

void begin() {
  lock = xSemaphoreCreateMutex();
  setState(PrintState::Idle, 0, "");
}

bool start(const AppData& d, int32_t monday) {
  if (running || !weekReady(d, monday)) return false;
  jobData = d;
  jobMonday = monday;
  running = true;
  if (xTaskCreatePinnedToCore(job, "print", 8192, nullptr, 1, nullptr, 0) != pdPASS) {
    running = false;
    setState(PrintState::Failed, 0, "Couldn't start");
    return false;
  }
  return true;
}

PrintStatus status() {
  xSemaphoreTake(lock, portMAX_DELAY);
  PrintStatus s = st;
  xSemaphoreGive(lock);
  return s;
}

}  // namespace printer

#endif  // ENABLE_PRINTER
