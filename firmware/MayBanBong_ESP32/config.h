// =====================================================================
//  config.h — TẤT CẢ THÔNG SỐ CẦN CHỈNH NẰM Ở FILE NÀY
//  Máy bắn bóng pickleball · ESP32 DevKit V1 (30 chân) + đế G-V-S
// =====================================================================
#pragma once

#define FW_VERSION   "3.0.0"
#define DEVICE_NAME  "MayBanBong_PRO"   // Tên WiFi + tên Bluetooth

// ---------- Kênh kết nối (1 = bật, 0 = tắt) ----------
#define ENABLE_WIFI        1   // WiFi phát sẵn, mở http://192.168.4.1 là có app
#define ENABLE_BLE         1   // Bluetooth BLE cho app trên Chrome/Edge (Web Bluetooth)
#define ENABLE_BT_CLASSIC  0   // Bluetooth SPP cho App Android cũ (.apk). Tốn thêm RAM,
                               // chỉ bật khi thật sự cần dùng app .apk cũ.
#define WIFI_AP_PASS  ""       // "" = mạng mở. Muốn đặt mật khẩu: tối thiểu 8 ký tự
#define WIFI_CHANNEL  1
#define USB_BAUD      115200

// ---------- Chân GPIO (đúng sơ đồ so-do-de-esp32-30p, rev 1.0) ----------
// Motor 1 – JGB37-520, phễu cấp bóng (2 chiều)  – BTS7960 #1
#define PIN_M1_RPWM  32
#define PIN_M1_LPWM  33
#define PIN_M1_EN    4     // R_EN (L_EN nối cứng 3.3V)
// Motor 2 – DC 895 #1, bánh trên (1 chiều)      – BTS7960 #2 (LPWM nối GND)
#define PIN_M2_RPWM  25
#define PIN_M2_EN    27
// Motor 3 – DC 895 #2, bánh dưới (1 chiều)      – BTS7960 #3 (đảo dây M+/M- ở cọc vít)
#define PIN_M3_RPWM  26
#define PIN_M3_EN    13
// Motor 4 – Nema 17 + TB6600, trục vít chỉnh góc bắn
#define PIN_M4_PUL   18
#define PIN_M4_DIR   19
#define PIN_M4_ENA   21

// ---------- Motor DC ----------
#define PWM_FREQ_HZ        20000    // 20 kHz: BTS7960 chạy êm
#define PWM_BITS           8        // duty 0..255
#define DC_RAMP_PCT_PER_S  50.0f    // tăng/giảm tốc mượt: 0 -> 50% mất 1 giây
#define M3_STAGGER_MS      250      // M3 khởi động trễ sau M2 để tránh sụt nguồn

// ---------- Motor 4 – Stepper ----------
// !!! STEPS_PER_REV phải KHỚP với công tắc DIP trên TB6600 !!!
//   Bảng in trên vỏ TB6600 thông dụng (S1 S2 S3):
//   200 = ON ON OFF | 400 = ON OFF ON | 800 = ON OFF OFF | 1600 = OFF ON OFF | 3200 = OFF OFF ON
#define STEPS_PER_REV      1600
#define M4_MAX_RPM         300.0f   // giới hạn tốc độ chạy tay (jog)
#define M4_ACCEL_RPM_S     120.0f   // gia tốc: tăng/giảm 120 RPM mỗi giây
#define M4_GOTO_RPM        120.0f   // tốc độ khi tự chạy tới vị trí (Về gốc / Đi tới)
#define M4_DIR_INVERT      false    // true nếu chiều quay bị ngược so với mong muốn
#define M4_HOLD_WHEN_STOP  false    // true = giữ cứng trục khi dừng (dùng khi trục vít bị tụt)
#define M4_SAVE_POSITION   true     // nhớ vị trí con lăn vào flash, mất điện vẫn còn

// ---------- An toàn ----------
#define APP_LEASE_MS       4000     // app im lặng quá lâu (mất kết nối) ...
#define STOP_ON_APP_LOST   true     // ... thì tự dừng tất cả motor
#define DISABLE_BROWNOUT   1        // giữ như bản cũ: tránh reset khi sụt áp lúc cắm USB
