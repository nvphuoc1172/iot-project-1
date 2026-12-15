# Báo cáo cập nhật hệ thống — 15/12/2026

**Nguyễn Văn Phước · 23120074 · Nhóm 12**  
Tổng hợp các thay đổi phần cứng, firmware ESP32 và luồng Node-RED thực hiện trong phiên làm việc ngày 14–15/12/2026.

---

## 1. Phần cứng & Bố trí sơ đồ chân ESP32 (NodeMCU-32S 38 chân)

### 1.1. Sơ đồ cổng các linh kiện ĐÃ MẮC phần cứng

| Linh kiện | Chân ESP32 | Hàng chân | Trạng thái trong `sketch.ino` | Ghi chú đấu nối |
|---|---|---|---|---|
| **Cảm biến lửa LM393 (`D0`)** | **`GPIO 35`** | Trái | ✅ Đã tích hợp | `INPUT`, Active LOW, debounce 200 ms, nguồn `3V3` |
| **Cảm biến nhiệt ẩm DHT (`DATA`)** | **`GPIO 32`** | Trái | ✅ Đã tích hợp | 1-Wire, đọc mỗi 5 giây, nguồn `3V3` |
| **LED RGB — Đỏ (`R`)** | **`GPIO 25`** | Trái | ✅ Đã tích hợp | PWM 5 kHz, 8-bit, Gamma 2.0, qua trở 220 Ω |
| **LED RGB — Xanh lá (`G`)** | **`GPIO 26`** | Trái | ✅ Đã tích hợp | PWM 5 kHz, 8-bit, Gamma 2.0, qua trở 220 Ω |
| **LED RGB — Xanh dương (`B`)** | **`GPIO 27`** | Trái | ✅ Đã tích hợp | PWM 5 kHz, 8-bit, Gamma 2.0, qua trở 220 Ω |
| **Module Relay 5V (`IN`)** | **`GPIO 33`** | Trái | ⬜ Đã mắc, chờ ghép code | Nguồn `VCC = 5V`, sạch xung boot; LED đỏ minh họa bơm đấu qua tiếp điểm `COM–NO` (không tốn GPIO) |
| **Nút nhấn khẩn cấp (Pull-down 10 kΩ)** | **`GPIO 13`** *(hoặc `19`)* | Trái *(hoặc Phải)* | ⬜ Đã mắc, chờ ghép code | Chân 1 → `3V3`; chân chéo góc → GPIO + 1 đầu trở 10 kΩ; đầu còn lại của trở → `GND` (`INPUT`) |
| **Còi Buzzer 5V** | **`GPIO 22`** *(hoặc `14`)* | Phải *(hoặc Trái)* | ⬜ Đã mắc, chờ ghép code | Cực `(+)` → GPIO, cực `(-)` → `GND` (ưu tiên `GPIO 22` sạch xung boot) |

### 1.2. Linh kiện CHƯA MẮC duy nhất: Cảm biến khí gas / khói MQ-2

| Linh kiện | Chân ESP32 dự kiến | Hàng chân | Tùy chọn sử dụng (`A0` / `D0`) |
|---|---|---|---|
| **Cảm biến MQ-2** | **`GPIO 34`** *(dự phòng: **`GPIO 36 (VP)`**, **`GPIO 39 (VN)`**)* | Trái | • **Nếu dùng ngõ Analog (`A0`):** cắm **`GPIO 34`** (thuộc ADC1, đọc `analogRead()` không bị ảnh hưởng khi bật Wi-Fi) — **bắt buộc qua cầu phân áp 1 kΩ – 2 kΩ** để hạ 5V về ≤ 3.3V.<br>• **Nếu dùng ngõ Digital (`D0`):** vẫn cắm được vào **`GPIO 34`** (hoặc **`GPIO 36` / `GPIO 39`**) để đọc `digitalRead()`, chỉnh ngưỡng bằng biến trở trên module (nhớ hạ áp 5V → 3.3V nếu module MQ-2 cấp nguồn 5V). |

