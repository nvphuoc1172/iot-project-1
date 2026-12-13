# Cập nhật lưu dữ liệu cảm biến lên ThingSpeak và đọc lịch sử ghi xuống Dashboard

Tài liệu tóm tắt phần cấu hình **Node-RED + ThingSpeak** cho chức năng **ID 7 (Lưu dữ liệu Cloud)** và **ID 8 (Biểu đồ lịch sử)** để các thành viên trong nhóm dễ dàng import, cấu hình bảo mật và tiếp tục tích hợp.

## Test nhanh sau khi cấu hình các bước bên dưới xong:
- Vào tab Overview Flow
- Vào các node injection test mq2, test dht, test ir
- Ở các node này, chỉnh sửa nội dung theo ý thích và nhấn nút hình vuông bên trái
- Xác nhận function Save Latest Sensor cập nhật
- Qua tab History Flow, chờ 30s hoặc nhấn button ở cuối trang để cập nhật data mới.


---

## 1. Tổng quan kiến trúc đã triển khai

Bản [flows.json](node-red/json/flows.json) gồm ba tab. Phần này mô tả hai tab cảm biến sử dụng **Dashboard 2.0**. Xem [hướng dẫn chạy của Thành](Thanh.md) cho tab Authentication Flow.

1. **`Overview Flow`** *(giám sát thời gian thực + đẩy dữ liệu lên ThingSpeak — ID 1, 3, 5, 7)*:
   `MQTT (fire/dht, fire/mq2, fire/ir)` → `Save Latest Sensors (Flow Context)` → `Every 20s` → `Build ThingSpeak Request` → `Send to ThingSpeak (HTTP GET)` → `ThingSpeak Cloud`
2. **`History Flow`** *(đọc lịch sử từ ThingSpeak + vẽ biểu đồ lên Web Dashboard — ID 8)*:
   `Nút Tải lại lịch sử / Timer` → `Read ThingSpeak History (HTTP GET)` → `Format ThingSpeak History (5 outputs)` → `5 biểu đồ ui-chart (/dashboard/history)`

> **Môi trường**: Cài gói `@flowfuse/node-red-dashboard` trong **Manage palette** của Node-RED trước khi import `src/node-red/json/flows.json`.

---

## 2. Hướng dẫn cấu hình MQTT Broker & import `emqxsl-ca.crt` vào mục CA Certificate

Khi export `flows.json`, Node-RED tự động loại bỏ **Username/Password MQTT** và **nội dung chứng chỉ TLS** vì lý do bảo mật. Ngoài ra, file `emqxsl-ca.crt` đã được thêm vào `.gitignore` nên không có sẵn khi clone repo.

Sau khi import `src/node-red/json/flows.json`, các thành viên thực hiện:

1. **Chuẩn bị file `emqxsl-ca.crt`**:
   - Nhận file từ nhóm hoặc tự tạo file `src/node-red/certs/emqxsl-ca.crt` bằng cách copy đoạn từ `-----BEGIN CERTIFICATE-----` đến `-----END CERTIFICATE-----` trong `src/sketch.ino`.
2. **Nạp `emqxsl-ca.crt` vào Node-RED**:
   - Mở tab **`Overview Flow`**, nhấn đúp vào một node `mqtt in` bất kỳ (ví dụ `fire/dht`).
   - Tại dòng **Server (`EMQX MQTT`)**, bấm biểu tượng **cây bút (✏️)** để mở cấu hình broker.
   - Ở tab **Connection**, nhìn dòng **TLS Configuration** (dưới ô `Use TLS`) → bấm biểu tượng **cây bút (✏️)**.
   - Tại dòng **CA Certificate**: bấm **`×`** để xóa tên file rỗng cũ (nếu có), sau đó bấm **Upload** và chọn file `emqxsl-ca.crt` *(hoặc dán đường dẫn nếu đang ở chế độ Local files)*.
   - Giữ tick **Verify server certificate** → bấm **Update**.
3. **Nhập tài khoản EMQX**:
   - Quay lại cửa sổ `Edit mqtt-broker node`, chuyển sang tab **Security**.
   - Nhập **Username** và **Password** của broker EMQX (giữ trống ô **Client ID** ở tab Connection để tránh trùng ID với ESP32).
   - Bấm **Update** → **Done** → **Deploy**. Khi 3 node `mqtt in` hiện chấm xanh **`connected`** là thành công.

---

## 3. Tại sao cần node `Save Latest Sensors`?

- **Bài toán**: Các cảm biến gửi dữ liệu trên **3 topic MQTT độc lập** (`fire/dht`, `fire/mq2`, `fire/ir`) vào các mốc thời gian lệch nhau. Trong khi đó, gói miễn phí của ThingSpeak giới hạn **tối đa 1 lần cập nhật mỗi 15 giây cho toàn bộ Channel**.
- **Vấn đề nếu gửi trực tiếp**: Nếu nối từng node `mqtt in` gửi thẳng sang ThingSpeak, các yêu cầu sẽ đến sát nhau (< 15 giây) và bị ThingSpeak từ chối (trả về `0`), gây mất dữ liệu.
- **Giải pháp (`Save Latest Sensors`)**:
  - Hứng tất cả các topic MQTT và cập nhật giá trị mới nhất của từng cảm biến vào bộ nhớ tạm của tab (**Flow Context**, biến `latest_sensors`).
  - Bộ đếm **`Every 20s`** định kỳ 20 giây đọc `latest_sensors`, gom tất cả các field hiện có thành **1 HTTP request duy nhất** gửi lên ThingSpeak.
  - **Lợi ích**: Không bị drop gói tin do giới hạn 15 giây, tiết kiệm hạn mức bản tin (gửi 5 field cùng lúc chỉ tính 1 bản tin), và dễ mở rộng thêm các cảm biến/trạng thái mới sau này (như Relay).

