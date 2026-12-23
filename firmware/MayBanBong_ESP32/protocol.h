// =====================================================================
//  protocol.h — Bộ phân tích lệnh văn bản (giống Serial Monitor) dùng
//  chung cho USB, Bluetooth BLE, Bluetooth SPP và WiFi.
//  Không phụ thuộc phần cứng -> kiểm thử được trên máy tính.
//
//  Lệnh (gõ nhiều lệnh trên 1 dòng, cách nhau bằng dấu cách , hoặc ;)
//    1.<%>  2.<%>  3.<%>    Motor DC: M1 -100..100, M2/M3 0..100   VD: 2.45 3.25
//    4.<rpm>                Stepper chạy tay -300..300 RPM, 4.0 = dừng
//    4.set0                 Đặt gốc 0 (chỉ khi M4 đứng yên)
//    4.home | 4.goto <xung> | 4.move <xung>   Tự chạy về gốc / tới vị trí / nhích
//    0 | s | stop           Dừng tất cả (giảm tốc mượt)
//    ? | status   h | help  Xem trạng thái / trợ giúp
//    json | snap <id> | ping <id> | info | tele <ms>   Lệnh máy (trả về JSON)
// =====================================================================
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <ctype.h>
#include "machine.h"

enum LinkId { LINK_USB = 0, LINK_BLE, LINK_SPP, LINK_WEB, LINK_COUNT };
static const char* const LINK_NAME[LINK_COUNT] = {"USB", "BLE", "SPP", "WiFi"};
static const char* const MOTOR_NAME[5] = {"", "Pheu", "Banh tren", "Banh duoi", "Truc vit"};

// Nơi nhận các dòng phản hồi (Serial, BLE, WiFi...)
class Sink {
 public:
  virtual void line(const char* s) = 0;
  void printf(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[200];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    line(b);
  }
};

class Protocol {
 public:
  explicit Protocol(Machine& m) : m_(m) {}
  uint32_t logSeq = 0;  // số thứ tự nhật ký (để app WiFi biết có dòng mới)

