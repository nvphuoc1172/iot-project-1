# HƯỚNG DẪN KỸ THUẬT: CÒI BÁO ĐỘNG BUZZER 5V

Tài liệu hướng dẫn chi tiết cách phân biệt loại còi (Active vs Passive), cách đấu nối an toàn và lập trình tạo âm thanh báo động còi hú PCCC trên **ESP32 NodeMCU-32S (38 chân)** qua chân **GPIO 22**.

---

## 1. THÔNG SỐ KỸ THUẬT QUAN TRỌNG

| Thông số | Giá trị kỹ thuật | Ý nghĩa & Lưu ý cho sinh viên |
|---|---|---|
| **Điện áp hoạt động** | $3.3\,\text{V} - 5.0\,\text{V}$ | Kích trực tiếp bằng mức điện áp $3.3\,\text{V}$ từ GPIO 22 của ESP32 vẫn cho âm lượng kêu to rõ. |
| **Dòng tiêu thụ** | $15\,\text{mA} - 30\,\text{mA}$ | Nằm trong phạm vi chịu tải cho phép của chân GPIO ESP32 khi phát xung ngắt quãng. |
| **Cường độ âm thanh** | $\ge 85\,\text{dB}$ tại khoảng cách $10\,\text{cm}$ | Đủ lớn để gây chú ý trong không gian phòng học tập/thực nghiệm. |
| **Chân điều khiển ưu tiên** | **GPIO 22** | Chân Digital Output "sạch", hỗ trợ phát xung âm thanh PWM qua bộ `ledcWriteTone()` hoặc `tone()`. |

---

## 2. PHÂN BIỆT CÒI CHỦ ĐỘNG (ACTIVE) & CÒI THỤ ĐỘNG (PASSIVE)

Trong túi linh kiện của sinh viên thường gặp 1 trong 2 loại còi sau:

```text
       ACTIVE BUZZER (Còi chủ động)                  PASSIVE BUZZER (Còi thụ động)
       +--------------------------+                  +--------------------------+
       |   Có miếng dán niêm phong|                  |    Không dán niêm phong  |
       |  Mặt đáy phủ keo đen kín |                  |   Mặt đáy lộ vi mạch xanh|
       +--------------------------+                  +--------------------------+
       => Cấp điện là KÊU LIÊN TỤC                   => Cần cấp XUNG PWM mới kêu
```

1. **Active Buzzer (Còi chủ động - Phổ biến nhất):**
   * *Đặc điểm:* Bên trong đã tích hợp sẵn mạch dao động.
   * *Cách điều khiển:* Chỉ cần xuất lệnh `digitalWrite(22, HIGH)` là còi tự phát âm thanh tần số cố định $\approx 2.3\,\text{kHz}$. Xuất `LOW` là tắt.
2. **Passive Buzzer (Còi thụ động):**
   * *Đặc điểm:* Không có mạch tạo dao động bên trong, giống như một chiếc loa mini màng gốm piezo.
   * *Cách điều khiển:* Phải dùng hàm phát tần số như `tone()` hoặc `ledcWriteTone()` để tạo âm sắc trầm bổng khác nhau (như tiếng xe cứu hỏa).

---

## 3. BẢNG ĐẤU NỐI CHÂN CHI TIẾT (WIRING TABLE)

Buzzer có 2 chân phân biệt cực tính:
* **Chân Dương (+):** Thường là chân dài hơn, hoặc trên vỏ nhựa có dập dấu cộng `(+)`.
* **Chân Âm (-):** Chân ngắn hơn.

| Chân trên Buzzer | Nối vào chân ESP32 (38P) | Ghi chú an toàn |
|---|---|---|
| **Cực Dương (+)** | Chân **GPIO 22** | Nhận tín hiệu điều khiển bật/tắt hoặc xung âm thanh. |
| **Cực Âm (-)** | Chân **GND** | Nối đất chung hệ thống. |

> [!CAUTION]
> **CẢNH BÁO:** Không cắm ngược cực của còi Buzzer. Cắm ngược cực còi sẽ không kêu và có thể làm nóng linh kiện nếu để ngâm nguồn lâu.

---

## 4. MÃ NGUỒN TEST NHANH (QUICK TEST CODE)

Đoạn code sau hỗ trợ cả 2 chế độ: tiếng bíp ngắt quãng cho **Active Buzzer** và tiếng còi hú xe cứu hỏa cho **Passive Buzzer**:

```cpp
/*
 * TEST CÒI BÁO ĐỘNG BUZZER 5V (GPIO 22)
 * Cực (+) nối GPIO 22
 * Cực (-) nối GND
 * Nhóm 12 - Đồ án IoT
 */

const int PIN_BUZZER = 22; // GPIO 22

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW); // Mặc định tắt còi lúc khởi động

  Serial.println("==========================================");
  Serial.println("      BAT DAU TEST COI BUZZER (GPIO 22)   ");
  Serial.println("==========================================");
}

// 1. Tiếng kêu bíp báo hiệu ngắt quãng (Phù hợp Active Buzzer)
void beepAlert(int times, int delayMs) {
  for (int i = 0; i < times; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(delayMs);
    digitalWrite(PIN_BUZZER, LOW);
    delay(delayMs);
  }
}

// 2. Tiếng còi hú PCCC thay đổi tần số (Phù hợp Passive Buzzer)
void sirenPCCC() {
  // Tăng tần số từ 600Hz lên 1200Hz
  for (int freq = 600; freq <= 1200; freq += 20) {
    tone(PIN_BUZZER, freq);
    delay(15);
  }
  // Giảm tần số từ 1200Hz về 600Hz
  for (int freq = 1200; freq >= 600; freq -= 20) {
    tone(PIN_BUZZER, freq);
    delay(15);
  }
  noTone(PIN_BUZZER);
}

void loop() {
  Serial.println("Kich hoat: Bip canh bao khan cap (Active mode)");
  beepAlert(3, 150); // Bíp 3 tiếng nhanh
  delay(1500);

  Serial.println("Kich hoat: Tieng coi hu bao chay (Siren mode)");
  for (int i = 0; i < 2; i++) {
    sirenPCCC();
  }
  
  // Đảm bảo còi tắt hoàn toàn
  digitalWrite(PIN_BUZZER, LOW);
  noTone(PIN_BUZZER);
  
  Serial.println("Nghi 3 giay truoc khi lap lai...");
  delay(3000);
}
```
