# HƯỚNG DẪN KỸ THUẬT: ĐÈN LED RGB ĐƠN (4 CHÂN, ÂM CHUNG - COMMON CATHODE)

Tài liệu hướng dẫn chi tiết cách nhận biết các chân của bóng LED RGB 4 chân rời, cách tính điện trở hạn dòng bảo vệ chân GPIO, sơ đồ đấu nối và mã nguồn điều khiển màu sắc cảnh báo bằng xung PWM trên **ESP32 NodeMCU-32S (38 chân)**.

---

## 1. THÔNG SỐ KỸ THUẬT QUAN TRỌNG

| Thông số | Giá trị kỹ thuật | Ý nghĩa & Lưu ý cho sinh viên |
|---|---|---|
| **Cấu tạo chân** | 4 chân (3 chân Anode dương R-G-B, 1 chân Cathode âm chung) | **Cực âm chung (Common Cathode)**: Chân chung nối đất (GND), cấp điện áp dương vào chân R, G, B để phát sáng. |
| **Điện áp rơi ($V_F$)** | Đỏ: $\approx 1.8\,\text{V} - 2.2\,\text{V}$; Xanh lá & Xanh dương: $\approx 3.0\,\text{V} - 3.2\,\text{V}$ | Điện áp làm việc của từng màu khác nhau. |
| **Dòng làm việc an toàn ($I_F$)** | $10\,\text{mA} - 20\,\text{mA}$ | Giới hạn dòng tối đa của chân GPIO ESP32 là $12\,\text{mA} - 20\,\text{mA}$. Vượt quá mức này sẽ phá hỏng bộ đệm output của vi điều khiển! |
| **Điện trở hạn dòng bắt buộc** | **$220\,\Omega$ – $330\,\Omega$** cho mỗi kênh màu | **BẮT BUỘC**: Cần 3 con điện trở riêng biệt cho 3 chân R, G, B. |

---

## 2. CÁCH XÁC ĐỊNH THỨ TỰ CHÂN CỦA BÓNG LED RGB 4 CHÂN

Đặt bóng LED quay phần mặt dẹt (vát) sang bên trái, hoặc quan sát độ dài của các chân từ trái sang phải:

```text
               +-----------------+
              /     LED RGB       \
             |   Bóng tròn 5mm    |
             +--------------------+
               |    |      |    |
               1    2      3    4
              (R) (GND)   (G)  (B)
```

| Thứ tự chân | Đặc điểm nhận dạng | Tên cực | Kết nối vào ESP32 |
|:---:|---|:---:|---|
| **Chân 1** | Nằm ngoài cùng bên trái (cạnh chân dài nhất) | **Anode Đỏ (R)** | Nối qua **Điện trở $220\,\Omega$** $\rightarrow$ **GPIO 25** |
| **Chân 2** | **Chân dài nhất trong 4 chân** | **Cathode chung (-)** | Nối trực tiếp vào chân **GND** |
| **Chân 3** | Nằm kế bên phải chân dài nhất | **Anode Xanh lá (G)** | Nối qua **Điện trở $220\,\Omega$** $\rightarrow$ **GPIO 26** |
| **Chân 4** | Nằm ngoài cùng bên phải | **Anode Xanh dương (B)** | Nối qua **Điện trở $220\,\Omega$** $\rightarrow$ **GPIO 27** |

---

## 3. CẢNH BÁO AN TOÀN TRÁNH CHÁY LED VÀ CHÁY CHIP

> [!CAUTION]
> **1. BẮT BUỘC PHẢI CÓ ĐIỆN TRỞ HẠN DÒNG:** Tuyệt đối không cắm thẳng chân 1, 3, 4 vào chân GPIO của ESP32. Nếu không có trở $220\,\Omega$, dòng điện ngắn mạch sẽ làm cháy tim bóng LED ngay lập tức và có thể làm hỏng khối xuất tín hiệu GPIO của ESP32.
> 
> **2. KHÔNG DÙNG CHUNG 1 ĐIỆN TRỞ TRÊN CHÂN GND:** Có bạn thắc mắc "Tại sao không nối 1 trở $220\,\Omega$ ở chân GND chung cho tiết kiệm?".
> * *Lý do kỹ thuật:* Nếu nối trở chung ở chân GND, khi bật đồng thời 2 hoặc 3 màu, dòng điện cộng dồn sẽ gây sụt áp, làm màu sắc bị lệch và độ sáng thay đổi thất thường. **Bắt buộc dùng 3 con trở riêng biệt trên 3 đường R, G, B**.

