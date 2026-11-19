# HƯỚNG DẪN CHI TIẾT SƠ ĐỒ CHÂN & PHÂN LOẠI GPIO CHO ESP32 (NodeMCU-32S / 38-PIN)

Tài liệu này cung cấp toàn bộ kiến thức cần thiết về sơ đồ chân, phân loại chức năng, quy tắc ưu tiên cắm **Analog / Digital**, mạch bảo vệ và các lưu ý an toàn khi sử dụng vi điều khiển **ESP32 NodeMCU-32S (bản 38 chân)** trong dự án Hệ thống cảnh báo cháy & phun nước minh họa.

---

## 1. SƠ ĐỒ CHÂN TỔNG QUAN (PINOUT MAP)

Dự án nhóm chính thức sử dụng biến thể **ESP32 DevKit / NodeMCU-32S loại 38 chân (38-pin)** kết hợp với mạch mở rộng **Breakout Board 38P**.

### Sơ đồ chi tiết ESP32 DevKit 38 Chân (NodeMCU-32S / ESP32-WROOM-32)

```text
                               +-------------------+
                       3V3 [ ] |                   | [ ] GND
                        EN [ ] |                   | [ ] GPIO 23 (VSPI MOSI)
             (ADC1_0)  D36 [ ] |                   | [ ] GPIO 22 (I2C SCL)
             (ADC1_3)  D39 [ ] |                   | [ ] GPIO 1  (TX0 / Debug)
             (ADC1_6)  D34 [ ] |                   | [ ] GPIO 3  (RX0 / Debug)
             (ADC1_7)  D35 [ ] |                   | [ ] GPIO 21 (I2C SDA)
             (ADC1_4)  D32 [ ] |                   | [ ] GND
             (ADC1_5)  D33 [ ] |                   | [ ] GPIO 19 (VSPI MISO)
             (DAC1)    D25 [ ] |      ESP32        | [ ] GPIO 18 (VSPI SCK)
             (DAC2)    D26 [ ] |     38 PINS       | [ ] GPIO 5  (VSPI CS)
                       D27 [ ] |    NodeMCU-32S    | [ ] GPIO 17 (UART2 TX)
                       D14 [ ] |                   | [ ] GPIO 16 (UART2 RX)
             (ADC2_5)  D12 [ ] |                   | [ ] GPIO 4  (1-Wire / DHT11)
                       GND [ ] |                   | [ ] GPIO 0  (BOOT)
             (ADC2_4)  D13 [ ] |                   | [ ] GPIO 2  (Onboard LED)
           🔴 (FLASH)   D9 [ ] |                   | [ ] GPIO 15 (Strapping)
           🔴 (FLASH)  D10 [ ] |                   | [ ] GPIO 8  (FLASH) 🔴
           🔴 (FLASH)  D11 [ ] |                   | [ ] GPIO 7  (FLASH) 🔴
                  5V / VIN [ ] |                   | [ ] GPIO 6  (FLASH) 🔴
                               +-------------------+
                                       [USB]
```

> [!CAUTION]
> **CẢNH BÁO SỐNG CÒN VỚI BẢN 38 CHÂN:**
> Bản 38 chân đưa thêm 6 chân kết nối trực tiếp với bộ nhớ Flash SPI tích hợp bên trong chip ra hàng chân ngoài: **GPIO 6, GPIO 7, GPIO 8, GPIO 9, GPIO 10, GPIO 11** (nằm ở 2 góc dưới cùng sát cổng USB).
> **TUYỆT ĐỐI KHÔNG CẮM BẤT KỲ DÂY NÀO VÀO 6 CHÂN NÀY**. Bất kỳ tác động điện áp nào vào 6 chân này sẽ làm treo vi điều khiển, lỗi nạp chương trình hoặc hỏng vĩnh viễn chip ESP32!

---

## 2. PHÂN LOẠI MỨC ĐỘ AN TOÀN KHI SỬ DỤNG GPIO

