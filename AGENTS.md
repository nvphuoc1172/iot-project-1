# Quy tắc làm việc cho Agent trong dự án IoT PCCC

Các quy tắc sau áp dụng bắt buộc cho mọi phiên làm việc trong repository này:

## 1. Chỉ hướng dẫn trước, không tự ý viết code
- Khi hướng dẫn các luồng cơ bản, luồng nâng cao, firmware ESP32, MQTT, Node-RED, dashboard hoặc tích hợp dịch vụ liên quan: **không được viết hoặc chỉnh sửa code trực tiếp**.
- Chỉ được đưa ra hướng dẫn, giải thích, cấu trúc hoặc các bước thực hiện.
- Chỉ được viết hoặc sửa mã nguồn khi người dùng **cho phép rõ ràng**.

## 2. Hướng dẫn luồng theo từng mũi tên thành phần
- Khi hướng dẫn bất kỳ luồng dữ liệu/xử lý nào (ví dụ: `Input → ESP32 → MQTT → Node-RED backend → Dashboard` hoặc `Dashboard → Node-RED backend → MQTT → ESP32 → Output`), phải tách nhỏ hướng dẫn theo **từng mũi tên thành phần** của luồng.
- Sau mỗi bước/mũi tên, cần **hỏi lại người dùng** (xác nhận đã hiểu, đã làm xong hoặc có vướng mắc gì không) trước khi đi tiếp sang mũi tên tiếp theo.

## 3. Quy tắc Git: Tự động commit và push kèm JSON đang chạy
- Tự động chạy `git add`, `git commit` (theo đúng quy chuẩn `type(scope): description` trong [docs/commit_rule.md](docs/commit_rule.md)) và `git push` lên remote.
- Trước mỗi lần commit/push, luôn đồng bộ file JSON Node-RED đang chạy (`~/.node-red/flows.json`) vào `src/node-red/json/flows.json` (đảm bảo đã kiểm tra không chứa API Key hoặc mật khẩu bí mật) để push đồng bộ cả code lẫn JSON đang chạy.
