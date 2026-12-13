# Chạy thử đăng ký, đăng nhập và đăng xuất

**Lê Nhật Thành · 23120357 · Nhóm 12**
Chức năng ID 11 trong proposal, yêu cầu nâng cao #9.

Chỉ cần import [flows.json](node-red/json/flows.json) **một lần**. File đã gồm Overview Flow, History Flow và Authentication Flow. Mọi người có thể thử đăng nhập ngay cả khi chưa có ESP32 hoặc chưa cấu hình ThingSpeak.

## 1. Khởi động từ thư mục gốc của repo

Dùng Node.js 24 như máy đã kiểm thử. Nếu Node-RED đang chạy ở cổng 1880, nhấn **Deploy** để lưu thay đổi rồi nhấn **Ctrl+C** trong terminal đang chạy nó.

Mở thư mục `iot-project-1` trong VS Code, chọn **Terminal → New Terminal**. Kiểm tra terminal đang ở thư mục chứa `package.json` và `package-lock.json`, rồi chạy lần lượt:

```sh
npm ci
npm start
```

- Chạy `npm ci` khi mới clone hoặc khi nhóm cập nhật các gói phụ thuộc. Những lần sau chỉ cần `npm start`.
- Giữ terminal mở trong lúc demo. Khi thấy `Started flows`, mở [Node-RED Editor](http://localhost:1880/).
- **Luôn dùng `npm start`**. Lệnh này tạo bảng tài khoản nếu chưa có, đặt đường dẫn SQLite và nạp phần quản lý phiên. Chạy riêng `node-red` sẽ bỏ qua các bước đó.

## 2. Import một lần

**Nếu đã có đủ ba tab cùng hai node Register API và Login API**, bỏ qua bước import. Nếu chỉ có một phần flow cũ, tránh import chồng lên bản đang chạy. Để thử bản gộp mà vẫn giữ nguyên các tab cũ, dừng Node-RED rồi chạy trong PowerShell tại thư mục gốc của repo:

```powershell
$env:IOT_NODE_RED_DIR = Join-Path $PWD '.node-red-local'
npm start
```

Thư mục riêng này lưu flow và cấu hình MQTT riêng. Dùng lại cùng biến khi mở terminal mới để tiếp tục với bản gộp. Muốn quay lại editor cũ, dừng Node-RED, chạy `Remove-Item Env:IOT_NODE_RED_DIR` trong cùng terminal rồi `npm start`.

1. Trong editor, nhấn **Ctrl+I → select a file to import**.
2. Chọn `src/node-red/json/flows.json` → **Import**. Kiểm tra ba tab của nhóm đều xuất hiện.
3. Nhấn **Deploy**. Trong tab **Authentication Flow**, kiểm tra có `Register API` và `Login API`.
4. Bấm nút vuông cạnh node Inject nối vào `Check Users`. Mở Debug, bung phần tử đầu tiên để xem `total`. Database mới có `total: 0`.

Node-RED lưu flow đã Deploy trong thư mục người dùng `~/.node-red`. Khi pull code mới, các file JSON trong repo không tự thay thế flow đang chạy. Nếu editor báo trùng node hoặc đã có bản Authentication Flow cũ, hãy hủy import và sao lưu flow hiện tại bằng **Ctrl+E → all flows → Download** trước khi cập nhật.

## 3. Test nhanh trước khi demo

| Thao tác | Kết quả mong đợi |
|---|---|
| Mở [Overview](http://localhost:1880/dashboard/overview) trong cửa sổ ẩn danh chưa đăng nhập | Trình duyệt chuyển về `/account` |
| Vào [Tạo tài khoản](http://localhost:1880/account/register), nhập email thử và mật khẩu từ 8 ký tự, nhập lại đúng mật khẩu | Hiện thông báo tạo tài khoản thành công |
| Đăng ký lại cùng email | Báo email đã được đăng ký |
| Vào [Đăng nhập](http://localhost:1880/account), thử sai rồi đúng mật khẩu | Sai thì báo lỗi, đúng thì mở Overview |
| Nhấn F5, sau đó mở [History](http://localhost:1880/dashboard/history) ở tab khác cùng phiên | Vẫn xem được Dashboard |
| Nhấn **Đăng xuất** ở góc trên bên phải, thử mở lại Overview | Các tab cùng phiên về trang đăng nhập và không vào được Overview |

Phiên kéo dài tối đa **2 giờ**. Khởi động lại Node-RED sẽ kết thúc phiên nhưng vẫn giữ tài khoản. Dùng cùng một địa chỉ `localhost` suốt buổi demo vì trình duyệt lưu cookie riêng cho `127.0.0.1`.

## 4. Dữ liệu nào dùng chung?

- **Tài khoản riêng trên từng máy.** SQLite lưu email và mật khẩu đã băm bằng scrypt trong `src/database/users.db`. Mỗi người tự tạo tài khoản test trên máy mình. Không đưa file database, thông tin đăng nhập hay API key lên Git.
- **Dữ liệu cảm biến dùng chung.** Khi các máy cấu hình cùng kênh ThingSpeak, người dùng đăng nhập sẽ xem lịch sử của cùng mô hình ESP32. Xem [hướng dẫn MQTT và ThingSpeak của Thuận](Thuan-12-12-2026_report.md) để kết nối dữ liệu thật.

## 5. Nếu gặp lỗi

| Hiện tượng | Cách xử lý |
|---|---|
| `EADDRINUSE` hoặc cổng 1880 đang bận | Dừng phiên Node-RED cũ rồi chạy lại `npm start` |
| `Cannot GET /account` | Kiểm tra đang chạy từ đúng repo bằng `npm start` |
| `Cannot POST /api/login` hoặc `/api/register` | Kiểm tra đã import và Deploy Authentication Flow, hai node HTTP In dùng phương thức POST |
| SQLite báo không mở được database | Kiểm tra terminal có `SQLite ready` và Database của node SQLite là `${IOT_USERS_DB}`, chế độ Read-Write |
| Dashboard báo trùng URL | Kiểm tra các trang cùng đường dẫn trong **Dashboard 2.0 → Layout**. Sao lưu trước khi xử lý bản trùng |
| Đăng nhập được nhưng biểu đồ trống | Kiểm tra riêng kết nối MQTT, Channel ID và khóa đọc ThingSpeak |

Để kiểm tra tự động, chạy `npm test` ở thư mục gốc. Bộ test dùng SQLite tạm. Khi xem Debug, tránh hiển thị toàn bộ `msg` vì request có thể chứa mật khẩu.
