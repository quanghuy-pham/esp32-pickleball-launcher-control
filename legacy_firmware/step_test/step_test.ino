/* ======================================================================================
 * CHƯƠNG TRÌNH TEST RIÊNG BIỆT: STEPPER NEMA 17 + DRIVER TB6600
 * Mục đích: Kiểm tra độc lập tính năng xoay THUẬN (Tiến) - NGHỊCH (Lùi)
 * File: step_test/step_test.ino
 * ======================================================================================
 * ĐẤU NỐI VỚI ĐẾ ESP32 30 CHÂN (Hoặc chân ESP32 DevKit):
 *   - GPIO 18 (Hàng 18 chân S) -> Nối chân PUL+ trên TB6600
 *   - GPIO 19 (Hàng 19 chân S) -> Nối chân DIR+ trên TB6600
 *   - GPIO 21 (Hàng 21 chân S) -> Nối chân ENA+ trên TB6600
 *   - Chân GND (Hàng chân G)   -> Nối chung 3 chân PUL-, DIR-, ENA- trên TB6600
 *
 * NGUỒN ĐỘNG LỰC:
 *   - Cọc VCC của TB6600 -> Nối nguồn 24V (hoặc 12V) từ nguồn tổ ong
 *   - Cọc GND của TB6600 -> Nối nguồn V- (GND) từ nguồn tổ ong
 * ====================================================================================== */

const int PIN_PUL = 18; // Chân phát xung bước (Pulse)
const int PIN_DIR = 19; // Chân chọn chiều quay (Direction)
const int PIN_ENA = 21; // Chân cho phép / ngắt lực (Enable)

// Cấu hình vi bước: 1600 xung/vòng (DIP: SW1=ON, SW2=OFF, SW3=ON)
// Tốc độ: thời gian trễ giữa mỗi nửa chu kỳ xung (micro-giây)
// 600 us -> chu kỳ 1200 us -> ~833 Hz (~31 RPM)
unsigned long stepDelayUs = 600; 

// Trạng thái vận hành
enum MotorState {
  STATE_STOPPED,
  STATE_FORWARD,
  STATE_REVERSE,
  STATE_AUTO_TEST
};

MotorState currentState = STATE_STOPPED;
bool dirInverted = false; // Đảo logic nếu muốn test
unsigned long autoTimerMs = 0;
int autoPhase = 0; // 0: Tiến, 1: Nghỉ, 2: Lùi, 3: Nghỉ

void setDirection(bool forward) {
  bool pinLevel = forward ? LOW : HIGH;
  if (dirInverted) {
    pinLevel = !pinLevel;
  }
  digitalWrite(PIN_DIR, pinLevel);
  // Đợi 20 micro-giây để điện áp chân DIR xác lập ổn định trên Opto TB6600 trước khi phát xung
  delayMicroseconds(20);
}

void printMenu() {
  Serial.println(F("\n========================================================"));
  Serial.println(F("         TEST DONG CO BUOC NEMA 17 + TB6600             "));
  Serial.println(F("========================================================"));
  Serial.println(F(" Cac lenh dieu khien qua Serial (Baudrate: 115200):"));
  Serial.println(F("   1 hoac f   : Chay TIEN (Thuan)"));
  Serial.println(F("   2 hoac r   : Chay LUI  (Nghich)"));
  Serial.println(F("   0 hoac s   : DUNG dong co"));
  Serial.println(F("   a          : Che do AUTO (Tu dong Tien 3s -> Nghi -> Lui 3s)"));
  Serial.println(F("   inv        : Dao nguoc logic chan DIR (HIGH <-> LOW)"));
  Serial.println(F("   + / -      : Tang / Giam toc do"));
  Serial.println(F("   ?          : In lai Menu nay"));
  Serial.println(F("========================================================"));
  Serial.print(F(" [CAU HINH] PUL=GPIO18 | DIR=GPIO19 | ENA=GPIO21 | Logic DIR dao: "));
  Serial.println(dirInverted ? F("DANG BAT") : F("DANG TAT (Chuan)"));
  Serial.println(F("========================================================\n"));
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(PIN_PUL, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_ENA, OUTPUT);

  digitalWrite(PIN_PUL, LOW);
  digitalWrite(PIN_DIR, LOW);
  // TB6600: ENA = LOW là CHO PHÉP (khóa trục), HIGH là THẢ LỎNG trục
  digitalWrite(PIN_ENA, LOW); 

  printMenu();
  Serial.println(F(">> Hay go '1' de chay Tien hoac '2' de chay Lui..."));
}

