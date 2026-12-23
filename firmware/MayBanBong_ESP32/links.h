// =====================================================================
//  links.h — Các kênh kết nối: USB Serial, Bluetooth BLE (Nordic UART),
//  Bluetooth SPP (app Android cũ) và WiFi (web + API cho app).
//  Mọi lệnh đều được xử lý trong loop() -> không tranh chấp dữ liệu
//  giữa các luồng (bản cũ gọi xử lý lệnh ngay trong callback BLE).
// =====================================================================
#pragma once
#include <Arduino.h>
#include "protocol.h"

#if ENABLE_WIFI
#include <WiFi.h>
#include <WebServer.h>
#include "webapp.h"
#endif
#if ENABLE_BLE
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>
#endif
#if ENABLE_BT_CLASSIC
#include <BluetoothSerial.h>
#endif

extern Protocol proto;

// ---------- Nhật ký vòng: app WiFi đọc lại các dòng mới ----------
class LogRing {
 public:
  void add(const char* s) {
    char* d = buf_[head_ % N];
    strncpy(d, s, W - 1);
    d[W - 1] = 0;
    head_++;
    proto.logSeq = head_;
  }
  void dump(String& out, uint32_t since) const {
    uint32_t start = head_ > N ? head_ - N : 0;
    if (since > start) start = since;
    for (uint32_t i = start; i < head_; i++) { out += buf_[i % N]; out += '\n'; }
  }
  uint32_t seq() const { return head_; }
 private:
  static const int N = 48, W = 128;
  char buf_[N][W];
  uint32_t head_ = 0;
};
static LogRing logRing;

// ---------- Ghép ký tự thành dòng lệnh ----------
struct LineBuf {
  char b[192];
  uint8_t n = 0;
  bool feed(char c) {  // true khi nhận đủ 1 dòng (nằm trong b)
    if (c == '\n' || c == '\r') {
      if (!n) return false;
      b[n] = 0;
      n = 0;
      return true;
    }
    if (n < sizeof(b) - 1) b[n++] = c;
    return false;
  }
};

// ======================= BLUETOOTH BLE =======================
#if ENABLE_BLE
#define NUS_SERVICE "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX      "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"   // app -> ESP32
#define NUS_TX      "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"   // ESP32 -> app

static BLEServer* bleServer = nullptr;
static BLECharacteristic* bleTx = nullptr;
static volatile bool bleConnected = false, bleDropped = false;
static volatile uint16_t bleMtu = 23;
static QueueHandle_t bleRxQ = nullptr;
static LineBuf bleLine;
static char bleOut[3072];                // hàng đợi gửi (chỉ dùng trong loop)
static size_t bleHead = 0, bleTail = 0;
static uint32_t bleLastDrain = 0, bleAdvertiseAt = 0;

class BleServerCb : public BLEServerCallbacks {
  void onConnect(BLEServer*, esp_ble_gatts_cb_param_t*) override {
    bleMtu = 23;
    bleConnected = true;
    BLEDevice::getAdvertising()->stop();   // độc quyền 1 thiết bị
  }
  void onDisconnect(BLEServer*, esp_ble_gatts_cb_param_t*) override {
    bleConnected = false;
    bleDropped = true;
  }
  void onMtuChanged(BLEServer*, esp_ble_gatts_cb_param_t* p) override { bleMtu = p->mtu.mtu; }
};

class BleRxCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {  // chạy ở luồng Bluetooth: chỉ chép vào hàng đợi
    auto v = c->getValue();   // String (core 3.x) hoặc std::string (core 2.x)
    for (size_t i = 0; i < v.length(); i++) {
      char ch = v[i];
      xQueueSend(bleRxQ, &ch, 0);
    }
  }
};

static void bleSendLine(const char* s) {
  if (!bleConnected) return;
  size_t len = strlen(s) + 1;
  size_t used = (bleHead + sizeof(bleOut) - bleTail) % sizeof(bleOut);
  if (used + len >= sizeof(bleOut)) return;   // đầy: bỏ cả dòng, không gửi nửa dòng
  for (size_t i = 0; i < len; i++) {
    bleOut[bleHead] = (i + 1 == len) ? '\n' : s[i];
    bleHead = (bleHead + 1) % sizeof(bleOut);
  }
}

