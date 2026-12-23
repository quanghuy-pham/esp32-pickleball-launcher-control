// =====================================================================
//  machine_hw.h — Phần cứng thật: PWM (LEDC) cho 3 BTS7960 và
//  FastAccelStepper cho TB6600 (xung do phần cứng RMT tạo ra, không
//  bị giật khi WiFi/Bluetooth đang bận như cách bật/tắt chân bằng tay).
// =====================================================================
#pragma once
#include <Arduino.h>
#include <esp_arduino_version.h>
#include <FastAccelStepper.h>
#include <Preferences.h>
#include "machine.h"

// Thứ tự kênh PWM: 0 = M1 RPWM, 1 = M1 LPWM, 2 = M2 RPWM, 3 = M3 RPWM
static const int PWM_PIN[4] = {PIN_M1_RPWM, PIN_M1_LPWM, PIN_M2_RPWM, PIN_M3_RPWM};
static const int EN_PIN[3] = {PIN_M1_EN, PIN_M2_EN, PIN_M3_EN};

class HwMachine : public Machine {
 public:
  bool begin() {
    // 1) Khoá tất cả chân ra ở mức an toàn ngay khi khởi động
    const int outs[] = {PIN_M1_EN, PIN_M2_EN, PIN_M3_EN, PIN_M1_RPWM, PIN_M1_LPWM,
                        PIN_M2_RPWM, PIN_M3_RPWM, PIN_M4_PUL, PIN_M4_DIR};
    for (int p : outs) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
    pinMode(PIN_M4_ENA, OUTPUT);
    digitalWrite(PIN_M4_ENA, M4_HOLD_WHEN_STOP ? LOW : HIGH);  // ENA+ HIGH = nhả trục

    // 2) PWM 20 kHz cho 3 mạch BTS7960
    for (int i = 0; i < 4; i++) pwmAttach(PWM_PIN[i], i);

    // 3) Stepper Nema 17 qua TB6600
    engine_.init();
    st_ = engine_.stepperConnectToPin(PIN_M4_PUL);
    if (!st_) return false;
    st_->setDirectionPin(PIN_M4_DIR, !M4_DIR_INVERT, 200);  // đổi chiều: chờ 200 µs rồi mới phát xung
    st_->setEnablePin(PIN_M4_ENA, true);                    // ENA+ mức LOW = driver hoạt động
    if (M4_HOLD_WHEN_STOP) {
      st_->setAutoEnable(false);
      st_->enableOutputs();
    } else {
      st_->setAutoEnable(true);        // tự bật driver trước khi chạy, tự nhả sau khi dừng
      st_->setDelayToEnable(5000);     // 5 ms cho TB6600 sẵn sàng
      st_->setDelayToDisable(300);     // giữ trục thêm 0.3 s cho ổn định rồi mới nhả
    }
    st_->setAcceleration((int32_t)rpmToHz(M4_ACCEL_RPM_S));

#if M4_SAVE_POSITION
    prefs_.begin("maybanbong", false);
    savedPos_ = prefs_.getInt("pos", 0);
    homed_ = savedHomed_ = prefs_.getBool("homed", false);
    st_->setCurrentPosition(savedPos_);
#endif
    return true;
  }

  bool restoredPosition() const { return homed_; }

  // ---------------- Motor 4 ----------------
  void setJogRpm(float rpm) override {
    if (!st_) return;
    rpm = clampf(rpm, -M4_MAX_RPM, M4_MAX_RPM);
    gotoActive_ = pendingGoto_ = false;
    if (fabsf(rpm) < 0.5f) {
      jogRpm_ = 0;
      st_->stopMove();                 // giảm tốc theo gia tốc rồi dừng
      return;
    }
    jogRpm_ = rpm;
    st_->setSpeedInHz((uint32_t)lroundf(rpmToHz(fabsf(rpm))));
    if (rpm > 0) st_->runForward(); else st_->runBackward();   // tự đảo chiều mượt nếu cần
    st_->applySpeedAcceleration();
  }

  void gotoPos(int32_t pos) override {
    if (!st_) return;
    jogRpm_ = 0;
    gotoPos_ = pos;
    gotoActive_ = true;
    st_->setSpeedInHz((uint32_t)lroundf(rpmToHz(M4_GOTO_RPM)));
    if (st_->isRunning()) {            // đang chạy: dừng mượt trước rồi mới đi tới đích
      st_->stopMove();
      pendingGoto_ = true;
    } else {
      pendingGoto_ = false;
      st_->moveTo(pos);
    }
  }