| Mức độ | Nhãn màu | Ý nghĩa sử dụng |
| :--- | :---: | :--- |
| **Cực kỳ an toàn** | 🟢 | Hoạt động bình thường ở mọi chế độ, khuyên dùng làm GPIO chuẩn (Input/Output). |
| **Chỉ làm ngõ vào** | 🟠 | Chỉ dùng làm `INPUT` (không hỗ trợ `OUTPUT`, không có trở kéo nội). |
| **Cần thận trọng** | 🟡 | Là chân Boot (Strapping Pins) hoặc chân nạp Serial; cần chú ý trạng thái lúc khởi động. |
| **Cấm sử dụng** | 🔴 | Tuyệt đối không đấu dây; sẽ làm treo mạch hoặc hỏng vi điều khiển. |

* 🟢 **Tuyệt đối an toàn:** `GPIO 4, 16, 17, 18, 19, 21, 22, 23, 27, 32, 33` và các chân DAC/PWM (`25, 26`).
* 🟠 **Chỉ làm ngõ vào:** `GPIO 34, 35, 36 (VP), 39 (VN)`.
* 🟡 **Cẩn trọng (Chân Boot/Debug):** `GPIO 0, 1, 2, 3, 12, 15`.
* 🔴 **Cấm sử dụng (Chân Flash):** `GPIO 6, 7, 8, 9, 10, 11`.

---

## 3. NGUYÊN TẮC ƯU TIÊN: CHÂN NÀO CẮM ANALOG, CHÂN NÀO CẮM DIGITAL?

### 3.1. Các chân ƯU TIÊN cắm ANALOG

Cảm biến Analog (như **MQ-2**) cần đọc bằng hàm `analogRead(pin)`.

```mermaid
graph TD
    subgraph UUTIEN_1 ["🏆 ƯU TIÊN SỐ 1 CHO ANALOG INPUT (Tối ưu tài nguyên nhất)"]
        A1["GPIO 36 (VP)"]
        A2["GPIO 39 (VN)"]
        A3["GPIO 34"]
        A4["GPIO 35"]
    end
    
    subgraph UUTIEN_2 ["🥈 ƯU TIÊN SỐ 2 (Dùng khi hết 4 chân trên)"]
        B1["GPIO 32"]
        B2["GPIO 33"]
    end

    subgraph DAC_PWM ["⚡ PWM / ANALOG OUT"]
        D1["GPIO 25 (DAC1 / PWM)"]
        D2["GPIO 26 (DAC2 / PWM)"]
    end
```

#### 🏆 Ưu tiên số 1 cho Analog Input: `GPIO 34, 35, 36 (VP), 39 (VN)`
* **Lý do kỹ thuật:** 4 chân này vốn dĩ là **Input-Only** (không thể xuất xung `OUTPUT`). Trong khi đó, cả 4 chân này đều thuộc **ADC1** (đọc Analog cực kỳ chuẩn xác và **hoàn toàn không bị vô hiệu hóa khi bật Wi-Fi**).
* **Kết luận:** Hãy dành riêng 4 chân này cho cảm biến đọc Analog như **MQ-2**, tiết kiệm các chân 2 chiều khác cho Relay, Còi, LED RGB.

#### ❌ CÁC CHÂN TUYỆT ĐỐI TRÁNH DÙNG CHO ANALOG:
* **Toàn bộ các chân thuộc ADC2:** `GPIO 0, 2, 4, 12, 13, 14, 15, 25, 26, 27`.
* Khi gọi `WiFi.begin()` hoặc bật Bluetooth, **bộ ADC2 bị phần cứng Wi-Fi chiếm dụng hoàn toàn**. Lệnh `analogRead()` trên các chân này sẽ lập tức trả về giá trị 0 hoặc làm treo mạch!

---

### 3.2. Các chân ƯU TIÊN cắm DIGITAL

Tín hiệu số gồm 2 dạng: **Digital Input** (nút nhấn, cảm biến phát hiện mức HIGH/LOW) và **Digital Output** (kích Relay, bật tắt LED, còi Buzzer, LED RGB).

