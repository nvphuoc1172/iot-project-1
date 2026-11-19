# HƯỚNG DẪN KỸ THUẬT: CẢM BIẾN LỬA HỒNG NGOẠI LM393 (3 CHÂN)

Tài liệu hướng dẫn chi tiết cách đấu nối an toàn, cân chỉnh độ nhạy và lập trình ngắt báo động cho module **Cảm biến lửa LM393 (loại 3 chân)** kết nối với vi điều khiển **ESP32 NodeMCU-32S (38 chân)**.

---

## 1. THÔNG SỐ KỸ THUẬT QUAN TRỌNG

| Thông số | Giá trị kỹ thuật | Ý nghĩa & Lưu ý cho sinh viên |
|---|---|---|
| **Điện áp hoạt động (VCC)** | $3.3\,\text{V} - 5.0\,\text{V}$ | **Khuyến nghị cấp 3.3V** từ chân `3V3` của ESP32. Vì module dùng IC so sánh LM393, khi cấp 3.3V thì ngõ ra `D0` sẽ xuất đúng mức logic $3.3\,\text{V}$ an toàn cho ESP32. |
| **Dạng ngõ ra (D0)** | Digital Output (Mức logic $0$ hoặc $1$) | Tín hiệu nhị phân sạch, rất thích hợp dùng cho ngắt ngoài (`Interrupt`). |
| **Dải bước sóng quang phổ** | $760\,\text{nm} - 1100\,\text{nm}$ | Dải sóng hồng ngoại phát ra mạnh nhất từ ngọn lửa trần. |
| **Góc quét phát hiện** | $\approx 60^\circ$ | Đầu cảm biến cần hướng về khu vực cần giám sát cháy. |
| **Khoảng cách phát hiện** | $20\,\text{cm} - 100\,\text{cm}$ | Tùy thuộc vào kích thước ngọn lửa và mức vặn biến trở nhạy. |

---

## 2. NGUYÊN LÝ HOẠT ĐỘNG & QUY TẮC MỨC LOGIC CỦA CHÂN D0

Module cảm biến lửa LM393 hoạt động theo cơ chế **kéo xuống mức Thấp (Active LOW)**:
* **Khi KHÔNG có lửa:** Chân `D0` xuất ra mức **HIGH (3.3V)**. Đèn LED chỉ thị tín hiệu trên module **TẮT**.
* **Khi PHÁT HIỆN LỬA:** Đầu thu quang hồng ngoại dẫn điện $\rightarrow$ Bộ so sánh LM393 lật trạng thái $\rightarrow$ Chân `D0` bị kéo xuống mức **LOW (0V)**. Đèn LED chỉ thị tín hiệu trên module **SÁNG ĐỎ**.

> [!TIP]
> Do ngõ ra chuyển từ `HIGH` sang `LOW` khi phát hiện lửa, chúng ta sẽ cấu hình ngắt ngoài của ESP32 theo dạng **FALLING** (sườn xuống) trên chân `GPIO 18` để phản ứng gần như tức thì ($<1\,\text{ms}$) mà không cần chờ hàm `loop()` quét qua.

---

## 3. CẢNH BÁO AN TOÀN TRÁNH HỎNG LINH KIỆN

> [!CAUTION]
> **1. NGUỒN CẤP VCC:** Không nên cấp $5\,\text{V}$ cho module này nếu cắm chân D0 thẳng vào ESP32. Nếu cấp $5\,\text{V}$, mức HIGH của chân D0 sẽ xuất ra xấp xỉ $5\,\text{V}$, lâu dài sẽ gây lão hóa hoặc cháy chân GPIO 18 của ESP32. Hãy cắm vào chân **3V3**.
> 
> **2. NHIỄU ÁNH SÁNG MÔI TRƯỜNG:** Ánh sáng mặt trời trực tiếp hoặc đèn dây tóc công suất lớn cũng phát ra tia hồng ngoại. Cần che chắn và tinh chỉnh biến trở để tránh báo động giả.
> 
> **3. AN TOÀN KHI TEST LỬA:** Tuyệt đối không dí ngọn lửa bật lửa quá gần (<5 cm) làm nóng chảy bóng LED thu hồng ngoại màu đen trên đầu module.

