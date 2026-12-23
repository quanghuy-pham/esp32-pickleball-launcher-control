/*
 * ======================================================================================
 * CHƯƠNG TRÌNH ĐIỀU KHIỂN MÁY BẮN BÓNG - ESP32 DEVKIT V1 (30P) + ĐẾ MỞ RỘNG G-V-S
 * TÍCH HỢP ĐIỀU KHIỂN QUA CẢ SERIAL MONITOR (USB) VÀ WIFI WEB TERMINAL (ĐIỆN THOẠI/PC)
 * ======================================================================================
 *
 * THÔNG TIN KẾT NỐI WIFI ACCESS POINT (AP):
 * --------------------------------------------------------------------------------------
 * - Tên WiFi (SSID): MayBanBong_PRO
 * - Mật khẩu (PASS): Không có (Mạng mở - Bấm là kết nối ngay)
 * - Địa chỉ IP web : http://192.168.4.1  (Mở Chrome/Safari/Cốc Cốc trên điện thoại)
 * - Giao diện Web  : Terminal dòng lệnh y hệt Serial Monitor + Phím tắt Dừng & Trạng thái
 *
 * QUY ƯỚC 4 ĐỘNG CƠ & SƠ ĐỒ ĐẤU NỐI TRÊN ĐẾ ESP32 30P (JUMPER VÀNG = 3.3V):
 * --------------------------------------------------------------------------------------
 * 1. ĐỘNG CƠ 1 (Mã lệnh: 1.<tốc_độ>) -> Motor JGB37-520 (Xoay phễu cấp bóng - Có đảo chiều)
 *    - Hàng GPIO 32: S -> RPWM | V(3.3V) -> VCC  | G -> GND
 *    - Hàng GPIO 33: S -> LPWM | (V, G để trống)
 *    - Hàng GPIO 4 : S -> R_EN | V(3.3V) -> L_EN | (G để trống)
 *    - Giá trị nhập: -100 đến 100 (% PWM). VD: 1.30 (quay thuận 30%), 1.-30 (quay ngược gỡ kẹt), 1.0 (dừng)
 *
 * 2. ĐỘNG CƠ 2 (Mã lệnh: 2.<tốc_độ>) -> Motor DC 895 #1 (Bánh bắn 1 - Quay 1 chiều)
 *    - Hàng GPIO 25: S -> RPWM | V(3.3V) -> VCC  | G -> GND
 *    - Hàng GPIO 27: S -> R_EN | V(3.3V) -> L_EN | G -> LPWM
 *    - Giá trị nhập: 0 đến 100 (% PWM). VD: 2.30 (chạy 30% công suất), 2.0 (dừng mượt)
 *
 * 3. ĐỘNG CƠ 3 (Mã lệnh: 3.<tốc_độ>) -> Motor DC 895 #2 (Bánh bắn 2 - Ngược chiều Motor 2)
 *    - Hàng GPIO 26: S -> RPWM | V(3.3V) -> VCC  | G -> GND
 *    - Hàng GPIO 13: S -> R_EN | V(3.3V) -> L_EN | G -> LPWM
 *    - Lưu ý phần cứng: Đảo 2 dây M+ và M- tại cọc vít BTS7960 của Motor 3 so với Motor 2
 *      để 2 bánh bắn quay ngược chiều nhau cuốn bóng bay ra trước.
 *    - Giá trị nhập: 0 đến 100 (% PWM). VD: 3.30 (chạy 30% công suất), 3.0 (dừng mượt)
 *
 * 4. ĐỘNG CƠ 4 (Mã lệnh: 4.<rpm>) -> Stepper Nema 17 + Driver TB6600 (Xoay trục vít)
 *    - Hàng GPIO 18: S -> PUL+ | G -> PUL- (V để trống)
 *    - Hàng GPIO 19: S -> DIR+ | G -> DIR- (V để trống)
 *    - Hàng GPIO 21: S -> ENA+ | G -> ENA- (V để trống)
 *    - Cài đặt DIP Switch TB6600 (Vi bước 1/8 = 1600 xung/vòng, Dòng 1.5A):
 *      SW1=ON, SW2=OFF, SW3=ON | SW4=ON, SW5=ON, SW6=OFF
 *    - Giá trị nhập: -300 đến 300 (Vòng/phút - RPM). VD: 4.30 (quay 30 RPM), 4.-30 (quay ngược), 4.0 (dừng)
 *
 * AN TOÀN BẢO VỆ CỔNG USB MÁY TÍNH KHI VỪA CẮM CÁP VỪA CHẠY NGUỒN 24V:
 * --------------------------------------------------------------------------------------
 * - KHI ĐANG CẮM CÁP USB MÁY TÍNH: RÚT dây OUT+ (5.0V) của LM2596 ra khỏi chân 5V của đế!
 *   (Chỉ giữ dây GND chung nối từ chân GND của đế về cọc V- của nguồn tổ ong 24V).
 * - Siết chặt dây âm động lực B- từ 3 mạch BTS7960 và TB6600 về cọc V- nguồn 24V.
 * ======================================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <esp_arduino_version.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ======================================================================================
// 1. CẤU HÌNH WIFI ACCESS POINT & WEB SERVER
// ======================================================================================
const char* WIFI_AP_SSID = "MayBanBong_PRO";
const char* WIFI_AP_PASS = NULL; // Mạng mở (không mật khẩu) để tránh lỗi bắt tay WPA2 trên điện thoại
WebServer server(80);

// ======================================================================================
// 1.1 CẤU HÌNH BLUETOOTH BLE NORDIC UART (NUS) - ĐỘC QUYỀN 1 THIẾT BỊ
// ======================================================================================
const char* BLE_DEVICE_NAME        = "MayBanBong_PRO";
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer*         pBleServer         = nullptr;
BLECharacteristic* pTxCharacteristic  = nullptr;
bool               bleDeviceConnected = false;
bool               oldBleConnected    = false;
String             bleRxBuffer        = "";

// Bộ đệm lưu trữ nhật ký (Log Buffer) phục vụ truyền phát lên Web Terminal theo thời gian thực
#define LOG_MAX_LINES 60
String        logHistory[LOG_MAX_LINES];
unsigned long logHistorySeq[LOG_MAX_LINES];
int           logHistoryHead = 0;
unsigned long globalLogSeq   = 0;

// Giao diện Web Terminal Dark Mode nhúng trực tiếp vào Flash (PROGMEM)
const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no, viewport-fit=cover">
  <title>Điều Khiển Máy Bắn Bóng</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    html, body {
      background-color: #0d1117;
      color: #c9d1d9;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
      height: 100%;
      height: 100dvh;
      display: flex;
      flex-direction: column;
      overflow: hidden;
    }
    header {
      background-color: #161b22;
      border-bottom: 1px solid #30363d;
      padding: 8px 12px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      flex-shrink: 0;
    }
    .title {
      font-size: 15px;
      font-weight: 700;
      color: #58a6ff;
      display: flex;
      align-items: center;
      gap: 6px;
    }
    .badge-box {
      display: flex;
      gap: 6px;
      align-items: center;
      font-size: 12px;
    }
    .badge {
      background: #21262d;
      padding: 3px 8px;
      border-radius: 12px;
      border: 1px solid #30363d;
      color: #8b949e;
      display: flex;
      align-items: center;
    }
    .status-dot {
      display: inline-block;
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: #238636;
      margin-right: 5px;
      box-shadow: 0 0 6px #2ea043;
    }

    /* Thanh điều khiển nhanh nút bấm */
    .quick-panel {
      background: #161b22;
      border-bottom: 1px solid #30363d;
      padding: 8px 10px;
      display: flex;
      flex-direction: column;
      gap: 6px;
      flex-shrink: 0;
    }
    .quick-row {
      display: flex;
      align-items: center;
      gap: 6px;
      overflow-x: auto;
      white-space: nowrap;
      scrollbar-width: none;
    }
    .quick-row::-webkit-scrollbar { display: none; }
    .row-label {
      font-size: 11px;
      font-weight: 700;
      color: #8b949e;
      min-width: 58px;
    }
    .qbtn {
      border: 1px solid #30363d;
      border-radius: 6px;
      padding: 6px 10px;
      font-size: 12px;
      font-weight: 600;
      background: #21262d;
      color: #c9d1d9;
      cursor: pointer;
      display: inline-flex;
      align-items: center;
      gap: 4px;
      flex-shrink: 0;
    }
    .qbtn:active { transform: scale(0.95); opacity: 0.8; }
    .qbtn-stop {
      background: #da3633;
      border-color: #f85149;
      color: #ffffff;
      font-weight: bold;
      box-shadow: 0 0 6px rgba(218,54,51,0.5);
    }
    .qbtn-blue {
      background: #1f6feb;
      border-color: #388bfd;
      color: #ffffff;
    }
    .qbtn-green {
      background: #238636;
      border-color: #2ea043;
      color: #ffffff;
    }

    /* Cửa sổ Terminal hiển thị Log */
    #terminal {
      flex: 1;
      padding: 10px 12px;
      overflow-y: auto;
      font-family: ui-monospace, SFMono-Regular, "SF Mono", Menlo, Consolas, monospace;
      font-size: 12px;
      line-height: 1.45;
      background-color: #090d13;
      word-break: break-all;
      white-space: pre-wrap;
    }
    .line { margin-bottom: 2px; }
    .line-cmd { color: #58a6ff; font-weight: 600; }
    .line-ok { color: #3fb950; font-weight: 600; }
    .line-stop { color: #f85149; font-weight: 700; }
    .line-err { color: #f85149; }
    .line-warn { color: #d29922; }
    .line-header { color: #79c0ff; font-weight: bold; }
    .line-status { color: #56d364; }

    /* KHU VỰC NHẬP LỆNH TEXT (LUÔN NỔI BẬT & KHÔNG BỊ CHE KHUẤT) */
    .input-section {
      background: #161b22;
      border-top: 2px solid #58a6ff;
      padding: 10px 12px;
      padding-bottom: max(14px, env(safe-area-inset-bottom));
      display: flex;
      flex-direction: column;
      gap: 6px;
      flex-shrink: 0;
      box-shadow: 0 -4px 12px rgba(0,0,0,0.4);
      z-index: 999;
    }
    .chips-row {
      display: flex;
      gap: 6px;
      overflow-x: auto;
      scrollbar-width: none;
    }
    .chips-row::-webkit-scrollbar { display: none; }
    .chip {
      background: #21262d;
      border: 1px solid #30363d;
      border-radius: 12px;
      padding: 3px 10px;
      font-size: 12px;
      font-family: monospace;
      color: #58a6ff;
      cursor: pointer;
      white-space: nowrap;
    }
    .chip:active { background: #30363d; }
    .input-row {
      display: flex;
      gap: 8px;
      align-items: center;
    }
    .input-box {
      flex: 1;
      background: #0d1117;
      border: 2px solid #388bfd;
      border-radius: 8px;
      padding: 12px 14px;
      color: #ffffff;
      font-size: 16px;
      font-weight: 600;
      font-family: monospace;
      outline: none;
    }
    .input-box:focus {
      border-color: #58a6ff;
      box-shadow: 0 0 0 3px rgba(88,166,255,0.3);
    }
    .btn-send {
      background-color: #238636;
      border: 1px solid #2ea043;
      border-radius: 8px;
      color: #ffffff;
      font-size: 14px;
      font-weight: 700;
      padding: 12px 18px;
      cursor: pointer;
      white-space: nowrap;
      box-shadow: 0 2px 6px rgba(35,134,54,0.4);
    }
    .btn-send:active { transform: scale(0.96); }
  </style>
</head>
<body>
  <header>
    <div class="title">🎾 MÁY BẮN BÓNG</div>
    <div class="badge-box">
      <span class="badge"><span class="status-dot" id="dot"></span><span id="conn-text">Đã kết nối</span></span>
      <button class="qbtn qbtn-stop" onclick="sendCmd('0')">🛑 DỪNG HẾT</button>
    </div>
  </header>

  <!-- BẢNG NÚT BẤM NHANH TIỆN LỢI -->
  <div class="quick-panel">
    <div class="quick-row">
      <span class="row-label">Bắn bóng:</span>
      <button class="qbtn qbtn-green" onclick="sendCmd('2.30 3.30')">2 Bánh 30%</button>
      <button class="qbtn qbtn-blue" onclick="sendCmd('2.45 3.45')">2 Bánh 45%</button>
      <button class="qbtn qbtn-blue" onclick="sendCmd('2.60 3.60')">2 Bánh 60%</button>
      <button class="qbtn" onclick="sendCmd('2.0 3.0')">Dừng bánh</button>
    </div>
    <div class="quick-row">
      <span class="row-label">Phễu (M1):</span>
      <button class="qbtn qbtn-green" onclick="sendCmd('1.30')">Cấp 30%</button>
      <button class="qbtn" onclick="sendCmd('1.-30')">Đảo gỡ kẹt (-30%)</button>
      <button class="qbtn" onclick="sendCmd('1.0')">Dừng phễu</button>
    </div>
    <div class="quick-row">
      <span class="row-label">Trục vít:</span>
      <button class="qbtn qbtn-green" onclick="sendCmd('4.30')">Đẩy 30 RPM</button>
      <button class="qbtn" onclick="sendCmd('4.-30')">Lùi (-30)</button>
      <button class="qbtn" onclick="sendCmd('4.0')">Dừng vít</button>
      <button class="qbtn" onclick="sendCmd('?')">📊 Trạng thái</button>
    </div>
  </div>

  <!-- CỬA SỔ NHẬT KÝ TERMINAL -->
  <div id="terminal"></div>

  <!-- KHU VỰC NHẬP LỆNH TEXT NỔI BẬT DƯỚI ĐÁY -->
  <div class="input-section">
    <div class="chips-row">
      <span style="font-size: 11px; color: #8b949e; align-self: center;">Mẫu lệnh:</span>
      <span class="chip" onclick="putCmd('2.30 3.30 1.25')">2.30 3.30 1.25</span>
      <span class="chip" onclick="putCmd('2.40 3.40')">2.40 3.40</span>
      <span class="chip" onclick="putCmd('1.30')">1.30</span>
      <span class="chip" onclick="putCmd('4.30')">4.30</span>
      <span class="chip" onclick="putCmd('0')">0 (Dừng)</span>
      <span class="chip" onclick="putCmd('?')">? (Xem)</span>
    </div>
    <div class="input-row">
      <input type="text" id="cmdInput" class="input-box" placeholder="Gõ lệnh ở đây (vd: 2.30 hoặc 0)..." autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false">
      <button class="btn-send" onclick="submitTextCmd()">GỬI LỆNH</button>
    </div>
  </div>

  <script>
    const term = document.getElementById('terminal');
    const input = document.getElementById('cmdInput');
    const dot = document.getElementById('dot');
    const connText = document.getElementById('conn-text');
    let lastSeq = 0;
    let isPolling = false;

    function appendLine(text) {
      const div = document.createElement('div');
      div.className = 'line';
      if (text.startsWith('> ')) {
        div.className += ' line-cmd';
      } else if (text.includes('[OK]')) {
        div.className += ' line-ok';
      } else if (text.includes('[STOP]')) {
        div.className += ' line-stop';
      } else if (text.includes('[LOI]')) {
        div.className += ' line-err';
      } else if (text.includes('[CHU Y]')) {
        div.className += ' line-warn';
      } else if (text.startsWith('===') || text.startsWith('---')) {
        div.className += ' line-header';
      } else if (text.includes('[M1') || text.includes('[M2') || text.includes('[M3') || text.includes('[M4')) {
        div.className += ' line-status';
      }
      div.textContent = text;
      term.appendChild(div);
      term.scrollTop = term.scrollHeight;
    }

    async function sendCmd(cmd) {
      try {
        await fetch('/cmd?line=' + encodeURIComponent(cmd));
        pollLogs();
      } catch (e) {}
    }

    function putCmd(val) {
      input.value = val;
      input.focus();
    }

    function submitTextCmd() {
      const val = input.value.trim();
      if (!val) return;
      input.value = '';
      sendCmd(val);
    }

    input.addEventListener('keydown', (e) => {
      if (e.key === 'Enter') {
        submitTextCmd();
      }
    });

    async function pollLogs() {
      if (isPolling) return;
      isPolling = true;
      try {
        const res = await fetch('/logs?seq=' + lastSeq);
        if (res.ok) {
          dot.style.background = '#238636';
          dot.style.boxShadow = '0 0 6px #2ea043';
          connText.textContent = 'Đã kết nối';
          const txt = await res.text();
          if (txt.length > 0) {
            const lines = txt.split('\n');
            for (let i = 0; i < lines.length; i++) {
              const l = lines[i];
              if (l.startsWith('SEQ:')) {
                lastSeq = parseInt(l.substring(4), 10);
              } else if (l.length > 0) {
                appendLine(l);
              }
            }
          }
        } else {
          dot.style.background = '#da3633';
          connText.textContent = 'Mất mạng';
        }
      } catch (err) {
        dot.style.background = '#da3633';
        connText.textContent = 'Mất mạng';
      } finally {
        isPolling = false;
      }
    }

    setInterval(pollLogs, 300);
    pollLogs();
  </script>
</body>
</html>
)rawliteral";

// ======================================================================================
// 2. KHAI BÁO CHÂN GPIO (PIN MAPPING)
// ======================================================================================

// --- ĐỘNG CƠ 1: JGB37-520 (Xoay phễu cấp bóng) ---
const int M1_RPWM_PIN = 32;
const int M1_LPWM_PIN = 33;
const int M1_REN_PIN  = 4;

// --- ĐỘNG CƠ 2: DC 895 #1 (Bánh bắn 1) ---
const int M2_RPWM_PIN = 25;
const int M2_REN_PIN  = 27;

// --- ĐỘNG CƠ 3: DC 895 #2 (Bánh bắn 2 - Ngược chiều) ---
const int M3_RPWM_PIN = 26;
const int M3_REN_PIN  = 13;

// --- ĐỘNG CƠ 4: Stepper Nema 17 + TB6600 (Xoay trục vít) ---
const int M4_PUL_PIN  = 18;
const int M4_DIR_PIN  = 19;
const int M4_ENA_PIN  = 21;

// Danh sách toàn bộ các chân xuất tín hiệu để khóa LOW ngay lập tức khi khởi động
const int ALL_OUT_PINS[] = {
  M1_REN_PIN, M2_REN_PIN, M3_REN_PIN,
  M1_RPWM_PIN, M1_LPWM_PIN, M2_RPWM_PIN, M3_RPWM_PIN,
  M4_PUL_PIN, M4_DIR_PIN, M4_ENA_PIN
};

// ======================================================================================
// 3. CẤU HÌNH PWM, SOFT-START/STOP & STEPPER
// ======================================================================================
const int PWM_FREQ       = 20000; // 20 kHz (BTS7960 chạy êm, không kêu rít)
const int PWM_RESOLUTION = 8;     // 8-bit (0 .. 255)
const int PWM_MAX_DUTY   = 255;

#if ESP_ARDUINO_VERSION_MAJOR < 3
const int CH_M1_RPWM = 0;
const int CH_M1_LPWM = 1;
const int CH_M2_RPWM = 2;
const int CH_M3_RPWM = 3;
#endif

// Chu kỳ cập nhật bộ tăng/giảm tốc mượt (Ramp)
const unsigned long RAMP_INTERVAL_MS = 20; // 20ms (50 lần/giây)

// Tốc độ tăng/giảm công suất tối đa (%/giây) cho Motor DC 1, 2, 3
// 50%/giây -> từ 0% lên 50% mất 1.0 giây (chống sụt áp nguồn 24V và chống dội áp Back-EMF)
const float DC_RAMP_PCT_PER_SEC = 50.0f;

// Độ trễ khởi động lệch pha giữa Motor 2 và Motor 3 khi cùng xuất phát từ 0% (ms)
const unsigned long STAGGER_M3_DELAY_MS = 250;

// Cấu hình Stepper Nema 17 (Motor 4)
const float STEPPER_STEPS_PER_REV = 1600.0f; // Vi bước 1/8 (200 * 8 = 1600 xung/vòng)
const float STEPPER_MAX_RPM       = 300.0f;  // Giới hạn RPM an toàn
const float STEPPER_RAMP_RPM_S    = 120.0f;  // Gia tốc mượt cho Stepper (120 RPM/giây)
// Có giữ cứng trục Stepper khi RPM = 0 hay nhả trục cho mát?
// false = nhả trục khi dừng (ENA+ = HIGH) để motor Nema 17 không bị nóng khi chờ
// true  = khóa cứng trục khi dừng (ENA+ = LOW)
const bool  STEPPER_HOLD_WHEN_STOP = false;

// ======================================================================================
// 4. BIẾN TRẠNG THÁI (RUNTIME STATE)
// ======================================================================================
float targetPct_M1 = 0.0f, currentPct_M1 = 0.0f; // -100.0 .. +100.0 (%)
float targetPct_M2 = 0.0f, currentPct_M2 = 0.0f; //    0.0 .. +100.0 (%)
float targetPct_M3 = 0.0f, currentPct_M3 = 0.0f; //    0.0 .. +100.0 (%)
float targetRPM_M4 = 0.0f, currentRPM_M4 = 0.0f; // -300.0 .. +300.0 (RPM)

// Vị trí nguyên bản con lăn Stepper Nema 17 (Motor 4)
volatile int32_t m4CurrentSteps = 0; // Đếm số vi bước tích lũy từ mốc 0 (1600 xung = 1 vòng)

unsigned long lastRampMs         = 0;
unsigned long m3StartHoldUntilMs = 0;

// Biến phát xung Stepper bằng bộ đếm micro-giây
unsigned long lastStepToggleUs = 0;
unsigned long halfStepPeriodUs = 0;
bool          stepPinState     = false;

// Bộ đệm đọc chuỗi lệnh từ Serial Monitor
String serialBuffer = "";

// Khai báo trước các hàm xử lý lệnh và log
void processSerialLine(String line);
void logRaw(const String& text);
void logPrintln(const String& s = "");
void logPrintf(const char* format, ...);

// ======================================================================================
// 4.1 CALLBACKS BLUETOOTH BLE (ĐỘC QUYỀN 1 THIẾT BỊ & NHẬN LỆNH)
// ======================================================================================
class MyBleServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    bleDeviceConnected = true;
    // Khóa phát sóng ngay lập tức: các thiết bị khác quét sẽ không thấy và không nối chen ngang
    BLEDevice::getAdvertising()->stop();
    Serial.println(F("\n[BLE] >> Thiet bi da ket noi Bluetooth! (Khoa phat song doc quyen 1-1)"));
  }

  void onDisconnect(BLEServer* pServer) override {
    bleDeviceConnected = false;
    Serial.println(F("\n[BLE] >> Thiet bi da ngat ket noi Bluetooth."));
  }
};

class MyBleRxCallbacks: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    String rxValue = pCharacteristic->getValue();
    if (rxValue.length() > 0) {
      for (size_t i = 0; i < rxValue.length(); i++) {
        char c = rxValue[i];
        if (c == '\n' || c == '\r') {
          if (bleRxBuffer.length() > 0) {
            String cmd = bleRxBuffer;
            bleRxBuffer = "";
            logPrintf("[BLE >> ESP32] %s\n", cmd.c_str());
            processSerialLine(cmd);
          }
        } else {
          bleRxBuffer += c;
        }
      }
    }
  }
};

// ======================================================================================
// 5. HỆ THỐNG GHI LOG ĐỒNG BỘ (SERIAL, BLE NOTIFY & WEB TERMINAL)
// ======================================================================================
void appendLog(const String& line) {
  int idx = logHistoryHead % LOG_MAX_LINES;
  logHistory[idx] = line;
  logHistorySeq[idx] = ++globalLogSeq;
  logHistoryHead++;
}

void logRaw(const String& text) {
  // 1. In ra Serial Monitor
  Serial.print(text);

  // 2. Gửi thông báo BLE TX về app (nếu có kết nối Bluetooth)
  if (bleDeviceConnected && pTxCharacteristic != nullptr) {
    int sendStart = 0;
    int sendLen = text.length();
    while (sendStart < sendLen) {
      int chunk = (sendLen - sendStart > 60) ? 60 : (sendLen - sendStart);
      String part = text.substring(sendStart, sendStart + chunk);
      pTxCharacteristic->setValue(part);
      pTxCharacteristic->notify();
      sendStart += chunk;
    }
  }

  // 3. Tách từng dòng đưa vào bộ đệm Web Terminal
  int start = 0;
  int len = text.length();
  while (start < len) {
    int end = text.indexOf('\n', start);
    String line;
    if (end == -1) {
      line = text.substring(start);
      start = len;
    } else {
      line = text.substring(start, end);
      start = end + 1;
    }
    line.replace("\r", "");
    if (line.length() > 0) {
      appendLog(line);
    }
  }
}

void logPrintln(const String& s) {
  logRaw(s + "\n");
}

void logPrintf(const char* format, ...) {
  char buf[256];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, sizeof(buf), format, args);
  va_end(args);
  logRaw(String(buf));
}

// ======================================================================================
// 6. CÁC HÀM PHẦN CỨNG CƠ SỞ (PWM & GPIO)
// ======================================================================================
float clampVal(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

float moveTowards(float current, float target, float maxDelta) {
  if (fabsf(target - current) <= maxDelta) return target;
  return (target > current) ? (current + maxDelta) : (current - maxDelta);
}

void writePwmPin(int pin, int channel, int duty) {
  duty = constrain(duty, 0, PWM_MAX_DUTY);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcWrite(pin, duty);
#else
  (void)pin;
  ledcWrite(channel, duty);
#endif
}

// Cập nhật phần cứng Động cơ 1 (JGB37-520 - Có đảo chiều)
void applyMotor1Hardware(float pct) {
  if (fabsf(pct) < 0.5f) {
    // Đã giảm tốc về 0 -> hạ PWM về 0 và ngắt R_EN để thả nổi cầu H an toàn
    writePwmPin(M1_RPWM_PIN, 0, 0);
    writePwmPin(M1_LPWM_PIN, 1, 0);
    digitalWrite(M1_REN_PIN, LOW);
    return;
  }

  int duty = (int)roundf((fabsf(pct) / 100.0f) * PWM_MAX_DUTY);
  duty = constrain(duty, 0, PWM_MAX_DUTY);

  digitalWrite(M1_REN_PIN, HIGH);
  if (pct > 0.0f) {
    writePwmPin(M1_LPWM_PIN, 1, 0);
    writePwmPin(M1_RPWM_PIN, 0, duty);
  } else {
    writePwmPin(M1_RPWM_PIN, 0, 0);
    writePwmPin(M1_LPWM_PIN, 1, duty);
  }
}

// Cập nhật phần cứng Động cơ 2 & 3 (Motor 895 - Quay 1 chiều)
void applyUnidirMotorHardware(int rpwmPin, int renPin, int channel, float pct) {
  if (pct < 0.5f) {
    writePwmPin(rpwmPin, channel, 0);
    digitalWrite(renPin, LOW);
    return;
  }

  int duty = (int)roundf((pct / 100.0f) * PWM_MAX_DUTY);
  duty = constrain(duty, 0, PWM_MAX_DUTY);

  digitalWrite(renPin, HIGH);
  writePwmPin(rpwmPin, channel, duty);
}

// Cập nhật chiều quay, chân ENA và chu kỳ xung của Stepper (Động cơ 4)
void updateStepperTiming(float rpm) {
  float absRpm = fabsf(rpm);
  if (absRpm < 0.2f) {
    halfStepPeriodUs = 0;
    stepPinState = false;
    digitalWrite(M4_PUL_PIN, LOW);
    // Nhả hoặc khóa trục theo cấu hình
    digitalWrite(M4_ENA_PIN, STEPPER_HOLD_WHEN_STOP ? LOW : HIGH);
    return;
  }

  // Bật driver TB6600 (ENA+ = LOW)
  digitalWrite(M4_ENA_PIN, LOW);

  // Chọn chiều quay (khớp với cơ khí thực tế: rpm >= 0 là TIẾN/ĐẨY -> LOW, rpm < 0 là LÙI/KÉO -> HIGH)
  digitalWrite(M4_DIR_PIN, (rpm >= 0.0f) ? LOW : HIGH);

  // Tần số xung (Hz) = (RPM * 1600) / 60
  float freqHz = (absRpm * STEPPER_STEPS_PER_REV) / 60.0f;
  if (freqHz < 1.0f) freqHz = 1.0f;

  // Nửa chu kỳ xung vuông (micro-giây)
  unsigned long halfUs = (unsigned long)(500000.0f / freqHz);
  if (halfUs < 25) halfUs = 25; // Giới hạn tần số tối đa 20kHz bảo vệ opto TB6600
  halfStepPeriodUs = halfUs;
}

// ======================================================================================
// 6.1 GÓI DỮ LIỆU TELEMETRY JSON TOÀN DIỆN CHO PHÂN TÍCH KHOA HỌC
// ======================================================================================
String getTelemetryJson() {
  float m4Rev = (float)m4CurrentSteps / STEPPER_STEPS_PER_REV;
  float absRpm = fabsf(currentRPM_M4);
  float freqHz = (absRpm >= 0.2f) ? ((absRpm * STEPPER_STEPS_PER_REV) / 60.0f) : 0.0f;
  unsigned long halfUs = (freqHz >= 1.0f) ? (unsigned long)(500000.0f / freqHz) : 0;

  int m1Duty = (int)roundf((fabsf(currentPct_M1) / 100.0f) * PWM_MAX_DUTY);
  int m2Duty = (int)roundf((clampVal(currentPct_M2, 0.0f, 100.0f) / 100.0f) * PWM_MAX_DUTY);
  int m3Duty = (int)roundf((clampVal(currentPct_M3, 0.0f, 100.0f) / 100.0f) * PWM_MAX_DUTY);

  bool isM4Stopped = (targetRPM_M4 == 0.0f && absRpm < 0.2f);

  char buf[512];
  snprintf(buf, sizeof(buf),
    "{\"type\":\"TELEMETRY\",\"uptime_ms\":%lu,"
    "\"m1\":{\"target\":%.1f,\"cur\":%.1f,\"duty\":%d,\"dir\":%d},"
    "\"m2\":{\"target\":%.1f,\"cur\":%.1f,\"duty\":%d,\"en\":%d},"
    "\"m3\":{\"target\":%.1f,\"cur\":%.1f,\"duty\":%d,\"en\":%d},"
    "\"m4\":{\"target\":%.1f,\"cur\":%.1f,\"freq_hz\":%.1f,\"period_us\":%lu,\"dir\":%d,\"steps\":%ld,\"rev\":%.2f,\"stopped\":%s}}",
    millis(),
    targetPct_M1, currentPct_M1, m1Duty, (currentPct_M1 > 0 ? 1 : (currentPct_M1 < 0 ? -1 : 0)),
    targetPct_M2, currentPct_M2, m2Duty, (currentPct_M2 >= 0.5f ? 1 : 0),
    targetPct_M3, currentPct_M3, m3Duty, (currentPct_M3 >= 0.5f ? 1 : 0),
    targetRPM_M4, currentRPM_M4, freqHz, halfUs, (currentRPM_M4 >= 0 ? 1 : 0), (long)m4CurrentSteps, m4Rev,
    isM4Stopped ? "true" : "false"
  );
  return String(buf);
}

// ======================================================================================
// 7. HÀM IN TRẠNG THÁI & XỬ LÝ LỆNH ĐIỀU KHIỂN
// ======================================================================================
void printStatus() {
  float m4Rev = (float)m4CurrentSteps / STEPPER_STEPS_PER_REV;
  logPrintln(F("------------------------------------------------------------"));
  logPrintf(" [M1 - Pheu JGB37]   Muc tieu: %6.1f %%   | Hien tai: %6.1f %%\n", targetPct_M1, currentPct_M1);
  logPrintf(" [M2 - Banh ban 1]   Muc tieu: %6.1f %%   | Hien tai: %6.1f %%\n", targetPct_M2, currentPct_M2);
  logPrintf(" [M3 - Banh ban 2]   Muc tieu: %6.1f %%   | Hien tai: %6.1f %%\n", targetPct_M3, currentPct_M3);
  logPrintf(" [M4 - Con lan]      Muc tieu: %6.1f RPM | Hien tai: %6.1f RPM | Vi tri: %ld xung (%+.2f vong)\n",
            targetRPM_M4, currentRPM_M4, (long)m4CurrentSteps, m4Rev);
  logPrintln(F("------------------------------------------------------------"));
}

void printHelp() {
  logPrintln(F("\n================ DIEU KHIEN MAY BAN BONG (ESP32) ================"));
  logPrintln(F(" Cu phap: <so_motor>.<gia_tri> (co the go nhieu lenh cach nhau dau cach/phay)"));
  logPrintln(F("   1.<pct> : Motor 1 - Pheu JGB37 (-100 .. 100 %). VD: 1.30 hoac 1.-25"));
  logPrintln(F("   2.<pct> : Motor 2 - Banh ban 1 (   0 .. 100 %). VD: 2.30"));
  logPrintln(F("   3.<pct> : Motor 3 - Banh ban 2 (   0 .. 100 %). VD: 3.30"));
  logPrintln(F("   4.<rpm> : Motor 4 - Con lan Stepper (-300 .. 300 RPM). VD: 4.30 (Tien), 4.-30 (Lui)"));
  logPrintln(F("   4.set0  : Dat lai moc vi tri 0 cho con lan"));
  logPrintln(F(" Vi du go gop: 1.30 2.40 3.40 4.30"));
  logPrintln(F(" Lenh nhanh  : '0' hoac 's' = DUNG TAT CA | '?' = Xem trang thai"));
  logPrintln(F("=================================================================\n"));
}

// Dừng toàn bộ 4 motor (dùng Soft-Stop cho Motor DC để tránh dội áp ngược Back-EMF)
void stopAllMotors() {
  targetPct_M1 = 0.0f;
  targetPct_M2 = 0.0f;
  targetPct_M3 = 0.0f;
  targetRPM_M4 = 0.0f;
  logPrintln(F(">> [STOP] Da dat muc tieu tat ca Motor = 0 (dang giam toc muot...)"));
  printStatus();
}

// Phân tích 1 cụm lệnh đơn (VD: "1.30", "2.45", "0", "?", "4.set0")
void processSingleToken(String token) {
  token.trim();
  if (token.length() == 0) return;

  // Lệnh dừng tất cả
  if (token.equalsIgnoreCase("0") || token.equalsIgnoreCase("s") || token.equalsIgnoreCase("stop")) {
    stopAllMotors();
    return;
  }

  // Lệnh xem trạng thái / trợ giúp
  if (token.equalsIgnoreCase("?") || token.equalsIgnoreCase("p") || token.equalsIgnoreCase("status")) {
    printStatus();
    return;
  }
  if (token.equalsIgnoreCase("h") || token.equalsIgnoreCase("help")) {
    printHelp();
    return;
  }

  // Lệnh xuất gói Telemetry JSON phục vụ nút Chụp RAW và phân tích khoa học
  if (token.equalsIgnoreCase("json") || token.equalsIgnoreCase("?json") || token.equalsIgnoreCase("snap") || token.equalsIgnoreCase("telemetry")) {
    logRaw(getTelemetryJson() + "\n");
    return;
  }

  // Lệnh đặt mốc 0 cho Motor 4 (Con lăn Stepper) có Khóa An Toàn
  if (token.equalsIgnoreCase("4.set0") || token.equalsIgnoreCase("4.zero") || token.equalsIgnoreCase("set0")) {
    if (targetRPM_M4 != 0.0f || fabsf(currentRPM_M4) >= 0.2f) {
      logPrintf(">> [CANH BAO] Dong co 4 dang quay (Muc tieu: %.1f RPM, Hien tai: %.1f RPM)! Hay dung han ve 0 RPM truoc khi xet goc.\n",
                targetRPM_M4, currentRPM_M4);
      return;
    }
    m4CurrentSteps = 0;
    logPrintln(F(">> [M4] DA DAT LAI MOC VI TRI GOC: 0 xung (0.00 vong)"));
    printStatus();
    return;
  }

  // Kiểm tra định dạng <motor_id>.<gia_tri> (VD: 1.30, 2.30, 4.-30)
  int dotIdx = token.indexOf('.');
  if (dotIdx <= 0) {
    logPrintf(">> [LOI] Lenh khong hop le: '%s'. Hay go theo mau: 1.30, 2.30, 3.30, 4.30 hoac 0\n", token.c_str());
    return;
  }

  String idStr  = token.substring(0, dotIdx);
  String valStr = token.substring(dotIdx + 1);
  idStr.trim();
  valStr.trim();

  int motorId = idStr.toInt();
  if (motorId < 1 || motorId > 4 || valStr.length() == 0) {
    logPrintf(">> [LOI] So thu tu motor phai tu 1 den 4 (nhan duoc: '%s')\n", token.c_str());
    return;
  }

  float val = valStr.toFloat();

  switch (motorId) {
    case 1: {
      targetPct_M1 = clampVal(val, -100.0f, 100.0f);
      logPrintf(">> [OK] Motor 1 (Pheu JGB37) -> Muc tieu: %.1f %%\n", targetPct_M1);
      break;
    }
    case 2: {
      if (val < 0.0f) {
        logPrintln(F(">> [CHU Y] Motor 2 (Banh ban 1) chi quay 1 chieu -> tu dong lay gia tri >= 0"));
      }
      bool wasStopped = (currentPct_M2 < 1.0f && targetPct_M2 < 1.0f);
      targetPct_M2 = clampVal(val, 0.0f, 100.0f);
      // Nếu cả M2 và M3 cùng khởi động từ 0, giữ M3 trễ 250ms để tránh sụt nguồn đột ngột
      if (wasStopped && targetPct_M2 > 0.0f && currentPct_M3 < 1.0f) {
        m3StartHoldUntilMs = millis() + STAGGER_M3_DELAY_MS;
      }
      logPrintf(">> [OK] Motor 2 (Banh ban 1) -> Muc tieu: %.1f %%\n", targetPct_M2);
      break;
    }
    case 3: {
      if (val < 0.0f) {
        logPrintln(F(">> [CHU Y] Motor 3 (Banh ban 2) chi quay 1 chieu -> tu dong lay gia tri >= 0"));
      }
      if (currentPct_M3 < 1.0f && targetPct_M2 > 0.0f && currentPct_M2 < targetPct_M2) {
        m3StartHoldUntilMs = millis() + STAGGER_M3_DELAY_MS;
      }
      targetPct_M3 = clampVal(val, 0.0f, 100.0f);
      logPrintf(">> [OK] Motor 3 (Banh ban 2) -> Muc tieu: %.1f %%\n", targetPct_M3);
      break;
    }
    case 4: {
      targetRPM_M4 = clampVal(val, -STEPPER_MAX_RPM, STEPPER_MAX_RPM);
      logPrintf(">> [OK] Motor 4 (Stepper Truc vit) -> Muc tieu: %.1f RPM\n", targetRPM_M4);
      break;
    }
  }
}

// Tách dòng lệnh có chứa nhiều lệnh cách nhau bằng dấu cách, dấu phẩy hoặc chấm phẩy
void processSerialLine(String line) {
  line.trim();
  if (line.length() == 0) return;

  // Chuẩn hóa: nếu người dùng gõ "4. 30" (có khoảng trắng ngay sau dấu chấm), ghép lại thành "4.30"
  while (line.indexOf(". ") != -1) {
    line.replace(". ", ".");
  }

  // Thay dấu phẩy và chấm phẩy thành khoảng trắng để tách token đồng nhất
  line.replace(',', ' ');
  line.replace(';', ' ');

  int startPos = 0;
  int len = line.length();
  while (startPos < len) {
    while (startPos < len && line.charAt(startPos) == ' ') startPos++;
    if (startPos >= len) break;

    int endPos = line.indexOf(' ', startPos);
    if (endPos == -1) endPos = len;

    String token = line.substring(startPos, endPos);
    processSingleToken(token);
    startPos = endPos + 1;
  }
}

void pollSerialInput() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialBuffer.length() > 0) {
        logPrintln("> " + serialBuffer);
        processSerialLine(serialBuffer);
        serialBuffer = "";
      }
    } else {
      if (serialBuffer.length() < 120) {
        serialBuffer += c;
      }
    }
  }
}