### 1.3. Xử lý phần cứng thực tế
- **Sửa lỗi ngắn mạch cụm nút nhấn Pull-down 10 kΩ:** Đổi đúng vai trò dây `GND` (nối vào đầu tự do của trở 10 kΩ) và dây `GPIO` (nối tại điểm giao giữa chân nút và điện trở) → hết hiện tượng sụt áp tắt đèn `PWR` của Relay khi nhấn nút.
- **Kiểm tra & cân chỉnh LM393:** Hướng dẫn cân chỉnh biến trở xanh tại ngưỡng vừa tắt đèn `D0-LED` + lùi 1/8–1/4 vòng để tối ưu tầm phát hiện lửa và tránh báo giả.
- **Kiểm tra LED RGB:** Xác nhận cả 3 kênh thuần Đỏ / Xanh lá / Xanh dương trên `GPIO 25, 26, 27` đều hoạt động đúng chuẩn Âm chung (Common Cathode).

---

## 2. Cập nhật Firmware & Tài liệu trong Repository

- **Commit `9176856` — `feat(sketch): add MQTT RGB LED control on GPIO 25, 26, 27`:**
  - Tích hợp subscribe `fire/rgb/cmd`, tách JSON `r/g/b` (`extractJsonInt`), điều khiển PWM (`setRgbColor`, tương thích ESP32 Arduino Core v2 và v3).
- **Commit `05a86de` — `feat(sketch): add local fire-risk fallback logic for RGB LED` & tài liệu:**
  - Thêm hàm `applyLocalRiskLed()` trong `src/sketch/sketch.ino`:
    - **Ưu tiên tuyệt đối:** Khi `irState == 1` (phát hiện lửa), bật ngay LED Đỏ `(255, 0, 0)` cục bộ không cần chờ độ trễ MQTT.
    - **Khi có MQTT:** Chạy đúng màu nhận từ Node-RED (`fire/rgb/cmd`).
    - **Dự phòng khi mất Wi-Fi / MQTT:** Tự đánh giá 3 mức cục bộ (`IR = 1` → Đỏ; `temp >= 35°C` hoặc `temp >= 32°C && hum <= 45%` → Vàng; còn lại → Xanh lá).
  - Thêm `src/sketch/Wifi_test.ino` và sơ đồ mạch `docs/guides/sensors/mq2_circuit_diagram.png`.
- **Thay đổi mới nhất trên `src/sketch/sketch.ino`:**
  - Thêm nén **Gamma 2.0** (`val = val * val / 255`) vào đầu hàm `setRgbColor()` để màu pha trung gian / vàng cam / pastel hiển thị đậm và chuẩn màu hơn trên LED RGB rời.
- **Bảo mật cấu hình bằng `.env`:**
  - Tạo `.env.example` mẫu cho nhóm (ThingSpeak Channel ID, Write/Read API Key, Gmail SMTP).
  - Cập nhật `src/node-red/start.js` tự động nạp `.env` bằng `process.loadEnvFile()` (Node.js 24) và trỏ `IOT_SETTINGS_FILE` tới `src/database/settings.json`.
  - Bổ sung `/src/database/settings.json` vào `.gitignore` (cùng `.env` có sẵn) để tuyệt đối không commit API Key, mật khẩu hay danh sách email cá nhân lên Git.

---

## 3. Nâng cấp luồng Node-RED (`Settings Flow` & `Overview Flow`)

### 3.1. Tab mới: `Settings Flow` (`/dashboard/settings`)
- Khởi tạo và lưu cấu hình dùng chung trong biến `global.pccc_settings` gồm:
  - **Màu LED cho 3 mức:** `safe` (`#00ff00`), `warning` (`#ff5500`), `alarm` (`#ff0000`).
  - **Ngưỡng cảm biến (Thresholds):**
    - `temp_warning`: `35°C`
    - `temp_dry_warning`: `32°C`, `hum_dry_warning`: `45%` *(nóng + hanh khô: `hum <= 45%`)*
    - `mq2_alarm`: `2000` (ADC)
    - `alarm_hold_sec`: `5` giây (giữ trạng thái báo động chống nhấp nháy)
  - **Danh sách Email nhận cảnh báo (`email`):** công tắc bật/tắt, `cooldown_sec` (mặc định `60` giây), và danh sách nhiều `recipients` hỗ trợ đầy đủ **Thêm / Sửa / Xóa** trực tiếp trên giao diện `Settings Panel`.

