# BÁO CÁO KẾ HOẠCH ĐẤU NỐI & VẬN HÀNH ỔN ĐỊNH HỆ THỐNG ĐIỀU KHIỂN MÁY BẮN BÓNG

Tài liệu này tổng hợp toàn bộ kế hoạch đấu nối phần cứng, phân phối nguồn động lực, chuyển mức tín hiệu, khử nhiễu điện từ (EMI) và quy trình kiểm tra đóng điện an toàn cho dự án `dk-maybanbong.kicad_sch`.

![Sơ đồ nguyên lý đấu nối tổng thể](./so-do-dau-noi-truc-quan.png)

---

## 1. Danh mục Thiết bị & Linh kiện Toàn hệ thống (BOM Chuẩn hóa)

| STT | Ký hiệu trên Sơ đồ | Tên thiết bị / Linh kiện | Số lượng | Vai trò & Đặc tính kỹ thuật trong hệ thống |
| :--- | :--- | :--- | :---: | :--- |
| **1** | `J_PWR1` | **Nguồn tổ ong 24V DC (20A – 30A)** | 1 bộ | Nguồn tổng 480W–720W, có 3 cặp cọc `V+` và `V- (COM)` để đi dây hình sao. |
| **2** | `U_BUCK1` | **Mạch hạ áp DC-DC LM2596 (hoặc XL4015)** | 1 mạch | Hạ áp từ `24V` xuống chuẩn **`5.0V`** cấp cho chân `VIN` của ESP32, `VCC` của 3x BTS7960 và `HV` của Level Shifter. |
| **3** | `U_ESP32` | **ESP32 DevKit (30/38 chân) + Đế Breakout vít vặn** | 1 bộ | Vi điều khiển trung tâm phát xung PWM (bánh bắn, cấp bóng) và xung Step/Dir (quay góc). |
| **4** | `BTS1`, `BTS2` | **Module Cầu H BTS7960B (IBT-2 / HW-039)** | 2 module | Điều tốc độc lập 2 **Động cơ DC 895 (12–24V)** làm 2 bánh bắn bóng (quay 1 chiều, dòng đỉnh 15–25A). |
| **5** | `BTS3` | **Module Cầu H BTS7960B (IBT-2 / HW-039)** | 1 module | Điều khiển **Động cơ giảm tốc JGB37-520 (12–24V)** cấp bóng / nâng hạ (có đảo chiều thuận/nghịch). |
| **6** | `U_LVL1` | **Module Logic Level Shifter 3.3V -> 5V (hoặc 74HC245)** | 1 mạch | Đệm mức logic từ `3.3V` của ESP32 lên `5.0V` đủ dòng kích dứt khoát cho Optocoupler của TB6600. |
| **7** | `J_TB_SIG1`, `J_TB_PWR1` | **Driver Stepper TB6600** | 1 module | Điều khiển vi bước cho **Động cơ bước Nema 17 (1.5A – 2.0A)** định vị góc bắn chính xác. |
| **8** | `R_BTS1..3` | **Điện trở 10kΩ (1/4W)** | 3 con | Điện trở kéo xuống `GND` (Pull-down) tại cụm chân `R_EN + L_EN` của 3 mạch BTS7960, khóa cầu H khi ESP32 khởi động. |
| **9** | `C_EMI1..3` | **Tụ gốm 104 (0.1µF / 50V)** | 3–6 con | Hàn trực tiếp trên 2 cực của 2 motor 895 và 1 motor JGB37-520 để dập tia lửa chổi than (chống treo ESP32). |
| **10** | Phụ kiện nguồn | **Cầu chì / CB DC 30A (nhánh động lực) & 2A (nhánh LM2596)** | 1 bộ | Bảo vệ ngắn mạch, kết hợp thanh Domino chia nguồn và dây điện `1.5mm² – 2.5mm²` (14–16 AWG). |

---

## 2. Kiến trúc Phân phối Nguồn Hình Sao (Star Grounding) Chống Sụt Áp & Treo ESP32

Hai động cơ 895 khi khởi động (đề pa) có thể rút dòng tức thời lên tới **15A – 25A mỗi motor**. Nếu lấy nguồn nuôi mạch hạ áp `LM2596` chung trên cùng một sợi dây dẫn hoặc cùng một cầu Domino với 2 mạch `BTS7960` của motor 895, điện áp rơi trên dây đồng và xung nhiễu cảm ứng sẽ làm `GND` của ESP32 bị dâng áp, gây reset ESP32 hoặc cháy cổng tín hiệu.