#### 🟢 Ưu tiên cho Digital Input (Nút nhấn, Cảm biến lửa LM393 D0, DHT11 Data)
* **Khuyên dùng:** `GPIO 18, 19, 21, 22, 23, 27, 4`
* **Lý do kỹ thuật:**
  1. Hỗ trợ đầy đủ điện trở kéo nội bộ: Khai báo `pinMode(pin, INPUT_PULLUP)` trong code là có thể cắm thẳng nút nhấn xuống GND mà **không cần hàn thêm trở ngoài**.
  2. Hỗ trợ ngắt ngoài (`attachInterrupt`) rất nhạy, phù hợp cho cảm biến lửa LM393 chân D0 để ngắt báo động tức thì khi phát hiện lửa.

#### 🟢 Ưu tiên cho Digital Output (Module Relay, Còi Buzzer, LED RGB)
* **Khuyên dùng hàng đầu:** `GPIO 16, 17, 18, 19, 21, 22, 23, 25, 26, 27`
* **LƯU Ý CỰC KỲ QUAN TRỌNG VỚI RELAY:**
  * Tránh cắm Relay vào các chân **GPIO 0, 2, 5, 12, 15**.
  * Trong khoảng 0.5 – 1 giây đầu khi vừa cắm nguồn ESP32, các chân Boot (0, 2, 12, 15) và chân CS (5) sẽ tự động phát ra các xung kiểm tra chip.
  * Nếu cắm Relay vào các chân này, **Relay sẽ bị đóng ngắt giật "tạch tạch" 1-2 lần khi khởi động**.
  * Do đó, chân **GPIO 23** là lựa chọn an toàn tuyệt đối cho Relay.

---

### 3.3. MA TRẬN TỔNG HỢP ƯU TIÊN CẮM DÂY (DECISION MATRIX)

Dưới đây là bảng phân chân chính thức khớp với 3 Block chức năng của dự án:

| Block | Linh kiện / Thiết bị | Dạng tín hiệu | Chân ESP32 | Vì sao chọn? | Lưu ý đấu nối |
| :---: | :--- | :---: | :---: | :--- | :--- |
| **Sensor** | **Khói MQ-2 (AO)** | Analog In | **GPIO 34** | Thuộc ADC1, không mất khi bật Wi-Fi; tận dụng chân Input-Only. | **Bắt buộc qua cầu phân áp 1kΩ - 2kΩ** hạ 5V về ≤3.3V. |
| **Sensor** | **Lửa LM393 (D0)** | Digital In | **GPIO 18** | Có `INPUT_PULLUP`, hỗ trợ ngắt tức thì (`attachInterrupt`). | Cấp VCC = 3.3V để ngõ ra D0 an toàn với ESP32. |
| **Sensor** | **Nhiệt ẩm DHT11 (DATA)** | Digital In/Out | **GPIO 4** | Giao thức 1-Wire tốc độ cao, chân an toàn không vướng Boot. | Thêm trở kéo 4.7kΩ–10kΩ nếu dùng cảm biến trần. |
| **Alert** | **Nút nhấn khẩn cấp** | Digital In | **GPIO 19** | Tận dụng lệnh `pinMode(pin, INPUT_PULLUP)`. | 1 chân vào GPIO 19, 1 chân nối thẳng GND. |
| **Alert** | **Còi Buzzer 5V** | Digital Out | **GPIO 22** | Hỗ trợ phát xung âm thanh qua bộ `ledcWrite()`. | Cực (+) vào GPIO 22, cực (-) vào GND. |
| **Alert** | **LED RGB (Âm chung)** | Digital Out | **GPIO 25, 26, 27** | 3 kênh PWM điều khiển màu độc lập qua `ledcWrite()`. | Cathode chung -> GND; R -> 25, G -> 26, B -> 27 (qua 3 trở 220Ω). |
| **Action** | **Module Relay 5V** | Digital Out | **GPIO 23** | **Không bị nhảy xung lúc boot**, chống giật relay lúc bật nguồn. | Tín hiệu IN vào GPIO 23, nguồn VCC 5V. |
| **Action** | **Đèn LED đỏ (Minh họa bơm)** | Tải cơ khí | **Không tốn GPIO** | Đấu trực tiếp vào tiếp điểm **NO - COM** của Relay. | Nối qua trở 220Ω, tự sáng khi Relay đóng tiếp điểm. |
| *Dự phòng* | **Chân mở rộng / I2C** | In/Out | **GPIO 21, 16, 17** | Các chân sạch, rảnh rỗi dùng mở rộng sau này. | GPIO 21 chuẩn SDA nếu gắn màn hình LCD/OLED. |

