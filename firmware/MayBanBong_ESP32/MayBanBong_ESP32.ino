/*
 * =====================================================================
 *  MÁY BẮN BÓNG PICKLEBALL — FIRMWARE ESP32  v3
 *  3 x BTS7960 (M1 phễu, M2 bánh trên, M3 bánh dưới) + TB6600 (M4 góc bắn)
 *  Điều khiển qua: USB Serial · Bluetooth BLE · WiFi (· Bluetooth SPP)
 * =====================================================================
 *  Thư viện cần cài (Arduino IDE > Library Manager):
 *    - FastAccelStepper  (tác giả Jochen Kiemes)  >= 0.31
 *  Board: "ESP32 Dev Module" + Partition Scheme: "Huge APP (3MB No OTA/1MB SPIFFS)"
 *  Mọi thông số chỉnh trong config.h. Xem HUONG_DAN_SU_DUNG.txt.
 * =====================================================================
 */
#include "config.h"
#include "machine_hw.h"
#include "protocol.h"
#if DISABLE_BROWNOUT
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#endif

HwMachine machine;
Protocol proto(machine);
#include "links.h"

void setup() {
#if DISABLE_BROWNOUT
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
#endif
  bool stepperOk = machine.begin();   // khoá chân an toàn trước tiên
  Serial.begin(USB_BAUD);
  delay(100);
  linksBegin();

  broadcast.line("=================================================");
  broadcast.line("  MAY BAN BONG ESP32 v" FW_VERSION " - SAN SANG");
#if ENABLE_WIFI
  broadcast.printf("  WiFi: %s  ->  http://192.168.4.1", DEVICE_NAME);
#endif
#if ENABLE_BLE
  broadcast.printf("  Bluetooth BLE: %s", DEVICE_NAME);
#endif
#if ENABLE_BT_CLASSIC
  broadcast.printf("  Bluetooth SPP (app Android cu): %s", DEVICE_NAME);
#endif
  broadcast.printf("  Stepper: %d xung/vong (kiem tra DIP TB6600!)", STEPS_PER_REV);
  if (!stepperOk) broadcast.line("  [LOI] Khong khoi tao duoc stepper M4 (chan PUL?)");
  else if (machine.restoredPosition()) broadcast.printf("  Khoi phuc vi tri M4 tu bo nho: %ld xung", (long)machine.step().pos);
  else broadcast.line("  M4 chua co goc: hay bam 'Dat goc' truoc khi thu mau");
  broadcast.line("=================================================");
  proto.help(broadcast);
}

void loop() {
  uint32_t now = millis();
  machine.update(now);   // dốc tăng/giảm tốc motor DC + stepper
  linksLoop(now);        // nhận lệnh, gửi telemetry, kiểm tra an toàn
}
