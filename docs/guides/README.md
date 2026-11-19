# MỤC LỤC TÀI LIỆU HƯỚNG DẪN KỸ THUẬT PHẦN CỨNG (HARDWARE GUIDES)

Thư mục này chứa toàn bộ các tài liệu hướng dẫn kỹ thuật chi tiết, quy chuẩn đấu nối chân, mạch bảo vệ chống cháy chập, cảnh báo an toàn và mã nguồn kiểm tra nhanh (Quick Test Code) cho từng linh kiện trong dự án **Hệ thống cảnh báo cháy và phun nước minh họa (Nhóm 12 — Đồ án IoT)**.

---

## 📌 TÀI LIỆU TỔNG QUAN HỆ THỐNG
* **[Hướng dẫn sơ đồ chân & Phân loại GPIO ESP32 (38-pin)](./esp32_pinout_guide.md):** Bản quy hoạch tổng thể các chân GPIO trên ESP32 DevKit 38 chân, phân biệt ADC1/ADC2 an toàn với Wi-Fi, cảnh báo cấm cắm 6 chân Flash và sơ đồ đấu nối toàn hệ thống.

---

## 1. 🔍 SENSOR BLOCK (KHỐI CẢM BIẾN GIÁM SÁT)
Bao gồm các cảm biến thu thập thông số môi trường và nhận diện nguy cơ cháy:

| Linh kiện | Tín hiệu | Chân ESP32 | File hướng dẫn chi tiết | Điểm cốt tử cần lưu ý |
|---|:---:|:---:|---|---|
| **Khói & Gas MQ-2** | Analog (AO) | **GPIO 34** (ADC1) | [docs/guides/sensors/mq2.md](./sensors/mq2.md) | **Bắt buộc dùng cầu phân áp 1kΩ - 2kΩ** hạ áp 5V về ≤3.3V. Dây sấy ấm lên là bình thường. |
| **Lửa hồng ngoại LM393** | Digital (D0) | **GPIO 18** | [docs/guides/sensors/flame_lm393.md](./sensors/flame_lm393.md) | Module 3 chân. Cấp VCC = 3.3V để ngõ ra D0 chuẩn mức 3.3V. Chỉnh biến trở chống nhiễu quang. |
| **Nhiệt độ & Độ ẩm DHT11** | Digital 1-Wire | **GPIO 4** | [docs/guides/sensors/dht11.md](./sensors/dht11.md) | Đọc cách nhau tối thiểu 2 giây. Thêm trở kéo 4.7kΩ–10kΩ nếu dùng cảm biến rời. |

---

## 2. 🚨 ALERT BLOCK (KHỐI CẢNH BÁO TẠI CHỖ)
Bao gồm các thiết bị chỉ thị trạng thái, phát âm thanh báo động và nút thao tác khẩn cấp:

| Linh kiện | Tín hiệu | Chân ESP32 | File hướng dẫn chi tiết | Điểm cốt tử cần lưu ý |
|---|:---:|:---:|---|---|
| **LED RGB Âm chung (4 chân)** | PWM Output | **GPIO 25, 26, 27** | [docs/guides/alerts/rgb_led.md](./alerts/rgb_led.md) | Chân dài nhất nối GND. **Bắt buộc 3 trở 220Ω** cho 3 chân R, G, B để không cháy LED và hỏng chip. |
| **Còi Buzzer 5V** | Digital / PWM | **GPIO 22** | [docs/guides/alerts/buzzer.md](./alerts/buzzer.md) | Phân biệt Active (kêu bíp) vs Passive (hú siren PCCC). Không cắm ngược cực (+/-). |
| **Nút nhấn 12x12mm (4 chân)** | Digital Input | **GPIO 19** | [docs/guides/alerts/button.md](./alerts/button.md) | Dùng chế độ `INPUT_PULLUP` không cần hàn trở ngoài. Cắm 2 chân chéo góc. Đã có thuật toán chống rung (Debounce). |

---

## 3. 💦 ACTION BLOCK (KHỐI CHẤP HÀNH DẬP LỬA)
Bao gồm thiết bị đóng ngắt động lực và đèn chỉ thị minh họa hành động xả nước:

| Linh kiện | Tín hiệu | Chân ESP32 | File hướng dẫn chi tiết | Điểm cốt tử cần lưu ý |
|---|:---:|:---:|---|---|
| **Module Relay 5V & LED đơn đỏ** | Digital Output & Tải cơ | **GPIO 23** (Relay IN) | [docs/guides/actions/relay_water_led.md](./actions/relay_water_led.md) | **Đèn LED đỏ đấu vào tiếp điểm NO - COM** (kèm trở 220Ω), tự sáng khi Relay đóng. Khởi tạo `digitalWrite(HIGH)` trước `pinMode` để chống giật relay. |

---

### ⚠️ QUY TẮC AN TOÀN CHUNG KHI LẮP RÁP MẠCH
1. **Kiểm tra kỹ trước khi cắm điện:** Luôn rà soát lại các chân cấp nguồn $5\,\text{V}$, $3.3\,\text{V}$ và $\text{GND}$ trước khi cắm dây USB.
2. **Nối chung Mass (Common Ground):** Khi sử dụng nguồn Adapter 5V cấp ngoài cho Relay hoặc MQ-2, bắt buộc phải nối dây GND nguồn ngoài với GND của ESP32.
3. **Cấm chạm vào 6 chân Flash:** Tuyệt đối không cắm dây vào GPIO 6, 7, 8, 9, 10, 11 trên ESP32 38 chân.