---

## 4. BẢNG TRA CỨU NHANH TẤT CẢ CÁC CHÂN (CHEATSHEET)

| Chân | Hướng I/O | Mức an toàn | Ưu tiên Analog / Digital | Ghi chú & Cảnh báo |
| :---: | :---: | :---: | :---: | :--- |
| **GPIO 0** | In/Out | 🟡 | Tránh dùng | Chân nút BOOT; phải là HIGH lúc khởi động. |
| **GPIO 1** | Out | 🟡 | Tránh dùng | Chân nạp USB Serial TX0. |
| **GPIO 2** | In/Out | 🟡 | Tránh dùng | Nối LED xanh onboard; phát xung khi nạp code. |
| **GPIO 3** | In | 🟡 | Tránh dùng | Chân nạp USB Serial RX0. |
| **GPIO 4** | In/Out | 🟢 | **Digital In/Out (DHT11)** | Chuẩn cho 1-Wire (DHT11/22). Thuộc ADC2 (tránh Analog). |
| **GPIO 5** | In/Out | 🟢 | **Digital Out (CS)** | VSPI CS. Phát xung PWM nhẹ lúc boot (tránh Relay). |
| **GPIO 6-11**| **CẤM** | 🔴 | **CẤM DÙNG (FLASH)** | Nối trực tiếp chip nhớ Flash bên trong. Tuyệt đối không cắm. |
| **GPIO 12**| In/Out | 🟡 | Tránh dùng | Chân Strapping chọn điện áp Flash (nguy hiểm nếu kéo High). |
| **GPIO 13**| In/Out | 🟢 | **Digital In/Out** | Dùng tốt cho Digital. Thuộc ADC2 (tránh Analog). |
| **GPIO 14**| In/Out | 🟢 | **Digital In/Out** | Dùng tốt cho Digital. Thuộc ADC2 (tránh Analog). |
| **GPIO 15**| In/Out | 🟡 | Tránh dùng | Chân Strapping xuất log boot. |
| **GPIO 16**| In/Out | 🟢 | **Digital In/Out** | Tuyệt đối an toàn. Chân rảnh dự phòng mở rộng. |
| **GPIO 17**| In/Out | 🟢 | **Digital In/Out** | Tuyệt đối an toàn. Chân rảnh dự phòng mở rộng. |
| **GPIO 18**| In/Out | 🟢 | **Digital In (Flame D0)** | VSPI SCK, ngắt ngoài rất nhạy. Dành cho cảm biến lửa LM393. |
| **GPIO 19**| In/Out | 🟢 | **Digital In (Nút bấm)** | VSPI MISO. Rất tốt cho nút nhấn (`INPUT_PULLUP`). |
| **GPIO 21**| In/Out | 🟢 | **Digital In/Out (Dự phòng)** | Chuẩn I2C SDA hoặc GPIO sạch dự phòng. |
| **GPIO 22**| In/Out | 🟢 | **Digital Out (Buzzer)** | Chuẩn I2C SCL hoặc Digital Output / PWM cho Còi Buzzer. |
| **GPIO 23**| In/Out | 🟢 | **Digital Out (Relay)** | **Lý tưởng nhất cho Relay** (không bị giật xung lúc boot). |
| **GPIO 25**| In/Out | 🟢 | **PWM Out (LED RGB - R)** | Hỗ trợ DAC1 / PWM. Dành cho kênh Đỏ của LED RGB. |
| **GPIO 26**| In/Out | 🟢 | **PWM Out (LED RGB - G)** | Hỗ trợ DAC2 / PWM. Dành cho kênh Xanh lá của LED RGB. |
| **GPIO 27**| In/Out | 🟢 | **PWM Out (LED RGB - B)** | Tuyệt đối an toàn. Dành cho kênh Xanh dương của LED RGB. |
| **GPIO 32**| In/Out | 🟢 | **Analog In (Ưu tiên 2)** | Thuộc ADC1 (an toàn khi bật Wi-Fi). |
| **GPIO 33**| In/Out | 🟢 | **Analog In (Ưu tiên 2)** | Thuộc ADC1 (an toàn khi bật Wi-Fi). |
| **GPIO 34**| **Chỉ In**| 🟠 | **Analog In (MQ-2 AO)** | **Lý tưởng nhất cho MQ-2** (ADC1, không mất khi có Wi-Fi). |
| **GPIO 35**| **Chỉ In**| 🟠 | **Analog In (Dự phòng)** | Tận dụng chân Input-Only đọc cảm biến Analog. |
| **GPIO 36**| **Chỉ In**| 🟠 | **Analog In (Dự phòng)** | Chân VP, lọc nhiễu tốt, an toàn với Wi-Fi. |
| **GPIO 39**| **Chỉ In**| 🟠 | **Analog In (Dự phòng)** | Chân VN, lọc nhiễu tốt, an toàn với Wi-Fi. |

