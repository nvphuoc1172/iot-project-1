# HƯỚNG DẪN KỸ THUẬT: CẢM BIẾN NHIỆT ĐỘ & ĐỘ ẨM DHT11

Tài liệu hướng dẫn chi tiết cách đấu nối, xử lý điện trở kéo (Pull-up resistor), chu kỳ lấy mẫu và code kiểm tra cảm biến **DHT11** kết nối với vi điều khiển **ESP32 NodeMCU-32S (38 chân)**.

---

## 1. THÔNG SỐ KỸ THUẬT QUAN TRỌNG

| Thông số | Giá trị kỹ thuật | Ý nghĩa & Lưu ý cho sinh viên |
|---|---|---|
| **Điện áp hoạt động (VCC)** | $3.3\,\text{V} - 5.5\,\text{V}$ | Chạy rất tốt ở mức $3.3\,\text{V}$ lấy trực tiếp từ chân `3V3` của ESP32. |
| **Giao thức truyền dữ liệu** | Kỹ thuật số 1-Wire (Single-bus) | Chỉ dùng 1 dây tín hiệu duy nhất cho cả gửi tín hiệu kích hoạt và nhận chuỗi dữ liệu 40-bit. |
| **Dải đo nhiệt độ** | $0^\circ\text{C} - 50^\circ\text{C}$ (Sai số $\pm 2^\circ\text{C}$) | Đủ đáp ứng theo dõi nhiệt độ môi trường và phát hiện quá nhiệt khi cháy. |
| **Dải đo độ ẩm** | $20\% - 90\%\,\text{RH}$ (Sai số $\pm 5\%$) | Theo dõi độ ẩm phòng. |
| **Tần số lấy mẫu tối đa** | $\le 1\,\text{Hz}$ (Tối thiểu $1 - 2$ giây / lần đọc) | **QUAN TRỌNG:** Tuyệt đối không đọc DHT11 liên tục trong vòng lặp `loop()` mà không có delay. Đọc quá nhanh sẽ bị lỗi `NaN` (Not a Number) hoặc tràn bộ đệm. |

---

## 2. LƯU Ý PHÂN BIỆT DẠNG CẢM BIẾN: RỜI HAY MODULE?

Cảm biến DHT11 trên thị trường có 2 dạng chính, cần phân biệt để đấu nối đúng:

```text
DẠNG 1: MODULE CÓ BOARD XANH (3 CHÂN)        DẠNG 2: CẢM BIẾN TRẦN RỜI (3 hoặc 4 CHÂN)
       +-----------------+                           +-----------------+
       |      DHT11      |                           |      DHT11      |
       |  (Đã có trở SMD)|                           | (Cảm biến trần) |
       +-----------------+                           +-----------------+
          |     |     |                                 |   |   |   |
          -     +     S                                 1   2   3   4
         GND   VCC   DATA                              VCC DATA NC GND
   ==> ĐÃ CÓ TRỞ KÉO NỘI                             ==> BẮT BUỘC THÊM TRỞ KÉO NGOÀI
```

* **Nếu dùng Dạng 1 (Module có sẵn PCB):** Trên mạch đã hàn sẵn điện trở kéo dán $10\,\text{k}\Omega$ và tụ lọc. Bạn chỉ cần cắm thẳng 3 dây vào ESP32.
* **Nếu dùng Dạng 2 (Cảm biến rời):** Đường tín hiệu `DATA` ở trạng thái thả nổi (floating). **Bắt buộc phải mắc thêm 1 điện trở $4.7\,\text{k}\Omega$ hoặc $10\,\text{k}\Omega$ giữa chân DATA và chân VCC**.

```text
VCC (3.3V) ───────┬─────────────────────────────> Chân VCC của DHT11
                  │
             [ Điện trở 4.7kΩ - 10kΩ ]
                  │
GPIO 4    ────────┴─────────────────────────────> Chân DATA của DHT11
GND       ──────────────────────────────────────> Chân GND của DHT11
```

---

## 3. BẢNG ĐẤU NỐI CHÂN CHI TIẾT (WIRING TABLE)