  // ------------------------------------------------------------------
  void handleLine(int from, const char* text, Sink& out, uint32_t now) {
    now_ = now;
    char buf[192];
    size_t n = 0;
    for (const char* p = text; *p && n < sizeof(buf) - 1; p++) {
      char c = *p;
      if (c == ',' || c == ';' || c == '\t' || c == '\r' || c == '\n' || c == '=') c = ' ';
      if (c == ' ' && n > 0 && buf[n - 1] == '.') continue;  // "4. 30" -> "4.30"
      buf[n++] = c;
    }
    buf[n] = 0;

    char* tk[24];
    int nt = 0;
    char* save = nullptr;
    for (char* t = strtok_r(buf, " ", &save); t && nt < 24; t = strtok_r(nullptr, " ", &save)) tk[nt++] = t;
    if (nt == 0) return;

    Session& ss = s_[from];
    if (ss.app) ss.lease = now + APP_LEASE_MS;  // mọi dòng từ app đều gia hạn kết nối

    // Lệnh máy (tele/ping/snap/json/info) không in lại để khỏi rối nhật ký
    bool quiet = true;
    for (int i = 0; i < nt && quiet; i++) quiet = isQuietWord(tk[i]) || isNumber(tk[i]);
    if (!quiet) {
      char echo[200];
      int k = snprintf(echo, sizeof echo, ">");
      for (int i = 0; i < nt && k < (int)sizeof(echo) - 2; i++) k += snprintf(echo + k, sizeof(echo) - k, " %s", tk[i]);
      if (from != LINK_USB && k < (int)sizeof(echo) - 2) snprintf(echo + k, sizeof(echo) - k, "   (%s)", LINK_NAME[from]);
      out.line(echo);
    }

    for (int i = 0; i < nt; i++) {
      const char* t = tk[i];
      const char* arg = (i + 1 < nt) ? tk[i + 1] : nullptr;
      long iv = 0;

      if (is(t, "0") || is(t, "s") || is(t, "stop")) {
        m_.stopAll(now);
        out.line(">> [STOP] Dung tat ca motor (dang giam toc muot...)");
        status(out);
      } else if (is(t, "?") || is(t, "p") || is(t, "status")) {
        status(out);
      } else if (is(t, "h") || is(t, "help")) {
        help(out);
      } else if (is(t, "json") || is(t, "?json") || is(t, "telemetry")) {
        telemetry(out, "tele", 0);
      } else if (is(t, "snap") || is(t, "ping")) {
        long id = 0;
        if (arg && parseInt(arg, iv)) { id = iv; i++; }
        if (is(t, "snap")) telemetry(out, "snap", id);
        else out.printf("{\"ev\":\"pong\",\"n\":%ld,\"up\":%lu}", id, (unsigned long)now);
      } else if (is(t, "info")) {
        info(out);
      } else if (is(t, "tele")) {
        if (arg && parseInt(arg, iv)) { i++; setTele(from, iv, now, out); }
        else out.line(">> [LOI] Cu phap: tele <chu_ky_ms>, VD: tele 200 (tele 0 = tat)");
      } else if (is(t, "set0") || is(t, "4.set0") || is(t, "4.zero") || is(t, "zero")) {
        if (m_.setZero()) {
          out.line(">> [M4] DA DAT LAI MOC VI TRI GOC: 0 xung (0.00 vong)");
          status(out);
        } else {
          StepState s = m_.step();
          out.printf(">> [CANH BAO] Motor 4 dang quay (%.1f RPM)! Hay dung han truoc khi xet goc.", s.currentRpm);
        }
      } else if (is(t, "home") || is(t, "4.home")) {
        m_.gotoPos(0);
        motion(from);
        out.line(">> [OK] Motor 4 -> Ve goc 0");
      } else if (is(t, "goto") || is(t, "4.goto") || is(t, "move") || is(t, "4.move")) {
        if (arg && parseInt(arg, iv)) {
          i++;
          bool rel = is(t, "move") || is(t, "4.move");
          StepState s = m_.step();
          long base = s.gotoActive ? s.gotoPos : s.pos;
          long target = rel ? base + iv : iv;
          m_.gotoPos((int32_t)target);
          motion(from);
          out.printf(">> [OK] Motor 4 -> Di toi %ld xung (%+.2f vong)", target, (float)target / STEPS_PER_REV);
        } else {
          out.printf(">> [LOI] Cu phap: %s <so_xung>, VD: 4.goto 1600", t);
        }
      } else {
        motorToken(t, out, from, now);
      }
    }
  }

  // Gia hạn kết nối cho app WiFi (mỗi lần app hỏi trạng thái)
  void touch(int l, uint32_t now) {
    s_[l].app = true;
    s_[l].lease = now + APP_LEASE_MS;
  }

  // Kênh bị ngắt hẳn (BLE/SPP rời kết nối)
  void linkLost(int l, Sink& all, uint32_t now) {
    s_[l].app = false;
    s_[l].teleMs = 0;
    if (STOP_ON_APP_LOST && motionLink_ == l && m_.moving()) safetyStop(l, all, now);
  }

  // Gọi trong loop(): gửi telemetry định kỳ + kiểm tra an toàn
  void tick(uint32_t now, Sink* const sinks[LINK_COUNT], Sink& all) {
    now_ = now;
    for (int l = 0; l < LINK_COUNT; l++) {
      Session& s = s_[l];
      if (s.app && (int32_t)(now - s.lease) > 0) {  // app im lặng quá APP_LEASE_MS
        s.app = false;
        s.teleMs = 0;
        if (STOP_ON_APP_LOST && motionLink_ == l && m_.moving()) safetyStop(l, all, now);
      }
      if (s.teleMs && sinks[l] && now - s.lastTele >= s.teleMs) {
        s.lastTele = now;
        telemetry(*sinks[l], "tele", 0);
      }
    }
  }