---

## 5. SƠ ĐỒ ĐẤU NỐI HOÀN CHỈNH CHO HỆ THỐNG BÁO CHÁY

```text
       +-------------------------------------------------------------+
       |             ESP32 38-PIN CẤU HÌNH HỆ THỐNG BÁO CHÁY         |
       +-------------------------------------------------------------+
       | [SENSOR BLOCK]                                              |
       |  - Khói MQ-2 (AO qua phân áp)  --> GPIO 34 (ADC1 an toàn)   |
       |  - Cảm biến lửa LM393 (D0)     --> GPIO 18 (Ngắt nhanh)     |
       |  - Nhiệt độ DHT11 (DATA)       --> GPIO 4  (Chuẩn 1-Wire)   |
       |                                                             |
       | [ALERT BLOCK]                                               |
       |  - Nút bấm Mute/Khẩn cấp       --> GPIO 19 (Có PULLUP nội)  |
       |  - Còi Buzzer 5V               --> GPIO 22 (PWM Audio)      |
       |  - LED RGB Kênh Đỏ (R)         --> GPIO 25 (PWM)            |
       |  - LED RGB Kênh Xanh lá (G)    --> GPIO 26 (PWM)            |
       |  - LED RGB Kênh Xanh dương (B) --> GPIO 27 (PWM)            |
       |                                                             |
       | [ACTION BLOCK]                                              |
       |  - Module Relay bơm nước (IN)  --> GPIO 23 (Chống giật boot)|
       |  - LED đỏ minh họa bơm nước    --> Đấu vào NO-COM của Relay |
       +-------------------------------------------------------------+
```

### 5.1. Mạch cầu phân áp bảo vệ ESP32 từ ngõ ra 5V của MQ-2
Cảm biến MQ-2 chạy nguồn 5V nên chân AO có thể xuất điện áp lên đến gần 5V, trong khi chân ESP32 chỉ chịu tối đa 3.3V. **Bắt buộc dùng cầu phân áp:**
```text
Chân AO (0-5V) của MQ-2 ────[ Điện trở 1kΩ ]────┬────> Chân GPIO 34 của ESP32 (0-3.3V)
                                                │
                                         [ Điện trở 2kΩ ]
                                                │
                                               GND
```
*Công thức:* $V_{\text{ESP32}} = V_{\text{AO}} \times \frac{2\text{k}\Omega}{1\text{k}\Omega + 2\text{k}\Omega} = V_{\text{AO}} \times \frac{2}{3}$. Khi $V_{\text{AO}} = 5\,\text{V} \implies V_{\text{ESP32}} \approx 3.33\,\text{V}$ (ngưỡng an toàn tuyệt đối).

---