| Chân trên DHT11 | Ký hiệu thường gặp | Nối vào chân ESP32 (38P) | Chức năng kỹ thuật |
|---|:---:|---|---|
| **Chân Dương** | `VCC` hoặc `+` | Chân **3V3** | Cấp nguồn nuôi $3.3\,\text{V}$. |
| **Chân Âm** | `GND` hoặc `-` | Chân **GND** | Mass chung hệ thống. |
| **Chân Tín hiệu** | `DATA` hoặc `S` | Chân **GPIO 4** | Đường truyền dữ liệu 1-Wire thời gian thực. |

---

## 4. CẢNH BÁO AN TOÀN TRÁNH HỎNG CẢM BIẾN

> [!CAUTION]
> **1. CẮM ĐÚNG CỰC TÍNH (+/-):** Cắm ngược giữa chân VCC và GND sẽ làm cảm biến nóng ran chỉ sau 5 giây và chết vĩnh viễn chip xử lý bên trong. Hãy kiểm tra ký hiệu in trên vỏ nhựa trước khi cắm điện.
> 
> **2. NÉ CHÂN KHỞI ĐỘNG CỦA ESP32:** Không cắm chân DATA của DHT11 vào các chân Strapping (GPIO 0, 2, 12, 15) vì xung khởi động của DHT11 có thể kéo chân xuống thấp làm ESP32 rơi vào chế độ nạp Bootloader thay vì chạy chương trình. Chân **GPIO 4** là lựa chọn chuẩn xác và an toàn nhất.

---

## 5. MÃ NGUỒN TEST NHANH (QUICK TEST CODE)

Cài đặt thư viện **DHT sensor library** của Adafruit (trong Arduino IDE vào `Sketch -> Include Library -> Manage Libraries...`, tìm `DHT sensor library by Adafruit` và nhấn Install kèm phụ thuộc `Adafruit Unified Sensor`).

```cpp
/*
 * TEST CẢM BIẾN NHIỆT ĐỘ & ĐỘ ẨM DHT11 (GPIO 4)
 * Nhóm 12 - Đồ án IoT
 */

#include "DHT.h"

#define DHTPIN 4     // Chân DATA nối GPIO 4
#define DHTTYPE DHT11   // Định nghĩa loại cảm biến DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("==========================================");
  Serial.println("   BAT DAU TEST CAM BIEN DHT11 (GPIO 4)   ");
  Serial.println("==========================================");

  // Khởi động cảm biến
  dht.begin();
}

void loop() {
  // DHT11 cần tối thiểu 2 giây giữa các lần đọc
  delay(2000);

  // Đọc độ ẩm (%)
  float humidity = dht.readHumidity();
  // Đọc nhiệt độ (°C)
  float temperature = dht.readTemperature();

  // Kiểm tra xem việc đọc có thất bại hay không
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("LOI: Khong the doc du lieu tu cam bien DHT11!");
    Serial.println("-> Kiem tra lai day DATA, nguon cap hoac tro keo 4.7k-10k.");
    return;
  }

  // In kết quả ra Serial Monitor
  Serial.print("Nhiet do: ");
  Serial.print(temperature, 1);
  Serial.print(" °C | Do am: ");
  Serial.print(humidity, 1);
  Serial.println(" %");

  // Đánh giá cảnh báo nhiệt độ cao
  if (temperature > 50.0) {
    Serial.println(">>> NGUY HIEM: NHIET DO VUOT NGUONG BAO CHAY! <<<");
  }
}
```

---

## 6. KHẮC PHỤC LỖI THƯỜNG GẶP (TROUBLESHOOTING)

1. **Lỗi `Failed to read from DHT sensor!`:**
   * Dây tín hiệu cắm lỏng lẻo.
   * Cảm biến chưa có điện trở kéo (Pull-up resistor) lên $3.3\,\text{V}$. Hãy gắn trở $4.7\,\text{k}\Omega$ hoặc $10\,\text{k}\Omega$.
   * Gọi hàm `dht.readTemperature()` quá nhanh ($<1$ giây/lần). Phải có khoảng nghỉ tối thiểu $2$ giây.
2. **Nhiệt độ đọc ra hiển thị số âm bất thường hoặc $0$:**
   * Cảm biến bị sụt nguồn. Đo lại chân VCC xem có đủ $\ge 3.0\,\text{V}$ hay không.