- **Nhánh 1 (Động lực nặng - Cọc `V+1 / V-1` trên nguồn tổ ong)**: Đi dây `2.5mm²` (14 AWG) qua CB/Cầu chì 30A vào thanh Domino công suất cấp riêng cho `BTS1` (Motor 895 #1) và `BTS2` (Motor 895 #2).
- **Nhánh 2 (Động lực vừa - Cọc `V+2 / V-2` trên nguồn tổ ong)**: Đi dây `1.5mm²` (16 AWG) qua Cầu chì 10A cấp cho `BTS3` (JGB37-520) và `TB6600` (Stepper Nema 17).
- **Nhánh 3 (Nguồn Logic sạch - Cọc `V+3 / V-3` trên nguồn tổ ong)**: Đi dây `0.75mm²` qua Cầu chì 2A trực tiếp vào chân `IN+ / IN-` của **Mạch hạ áp LM2596 (`U_BUCK1`)**. Ngõ ra `OUT+ (+5.0V)` và `OUT- (GND)` của LM2596 cấp cho:
  1. Chân `VIN (5V)` và `GND` của `ESP32 DevKit`.
  2. Chân `VCC (+5V)` và `GND` trên header điều khiển của cả 3 mạch `BTS7960`.
  3. Chân `HV (+5V)` và `GND` của module chuyển mức `Level Shifter 3.3V -> 5V`.

> **QUY TẮC SỐNG CÒN TRƯỚC KHI NỐI MẠCH HẠ ÁP LM2596 VÀO ESP32:**
> Cấp nguồn 24V vào `IN+ / IN-` của LM2596 khi **chưa nối tải**, dùng đồng hồ vạn năng (VOM) đo `OUT+ / OUT-` và vặn biến trở trên LM2596 cho đến khi đồng hồ hiện đúng **`5.0V`** (hoặc `5.05V`), sau đó mới được đấu vào `VIN` của ESP32 và `VCC` của BTS7960!

---

## 3. Bảng Đấu nối Chi tiết Từng Khối (Pin-to-Pin Wiring Table)

| Chân ESP32 | Tên Net (Global Label) | Đấu tới Thiết bị / Chân đích | Linh kiện trung gian trên Bo đệm | Chức năng điều khiển |
| :--- | :--- | :--- | :--- | :--- |
| **`VIN (5V)`** | `+5V` | `LM2596 OUT+` | Cầu Domino +5V | Cấp nguồn 5.0V nuôi ESP32 |
| **`GND`** | `GND` | `LM2596 OUT-` | Cầu Domino GND chung | Mass tham chiếu toàn hệ thống |
| **`3V3`** | `+3V3` | `U_LVL1` chân `LV` | Đi trên bo đệm | Áp tham chiếu 3.3V cho phía LV của Level Shifter |
| **`GPIO 25`** | `M1_RPWM` | `BTS1` Header chân 5 (`RPWM`) | Nối thẳng | Xung PWM điều tốc Bánh bắn 1 (Motor 895 #1) |
| **`GPIO 27`** | `M1_EN` | `BTS1` Header chân 3 (`R_EN`) + chân 4 (`L_EN`) | **Trở `R_BTS1 = 10kΩ` nối xuống `GND`** | Cho phép/Khóa cầu H Bánh bắn 1 |
| **`GPIO 14`** | `M2_RPWM` | `BTS2` Header chân 5 (`RPWM`) | Nối thẳng | Xung PWM điều tốc Bánh bắn 2 (Motor 895 #2) |
| **`GPIO 13`** | `M2_EN` | `BTS2` Header chân 3 (`R_EN`) + chân 4 (`L_EN`) | **Trở `R_BTS2 = 10kΩ` nối xuống `GND`** | Cho phép/Khóa cầu H Bánh bắn 2 |
| **`GPIO 32`** | `M3_RPWM` | `BTS3` Header chân 5 (`RPWM`) | Nối thẳng | Xung PWM quay thuận JGB37-520 |
| **`GPIO 33`** | `M3_LPWM` | `BTS3` Header chân 6 (`LPWM`) | Nối thẳng | Xung PWM quay nghịch JGB37-520 |
| **`GPIO 4`** | `M3_EN` | `BTS3` Header chân 3 (`R_EN`) + chân 4 (`L_EN`) | **Trở `R_BTS3 = 10kΩ` nối xuống `GND`** | Cho phép/Khóa cầu H JGB37-520 |
| **`GPIO 18`** | `STEP_PUL` | `U_LVL1` (`LV1` -> `HV1`: `STEP_PUL_5V`) -> `TB6600 PUL+` | Đệm 3.3V -> 5V | Xung cấp bước (Step Pulse) cho Nema 17 |
| **`GPIO 19`** | `STEP_DIR` | `U_LVL1` (`LV2` -> `HV2`: `STEP_DIR_5V`) -> `TB6600 DIR+` | Đệm 3.3V -> 5V | Tín hiệu chọn chiều quay (Direction) cho Nema 17 |
| **`GPIO 21`** | `STEP_ENA` | `U_LVL1` (`LV3` -> `HV3`: `STEP_ENA_5V`) -> `TB6600 ENA+` | Đệm 3.3V -> 5V | Cho phép/Thả nổi trục Nema 17 (`LOW` = Giữ trục, `HIGH` = Thả trục) |

*(Chân `LPWM` của `BTS1` và `BTS2` nối cứng xuống `GND`; các chân `PUL-`, `DIR-`, `ENA-` của `TB6600` nối cứng xuống `GND`).*

---

## 4. Cài đặt DIP Switch TB6600 & Quy trình Kiểm tra Đóng điện An toàn

1. **Gạt công tắc DIP Switch trên TB6600 cho Nema 17 (1.5A – 2.0A)**:
   - **Vi bước 1/8 (`1600 xung/vòng`)**: `SW1 = ON`, `SW2 = OFF`, `SW3 = ON`.
   - **Dòng định mức `1.5A (Avg) / 1.7A (Peak)`**: `SW4 = ON`, `SW5 = ON`, `SW6 = OFF`.
2. **Khởi động mềm (Soft-Start) trong phần mềm**:
   - Tăng dần PWM của 2 motor 895 từ `0` lên mức đặt trong `800ms – 1500ms`, bật `BTS1` trước `BTS2` `300ms` để tránh sập nguồn tổ ong 24V.
3. **5 Bước kiểm tra trước khi chạy thật**:
   - Đo thông mạch kiểm tra không chạm chập `+24V`/`GND` và `+5V`/`GND`; đo trở `EN` xuống `GND` = `10kΩ`.
   - Chỉnh áp `LM2596` đạt chuẩn `5.0V` trước khi nối vào ESP32.
   - Đóng điện tĩnh kiểm tra 3 motor DC đứng im khi ESP32 khởi động.
   - Test từng motor ở `20% PWM` kiểm tra chiều quay.
   - Chạy full tải với hàm Soft-Start.
