// =====================================================================
//  machine.h — Logic điều khiển 4 motor, KHÔNG phụ thuộc phần cứng
//  (dùng chung cho ESP32 và cho bộ mô phỏng kiểm thử trên máy tính)
// =====================================================================
#pragma once
#include <stdint.h>
#include <math.h>
#include "config.h"

static const int PWM_MAX = (1 << PWM_BITS) - 1;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float moveTowards(float cur, float tgt, float maxStep) {
  if (fabsf(tgt - cur) <= maxStep) return tgt;
  return tgt > cur ? cur + maxStep : cur - maxStep;
}
inline float rpmToHz(float rpm) { return rpm * STEPS_PER_REV / 60.0f; }
inline float hzToRpm(float hz)  { return hz * 60.0f / STEPS_PER_REV; }

struct DcState   { float target, current; int duty, dir; };
struct StepState {
  float targetRpm, currentRpm;   // RPM có dấu (+ tiến, - lùi)
  int32_t pos, gotoPos;          // xung tính từ gốc 0
  bool running, gotoActive, homed;
};

// ---------- Bộ tăng/giảm tốc mượt cho 1 motor DC ----------
struct DcRamp {
  float target = 0, current = 0, lo = 0, hi = 100;
  uint32_t startMs = 0;                       // lúc bắt đầu khởi động từ 0
  void set(float pct, uint32_t now) {
    float t = clampf(pct, lo, hi);
    if (fabsf(target) < 0.5f && fabsf(current) < 0.5f && fabsf(t) >= 0.5f) startMs = now;
    target = t;
  }
  DcState state() const {
    int duty = (int)lroundf(fabsf(current) * PWM_MAX / 100.0f);
    if (fabsf(current) < 0.5f) duty = 0;
    int dir = current > 0.25f ? 1 : (current < -0.25f ? -1 : 0);
    return {target, current, duty, dir};
  }
};

// ---------- Máy bắn bóng: phần chung ----------
class Machine {
 public:
  Machine() {
    dc_[0].lo = -100;                         // M1 quay 2 chiều
    dc_[1].lo = dc_[2].lo = 0;                // M2, M3 chỉ quay 1 chiều
  }
  virtual ~Machine() {}

  // Motor DC: id 1..3, giá trị % (M1: -100..100, M2/M3: 0..100)
  void setDc(int id, float pct, uint32_t now) { dc_[id - 1].set(pct, now); }
  DcState dc(int id) const { return dc_[id - 1].state(); }

  // Motor 4 (stepper) – lớp con hiện thực
  virtual void setJogRpm(float rpm) = 0;      // chạy tay theo tốc độ, 0 = dừng
  virtual void gotoPos(int32_t pos) = 0;      // tự chạy tới vị trí tuyệt đối
  virtual bool setZero() = 0;                 // đặt gốc 0, false nếu đang quay
  virtual StepState step() = 0;

  void stopAll(uint32_t now) {
    for (int i = 1; i <= 3; i++) setDc(i, 0, now);
    setJogRpm(0);
  }
  bool moving() {
    for (auto& d : dc_) if (fabsf(d.target) >= 0.5f || fabsf(d.current) >= 0.5f) return true;
    return step().running;
  }

  // Gọi liên tục trong loop(): cập nhật dốc tăng/giảm tốc mỗi 20 ms
  void update(uint32_t now) {
    if (now - lastRamp_ >= 20) {
      float dt = (now - lastRamp_) / 1000.0f;
      if (dt > 0.2f) dt = 0.2f;                 // tránh nhảy cóc nếu loop bị nghẽn
      lastRamp_ = now;
      float maxStep = DC_RAMP_PCT_PER_S * dt;
      for (int i = 0; i < 3; i++) {
        DcRamp& d = dc_[i];
        // M3 chờ M2 khởi động trước M3_STAGGER_MS để không sụt nguồn 24V
        bool hold = (i == 2) && fabsf(d.current) < 0.5f && d.target > 0 &&
                    dc_[1].target > 0 && (now - dc_[1].startMs) < M3_STAGGER_MS;
        if (!hold) d.current = moveTowards(d.current, d.target, maxStep);
        applyDc(i + 1, d.current);
      }
    }
    updateStepper(now);
  }

 protected:
  virtual void applyDc(int id, float pct) = 0;      // xuất PWM ra phần cứng
  virtual void updateStepper(uint32_t now) { (void)now; }
  DcRamp dc_[3];
  uint32_t lastRamp_ = 0;
};