  bool setZero() override {
    if (!st_ || st_->isRunning() || fabsf(jogRpm_) > 0) return false;
    st_->setCurrentPosition(0);
    homed_ = true;
    gotoActive_ = pendingGoto_ = false;
    savePosition(0);
    return true;
  }

  StepState step() override {
    StepState s = {0, 0, 0, 0, false, false, homed_};
    if (!st_) return s;
    s.pos = st_->getCurrentPosition();
    s.running = st_->isRunning() || pendingGoto_;
    s.currentRpm = hzToRpm(st_->getCurrentSpeedInMilliHz(false) / 1000.0f);
    s.gotoActive = gotoActive_;
    s.gotoPos = gotoPos_;
    s.homed = homed_;
    if (gotoActive_) s.targetRpm = (gotoPos_ >= s.pos) ? M4_GOTO_RPM : -M4_GOTO_RPM;
    else s.targetRpm = jogRpm_;
    if (gotoActive_ && gotoPos_ == s.pos && !s.running) s.targetRpm = 0;
    return s;
  }

 protected:
  // ---------------- Motor DC ----------------
  void applyDc(int id, float pct) override {
    int i = id - 1;
    int duty = (fabsf(pct) < 0.5f) ? 0 : (int)lroundf(fabsf(pct) * PWM_MAX / 100.0f);
    int signedDuty = pct < 0 ? -duty : duty;
    if (signedDuty == last_[i]) return;          // không đổi -> khỏi ghi lại
    last_[i] = signedDuty;
    const int rp = (i == 0) ? 0 : i + 1;         // chỉ số kênh trong PWM_PIN
    if (duty == 0) {                             // về 0: hạ PWM, ngắt EN -> motor thả trôi
      pwmWrite(rp, 0);
      if (i == 0) pwmWrite(1, 0);
      digitalWrite(EN_PIN[i], LOW);
      return;
    }
    digitalWrite(EN_PIN[i], HIGH);
    if (i == 0 && pct < 0) {                     // M1 quay ngược (gỡ kẹt)
      pwmWrite(0, 0);
      pwmWrite(1, duty);
    } else {
      if (i == 0) pwmWrite(1, 0);
      pwmWrite(rp, duty);
    }
  }

  void updateStepper(uint32_t now) override {
    if (!st_) return;
    if (pendingGoto_ && !st_->isRunning()) {     // đã dừng hẳn -> bắt đầu đi tới đích
      pendingGoto_ = false;
      st_->moveTo(gotoPos_);
    }
    if (gotoActive_ && !pendingGoto_ && !st_->isRunning()) gotoActive_ = false;   // đã tới nơi

    // Lưu vị trí vào flash khi đã đứng yên 1 giây (đỡ mòn flash)
    if (st_->isRunning()) lastMoveMs_ = now;
    else if (now - lastMoveMs_ > 1000) savePosition(st_->getCurrentPosition());
  }

 private:
  static void pwmAttach(int pin, int ch) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    (void)ch;
    ledcAttach(pin, PWM_FREQ_HZ, PWM_BITS);
#else
    ledcSetup(ch, PWM_FREQ_HZ, PWM_BITS);
    ledcAttachPin(pin, ch);
#endif
    pwmWrite(ch, 0);
  }
  static void pwmWrite(int ch, int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(PWM_PIN[ch], duty);
#else
    ledcWrite(ch, duty);
#endif
  }

  void savePosition(int32_t pos) {
#if M4_SAVE_POSITION
    if (pos == savedPos_ && homed_ == savedHomed_) return;
    prefs_.putInt("pos", pos);
    prefs_.putBool("homed", homed_);
    savedPos_ = pos;
    savedHomed_ = homed_;
#else
    (void)pos;
#endif
  }

  FastAccelStepperEngine engine_;
  FastAccelStepper* st_ = nullptr;
  Preferences prefs_;
  float jogRpm_ = 0;
  int32_t gotoPos_ = 0, savedPos_ = 0;
  bool gotoActive_ = false, pendingGoto_ = false, homed_ = false, savedHomed_ = false;
  uint32_t lastMoveMs_ = 0;
  int last_[3] = {9999, 9999, 9999};
};