// Cắt dữ liệu theo MTU đã thoả thuận (bản cũ cắt 60 byte -> bị mất chữ khi MTU = 23)
static void bleDrain(uint32_t now) {
  if (!bleConnected) { bleHead = bleTail = 0; return; }
  if (now - bleLastDrain < 8) return;
  bleLastDrain = now;
  uint8_t chunk[244];
  size_t maxLen = bleMtu > 23 ? bleMtu - 3 : 20;
  if (maxLen > sizeof(chunk)) maxLen = sizeof(chunk);
  for (int k = 0; k < 4 && bleTail != bleHead; k++) {
    size_t n = 0;
    while (n < maxLen && bleTail != bleHead) {
      chunk[n++] = bleOut[bleTail];
      bleTail = (bleTail + 1) % sizeof(bleOut);
    }
    bleTx->setValue(chunk, n);
    bleTx->notify();
  }
}

static void bleBegin() {
  bleRxQ = xQueueCreate(512, sizeof(char));
  BLEDevice::init(DEVICE_NAME);
  BLEDevice::setMTU(247);
  bleServer = BLEDevice::createServer();
  bleServer->setCallbacks(new BleServerCb());
  BLEService* svc = bleServer->createService(NUS_SERVICE);
  bleTx = svc->createCharacteristic(NUS_TX, BLECharacteristic::PROPERTY_NOTIFY);
  bleTx->addDescriptor(new BLE2902());
  BLECharacteristic* rx = svc->createCharacteristic(
      NUS_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new BleRxCb());
  svc->start();

  // Gói quảng bá tối đa 31 byte: UUID 128-bit (18 B) ở gói chính, tên ở gói phản hồi.
  // (Bản cũ nhét cả hai vào 1 gói = 34 B nên UUID bị thư viện âm thầm bỏ đi.)
  BLEAdvertising* adv = BLEDevice::getAdvertising();
  BLEAdvertisementData main, scan;
  main.setFlags(0x06);
  main.setCompleteServices(BLEUUID(NUS_SERVICE));
  scan.setName(DEVICE_NAME);
  adv->setAdvertisementData(main);
  adv->setScanResponseData(scan);
  BLEDevice::startAdvertising();
}
#endif

// ======================= BLUETOOTH SPP (app .apk cũ) =======================
#if ENABLE_BT_CLASSIC
static BluetoothSerial SerialBT;
static LineBuf sppLine;
static bool sppWasConnected = false;
#endif

// ======================= Gửi dữ liệu tới từng kênh =======================
#if ENABLE_WIFI
static String* webReply = nullptr;  // bộ đệm phản hồi của yêu cầu HTTP đang xử lý
#endif

static void rawSend(int link, const char* s) {
  switch (link) {
    case LINK_USB: Serial.println(s); break;
#if ENABLE_BLE
    case LINK_BLE: bleSendLine(s); break;
#endif
#if ENABLE_BT_CLASSIC
    case LINK_SPP: if (SerialBT.hasClient()) SerialBT.println(s); break;
#endif
#if ENABLE_WIFI
    case LINK_WEB: if (webReply) { *webReply += s; *webReply += '\n'; } break;
#endif
    default: break;
  }
}

// Gửi tới đúng 1 kênh (telemetry định kỳ)
class LinkSink : public Sink {
 public:
  explicit LinkSink(int l) : l_(l) {}
  void line(const char* s) override { rawSend(l_, s); }
 private:
  int l_;
};

// Trả lời kênh gửi lệnh + chép dòng chữ vào nhật ký chung và cổng USB
class ReplySink : public Sink {
 public:
  explicit ReplySink(int l) : l_(l) {}
  void line(const char* s) override {
    rawSend(l_, s);
    if (s[0] != '{') {
      logRing.add(s);
      if (l_ != LINK_USB) Serial.println(s);
    }
  }
 private:
  int l_;
};

// Thông báo cho tất cả kênh đang kết nối (VD: dừng an toàn)
class BroadcastSink : public Sink {
 public:
  void line(const char* s) override {
    logRing.add(s);
    Serial.println(s);
#if ENABLE_BLE
    bleSendLine(s);
#endif
#if ENABLE_BT_CLASSIC
    if (SerialBT.hasClient()) SerialBT.println(s);
#endif
  }
};
static BroadcastSink broadcast;

// ======================= WiFi + Web =======================
#if ENABLE_WIFI
static WebServer web(80);

static void apiHeaders() {
  web.sendHeader("Access-Control-Allow-Origin", "*");          // app mở từ file vẫn gọi được
  web.sendHeader("Access-Control-Allow-Private-Network", "true");
  web.sendHeader("Cache-Control", "no-store");
}

static void webRun(const String& line) {
  String reply;
  reply.reserve(600);
  webReply = &reply;
  ReplySink out(LINK_WEB);
  proto.handleLine(LINK_WEB, line.c_str(), out, millis());
  webReply = nullptr;
  apiHeaders();
  web.send(200, "text/plain; charset=utf-8", reply);
}