### 5.2. Đấu nối Cảm biến lửa LM393 (Loại 3 chân: VCC, GND, D0)
Module cảm biến lửa LM393 có bộ so sánh điện áp tích hợp:
* **VCC:** Nối vào chân **3V3** của ESP32 *(Lưu ý: Cấp nguồn 3.3V giúp tín hiệu ngõ ra D0 ở mức 3.3V, bảo vệ an toàn cho chân vi điều khiển mà không cần trở hạ áp)*.
* **GND:** Nối vào **GND** của ESP32.
* **D0:** Nối trực tiếp vào **GPIO 18** của ESP32.
* **Chỉnh độ nhạy:** Xoay biến trở vi chỉnh màu xanh trên module để đèn LED tín hiệu chỉ sáng khi phát hiện ngọn lửa ở cự ly mong muốn.

---

### 5.3. Đấu nối LED RGB đơn (Loại 4 chân, Âm chung - Common Cathode)
Bóng LED RGB 4 chân có thứ tự chân thông thường (nhìn từ mặt vát, chân dài nhất là chân 2):
1. **Chân 1 (R - Đỏ):** Nối qua **Điện trở 220Ω** ────> **GPIO 25**
2. **Chân 2 (Cathode - Âm chung, chân dài nhất):** Nối trực tiếp xuống **GND**
3. **Chân 3 (G - Xanh lá):** Nối qua **Điện trở 220Ω** ────> **GPIO 26**
4. **Chân 4 (B - Xanh dương):** Nối qua **Điện trở 220Ω** ────> **GPIO 27**

> [!WARNING]
> **Tuyệt đối không nối chân R, G, B trực tiếp vào GPIO mà không có trở 220Ω**. Nếu không có trở hạn dòng, dòng điện quá mức sẽ làm cháy LED hoặc làm hỏng bộ đệm output của chip ESP32.

---

### 5.4. Đấu nối Action Block: Relay 5V và LED đơn minh họa xả nước
Relay nhận lệnh đóng ngắt từ ESP32, tiếp điểm đầu ra NO-COM điều khiển đèn LED đơn:
* **Tín hiệu điều khiển:**
  * **VCC Relay:** Nối nguồn **5V**.
  * **GND Relay:** Nối **GND**.
  * **IN Relay:** Nối vào **GPIO 23** của ESP32.
* **Tiếp điểm tải (NO - COM đóng ngắt LED đơn):**
```text
Nguồn 5V ────> Chân COM (Relay)
               Chân NO  (Relay) ────[ Điện trở 220Ω ]────> Anode (+) LED đỏ
                                                           Cathode (-) LED đỏ ────> GND
```
* Khi ESP32 kích GPIO 23, Relay đóng tiếp điểm (tạch) $\rightarrow$ dòng 5V đi qua NO $\rightarrow$ LED đỏ sáng rực rỡ tượng trưng cho máy bơm nước đang xả nước.
* Khi ngắt kích, tiếp điểm hở $\rightarrow$ LED đỏ tắt hoàn toàn.

---

### 5.5. Nguyên tắc Nối chung Mass (Common Ground)
Khi cấp nguồn ngoài 5V từ Adapter cho Module Relay hoặc cảm biến MQ-2:
* Chân **GND của nguồn ngoài 5V** bắt buộc phải được **nối chung với chân GND của ESP32**.
* Nếu không có điểm chung tham chiếu (Common Ground), tín hiệu điều khiển Relay sẽ không kích được và các giá trị đọc Analog/Digital sẽ bị nhiễu loạn.

---

### 5.6. Lưu ý về nhiệt độ của Cảm biến MQ-2
* Cảm biến MQ-2 bên trong có cuộn dây nung sấy (internal heater) để đốt nóng lớp màng bán dẫn SnO2.
* Do đó, sau khi cắm nguồn 2–5 phút, **vỏ kim loại của MQ-2 sẽ ấm/nóng nhẹ**. Đây là hiện tượng **hoàn toàn bình thường**, không phải chập mạch. Tuy nhiên, nếu board ESP32 bị nóng rát tay thì phải lập tức rút nguồn kiểm tra ngắn mạch.

---
*Tài liệu được cập nhật dựa trên cấu hình phần cứng thực tế của Nhóm 12 — Đồ án IoT.*
