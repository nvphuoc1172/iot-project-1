# Báo cáo cập nhật Chức năng 2 & Chức năng 4 — 15/12/2026

**Hà Công Thuận · 23120094 · Nhóm 12**  
Tóm tắt triển khai hai luồng **Cảnh báo cục bộ (Nút nhấn → ESP32 → Buzzer — ID 4)** và **Điều khiển Relay minh họa phun nước (Dashboard → Node-RED → MQTT → ESP32 → Relay — ID 2)**.

---

## 1. Bố trí chân phần cứng trên ESP32

Đã chuyển chân nút nhấn và còi khỏi `G25`/`G26` để không trùng với cụm LED RGB (`G25, G26, G27`) trong `src/sketch/sketch.ino`:

| Linh kiện | Chân ESP32 | Cấu hình / Đặc tính |
|---|---|---|
| Nút nhấn khẩn cấp (Button) | **`GPIO 13`** | Pull-down (`INPUT_PULLDOWN`, nhấn = `HIGH`, chống dội `50 ms`) |
| Còi Active Buzzer | **`GPIO 14`** | Output (`HIGH` = kêu, `LOW` = tắt) |
| Module Relay 5V (`IN`) | **`GPIO 33`** | Output Active HIGH (`HIGH` = bật bơm minh họa, `LOW` = tắt) |

---

## 2. Luồng 1 — Cảnh báo cục bộ: Nút nhấn → ESP32 → Buzzer (ID 4)

```mermaid
flowchart LR
  Sensor["Cảm biến cục bộ (IR = 1 hoặc Temp ≥ 45°C)"] --> Eval["ESP32: isSensorOverThreshold()"]
  Btn["Nút nhấn G13 (Pull-down)"] --> Debounce["ESP32: readButton() chống dội 50 ms, bắt cạnh lên"]
  Eval --> Logic["ESP32: updateBuzzer()"]
  Debounce --> Logic
  Logic --> Buzzer["Buzzer G14 (Active Buzzer)"]
```

- **Độc lập Wi-Fi / MQTT:** Toàn bộ `readIrSensor()`, `readButton()` và `updateBuzzer()` chạy trực tiếp trong `loop()` trước khoảng chờ gửi DHT và ngoài điều kiện `mqtt.connected()`.
- **Cơ chế kết hợp tự động + thủ công:**
  - Khi cảm biến chuyển từ an toàn → quá ngưỡng (`IR = 1` hoặc `lastTempC >= 45.0°C`): còi **tự động bật**.
  - Khi cảm biến hết quá ngưỡng: còi **tự động tắt**.
  - Bất cứ lúc nào (còi đang tắt hay đang kêu, kể cả khi đang quá ngưỡng), nhấn nút `G13` sẽ **đảo trạng thái (toggle)** còi ngay mà không bị vòng lặp ghi đè.
- **Kết quả kiểm thử thực tế:** Đã nạp và test ổn định cả 3 kịch bản (toggle lúc bình thường, tự bật/tắt theo cảm biến, toggle tắt/bật khi đang quá ngưỡng).

---

## 3. Luồng 2 — Điều khiển Relay từ Dashboard: Dashboard → Node-RED → MQTT → ESP32 → Relay (ID 2)

```mermaid
flowchart LR
  UI["Dashboard /overview: ui-switch Bật/Tắt Phun nước"] --> Fn["Node-RED: Build Relay Command"]
  Fn -->|"topic: fire/relay/cmd\n{state: 0|1}"| Broker["EMQX MQTT Broker"]
  Broker --> ESP["ESP32: onMqttMessage() & setRelayState()"]
  ESP --> Relay["Relay G33 (Active HIGH) → LED minh họa bơm"]
  ESP -.->|"Phản hồi: fire/relay/state\n{fire_spray_state: 0|1} (retain)"| Broker
```

- **Dashboard → Node-RED (`Overview Flow` trong `src/node-red/json/flows.json`):**
  - Thêm group **`Fire Spray (Relay)`** với widget `ui-switch` (`Bật / Tắt Phun nước (Relay)`, `passthru = false`, phát `1` / `0`).
  - Node function **`Build Relay Command`** chuẩn hóa đầu vào thành JSON `{"state": 1}` hoặc `{"state": 0}` với `msg.topic = "fire/relay/cmd"`.
- **Node-RED → MQTT:**
  - Node `mqtt out` gửi lên broker **EMQX MQTT** (`topic: fire/relay/cmd`, `QoS = 1`, `retain = false` để tránh kích bơm ngoài ý muốn khi ESP32 khởi động lại).
- **MQTT → ESP32 → Relay (`src/sketch/sketch.ino`):**
  - Khởi tạo chân `G33` mặc định **TẮT** trong `setup()`.
  - Khi kết nối EMQX, ESP32 tự `subscribe("fire/relay/cmd")`, parse payload trong `onMqttMessage()` và gọi `setRelayState()` để đóng/ngắt relay.
  - Sau mỗi lần đổi trạng thái (và ngay khi kết nối MQTT), ESP32 publish phản hồi `{"fire_spray_state": 0|1}` (`retain = true`) lên topic `fire/relay/state`.
- **Bước tiếp theo (Mũi tên 5):** Nối `mqtt in (fire/relay/state)` trên Node-RED để đồng bộ trạng thái thực về Dashboard và ghi vào `Field 5 (Fire Spray State)` trên ThingSpeak.