  // ------------------------------------------------------------------
  // Bảng trạng thái – giữ ĐÚNG định dạng cũ để App Android cũ đọc được
  void status(Sink& out) {
    DcState a = m_.dc(1), b = m_.dc(2), c = m_.dc(3);
    StepState s = m_.step();
    out.line("------------------------------------------------------------");
    out.printf(" [M1 - Pheu JGB37]   Muc tieu: %6.1f %%   | Hien tai: %6.1f %%", z(a.target), z(a.current));
    out.printf(" [M2 - Banh tren ]   Muc tieu: %6.1f %%   | Hien tai: %6.1f %%", z(b.target), z(b.current));
    out.printf(" [M3 - Banh duoi ]   Muc tieu: %6.1f %%   | Hien tai: %6.1f %%", z(c.target), z(c.current));
    out.printf(" [M4 - Truc vit  ]   Muc tieu: %6.1f RPM | Hien tai: %6.1f RPM | Vi tri: %ld xung (%+.2f vong)",
               z(s.targetRpm), z(s.currentRpm), (long)s.pos, (float)s.pos / STEPS_PER_REV);
    out.line("------------------------------------------------------------");
  }

  void help(Sink& out) {
    out.line("================ MAY BAN BONG v" FW_VERSION " ================");
    out.line(" 1.<%>  Pheu  (-100..100)   VD: 1.30  1.-25 (dao go ket)");
    out.line(" 2.<%>  Banh tren (0..100)  3.<%> Banh duoi (0..100)  VD: 2.45 3.25");
    out.line(" 4.<rpm> Truc vit chay tay (-300..300), 4.0 = dung");
    out.line(" 4.set0 dat goc | 4.home ve goc | 4.goto <xung> | 4.move <+-xung>");
    out.line(" 0 = DUNG TAT CA | ? = trang thai | json = goi du lieu | info");
    out.line("=====================================================");
  }

  void info(Sink& out) {
    out.printf("{\"ev\":\"info\",\"fw\":\"%s\",\"name\":\"%s\",\"spr\":%d,\"maxRpm\":%.0f,"
               "\"gotoRpm\":%.0f,\"accel\":%.0f,\"ramp\":%.0f,\"links\":\"%s\"}",
               FW_VERSION, DEVICE_NAME, STEPS_PER_REV, M4_MAX_RPM, M4_GOTO_RPM, M4_ACCEL_RPM_S,
               DC_RAMP_PCT_PER_S, linksList());
  }

  // Gói dữ liệu đầy đủ (1 dòng JSON) – dùng cho nút "Chụp mẫu" và vẽ giao diện
  void telemetry(Sink& out, const char* ev, long id) {
    DcState a = m_.dc(1), b = m_.dc(2), c = m_.dc(3);
    StepState s = m_.step();
    char buf[460];
    snprintf(buf, sizeof buf,
             "{\"ev\":\"%s\",\"id\":%ld,\"up\":%lu,"
             "\"m1\":{\"t\":%.1f,\"c\":%.1f,\"d\":%d,\"dir\":%d},"
             "\"m2\":{\"t\":%.1f,\"c\":%.1f,\"d\":%d},"
             "\"m3\":{\"t\":%.1f,\"c\":%.1f,\"d\":%d},"
             "\"m4\":{\"t\":%.1f,\"c\":%.1f,\"hz\":%.0f,\"pos\":%ld,\"rev\":%.3f,"
             "\"run\":%d,\"goto\":%d,\"gt\":%ld,\"homed\":%d},"
             "\"spr\":%d,\"ls\":%lu}",
             ev, id, (unsigned long)now_,
             z(a.target), z(a.current), a.duty, a.dir,
             z(b.target), z(b.current), b.duty,
             z(c.target), z(c.current), c.duty,
             z(s.targetRpm), z(s.currentRpm), fabsf(rpmToHz(s.currentRpm)), (long)s.pos,
             (float)s.pos / STEPS_PER_REV, s.running ? 1 : 0, s.gotoActive ? 1 : 0, (long)s.gotoPos,
             s.homed ? 1 : 0, STEPS_PER_REV, (unsigned long)logSeq);
    out.line(buf);
  }