### 3.2. Nâng cấp tab `Overview Flow`
- **`Save Latest Sensors`:** Trả tiếp `msg.payload = latest` để kích hoạt nhánh đánh giá rủi ro mỗi khi bất kỳ cảm biến nào (`fire/dht`, `fire/mq2`, `fire/ir`) có dữ liệu mới.
- **Thêm node `Evaluate Fire Risk` (2 outputs):**
  - Đọc `global.pccc_settings` và `flow.latest_sensors` để phân loại 3 mức: **`safe`** (`🟢 An toàn`), **`warning`** (`🟡 Chú ý`), **`alarm`** (`🔴 BÁO ĐỘNG CHÁY`) kèm thời gian giữ báo động.
  - Hỗ trợ `manual_reset` từ nút **`Confirm Safe`** để đặt lại `ir_state = 0`, `ir_peak = 0`, `last_alarm_ms = 0` và đưa hệ thống về An toàn.
  - **Out 1** → gửi `{ topic: "auto_risk", payload: level }` sang **`Build RGB Command`** và **`Build Email Alert`**.
  - **Out 2** → gửi `{ topic: "risk_label", payload: label }` sang **`RGB Control Panel`**.
- **Gộp giao diện điều khiển LED thành 1 node `RGB Control Panel` (`ui-template`):**
  - Chia 3 khu rõ ràng: **`Toggle RGB`** (`RGB On/Off` — tắt là tự khóa & làm mờ khu màu), **`RGB Color`** (`Auto Mode`, `Status`, `Color` picker nhỏ + nút `Apply`), và **`Confirm Safe`** (đặt lại trạng thái An toàn, đồng bộ bật lại `Auto Mode`).
- **Nâng cấp `Build RGB Command`:**
  - Hỗ trợ song song chế độ **Tự động (Auto)** và **Thủ công (Manual)**, chống gửi trùng MQTT (`last_rgb_sig`).
  - **Quy tắc an toàn:** Khi có **`alarm` (Báo cháy)** hoặc **`warning` (Chú ý)**, hệ thống **tự động ép đổi sang màu Báo động / Chú ý ngay lập tức** kể cả khi đang ở chế độ Thủ công.
  - Khi bấm **`Confirm Safe`** (`manual_reset`), tự động đọc màu `safe` mới nhất từ `Settings`, bật lại `Auto Mode` và ép gửi xuống ESP32.
  - Cấu hình `mqtt out` (`fire/rgb/cmd`) ở `QoS = 0`, `Retain = true`.

### 3.3. Hoàn thành luồng Email cảnh báo qua Gmail SMTP (ID 10)
- **Node `Build Email Alert`:**
  - Đọc cấu hình và danh sách nhiều người nhận từ `global.pccc_settings.email`.
  - **Leo thang gửi ngay:** chuyển lên mức nguy hiểm hơn (`safe → warning`, `warning/safe → alarm`) bỏ qua cooldown, gửi ngay lập tức.
  - **Chống spam:** giữ mức nguy hiểm kéo dài chỉ nhắc lại sau mỗi `cooldown_sec` giây.
  - **Thông báo phục hồi:** khi trở về `safe` (hoặc bấm `Confirm Safe`), gửi 1 email **`✅ [AN TOÀN]`** cho toàn bộ danh sách.
  - Nội dung Email HTML kèm thời gian (giờ VN) và bảng thông số cảm biến (`IR`, `DHT`, `MQ-2`).
- **Node `Send Gmail Alert` (`node-red-node-email`):** gửi qua `smtp.gmail.com:465` (SSL/TLS) dùng Gmail App Password (lưu riêng trong credentials, không đẩy lên Git).

---

## 4. Tổng kết tiến độ phần phụ trách (Proposal)
- ✅ **ID 3:** Giám sát nhiệt độ, độ ẩm (DHT → MQTT → Node-RED → Dashboard/History)
- ✅ **ID 5:** Giám sát tín hiệu lửa IR (LM393 → MQTT → Node-RED → Dashboard/History)
- ✅ **ID 6:** Điều khiển LED RGB (Auto 3 mức + Thủ công + `Settings Flow` + `Confirm Safe` + dự phòng cục bộ)
- ✅ **ID 10:** Email cảnh báo nhiều người nhận qua Gmail SMTP (`Warning` / `Alarm` / `Recovery`)