---

## 4. Cấu trúc các trường (Field) trên ThingSpeak của dự án

Channel ThingSpeak của dự án gồm **5 Field** (gói miễn phí hỗ trợ tối đa 8 Field và 3.000.000 bản tin/năm):

| Field | Tên hiển thị trên ThingSpeak | Nguồn dữ liệu (MQTT Topic / Key) | Ý nghĩa |
|---|---|---|---|
| **Field 1** | `Temperature (C)` | `fire/dht` → `temperature_c` | Nhiệt độ môi trường từ DHT11 (°C) |
| **Field 2** | `Humidity (%)` | `fire/dht` → `humidity_pct` | Độ ẩm không khí từ DHT11 (%) |
| **Field 3** | `MQ-2` | `fire/mq2` → `payload` | Giá trị ADC tương đối cảm biến khí gas / khói MQ-2 |
| **Field 4** | `IR Flame` | `fire/ir` → `ir_state` | Trạng thái phát hiện lửa hồng ngoại (`1` = có lửa, `0` = bình thường) |
| **Field 5** | `Fire Spray State` | *(Sẵn sàng cho nhánh Relay — ID 2)* | Trạng thái bật/tắt phun nước minh họa (`1` = đang phun, `0` = tắt) |

---

## 5. Tác dụng của `History Flow`

`History Flow` được tách thành một tab riêng để thực hiện chức năng **ID 8 (Biểu đồ lịch sử)** mà không làm rối luồng giám sát thời gian thực ở `Overview Flow`:

- **Truy vấn lịch sử từ Cloud (`Read ThingSpeak History`)**: Gọi REST API của ThingSpeak để lấy danh sách `N` bản ghi gần nhất (mặc định `results=30`) dưới dạng JSON gồm mốc thời gian `created_at` và giá trị các field.
- **Chuẩn hóa dữ liệu (`Format ThingSpeak History`)**: Tách mảng `feeds` thành **5 đầu ra độc lập** (tương ứng Field 1 → Field 5), chuyển giá trị từ chuỗi sang số (`Number`) và đổi `created_at` sang timestamp mili-giây (`{ x, y }`).
- **Hiển thị trực quan trên Dashboard 2.0**: Tạo trang **`History`** (`/dashboard/history`) gồm nút **`Tải lại lịch sử`** (kết hợp tự làm mới định kỳ) và **5 biểu đồ `ui-chart`** dùng chế độ **`Replace`** (vẽ lại sạch toàn bộ chuỗi lịch sử, không bị lặp điểm) với trục thời gian **`Timescale`**.

---

## 6. Cách gắn API Key & các vị trí cần lưu ý sau khi import `flows.json`

Để đảm bảo an toàn, **Write API Key**, **Read API Key** và **Channel ID** không được lưu trực tiếp trong `flows.json` trên GitHub mà được chia sẻ riêng qua kênh nhắn tin nội bộ của nhóm.

> **Phân biệt quan trọng**: ThingSpeak có **2 khóa khác nhau** cho 2 mục đích:
> - **Write API Key**: chỉ dùng để **ghi** dữ liệu lên Cloud (`Overview Flow`).
> - **Read API Key**: chỉ dùng để **đọc** dữ liệu lịch sử về (`History Flow`).

### Vị trí 1 — Tab `Overview Flow` (Gửi dữ liệu lên ThingSpeak)
1. Mở node **`Build ThingSpeak Request`** (`function`).
2. Tìm dòng khai báo khóa ở đầu hàm và thay bằng **Write API Key** của nhóm:
   ```javascript
   const WRITE_API_KEY = "DAN_WRITE_API_KEY_CUA_NHOM_VAO_DAY";
   ```
3. **Lưu ý kiểm tra node `Send to ThingSpeak` (`http request`)**:
   - Đảm bảo **URL** để **trống** (lấy động từ `msg.url`).
   - Đảm bảo **Method** là **`- set by msg.method -`** để không xuất hiện cảnh báo ghi đè thuộc tính `msg`.
   - Khi hoạt động đúng, debug `ThingSpeak Response` sẽ trả về số nguyên `> 0` (`entry_id`). Nếu trả về `"0"`, hãy kiểm tra lại khoảng cách gửi (>= 15 giây) hoặc khoảng trắng thừa trong API Key.

### Vị trí 2 — Tab `History Flow` (Đọc dữ liệu lịch sử về Dashboard)
1. Mở node **`Read ThingSpeak History`** (`http request`).
2. Cập nhật dòng **URL** bằng **Channel ID** và **Read API Key** của nhóm:
   ```text
   https://api.thingspeak.com/channels/<CHANNEL_ID>/feeds.json?api_key=<READ_API_KEY>&results=30
   ```
3. Đảm bảo **Method** là **`GET`** và **Return** là **`a parsed JSON object`**.
4. Bấm **Done** → **Deploy**, sau đó mở `http://localhost:1880/dashboard/history` và bấm **`Tải lại lịch sử`** để kiểm tra 5 biểu đồ.