static void webState() {
  String reply;
  webReply = &reply;
  LinkSink out(LINK_WEB);
  proto.telemetry(out, "tele", 0);
  webReply = nullptr;
  apiHeaders();
  web.send(200, "application/json", reply);
}

static void wifiBegin() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  const char* pass = strlen(WIFI_AP_PASS) >= 8 ? WIFI_AP_PASS : nullptr;
  if (!WiFi.softAP(DEVICE_NAME, pass, WIFI_CHANNEL, 0, 4)) broadcast.line(" [!] Khong khoi tao duoc WiFi AP");

  web.on("/", HTTP_GET, [] {                      // app điều khiển nằm sẵn trong ESP32
    web.sendHeader("Content-Encoding", "gzip");
    web.send_P(200, "text/html; charset=utf-8", (const char*)WEBAPP_GZ, WEBAPP_GZ_LEN);
  });
  web.on("/api/cmd", HTTP_GET, [] { proto.touch(LINK_WEB, millis()); webRun(web.arg("c")); });
  web.on("/api/state", HTTP_GET, [] { proto.touch(LINK_WEB, millis()); webState(); });
  web.on("/api/log", HTTP_GET, [] {
    String r = "SEQ:" + String(logRing.seq()) + "\n";
    logRing.dump(r, (uint32_t)web.arg("since").toInt());
    apiHeaders();
    web.send(200, "text/plain; charset=utf-8", r);
  });
  web.on("/cmd", HTTP_GET, [] { webRun(web.arg("line")); });   // tương thích app v2
  web.on("/telemetry", HTTP_GET, webState);                     // tương thích app v2
  web.onNotFound([] {
    if (web.method() == HTTP_OPTIONS) {
      apiHeaders();
      web.sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
      web.sendHeader("Access-Control-Allow-Headers", "*");
      web.send(204);
    } else {
      web.sendHeader("Location", "/");
      web.send(302, "text/plain", "");
    }
  });
  web.begin();
}
#endif

// ======================= Khởi động & vòng lặp =======================
static LineBuf usbLine;

static void linksBegin() {
#if ENABLE_BT_CLASSIC
  SerialBT.begin(DEVICE_NAME);   // khởi động trước BLE (dùng chung bộ Bluetooth)
#endif
#if ENABLE_BLE
  bleBegin();
#endif
#if ENABLE_WIFI
  wifiBegin();
#endif
}

static void handle(int link, const char* line) {
  ReplySink out(link);
  proto.handleLine(link, line, out, millis());
}

static void linksLoop(uint32_t now) {
  // 1) Đọc lệnh từ từng kênh (giới hạn mỗi vòng để không nghẽn)
  for (int i = 0; i < 256 && Serial.available() > 0; i++)
    if (usbLine.feed((char)Serial.read())) handle(LINK_USB, usbLine.b);

#if ENABLE_BLE
  char ch;
  for (int i = 0; i < 256 && xQueueReceive(bleRxQ, &ch, 0) == pdTRUE; i++)
    if (bleLine.feed(ch)) handle(LINK_BLE, bleLine.b);
  if (bleDropped) {                       // vừa mất kết nối BLE
    bleDropped = false;
    bleLine.n = 0;
    proto.linkLost(LINK_BLE, broadcast, now);
    bleAdvertiseAt = now + 300;           // phát sóng lại sau 0.3 s (không dùng delay)
  }
  if (bleAdvertiseAt && (int32_t)(now - bleAdvertiseAt) >= 0 && !bleConnected) {
    bleAdvertiseAt = 0;
    BLEDevice::startAdvertising();
    broadcast.line("[BLE] San sang cho thiet bi moi");
  }
#endif

#if ENABLE_BT_CLASSIC
  bool sppNow = SerialBT.hasClient();
  if (sppWasConnected && !sppNow) proto.linkLost(LINK_SPP, broadcast, now);
  sppWasConnected = sppNow;
  for (int i = 0; i < 256 && SerialBT.available() > 0; i++)
    if (sppLine.feed((char)SerialBT.read())) handle(LINK_SPP, sppLine.b);
#endif

#if ENABLE_WIFI
  web.handleClient();
#endif

  // 2) Telemetry định kỳ + kiểm tra mất kết nối
  static LinkSink usbSink(LINK_USB), bleSink(LINK_BLE), sppSink(LINK_SPP);
  Sink* sinks[LINK_COUNT] = {&usbSink, nullptr, nullptr, nullptr};
#if ENABLE_BLE
  if (bleConnected) sinks[LINK_BLE] = &bleSink;
  bleDrain(now);
#endif
#if ENABLE_BT_CLASSIC
  if (sppNow) sinks[LINK_SPP] = &sppSink;
#endif
  proto.tick(now, sinks, broadcast);
}