void processCommand(char c) {
  switch (c) {
    case '1':
    case 'f':
    case 'F': {
      currentState = STATE_FORWARD;
      digitalWrite(PIN_ENA, LOW); // Khóa trục
      setDirection(true);
      Serial.println(F("\n>>> [CHAY TIEN] Da bat DIR = HIGH (3.3V). Con lan dang day TIEN..."));
      break;
    }
    case '2':
    case 'r':
    case 'R': {
      currentState = STATE_REVERSE;
      digitalWrite(PIN_ENA, LOW); // Khóa trục
      setDirection(false);
      Serial.println(F("\n>>> [CHAY LUI] Da bat DIR = LOW (0.0V). Con lan dang chay LUI..."));
      break;
    }
    case '0':
    case 's':
    case 'S': {
      currentState = STATE_STOPPED;
      digitalWrite(PIN_PUL, LOW);
      Serial.println(F("\n>>> [DUNG] Da dung cap xung. Motor dung yen."));
      break;
    }
    case 'a':
    case 'A': {
      currentState = STATE_AUTO_TEST;
      autoPhase = 0;
      autoTimerMs = millis();
      digitalWrite(PIN_ENA, LOW);
      setDirection(true);
      Serial.println(F("\n>>> [AUTO TEST] Bat dau chu trinh: Tien 3s -> Nghi 1s -> Lui 3s -> Nghi 1s"));
      break;
    }
    case '+': {
      if (stepDelayUs > 150) {
        stepDelayUs -= 100;
        Serial.printf(">> Toc do TANG: Chu ky nua buoc = %lu us\n", stepDelayUs);
      } else {
        Serial.println(F(">> Da dat toc do toi da!"));
      }
      break;
    }
    case '-': {
      if (stepDelayUs < 3000) {
        stepDelayUs += 100;
        Serial.printf(">> Toc do GIAM: Chu ky nua buoc = %lu us\n", stepDelayUs);
      }
      break;
    }
    case '?': {
      printMenu();
      break;
    }
  }
}

void loop() {
  // 1. Đọc lệnh từ Serial Monitor
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.equalsIgnoreCase("inv")) {
      dirInverted = !dirInverted;
      Serial.printf(">> Da doi Logic DIR: Dao nguoc = %s\n", dirInverted ? "BAT" : "TAT");
      if (currentState == STATE_FORWARD) setDirection(true);
      if (currentState == STATE_REVERSE) setDirection(false);
    } else if (input.length() > 0) {
      processCommand(input.charAt(0));
    }
  }

  // 2. Xử lý chế độ Tự động Auto Test
  if (currentState == STATE_AUTO_TEST) {
    unsigned long now = millis();
    switch (autoPhase) {
      case 0: // Đang chạy tiến
        if (now - autoTimerMs >= 3000) {
          autoPhase = 1;
          autoTimerMs = now;
          Serial.println(F(" [AUTO] -> TAM NGHI 1 giay..."));
        }
        break;
      case 1: // Tạm nghỉ sau tiến
        if (now - autoTimerMs >= 1000) {
          autoPhase = 2;
          autoTimerMs = now;
          setDirection(false); // Đổi sang lùi
          Serial.println(F(" [AUTO] -> CHAY LUI 3 giay..."));
        }
        break;
      case 2: // Đang chạy lùi
        if (now - autoTimerMs >= 3000) {
          autoPhase = 3;
          autoTimerMs = now;
          Serial.println(F(" [AUTO] -> TAM NGHI 1 giay..."));
        }
        break;
      case 3: // Tạm nghỉ sau lùi
        if (now - autoTimerMs >= 1000) {
          autoPhase = 0;
          autoTimerMs = now;
          setDirection(true); // Đổi sang tiến
          Serial.println(F(" [AUTO] -> CHAY TIEN 3 giay..."));
        }
        break;
    }
  }

  // 3. Phát xung cho động cơ
  bool shouldStep = (currentState == STATE_FORWARD) || 
                    (currentState == STATE_REVERSE) || 
                    (currentState == STATE_AUTO_TEST && (autoPhase == 0 || autoPhase == 2));

  if (shouldStep) {
    digitalWrite(PIN_PUL, HIGH);
    delayMicroseconds(stepDelayUs);
    digitalWrite(PIN_PUL, LOW);
    delayMicroseconds(stepDelayUs);
  }
}
