# HƯỚNG DẪN KỸ THUẬT: MODULE RELAY 5V & LED ĐƠN MINH HỌA XẢ NƯỚC

Tài liệu hướng dẫn chi tiết nguyên lý hoạt động của Module Relay 5V có opto cách ly, cách đấu nối đèn LED đỏ đơn vào cọc tiếp điểm **NO - COM** để minh họa bơm nước, phân biệt mức kích Active LOW/HIGH và lập trình điều khiển trên **ESP32 NodeMCU-32S (38 chân)** qua **GPIO 23**.

---

## 1. THÔNG SỐ KỸ THUẬT QUAN TRỌNG

| Thông số | Giá trị kỹ thuật | Ý nghĩa & Lưu ý cho sinh viên |
|---|---|---|
| **Điện áp nuôi cuộn hút (VCC)** | $5.0\,\text{V}$ | **Bắt buộc cấp 5V**. Cuộn hút relay 5V cần đủ 5V để lực từ trường đủ mạnh hít tiếp điểm đóng dứt khoát ("tạch"). Cấp 3.3V relay có thể không nhảy hoặc chập chờn. |
| **Dòng kích cuộn hút** | $\approx 60\,\text{mA} - 80\,\text{mA}$ | Tiêu thụ dòng tương đối lớn khi relay đóng. |
| **Tín hiệu kích (IN)** | Mức logic $3.3\,\text{V} / 5.0\,\text{V}$ | Chân GPIO 23 của ESP32 xuất $3.3\,\text{V}$ kích mở Opto cách ly trên module rất an toàn và nhạy. |
| **Tiếp điểm chịu tải (NO / COM / NC)** | Lên đến $10\,\text{A} - 250\,\text{VAC} / 30\,\text{VDC}$ | Thừa sức đóng ngắt máy bơm nước thật hoặc đèn LED minh họa. |
| **Chân điều khiển tối ưu** | **GPIO 23** | Chân Digital Output sạch, **không bị phát xung kiểm tra (glitch) lúc boot**, chống hiện tượng tự động bật bơm nước khi vừa cắm nguồn. |

---

## 2. NGUYÊN LÝ TIẾP ĐIỂM ĐẦU RA: NO - COM - NC LÀ GÌ?

Phía bên cọc đấu vít (Terminal domino) của Relay có 3 vị trí cắm:

```text
                     CỌC ĐẤU VÍT TIẾP ĐIỂM RELAY:
                     +--------------------------+
                     |  [NC]    [COM]    [NO]   |
                     +--------------------------+
                       Thường   Chân     Thường
                        đóng    chung      mở
```

1. **COM (Common - Chân chung):** Điểm nguồn cấp vào cho tải.
2. **NO (Normally Open - Thường mở):**
   * *Khi Relay CHƯA được kích:* Tiếp điểm NO hở hoàn toàn khỏi COM $\rightarrow$ Không có dòng điện chạy qua tải.
   * *Khi Relay ĐƯỢC KÍCH (nhảy "tạch"):* Tiếp điểm NO đóng nối liền với COM $\rightarrow$ Mạch kín, tải được cấp điện hoạt động.
   * **==> ĐÂY LÀ TIẾP ĐIỂM DÙNG ĐỂ BẬT TẮT BƠM NƯỚC / ĐÈN LED MINH HỌA.**
3. **NC (Normally Closed - Thường đóng):** Ngược lại với NO (luôn thông điện khi chưa kích và ngắt khi kích). Không dùng trong dự án này.

---

## 3. SƠ ĐỒ ĐẤU NỐI MẠCH TẢI ĐÈN LED ĐƠN QUA NO - COM

Theo thiết kế hệ thống, đèn LED đơn đỏ sẽ đóng vai trò minh họa cho máy bơm nước dập lửa. Đèn được đấu trực tiếp vào cọc tiếp điểm của Relay:

```text
Nguồn 5V ────────────────> Chân COM của Relay
                           Chân NO  của Relay ────[ Điện trở 220Ω ]────> Anode (+) LED đỏ
                                                                       Cathode (-) LED đỏ ────> GND
```

* **Cực tính LED đỏ:** Chân dài là cực Dương (Anode), chân ngắn (hoặc bên cạnh vát của vành nhựa) là cực Âm (Cathode).
* **Điện trở $220\,\Omega$:** Bắt buộc phải có để hạn dòng. Nếu thiếu trở, khi relay đóng dòng 5V trực tiếp sẽ làm nổ cháy bóng LED!

---

## 4. BẢNG ĐẤU NỐI CHÂN ĐIỀU KHIỂN TỪ ESP32 (WIRING TABLE)

Phía cọc cắm 3 chân tín hiệu của Module Relay:

