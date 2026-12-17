# Hệ thống cảnh báo cháy và phun nước minh họa

Đồ án IoT — Nhóm 12, Khoa Công nghệ Thông tin, Trường Đại học Khoa học Tự nhiên, Đại học Quốc gia Thành phố Hồ Chí Minh.

Mô hình phục vụ học tập, sử dụng ESP32 để thu thập dữ liệu cảm biến, phát cảnh báo tại chỗ và giao tiếp với website Node-RED qua MQTT. Người dùng có thể theo dõi tín hiệu bất thường trong một không gian nhỏ và gửi lệnh điều khiển từ dashboard. Khi mất Wi-Fi hoặc MQTT, cảnh báo cục bộ trên ESP32 vẫn hoạt động theo thiết kế đề xuất.

Phần phun nước được minh họa bằng relay điều khiển LED theo bảng chức năng trong proposal.

## Chạy nhanh trên Windows

Cài Node.js 24 kèm npm. Sau khi clone repo, mở PowerShell tại thư mục có `package.json` và chạy

```powershell
.\run.cmd
```

Lần đầu cần Internet để cài thư viện. Script nạp sẵn bốn tab từ [flows.json](src/node-red/json/flows.json) vào `.node-red-local/team`, rồi gọi `npm start` để tạo bảng SQLite và chạy Node-RED. Khi thấy `Started flows`, mở [Đăng ký](http://localhost:1880/account/register) hoặc [Đăng nhập](http://localhost:1880/account). Giữ terminal mở và nhấn Ctrl+C để dừng.

Các lần sau dùng cùng lệnh. Nếu bản trong repo thay đổi sau khi pull, script giữ lại flow đã Deploy trên máy và báo khi hai bản khác nhau. Để dùng bản mới, dừng server, sao lưu bằng cách đổi tên thư mục `.node-red-local/team` rồi chạy lại và cấu hình lại thông tin kết nối. Không import chồng các tab.

Mỗi máy cần tự cấu hình MQTT, ThingSpeak, Telegram và Gmail để dùng các dịch vụ đó. Giữ khóa và mật khẩu trong `.env` hoặc phần credentials của Node-RED trên máy.

## Cảnh báo Gmail cho ID 10

Tạo file `.env` cùng cấp với `run.cmd`. Thay hai giá trị mẫu bằng tài khoản gửi và mật khẩu ứng dụng Gmail trên máy của bạn.

```dotenv
GMAIL_USER=sender@example.com
GMAIL_APP_PASSWORD=your_app_password
```

Khởi động lại bằng `.\run.cmd`. Script sao lưu và cập nhật sáu node Gmail và Settings của phiên bản cũ khi chúng còn nguyên bản. Nếu đã chỉnh các node này, script giữ nguyên bản tùy chỉnh và báo để bạn kiểm tra trước khi gộp. Giữ lại thư mục runtime để dùng tiếp cấu hình MQTT.

Đăng nhập, mở [Settings](http://localhost:1880/dashboard/settings), bật gửi email và thêm địa chỉ nhận. Đợi “Đã lưu!” rồi tải lại trang để kiểm tra. Danh sách dùng chung trên máy chạy Node-RED và được lưu ở `src/database/settings.json`. File này và `.env` đều được Git bỏ qua.

Thêm người nhận không gửi thư thử. Khi có dữ liệu cảm biến, hệ thống gửi thư lúc mức nguy cơ tăng, nhắc lại sau thời gian chờ nếu vẫn còn nguy cơ và gửi một lần khi trở về an toàn. Người nhận được đặt ở BCC. Xem trạng thái dưới node `Send Gmail Alert` trong Overview Flow. “Gmail chấp nhận” cho biết máy chủ SMTP đã nhận thư để chuyển tiếp, chưa xác nhận thư đã vào hộp thư đến.

## Thông báo Telegram cho ID 9

Xem [cách cấu hình Telegram và thử cảnh báo](docs/logs/Thanh_14_12.md) trước khi chạy Node-RED. Nhánh Telegram trong Overview Flow dùng hai biến riêng trên từng máy, `TELEGRAM_URL` và `TELEGRAM_CHAT_ID`.

## Chạy thủ công khi không dùng run.cmd

Chỉ cần import [flows.json](src/node-red/json/flows.json) một lần để có đủ bốn tab. Xem [hướng dẫn của Thành](docs/logs/Thanh.md) nếu máy đã có flow cũ hoặc cần thử đăng nhập.

Dùng Node.js 24 như máy đã kiểm thử. Mở terminal tại thư mục chứa `package.json` và chạy

```sh
npm ci
npm start
```

Chỉ chạy lại `npm ci` khi mới clone hoặc khi các gói thay đổi. Mỗi lần `npm start`, script [init.js](src/database/init.js) chạy [init.sql](src/database/init.sql) để tạo bảng `users` nếu chưa có. Có thể chạy riêng `npm run db:init`.

1. Dùng một phiên Node-RED duy nhất tại [localhost:1880](http://localhost:1880). Nếu đã chạy bằng lệnh `node-red`, dừng phiên đó trước khi dùng `npm start`. Lệnh này dùng lại cấu hình, flow và thông tin kết nối trong `~/.node-red`, đồng thời đặt biến môi trường `IOT_USERS_DB` trỏ đến `src/database/users.db` của repo trên từng máy.
2. Trong editor trống, nhấn Ctrl+I → **select a file to import** → chọn `src/node-red/json/flows.json` → **Import**. Kiểm tra đủ Overview Flow, History Flow, Authentication Flow và Settings Flow. Cấu hình MQTT và ThingSpeak theo [hướng dẫn](docs/logs/Thuan-12-12-2026_report.md).
3. Nhấn Deploy. Trong Authentication Flow, bấm nút inject nối với `Check Users`. Debug hiển thị một phần tử có `total` bằng 0 trên database mới. Nếu đường dẫn sai, kiểm tra đã chạy bằng `npm start` tại repo.

Mỗi máy có database riêng. Git bỏ qua database, file tạm SQLite và thư mục runtime. Khi chia sẻ flow, export JSON đã gỡ thông tin bí mật vào `src/node-red/json/`.

### Đăng nhập và đăng xuất (nâng cao #9)

- Dùng `run.cmd` hoặc `npm start` trong repo. Lệnh `node-red` độc lập bỏ qua [cấu hình xác thực](src/node-red/settings.js). Nếu đã có đủ bốn tab, không cần import lại.
- Mở [trang đăng nhập](http://localhost:1880/account) hoặc [tạo tài khoản](http://localhost:1880/account/register). Có thể dùng tài khoản SQLite đã tạo bằng flow cũ. Nút **Đăng xuất** nằm ở góc trên bên phải Dashboard.
- [Giao diện](src/node-red/account.html) gửi POST tới `/api/register` hoặc `/api/login`. Authentication Flow đảm nhiệm kiểm tra dữ liệu, truy vấn SQLite, băm và so sánh mật khẩu bằng scrypt. Catch theo dõi ba node SQLite và trả HTTP 500 khi truy vấn lỗi. Giữ nguyên `msg.req` và `msg.res` qua các node, tránh Debug toàn bộ message vì có mật khẩu.
- [Máy chủ](src/node-red/auth.js) chỉ cấp cookie HttpOnly, SameSite=Strict sau khi Login Response trả HTTP 200 với `success: true` và ID người dùng hợp lệ. Phiên lưu trong RAM tối đa 2 giờ, được kiểm tra khi tải Dashboard và kết nối Socket.IO. Tải lại trang vẫn giữ phiên. Đăng xuất, hết hạn hoặc khởi động lại sẽ hủy phiên. Dùng nhất quán tên máy `localhost` vì `127.0.0.1` có cookie riêng.
- Trên máy còn giữ hai widget cũ ở Accounts, các widget này đã ngắt dây. Dùng `/account` để đăng nhập. Chỉ import JSON sẽ không cài phần quản lý phiên.
- Bản demo chỉ lắng nghe trên máy cục bộ. Editor và API quản trị dùng cấu hình riêng trong `~/.node-red/settings.js`. Không công khai cổng 1880. Muốn triển khai qua mạng cần bảo vệ editor, dùng HTTPS và cập nhật cấu hình cookie, kiểm tra Origin cho HTTPS.

Chạy `npm test` để kiểm tra bằng Node-RED và SQLite tạm, không dùng tài khoản thật. Để chạy thêm kiểm thử trình duyệt trên máy có Google Chrome, cài `npm install --no-save --package-lock=false playwright`, sau đó chạy trong PowerShell:

```powershell
$env:IOT_CHROME_TEST = '1'
npm test
Remove-Item Env:IOT_CHROME_TEST
```

## Thành viên

| Thành viên | MSSV | Chức năng phụ trách |
|---|---|---|
| Lê Nhật Thành | 23120357 | MQ-2, Telegram Bot, xác thực tài khoản, cấu hình Wi-Fi |
| Nguyễn Văn Phước | 23120074 | DHT11, cảm biến lửa IR, LED RGB, email cảnh báo |
| Hà Công Thuận | 23120094 | Relay, nút nhấn và buzzer, lưu dữ liệu cloud, biểu đồ lịch sử |

## Chức năng

ID và phân công giữ nguyên theo proposal. Đây là phạm vi dự kiến, chưa phải danh sách tính năng đã hoàn thành.

| ID | Chức năng | Luồng xử lý | Phụ trách |
|---|---|---|---|
| 1 | Giám sát MQ-2 | MQ-2 → ESP32 → MQTT → Node-RED backend → dashboard; hiển thị tín hiệu ADC tương đối. | Thành |
| 2 | Điều khiển relay | Dashboard → Node-RED backend → MQTT → ESP32 → relay → LED; phản hồi trạng thái minh họa bơm nước. | Thuận |
| 3 | Giám sát nhiệt độ, độ ẩm | DHT11 → ESP32 → MQTT → Node-RED backend → dashboard. | Phước |
| 4 | Cảnh báo cục bộ | Nút nhấn → ESP32 → buzzer; không phụ thuộc MQTT. | Thuận |
| 5 | Giám sát tín hiệu lửa | Cảm biến lửa IR → ESP32 → MQTT → Node-RED backend → dashboard. | Phước |
| 6 | Điều khiển LED RGB | Dashboard → Node-RED backend → MQTT → ESP32 → LED RGB. | Phước |
| 7 | Lưu dữ liệu | Node-RED lưu dữ liệu cảm biến kèm timestamp lên Supabase dự kiến. | Thuận |
| 8 | Biểu đồ lịch sử | Node-RED đọc dữ liệu từ cloud và hiển thị biểu đồ. | Thuận |
| 9 | Thông báo Telegram | Sự kiện cảnh báo → Node-RED → Telegram Bot API → điện thoại. | Thành |
| 10 | Email cảnh báo | Sự kiện cảnh báo → Node-RED → email, dự kiến dùng Gmail SMTP. | Phước |
| 11 | Đăng ký, đăng nhập | Node-RED xác thực bằng SQLite, kiểm tra phiên Dashboard và hỗ trợ đăng xuất. | Thành |
| 12 | Cấu hình Wi-Fi | Dự kiến dùng WiFiManager trên ESP32 để nhập SSID và mật khẩu từ điện thoại khi mới lắp hoặc đổi mạng. | Thành |

## Sơ đồ luồng dữ liệu và xử lý

Các sơ đồ thể hiện luồng chức năng theo proposal. Proposal chưa quy định topic MQTT, cấu trúc payload, ngưỡng cảnh báo và cơ chế quản lý phiên; các chi tiết này cần khớp với mã nguồn khi hoàn thiện dự án.

### 1. Thu thập, hiển thị và lưu dữ liệu — ID 1, 3, 5, 7, 8

```mermaid
flowchart TD
  MQ["MQ-2: tín hiệu ADC tương đối · ID 1"] --> Read["ESP32 đọc dữ liệu cảm biến"]
  DHT["DHT11: nhiệt độ, độ ẩm · ID 3"] --> Read
  IR["Cảm biến lửa IR: tín hiệu phát hiện lửa · ID 5"] --> Read
  Read --> Publish["ESP32 publish dữ liệu qua MQTT"]
  Publish --> Broker["MQTT broker"]
  Broker --> Receive["Node-RED backend subscribe dữ liệu"]
  Receive --> Overview["Dashboard / Tổng quan: hiển thị dữ liệu hiện tại"]
  Receive --> Store["Node-RED ghi dữ liệu kèm timestamp · ID 7"]
  Store --> DB[("Supabase dự kiến")]
  History["Người dùng mở trang Lịch sử dữ liệu"] --> Query["Node-RED truy vấn dữ liệu lịch sử · ID 8"]
  Query --> DB
  DB --> Results["Node-RED nhận kết quả truy vấn"]
  Results --> Chart["Dashboard / Lịch sử dữ liệu: biểu đồ"]
```

### 2. Điều khiển thiết bị từ website — ID 2, 6

```mermaid
flowchart TD
  User["Người dùng đã được xác thực"] --> Action{"Thao tác trên dashboard"}
  Action -->|"Điều khiển relay · ID 2"| RelayCmd["Node-RED backend nhận lệnh relay"]
  Action -->|"Điều khiển LED RGB · ID 6"| RGBCmd["Node-RED backend nhận lệnh LED RGB"]
  RelayCmd --> PublishRelay["Publish lệnh relay qua MQTT"]
  RGBCmd --> PublishRGB["Publish lệnh LED RGB qua MQTT"]
  PublishRelay --> Broker["MQTT broker"]
  PublishRGB --> Broker
  Broker --> ESP["ESP32 subscribe và xử lý lệnh theo thiết bị"]
  ESP -->|"Lệnh relay"| Relay["Đóng / ngắt relay"]
  Relay --> LED["LED minh họa trạng thái bơm nước"]
  ESP -->|"Lệnh LED RGB"| RGB["Cập nhật LED RGB"]
  Relay --> Feedback["ESP32 publish phản hồi trạng thái relay"]
  Feedback --> BrokerStatus["MQTT broker"]
  BrokerStatus --> Backend["Node-RED backend nhận trạng thái"]
  Backend --> UI["Dashboard cập nhật trạng thái relay"]
```

### 3. Cảnh báo cục bộ và thông báo từ xa — ID 4, 9, 10

```mermaid
flowchart TD
  subgraph Local["Tại thiết bị · ID 4"]
    Button["Nhấn nút"] --> ESP["ESP32 xử lý nút nhấn"]
    ESP --> Buzzer["Kích hoạt buzzer"]
  end
  subgraph Remote["Thông báo từ xa · ID 9, 10"]
    Event["Sự kiện cảnh báo của hệ thống"] --> Backend["Node-RED xử lý sự kiện"]
    Backend --> Telegram["Telegram Bot API · ID 9"]
    Telegram --> Phone["Thông báo trên điện thoại"]
    Backend --> SMTP["Gmail SMTP dự kiến · ID 10"]
    SMTP --> Inbox["Email cảnh báo đến người nhận"]
  end
```

Luồng nút nhấn → ESP32 → buzzer không phụ thuộc Wi-Fi hoặc MQTT. Thông báo từ xa cần kết nối mạng và dịch vụ tương ứng. Proposal chưa mô tả điều kiện phát sinh sự kiện cảnh báo hoặc việc chuyển sự kiện nút nhấn lên Node-RED, nên sơ đồ giữ hai luồng riêng.

### 4. Đăng ký, đăng nhập và truy cập — ID 11

```mermaid
flowchart TD
  Account["Trang /account"] --> Choice{"Đăng ký hay đăng nhập?"}
  Choice -->|"Đăng ký"| Register["POST /api/register"]
  Register --> Create["Node-RED băm mật khẩu và lưu tài khoản vào SQLite"]
  Create --> Registered["Hiển thị kết quả đăng ký"]
  Choice -->|"Đăng nhập"| Login["POST /api/login"]
  Login --> Auth["Node-RED đọc tài khoản từ SQLite và kiểm tra mật khẩu"]
  Auth --> Result{"Xác thực thành công?"}
  Result -->|"Không"| Error["Hiển thị lỗi đăng nhập"]
  Error --> Account
  Result -->|"Có"| Session["Tạo phiên trên máy chủ và gửi cookie HttpOnly"]
  Session --> Dashboard["Kiểm tra phiên HTTP và Socket.IO"]
  Dashboard --> Pages["Tổng quan / Lịch sử dữ liệu / Nhật ký cảnh báo"]
  Pages -->|"Đăng xuất hoặc hết hạn"| EndSession["Hủy phiên và ngắt Socket.IO"]
  EndSession --> Account
```

### 5. Cấu hình kết nối Wi-Fi — ID 12

```mermaid
flowchart TD
  Start["ESP32 khởi động"] --> Saved{"Có cấu hình Wi-Fi đã lưu?"}
  Saved -->|"Có"| Connect["Thử kết nối Wi-Fi đã lưu"]
  Saved -->|"Không"| Portal["WiFiManager dự kiến: mở trang cấu hình"]
  Change["Người dùng yêu cầu đổi mạng"] --> Portal
  Portal --> Phone["Điện thoại truy cập trang cấu hình"]
  Phone --> Input["Nhập SSID và mật khẩu mới"]
  Input --> Save["ESP32 lưu cấu hình Wi-Fi"]
  Save --> Connect
  Connect --> Success{"Kết nối Wi-Fi thành công?"}
  Success -->|"Không"| Portal
  Success -->|"Có"| MQTT["Kết nối MQTT broker"]
  MQTT --> Ready["Trao đổi dữ liệu cảm biến và lệnh điều khiển"]
```

Nhánh thử lại cấu hình Wi-Fi diễn giải quy trình thiết lập; thời gian chờ và cách yêu cầu đổi mạng cần xác định trong firmware. Luồng cảnh báo cục bộ hoạt động độc lập với quá trình kết nối mạng.

## Phần cứng và công nghệ

- **Bộ điều khiển:** một ESP32 NodeMCU LuaNode32, 38 chân.
- **Cảm biến:** MQ-2, DHT11, cảm biến lửa hồng ngoại MKE-S04.
- **Thiết bị điều khiển và cảnh báo:** relay một kênh 5 V, nút nhấn 12×12 mm, buzzer 5 V, LED đơn và LED RGB.
- **Nguồn và phụ kiện:** adapter 5 V 2 A, điện trở 220 Ω, dây, jack, domino và bảng hàn.
- **Giao tiếp và website:** MQTT, Node-RED backend và dashboard.
- **Dịch vụ tích hợp:** Telegram Bot; Supabase, Supabase Auth, Gmail SMTP và WiFiManager còn ở trạng thái dự kiến trong proposal.

## Tài liệu và mô hình

- [Proposal gốc của nhóm](docs/proposal/12_23120357_23120074_23120094_PROPOSAL.pdf): chức năng, thiết kế, dự toán và phân công.
- [Bản mô tả ý tưởng Markdown](ideas/IOT_PCCC_SYSTEM.MD).
- [Mô hình hộp 3D định dạng STEP](docs/models/IoT_PCCC.step), thiết kế trong Fusion.
