# HƯỚNG DẪN KỸ THUẬT: NÚT NHẤN KHẨN CẤP / MUTE (BUTTON 12x12mm)

Tài liệu hướng dẫn chi tiết cách xác định chân nút bấm 4 chân, kỹ thuật dùng điện trở kéo nội `INPUT_PULLUP` để không cần hàn trở ngoài, kỹ thuật chống rung phím (Debounce) và lập trình điều khiển cảnh báo cục bộ trên **ESP32 NodeMCU-32S (38 chân)** qua **GPIO 19**.

---

## 1. THÔNG SỐ KỸ THUẬT QUAN TRỌNG

| Thông số | Giá trị kỹ thuật | Ý nghĩa & Lưu ý cho sinh viên |
|---|---|---|
| **Kích thước** | $12\times 12\,\text{mm}$, loại 4 chân cắm | Nút nhấn nhả (Momentary Tactile Push Button). Nhấn vào thì thông mạch, thả ra thì hở mạch. |
| **Điện áp chịu đựng** | Lên đến $12\,\text{V} - 24\,\text{V}$ | Hoàn toàn an toàn với mức logic $3.3\,\text{V}$ của ESP32. |
| **Điện trở kéo (Pull-up)** | Tích hợp sẵn trong ESP32 ($\approx 45\,\text{k}\Omega$) | **KHÔNG CẦN TRỞ NGOÀI:** Khai báo lệnh `pinMode(19, INPUT_PULLUP)` là xong. |
| **Chân kết nối ưu tiên** | **GPIO 19** | Chân hỗ trợ trở kéo nội cực tốt, không bị dính chế độ Boot lúc khởi động. |

---

## 2. NGUYÊN LÝ BÊN TRONG CỦA NÚT NHẤN 4 CHÂN

Nhiều sinh viên hay bị cắm nhầm nút nhấn khiến chân GPIO bị chập thẳng xuống GND liên tục do chưa hiểu cấu tạo 4 chân:

```text
SƠ ĐỒ BÊN TRONG NÚT NHẤN 4 CHÂN:
         Chân 1 ──┬───────/ ───────┬── Chân 3
                  │    (Tiếp điểm) │
         Chân 2 ──┘                └── Chân 4
       [ Cặp A thông nhau ]      [ Cặp B thông nhau ]
```

* **Quy tắc vàng:** Bên trong nút nhấn, **chân 1 luôn nối thông với chân 2**, và **chân 3 luôn nối thông với chân 4**.
* Khi bạn **NHẤN NÚT**, tiếp điểm đóng lại, nối thông cặp (1, 2) với cặp (3, 4).
* **MẸO CẮM DÂY KHÔNG BAO GIỜ SAI:** Hãy cắm vào **2 chân chéo góc nhau** (ví dụ: Chân 1 và Chân 4). Chắc chắn khi thả ra mạch sẽ hở và khi nhấn vào mạch sẽ kín!

---

## 3. SƠ ĐỒ ĐẤU NỐI TỐI GIẢN (KHÔNG CẦN ĐIỆN TRỞ)

Nhờ chế độ `INPUT_PULLUP`, bạn chỉ cần duy nhất 2 sợi dây cắm:

```text
Chân GPIO 19 của ESP32 ────────> Chân 1 của Nút nhấn
Chân GND của ESP32     ────────> Chân 4 của Nút nhấn (Chân đối diện chéo góc)
```

* **Trạng thái logic:**
  * **Khi THẢ nút:** Chân GPIO 19 được trở nội kéo lên mức **HIGH (3.3V)**.
  * **Khi NHẤN nút:** Tiếp điểm đóng nối GPIO 19 thẳng xuống GND $\rightarrow$ Trở thành mức **LOW (0V)**.

---

## 4. HIỆN TƯỢNG RUNG PHÍM (BOUNCING) & CÁCH KHẮC PHỤC

* **Vấn đề:** Khi bạn bấm nút, tiếp điểm lá đồng cơ khí bên trong sẽ rung và nảy lên nảy xuống trong khoảng $5 - 20\,\text{ms}$ trước khi ổn định. Nếu ESP32 đọc tín hiệu quá nhanh, nó sẽ tưởng bạn bấm nút liên tiếp 5-10 lần!
* **Giải pháp:** Sử dụng thuật toán chống rung bằng phần mềm (**Software Debounce**) bằng hàm `millis()`.

---

## 5. MÃ NGUỒN TEST NHANH CÓ CHỐNG RUNG (QUICK TEST CODE)

Đoạn code sau hiện thực hóa chức năng ID 4: Nhấn nút để bật/tắt (Toggle) còi báo động hoặc cảnh báo cục bộ:

```cpp
/*
 * TEST NÚT NHẤN KHẨN CẤP / MUTE (GPIO 19)
 * Tận dụng INPUT_PULLUP - Có chống rung phím (Debounce)
 * Nhóm 12 - Đồ án IoT
 */

const int PIN_BUTTON = 19; // GPIO 19

// Các biến phục vụ thuật toán chống rung phím (Debounce)
int lastButtonState = HIGH;   // Trạng thái nút lần đọc trước (mặc định HIGH do PULLUP)
int buttonState = HIGH;       // Trạng thái nút hiện tại đã lọc rung
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_DELAY = 50; // Khoảng thời gian lọc rung: 50 ms

// Biến trạng thái hệ thống cảnh báo (Toggle)
bool alarmActive = false;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Cấu hình GPIO 19 làm INPUT có điện trở kéo nội bộ lên 3.3V
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  Serial.println("==========================================");
  Serial.println("   BAT DAU TEST NUT NHAN KHAN (GPIO 19)   ");
  Serial.println("   Hay thu nhan nut de bat/tat can hieu!   ");
  Serial.println("==========================================");
}

void loop() {
  // Đọc mức logic tức thời từ chân GPIO 19
  int reading = digitalRead(PIN_BUTTON);

  // Nếu trạng thái vừa thay đổi (do rung phím hoặc mới nhấn thật)
  if (reading != lastButtonState) {
    lastDebounceTime = millis(); // Reset đồng hồ đo thời gian ổn định
  }

  // Khi tín hiệu đã ổn định liên tục quá 50ms
  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    // Nếu trạng thái đã thực sự thay đổi
    if (reading != buttonState) {
      buttonState = reading;

      // Chỉ xử lý khi nút vừa được NHẤN XUỐNG (chuyển sang mức LOW)
      if (buttonState == LOW) {
        alarmActive = !alarmActive; // Đổi trạng thái Bật <-> Tắt
        Serial.println("------------------------------------------");
        Serial.print(">>> NUT DA DUOC NHAN! Trang thai bao dong: ");
        if (alarmActive) {
          Serial.println("DANG BAT (ALARM ON) <<<");
        } else {
          Serial.println("DA TAT / MUTE (ALARM OFF) <<<");
        }
      }
    }
  }

  lastButtonState = reading;
}
```