---

## 4. BẢNG ĐẤU NỐI CHÂN CHI TIẾT (WIRING TABLE)

Module thực tế có 3 chân cắm:

| Chân trên Module LM393 | Nối vào chân ESP32 (38P) | Chức năng kỹ thuật |
|---|---|---|
| **VCC** | Chân **3V3** | Cấp nguồn nuôi 3.3V cho IC LM393 và quang trở hồng ngoại. |
| **GND** | Chân **GND** | Nối mass chung hệ thống. |
| **D0** | Chân **GPIO 18** | Tín hiệu ngắt số phát hiện lửa (Digital Input). |

---

## 5. HƯỚNG DẪN CÂN CHỈNH BIẾN TRỞ ĐỘ NHẠY (TRIMMER)

Trên board mạch có 1 biến trở vi chỉnh màu xanh dương có ốc vặn:
1. **Bước 1:** Đặt cảm biến trong điều kiện ánh sáng phòng bình thường (không có lửa).
2. **Bước 2:** Quan sát đèn LED báo tín hiệu D0 trên module:
   * Nếu đèn LED này đang **sáng sẵn**: Độ nhạy đang quá cao (bị nhiễu ánh sáng phòng). Dùng tua-vít vặn ốc **ngược chiều kim đồng hồ** từng chút một cho đến khi đèn LED vừa tắt hẳn.
   * Nếu đèn LED **tắt sẵn**: Quẹt bật lửa cách cảm biến khoảng $30\,\text{cm}$. Nếu đèn không sáng, vặn nhẹ **cùng chiều kim đồng hồ** để tăng độ nhạy.
3. **Bước 3:** Kiểm tra điểm chuyển trạng thái: Đèn phải tắt khi không có lửa và sáng rực ngay khi bật lửa.

---

## 6. MÃ NGUỒN TEST NHANH BẰNG NGẮT (INTERRUPT QUICK TEST)

Đoạn code sau sử dụng cơ chế ngắt phần cứng (`attachInterrupt`) trên `GPIO 18` để phát hiện lửa cực nhanh:

```cpp
/*
 * TEST CẢM BIẾN LỬA LM393 (3 CHÂN) DÙNG NGẮT PHẦN CỨNG
 * Chân D0 nối GPIO 18 (FALLING INTERRUPT)
 * Nhóm 12 - Đồ án IoT
 */

const int PIN_FLAME = 18; // GPIO 18

// Biến cờ ngắt (volatile để tránh tối ưu hóa trình biên dịch)
volatile bool flameDetected = false;
volatile unsigned long lastTriggerTime = 0;

// Hàm phục vụ ngắt (ISR) chạy tức thì khi phát hiện lửa
void IRAM_ATTR flameISR() {
  unsigned long now = millis();
  // Chống dội tín hiệu tối thiểu 200ms
  if (now - lastTriggerTime > 200) {
    flameDetected = true;
    lastTriggerTime = now;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Cấu hình GPIO 18 làm INPUT kéo lên
  pinMode(PIN_FLAME, INPUT_PULLUP);

  // Đăng ký ngắt sườn xuống: chuyển từ HIGH (an toàn) sang LOW (có lửa)
  attachInterrupt(digitalPinToInterrupt(PIN_FLAME), flameISR, FALLING);

  Serial.println("==========================================");
  Serial.println("  BAT DAU TEST CAM BIEN LUA LM393 (GPIO 18)");
  Serial.println("  Trang thai: Dang giam sat tia hong ngoai...");
  Serial.println("==========================================");
}

void loop() {
  // Kiểm tra cờ ngắt
  if (flameDetected) {
    flameDetected = false; // Xóa cờ
    Serial.println(">>> CANH BAO: PHAT HIEN NGON LUA! (GPIO 18 -> LOW) <<<");
  }

  // Đọc trạng thái tĩnh liên tục để kiểm tra khi dập lửa
  int state = digitalRead(PIN_FLAME);
  if (state == HIGH) {
    // Không có lửa
    // Serial.println("An toan..."); // Có thể bật nếu muốn debug liên tục
  }

  delay(500);
}
```