 private:
  struct Session {
    uint16_t teleMs = 0;
    uint32_t lastTele = 0, lease = 0;
    bool app = false;  // kênh này đang do app điều khiển (có gửi tele / poll)
  };
  Machine& m_;
  Session s_[LINK_COUNT];
  int motionLink_ = -1;  // kênh ra lệnh chạy motor gần nhất
  uint32_t now_ = 0;

  static bool is(const char* a, const char* b) { return strcasecmp(a, b) == 0; }
  static float z(float v) { return fabsf(v) < 0.05f ? 0.0f : v; }  // tránh in "-0.0"
  static bool isNumber(const char* s) { long v; return parseInt(s, v); }
  static bool isQuietWord(const char* s) {
    return is(s, "tele") || is(s, "ping") || is(s, "snap") || is(s, "json") || is(s, "info") ||
           is(s, "telemetry") || is(s, "?json");
  }
  static bool parseInt(const char* s, long& v) {
    char* e;
    v = strtol(s, &e, 10);
    return e != s && *e == 0;
  }
  static bool parseNum(const char* s, float& v) {
    char* e;
    v = strtof(s, &e);
    return e != s && *e == 0 && isfinite(v);
  }
  static const char* linksList() {
    return "USB"
#if ENABLE_BLE
           ",BLE"
#endif
#if ENABLE_BT_CLASSIC
           ",SPP"
#endif
#if ENABLE_WIFI
           ",WiFi"
#endif
        ;
  }

  void motion(int from) { motionLink_ = from; }

  void safetyStop(int l, Sink& all, uint32_t now) {
    m_.stopAll(now);
    motionLink_ = -1;
    all.printf(">> [AN TOAN] Mat ket noi app qua %s -> DUNG TAT CA motor", LINK_NAME[l]);
  }

  void setTele(int from, long ms, uint32_t now, Sink& out) {
    Session& s = s_[from];
    uint16_t v = ms <= 0 ? 0 : (uint16_t)(ms < 50 ? 50 : (ms > 5000 ? 5000 : ms));
    bool changed = v != s.teleMs;
    s.teleMs = v;
    s.app = v > 0;
    s.lease = now + APP_LEASE_MS;
    s.lastTele = now - v;  // gửi gói đầu tiên ngay
    if (changed) out.printf(">> [OK] Telemetry %s: %u ms", LINK_NAME[from], v);
  }

  void motorToken(const char* t, Sink& out, int from, uint32_t now) {
    const char* dot = strchr(t, '.');
    if (!dot || dot - t != 1 || !isdigit((unsigned char)t[0])) {
      out.printf(">> [LOI] Lenh khong hop le: '%s'. Go 'h' de xem huong dan.", t);
      return;
    }
    int id = t[0] - '0';
    float v;
    if (id < 1 || id > 4) {
      out.printf(">> [LOI] So motor phai tu 1 den 4 (nhan duoc: '%s')", t);
      return;
    }
    if (!parseNum(dot + 1, v)) {
      out.printf(">> [LOI] Gia tri khong hop le: '%s'", t);
      return;
    }
    motion(from);
    if (id == 4) {
      float rpm = clampf(v, -M4_MAX_RPM, M4_MAX_RPM);
      m_.setJogRpm(rpm);
      out.printf(">> [OK] Motor 4 (%s) -> Muc tieu: %.1f RPM", MOTOR_NAME[4], z(rpm));
      return;
    }
    if (id > 1 && v < 0) out.printf(">> [CHU Y] Motor %d chi quay 1 chieu -> lay gia tri 0", id);
    m_.setDc(id, v, now);
    out.printf(">> [OK] Motor %d (%s) -> Muc tieu: %.1f %%", id, MOTOR_NAME[id], z(m_.dc(id).target));
  }
};