// ======================================================================================
// 8. CÁC HÀM XỬ LÝ ĐƯỜNG DẪN WEB SERVER
// ======================================================================================
void handleRoot() {
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleCmd() {
  if (server.hasArg("line")) {
    String line = server.arg("line");
    line.trim();
    if (line.length() > 0) {
      logPrintln("> " + line);
      processSerialLine(line);
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleLogs() {
  unsigned long clientSeq = 0;
  if (server.hasArg("seq")) {
    clientSeq = server.arg("seq").toInt();
  }

  String resp = "";
  resp.reserve(1024);
  resp += "SEQ:";
  resp += String(globalLogSeq);
  resp += "\n";

  if (clientSeq == 0) {
    // Khách mới kết nối: gửi 25 dòng nhật ký gần nhất
    int start = (logHistoryHead > 25) ? (logHistoryHead - 25) : 0;
    for (int i = start; i < logHistoryHead; i++) {
      int idx = i % LOG_MAX_LINES;
      resp += logHistory[idx];
      resp += "\n";
    }
  } else {
    // Khách đã kết nối: chỉ gửi các dòng mới hơn clientSeq
    int start = (logHistoryHead > LOG_MAX_LINES) ? (logHistoryHead - LOG_MAX_LINES) : 0;
    for (int i = start; i < logHistoryHead; i++) {
      int idx = i % LOG_MAX_LINES;
      if (logHistorySeq[idx] > clientSeq) {
        resp += logHistory[idx];
        resp += "\n";
      }
    }
  }

  server.send(200, "text/plain; charset=utf-8", resp);
}

// ======================================================================================
// 9. SETUP & LOOP CHÍNH
// ======================================================================================
void setup() {
  // Vô hiệu hóa cảm biến Brownout tránh ESP32 bị reset liên tục khi cắm cáp USB bị sụt áp tức thời
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  // BƯỚC 1: KHÓA AN TOÀN TUYỆT ĐỐI NGAY DÒNG ĐẦU TIÊN (thay cho trở kéo xuống 10k)
  for (size_t i = 0; i < sizeof(ALL_OUT_PINS) / sizeof(ALL_OUT_PINS[0]); i++) {
    pinMode(ALL_OUT_PINS[i], OUTPUT);
    digitalWrite(ALL_OUT_PINS[i], LOW);
  }
  // Nhả trục Stepper khi mới bật điện nếu cấu hình không giữ trục
  digitalWrite(M4_ENA_PIN, STEPPER_HOLD_WHEN_STOP ? LOW : HIGH);

  // BƯỚC 2: KHỞI TẠO KÊNH PWM 20kHz CHO 3 MẠCH BTS7960
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(M1_RPWM_PIN, PWM_FREQ, PWM_RESOLUTION);
  ledcAttach(M1_LPWM_PIN, PWM_FREQ, PWM_RESOLUTION);
  ledcAttach(M2_RPWM_PIN, PWM_FREQ, PWM_RESOLUTION);
  ledcAttach(M3_RPWM_PIN, PWM_FREQ, PWM_RESOLUTION);
#else
  ledcSetup(CH_M1_RPWM, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(M1_RPWM_PIN, CH_M1_RPWM);
  ledcSetup(CH_M1_LPWM, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(M1_LPWM_PIN, CH_M1_LPWM);
  ledcSetup(CH_M2_RPWM, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(M2_RPWM_PIN, CH_M2_RPWM);
  ledcSetup(CH_M3_RPWM, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(M3_RPWM_PIN, CH_M3_RPWM);
#endif

  writePwmPin(M1_RPWM_PIN, 0, 0);
  writePwmPin(M1_LPWM_PIN, 1, 0);
  writePwmPin(M2_RPWM_PIN, 2, 0);
  writePwmPin(M3_RPWM_PIN, 3, 0);

  // BƯỚC 3: KHỞI TẠO SERIAL MONITOR
  Serial.begin(115200);
  delay(100);

  // BƯỚC 4: KHỞI TẠO WIFI ACCESS POINT (AP) & WEB SERVER
  WiFi.persistent(false);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  delay(50);
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);

  // Cấu hình IP và Subnet rõ ràng cho Access Point
  IPAddress apIP(192, 168, 4, 1);
  IPAddress apNetmask(255, 255, 255, 0);
  WiFi.softAPConfig(apIP, apIP, apNetmask);

  // Khởi chạy AP: Channel 1, SSID hiển thị công khai (hidden = 0), tối đa 4 máy kết nối
  bool apOk = WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS, 1, 0, 4);
  IPAddress myIP = WiFi.softAPIP();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCmd);
  server.on("/logs", HTTP_GET, handleLogs);
  server.on("/telemetry", HTTP_GET, []() {
    server.send(200, "application/json", getTelemetryJson());
  });
  server.begin();

  // BƯỚC 5: KHỞI TẠO BLUETOOTH BLE NORDIC UART (NUS) - ĐỘC QUYỀN 1 CLIENT
  BLEDevice::init(BLE_DEVICE_NAME);
  pBleServer = BLEDevice::createServer();
  pBleServer->setCallbacks(new MyBleServerCallbacks());

  BLEService *pBleService = pBleServer->createService(SERVICE_UUID);

  // Kênh TX: ESP32 gửi thông báo trạng thái/log về App
  pTxCharacteristic = pBleService->createCharacteristic(
                        CHARACTERISTIC_UUID_TX,
                        BLECharacteristic::PROPERTY_NOTIFY
                      );
  pTxCharacteristic->addDescriptor(new BLE2902());

  // Kênh RX: App gửi lệnh điều khiển xuống ESP32
  BLECharacteristic *pRxCharacteristic = pBleService->createCharacteristic(
                        CHARACTERISTIC_UUID_RX,
                        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
                      );
  pRxCharacteristic->setCallbacks(new MyBleRxCallbacks());

  pBleService->start();

  // Cấu hình Advertising để điện thoại luôn thấy rõ tên MayBanBong_PRO (Tránh lỗi thiết bị không tên)
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06); // Hỗ trợ tối ưu cho iPhone/Android
  pAdvertising->setMinPreferred(0x12);

  BLEAdvertisementData advData;
  advData.setName(BLE_DEVICE_NAME);
  advData.setCompleteServices(BLEUUID(SERVICE_UUID));
  pAdvertising->setAdvertisementData(advData);

  BLEAdvertisementData scanData;
  scanData.setName(BLE_DEVICE_NAME);
  pAdvertising->setScanResponseData(scanData);

  BLEDevice::startAdvertising();

  logPrintln(F("\n================================================================="));
  logPrintln(F("     MAY BAN BONG ESP32 - SAN SANG DIEU KHIEN"));
  logPrintln(F("================================================================="));
  if (apOk) {
    logPrintf(" [*] WiFi AP SSID : %s (Mang mo - Khong mat khau)\n", WIFI_AP_SSID);
    logPrintf(" [*] Dia chi IP   : http://%s\n", myIP.toString().c_str());
  } else {
    logPrintln(F(" [!] Canh bao: Khong the khoi tao WiFi AP!"));
  }
  logPrintf(" [*] Bluetooth BLE: %s (Mang NUS - Khoa doc quyen 1 client)\n", BLE_DEVICE_NAME);

  printHelp();
  printStatus();

  lastRampMs = millis();
  lastStepToggleUs = micros();
}

void loop() {
  // 1. Phục vụ yêu cầu Web Terminal qua WiFi (không chặn)
  server.handleClient();

  // 2. Đọc lệnh từ Serial Monitor qua USB (không chặn)
  pollSerialInput();

  // 3. Cập nhật bộ tăng/giảm tốc mượt (Soft-Start / Soft-Stop) mỗi 20ms
  unsigned long nowMs = millis();
  if (nowMs - lastRampMs >= RAMP_INTERVAL_MS) {
    float dtSec = (nowMs - lastRampMs) / 1000.0f;
    lastRampMs = nowMs;

    float maxDcStep   = DC_RAMP_PCT_PER_SEC * dtSec;
    float maxStepRpm  = STEPPER_RAMP_RPM_S * dtSec;

    // Motor 1: JGB37-520
    currentPct_M1 = moveTowards(currentPct_M1, targetPct_M1, maxDcStep);
    applyMotor1Hardware(currentPct_M1);

    // Motor 2: Bánh bắn 1 (895 #1)
    currentPct_M2 = moveTowards(currentPct_M2, targetPct_M2, maxDcStep);
    applyUnidirMotorHardware(M2_RPWM_PIN, M2_REN_PIN, 2, currentPct_M2);

    // Motor 3: Bánh bắn 2 (895 #2 - khởi động trễ nhẹ 250ms sau Motor 2 nếu cùng đề pa)
    if (nowMs >= m3StartHoldUntilMs || targetPct_M3 < currentPct_M3) {
      currentPct_M3 = moveTowards(currentPct_M3, targetPct_M3, maxDcStep);
    }
    applyUnidirMotorHardware(M3_RPWM_PIN, M3_REN_PIN, 3, currentPct_M3);

    // Motor 4: Stepper Nema 17
    currentRPM_M4 = moveTowards(currentRPM_M4, targetRPM_M4, maxStepRpm);
    updateStepperTiming(currentRPM_M4);
  }

  // 4. Phát xung vuông chuẩn micro-giây cho Stepper TB6600 (Motor 4)
  if (halfStepPeriodUs > 0) {
    unsigned long nowUs = micros();
    if (nowUs - lastStepToggleUs >= halfStepPeriodUs) {
      lastStepToggleUs = nowUs;
      stepPinState = !stepPinState;
      digitalWrite(M4_PUL_PIN, stepPinState ? HIGH : LOW);
      if (stepPinState) { // Đếm bước trên sườn lên (Rising edge)
        if (currentRPM_M4 > 0.0f) {
          m4CurrentSteps++;
        } else if (currentRPM_M4 < 0.0f) {
          m4CurrentSteps--;
        }
      }
    }
  }

  // 5. Quản lý trạng thái kết nối BLE (Tự động phát sóng lại khi người cũ ngắt kết nối)
  if (!bleDeviceConnected && oldBleConnected) {
    delay(500); // Đợi stack bluetooth ổn định
    pBleServer->startAdvertising(); // Mở phát sóng lại
    oldBleConnected = bleDeviceConnected;
    logPrintln(F("[BLE] >> Da mo lai phat song MayBanBong_PRO (San sang cho may moi)"));
  }
  if (bleDeviceConnected && !oldBleConnected) {
    oldBleConnected = bleDeviceConnected;
  }
}