| Chân trên Module Relay | Nối vào đâu? | Chức năng kỹ thuật |
|---|---|---|
| **VCC** | Chân **5V / VIN** của ESP32 (hoặc cực dương 5V nguồn Adapter ngoài) | Cấp nguồn 5V nuôi cuộn hút nam châm điện. |
| **GND** | Chân **GND** của ESP32 (nối chung GND nguồn ngoài) | Mass chung hệ thống. |
| **IN** | Chân **GPIO 23** của ESP32 | Tín hiệu lệnh kích đóng/ngắt relay từ vi điều khiển. |

---

## 5. CẢNH BÁO AN TOÀN VỀ MỨC KÍCH: ACTIVE LOW VS ACTIVE HIGH ⚠️

> [!CAUTION]
> **Hầu hết các module Relay 1 kênh bán trên thị trường Việt Nam là loại KÍCH MỨC THẤP (Active LOW):**
> * Khi chân `IN = LOW (0V)` $\rightarrow$ Relay ĐÓNG tiếp điểm (LED trên module sáng, relay nhảy tạch, LED đỏ xả nước bật sáng).
> * Khi chân `IN = HIGH (3.3V)` $\rightarrow$ Relay NGẮT tiếp điểm (Relay nhả, LED đỏ tắt).
> 
> **LỖI THƯỜNG GẶP:** Khi khởi động ESP32, nếu bạn chỉ viết `pinMode(23, OUTPUT);` mà không set trước mức `HIGH`, Relay sẽ lập tức bị đóng ngay trong vài mili-giây đầu tiên, làm LED đỏ lóe sáng hoặc bơm giật một nhịp!
> 
> **CÁCH XỬ LÝ CHUẨN TRONG CODE:** Luôn gán `digitalWrite(PIN_RELAY, HIGH)` **TRƯỚC** khi gọi lệnh `pinMode(PIN_RELAY, OUTPUT)`.

---

## 6. MÃ NGUỒN TEST NHANH RELAY & LED MINH HỌA (QUICK TEST CODE)

Đoạn code sau kích hoạt chu kỳ xả nước minh họa: Đóng relay trong 3 giây (LED đỏ sáng), sau đó ngắt relay trong 3 giây (LED đỏ tắt):

```cpp
/*
 * TEST MODULE RELAY 5V & LED ĐƠN MINH HỌA XẢ NƯỚC (GPIO 23)
 * Điều khiển Relay qua GPIO 23 (Active LOW)
 * Tiếp điểm NO - COM đóng ngắt nguồn nuôi LED đỏ qua trở 220Ω
 * Nhóm 12 - Đồ án IoT
 */

const int PIN_RELAY = 23; // GPIO 23 điều khiển chân IN của Relay

// Định nghĩa mức logic cho Relay kích mức Thấp (Active LOW)
#define RELAY_ON   LOW   // Kéo xuống 0V để đóng tiếp điểm NO-COM
#define RELAY_OFF  HIGH  // Đẩy lên 3.3V để ngắt tiếp điểm NO-COM

void setup() {
  Serial.begin(115200);
  delay(1000);

  // QUAN TRỌNG: Ghi mức OFF (HIGH) trước khi kích hoạt OUTPUT để chống giật relay
  digitalWrite(PIN_RELAY, RELAY_OFF);
  pinMode(PIN_RELAY, OUTPUT);

  Serial.println("==========================================");
  Serial.println("  BAT DAU TEST RELAY & LED XA NUOC (GPIO 23)");
  Serial.println("==========================================");
}

void loop() {
  // 1. KÍCH HOẠT XẢ NƯỚC MINH HỌA
  Serial.println(">>> LENH: KICH HOAT BOM XA NUOC! (Relay ON) <<<");
  digitalWrite(PIN_RELAY, RELAY_ON);
  Serial.println("-> Relay tạch đóng tiếp điểm NO-COM: LED do bat sang ruc ro.");
  delay(3000); // Giữ trạng thái xả nước trong 3 giây

  // 2. NGẮT XẢ NƯỚC
  Serial.println(">>> LENH: DUNG BOM XA NUOC! (Relay OFF) <<<");
  digitalWrite(PIN_RELAY, RELAY_OFF);
  Serial.println("-> Relay nhả tiếp điểm: LED do tat hoan toan.");
  delay(3000); // Nghỉ 3 giây trước khi lặp lại chu kỳ
}
```

---

## 7. BẢNG KIỂM TRA TỰ ĐÁNH GIÁ (CHECKLIST SAU KHI LẮP)

1. [ ] Đã nghe tiếng tiếp điểm kim loại kêu "tạch" rõ ràng khi nạp code chạy vòng lặp?
2. [ ] Đèn LED đỏ đã sáng rực rỡ khi có tiếng "tạch" và tắt hẳn khi nhả tiếp điểm?
3. [ ] Đã có điện trở $220\,\Omega$ mắc nối tiếp với đèn LED đỏ chưa?
4. [ ] Đã nối chung mass GND giữa nguồn nuôi Relay và ESP32 chưa?
