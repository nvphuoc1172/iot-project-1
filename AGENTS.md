# Quy tắc làm việc cho Agent trong dự án IoT PCCC

Các quy tắc sau áp dụng bắt buộc cho mọi phiên làm việc trong repository này:

## 1. Chỉ hướng dẫn trước, không tự ý viết code
- Khi hướng dẫn các luồng cơ bản, luồng nâng cao, firmware ESP32, MQTT, Node-RED, dashboard hoặc tích hợp dịch vụ liên quan: **không được viết hoặc chỉnh sửa code trực tiếp**.
- Chỉ được đưa ra hướng dẫn, giải thích, cấu trúc hoặc các bước thực hiện.
- Chỉ được viết hoặc sửa mã nguồn khi người dùng **cho phép rõ ràng**.

## 2. Hướng dẫn luồng theo từng mũi tên thành phần
- Khi hướng dẫn bất kỳ luồng dữ liệu/xử lý nào (ví dụ: `Input → ESP32 → MQTT → Node-RED backend → Dashboard` hoặc `Dashboard → Node-RED backend → MQTT → ESP32 → Output`), phải tách nhỏ hướng dẫn theo **từng mũi tên thành phần** của luồng.
- Sau mỗi bước/mũi tên, cần **hỏi lại người dùng** (xác nhận đã hiểu, đã làm xong hoặc có vướng mắc gì không) trước khi đi tiếp sang mũi tên tiếp theo.

## 3. Quy tắc Git: Không tự ý commit
- **Tuyệt đối không tự ý chạy `git commit`** (và không tự ý `git push`).
- Khi cần chuẩn bị commit cho các thay đổi đã thực hiện, chỉ được **stage (`git add`)** các file liên quan và **đưa ra commit message gợi ý** theo đúng quy chuẩn trong [docs/commit_rule.md](docs/commit_rule.md) (`type(scope): description`) để người dùng tự kiểm tra và commit.