---

## 4. BẢNG ĐẤU NỐI CHÂN CHI TIẾT (WIRING TABLE)

```text
GPIO 25 ────[ Điện trở 220Ω ]────> Chân 1 (R - Đỏ)
GND     ─────────────────────────> Chân 2 (Cathode chung - Chân dài nhất)
GPIO 26 ────[ Điện trở 220Ω ]────> Chân 3 (G - Xanh lá)
GPIO 27 ────[ Điện trở 220Ω ]────> Chân 4 (B - Xanh dương)
```

---

## 5. MÃ NGUỒN TEST NHANH VÀ TRỘN MÀU CẢNH BÁO (QUICK TEST CODE)

Code sử dụng bộ tạo xung PWM đa kênh (`ledcWrite`) trên ESP32 để điều khiển độ sáng và pha trộn màu sắc biểu thị 3 trạng thái an ninh PCCC:
* **Màu Xanh lá (Green):** Hệ thống an toàn bình thường.
* **Màu Vàng (Yellow):** Cảnh báo có khói nhẹ hoặc nhiệt độ tăng.
* **Màu Đỏ (Red):** Báo động khẩn cấp phát hiện ngọn lửa hoặc khói đậm đặc.

```cpp
/*
 * TEST ĐÈN LED RGB ÂM CHUNG (COMMON CATHODE) BẰNG PWM
 * R -> GPIO 25 (qua 220Ω)
 * G -> GPIO 26 (qua 220Ω)
 * B -> GPIO 27 (qua 220Ω)
 * Cathode -> GND
 * Nhóm 12 - Đồ án IoT
 */

const int PIN_RED   = 25;
const int PIN_GREEN = 26;
const int PIN_BLUE  = 27;

// Cấu hình thông số PWM
const int PWM_FREQ = 5000;    // Tần số 5 kHz chống nhấp nháy mắt
const int PWM_RES  = 8;       // Độ phân giải 8-bit (0 - 255)

// Hàm đặt màu RGB (r, g, b từ 0 đến 255)
void setColor(uint8_t red, uint8_t green, uint8_t blue) {
  // Với LED Âm chung (Common Cathode):
  // Duty = 255 là sáng nhất, Duty = 0 là tắt
  ledcWrite(PIN_RED, red);
  ledcWrite(PIN_GREEN, green);
  ledcWrite(PIN_BLUE, blue);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Khởi tạo các kênh PWM cho ESP32 (Hỗ trợ chuẩn Core 2.x & 3.x)
  #if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(PIN_RED, PWM_FREQ, PWM_RES);
    ledcAttach(PIN_GREEN, PWM_FREQ, PWM_RES);
    ledcAttach(PIN_BLUE, PWM_FREQ, PWM_RES);
  #else
    ledcSetup(0, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_RED, 0);
    ledcSetup(1, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_GREEN, 1);
    ledcSetup(2, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_BLUE, 2);
  #endif

  Serial.println("==========================================");
  Serial.println("  BAT DAU TEST LED RGB AM CHUNG (GPIO 25, 26, 27)");
  Serial.println("==========================================");
}

void loop() {
  // 1. Trạng thái AN TOÀN: Đèn màu Xanh lá
  Serial.println("Trang thai: AN TOAN -> Bat Den Xanh La");
  setColor(0, 255, 0);
  delay(2000);

  // 2. Trạng thái CHÚ Ý/CẢNH BÁO: Đèn màu Vàng (Đỏ + Xanh lá)
  Serial.println("Trang thai: CHU Y (Co khoi) -> Bat Den Vang");
  setColor(255, 180, 0);
  delay(2000);

  // 3. Trạng thái NGUY HIỂM CHÁY: Đèn màu Đỏ chớp nháy
  Serial.println("Trang thai: NGUY HIEM CHAY -> Chop Den Do");
  for (int i = 0; i < 4; i++) {
    setColor(255, 0, 0); // Đỏ rực
    delay(250);
    setColor(0, 0, 0);   // Tắt
    delay(250);
  }

  // 4. Trạng thái Xanh dương (Kiểm tra đủ 3 bóng)
  Serial.println("Trang thai: Test mau Xanh Duong");
  setColor(0, 0, 255);
  delay(1500);

  setColor(0, 0, 0); // Tắt trước khi lặp lại
  delay(1000);
}
```
