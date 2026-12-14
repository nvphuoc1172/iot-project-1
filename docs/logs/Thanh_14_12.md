# Gửi thông báo Telegram từ Node-RED

**Lê Nhật Thành · 23120357 · Nhóm 12 · 14/12/2026**

Chức năng ID 9 trong proposal, tương ứng yêu cầu nâng cao #6. Nhóm đã thử gửi bằng nút **Inject** và nhận được thông báo trên điện thoại khi Telegram đang chạy nền. Flow đã nối ba topic MQTT. Việc thử với ESP32 thật còn chờ kiểm tra.

Mở bot, bấm **Start** và gửi tin nhắn riêng. Lấy `message.chat.id` từ [getUpdates](https://core.telegram.org/bots/api#getupdates). Trong **User variables**, tạo thêm biến `TELEGRAM_CHAT_ID` bằng ID cuộc trò chuyện. Không đưa ID cá nhân vào Git.

## 1. Lưu URL và Chat ID Telegram trên Windows

Lệnh gán `$env:TELEGRAM_URL` trong PowerShell chỉ có hiệu lực trong phiên đó và các tiến trình con. Để những lần sau chỉ cần chạy `npm start`, lưu biến cho tài khoản Windows đang dùng.

1. Nhấn phím Windows, tìm **Edit environment variables for your account** và mở kết quả tương ứng.
2. Trong **User variables** (Biến người dùng), chọn **New…**. Nếu đã có `TELEGRAM_URL`, chọn biến đó rồi nhấn **Edit…**.
3. Điền hai trường theo bảng dưới đây. Thay `<TOKEN>` bằng token do [BotFather](https://t.me/BotFather) cấp, bỏ cả hai dấu `<` và `>`. Giữ nguyên chữ `bot` ngay trước token.
4. Nhấn **OK** ở tất cả cửa sổ để lưu. Thoát hẳn VS Code và Windows Terminal rồi mở lại từ menu Start để nhận biến mới. Nếu Node-RED đang chạy, nhớ **Deploy** và dừng bằng **Ctrl+C** trước khi thoát.

| Trường | Giá trị |
| --- | --- |
| Variable name | `TELEGRAM_URL` |
| Variable value | `https://api.telegram.org/bot<TOKEN>/sendMessage` |

**Giữ kín toàn bộ URL** vì nó chứa token. Biến người dùng được lưu dạng văn bản và các ứng dụng chạy dưới tài khoản đó có thể đọc được. Chỉ lưu trên máy cá nhân. Không đưa URL thật vào flow, Git, ảnh chụp hoặc log chia sẻ. Nếu bị lộ, thu hồi token qua BotFather, cấp token mới và cập nhật lại biến.

## 2. Kiểm tra biến và chạy Node-RED

Mở PowerShell mới tại thư mục `iot-project-1` chứa `package.json`. Kiểm tra định dạng mà không in token ra màn hình.

```powershell
$env:TELEGRAM_URL -cmatch '^https://api\.telegram\.org/bot[0-9]+:[A-Za-z0-9_-]+/sendMessage$'
```

- **True** nghĩa là URL đúng dạng. Cần gửi thử để biết token có hiệu lực hay không.
- **False** nghĩa là biến chưa được nạp hoặc URL sai dạng. Kiểm tra tên biến, khoảng trắng, dấu ngoặc và thử mở PowerShell mới từ menu Start.

Kiểm tra thêm `$env:TELEGRAM_CHAT_ID -match '^-?[0-9]+$'` trong cùng terminal. Kết quả cần là `True`.

Nếu mới clone repo, chạy `npm ci` một lần theo [hướng dẫn khởi động](Thanh.md). Chọn thư mục chạy như mục 3 rồi chạy `npm start`, giữ terminal mở và truy cập [Node-RED Editor](http://localhost:1880/).

## 3. Mở đúng flow

- **Máy mới** dùng mặc định `~/.node-red`. Trong editor trống, nhấn **Ctrl+I** và import [flows.json](node-red/json/flows.json) một lần rồi **Deploy**.
- **Máy đang dùng bản thử của Thành** chạy hai lệnh sau từ thư mục repo để giữ các tab đã lưu. Không cần import lại để tiếp tục thử bản cá nhân.

```powershell
$env:IOT_NODE_RED_DIR = Join-Path $PWD '.node-red-local'
npm start
```

Pull Git không tự cập nhật flow đã Deploy. Để thử bản chung khi đã có flow cũ, dừng Node-RED, chọn thư mục mới bằng `$env:IOT_NODE_RED_DIR = Join-Path $PWD '.node-red-local/telegram-demo'`, chạy `npm start` rồi import vào editor trống. Không import chồng lên tab cũ vì có thể gửi tin hai lần.

## 4. Điều kiện gửi thông báo

Trong **Overview Flow**, ba node MQTT và các nút thử **TG** đi vào **Telegram Alert → Send Telegram → Telegram HTTP status**. [Function](node-red/telegram-alert.js) đã được nhúng trong JSON. Function đọc `TELEGRAM_CHAT_ID` rồi tạo `chat_id` và `text`. HTTP Request dùng POST và toàn bộ ô URL là `${TELEGRAM_URL}`. Debug chỉ hiện mã HTTP.

| Topic | Dữ liệu mẫu | Cảnh báo | Phục hồi |
| --- | --- | --- | --- |
| `fire/mq2` | `620` | Dấu hiệu khói hoặc khí gas khi ADC ≥ 600 | ≤ 550 |
| `fire/ir` | `{"ir_state":1}` | Dấu hiệu ngọn lửa khi giá trị là 1 | 0 |
| `fire/dht` | `{"temperature_c":46,"humidity_pct":25}` | Nhiệt độ ≥ 45°C | ≤ 42°C |
| `fire/dht` | Trường `humidity_pct` | Độ ẩm ≤ 30% hoặc ≥ 80% | Từ mức thấp lên ≥ 35% hoặc từ mức cao xuống ≤ 75% |

Đây là ngưỡng thử nghiệm. MQ-2 cho giá trị ADC tương đối, chưa hiệu chuẩn ra ppm. Bot bỏ qua bản tin MQTT có cờ retained. Khi trạng thái thay đổi, bot liệt kê các cảnh báo còn tồn tại và điều kiện vừa phục hồi. Trạng thái mặc định lưu trong RAM và mất khi khởi động lại.

## 5. Thử khi chưa bật ESP32

Bấm lần lượt các nút sau trong bản chung, không Deploy giữa các lần bấm. Các nút TG chỉ nối tới Telegram. Các nút cũ có tên bắt đầu bằng test nối tới Save Latest Sensors.

| Nút | Kết quả mong đợi |
| --- | --- |
| TG MQ-2 alert, sau đó bấm lại | Một tin về khói hoặc khí gas. Lần hai không gửi lặp. |
| TG Flame alert | Tin mới có cả dấu hiệu lửa và khói. |
| TG MQ-2 reset | Hết cảnh báo khói, vẫn còn dấu hiệu lửa. |
| TG Flame reset | Nhận tin hết cảnh báo. |
| TG High temperature, sau đó TG DHT reset | Báo nhiệt độ cao rồi phục hồi. |
| TG Low humidity, sau đó TG DHT reset | Báo độ ẩm thấp rồi phục hồi. |
| TG High humidity, sau đó TG DHT reset | Báo độ ẩm cao rồi phục hồi. |

Mỗi nút DHT gửi cả nhiệt độ và độ ẩm. Bấm reset khi chưa có cảnh báo sẽ không sinh tin.

## 6. Kiểm tra lỗi và thử với ESP32

- **Không có tin** — xem trạng thái dưới Telegram Alert. Khi thiếu biến, bản chung dừng trước khi gửi. Kiểm tra cả hai biến trong terminal dùng để chạy Node-RED.
- **RequestError** — kiểm tra mạng và URL. Với HTTP 401 hoặc 404, kiểm tra token và đường dẫn. Với 400 hoặc 403, kiểm tra Chat ID và quyền gửi. Không chia sẻ lỗi chứa URL thật.
- **Sau lỗi gửi** — Function đã cập nhật trạng thái trước khi nhận phản hồi HTTP và chưa tự thử lại. Sau khi sửa lỗi, dùng nút reset tương ứng rồi kích hoạt lại.
- **HTTP 200 nhưng không hiện thông báo** — kiểm tra tin trong Telegram và bật thông báo cho cuộc trò chuyện, màn hình khóa. Xem [hướng dẫn Telegram](https://telegram.org/faq#notification-problems).
- **Khi thử ESP32** — cấu hình MQTT theo [hướng dẫn của Thuận](Thuan-12-12-2026_report.md), kiểm tra kết nối, đối chiếu topic và payload thực tế với bảng trên. Ghi nhận riêng topic nào firmware chưa phát. Thử chuyển trạng thái, chống lặp và phục hồi bằng tín hiệu mô phỏng an toàn. Không dùng lửa thật. Telegram phụ thuộc mạng và không thay thế cảnh báo tại chỗ.
