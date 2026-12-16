# HƯỚNG DẪN KỸ THUẬT: CẢM BIẾN KHÓI & KHÍ GAS MQ-2

Tài liệu hướng dẫn chi tiết cách đấu nối, thiết kế mạch cầu phân áp bảo vệ, kiểm soát nhiệt độ và code kiểm tra cảm biến **MQ-2** kết nối với vi điều khiển **ESP32 NodeMCU-32S (38 chân)**.

---

## 1. THÔNG SỐ KỸ THUẬT QUAN TRỌNG

| Thông số | Giá trị kỹ thuật | Ý nghĩa & Lưu ý cho sinh viên |
|---|---|---|
| **Điện áp hoạt động (VCC)** | $5.0\,\text{V} \pm 0.2\,\text{V}$ | **Bắt buộc cấp 5V** để cuộn sấy bên trong hoạt động đúng nhiệt độ phân tích khí. Cấp 3.3V cảm biến sẽ không chạy hoặc sai số cực lớn. |
| **Dòng tiêu thụ** | $\approx 150\,\text{mA} - 180\,\text{mA}$ | Dòng tương đối lớn do cuộn dây nung sấy (internal heater). Nên lấy từ chân 5V của nguồn ngoài hoặc chân 5V/VIN của ESP32. |
| **Tín hiệu ngõ ra (AO)** | $0\,\text{V} - 4.5\,\text{V}$ (Analog) | **Nguy hiểm cho ESP32**: Chân GPIO của ESP32 chỉ chịu tối đa $3.3\,\text{V}$. Nếu cắm trực tiếp AO vào ESP32 sẽ làm cháy chân ADC! |
| **Thời gian sấy nóng (Preheat)** | $1 - 2$ phút (khi test nhanh); $24\,\text{h}$ (khi hiệu chuẩn lần đầu) | Cảm biến cần thời gian để lớp SnO2 đạt nhiệt độ làm việc ổn định. |
| **Các loại khí phát hiện** | LPG, Propane, Hydrogen, Khói thuốc, Khói gỗ cháy | Phục vụ trực tiếp cho chức năng cảnh báo cháy sớm (ID 1). |

---

## 2. CẢNH BÁO AN TOÀN SỐNG CÒN

> [!CAUTION]
> **1. BẮT BUỘC DÙNG CẦU PHÂN ÁP:** Tuyệt đối không cắm thẳng chân `AO` của MQ-2 vào chân `GPIO 34` của ESP32. Điện áp vượt quá $3.3\,\text{V}$ sẽ gây chập hỏng bộ chuyển đổi ADC1 bên trong chip.
> 
> **2. HIỆN TƯỢNG TỎA NHIỆT LÀ BÌNH THƯỜNG:** Sau khi cắm nguồn khoảng $2 - 3$ phút, phần lưới kim loại bảo vệ của MQ-2 sẽ **nóng ấm lên**. Đây là hiện tượng **bình thường** do dây sấy làm việc. Đừng hoảng hốt rút nguồn trừ khi bạn ngửi thấy mùi khét nhựa của board hoặc sờ vào chip ESP32 thấy nóng rát tay.
> 
> **3. CẤM NỐI VÀO ADC2:** Chỉ cắm vào các chân thuộc bộ ADC1 (chọn **GPIO 34**). Nếu cắm vào chân ADC2, khi bật Wi-Fi cảm biến sẽ bị mất dữ liệu ngay lập tức.

---

## 3. SƠ ĐỒ MẠCH CẦU PHÂN ÁP (VOLTAGE DIVIDER)

Để hạ mức điện áp từ tối đa $5\,\text{V}$ của MQ-2 xuống ngưỡng an toàn tuyệt đối $\le 2.5\,\text{V}$ cho ESP32, nhóm sử dụng 2 điện trở bằng nhau (**cầu phân áp 1k – 1k**):
* $R_1 = 1\,\text{k}\Omega$
* $R_2 = 1\,\text{k}\Omega$

```text
Chân AO (0 - 5V) của MQ-2 ────[ Điện trở 1kΩ (R1) ]────┬────> Chân GPIO 34 của ESP32 (0 - 2.50V)
                                                       │
                                                [ Điện trở 1kΩ (R2) ]
                                                       │
                                                      GND
```

### Công thức tính toán điện áp:
$$V_{\text{ESP32}} = V_{\text{AO}} \times \frac{R_2}{R_1 + R_2} = V_{\text{AO}} \times \frac{1\,\text{k}\Omega}{1\,\text{k}\Omega + 1\,\text{k}\Omega} = V_{\text{AO}} \times \frac{1}{2}$$

* Khi không có khói: $V_{\text{AO}} \approx 0.5\,\text{V} \implies V_{\text{ESP32}} \approx 0.25\,\text{V}$ (ADC $\approx 300 - 650$, an toàn).
* Khi khói cực đậm: $V_{\text{AO}} \approx 4.8\,\text{V} - 5.0\,\text{V} \implies V_{\text{ESP32}} \approx 2.4\,\text{V} - 2.5\,\text{V}$ (ADC tối đa $\approx 3100$, còn biên độ an toàn rất lớn so với giới hạn $3.3\,\text{V}$ của ESP32).

---

## 4. BẢNG ĐẤU NỐI CHÂN CHI TIẾT (WIRING TABLE)

| Chân trên Module MQ-2 | Nối vào đâu? | Ghi chú kỹ thuật |
|---|---|---|
| **VCC** | Chân **5V / VIN** của ESP32 (hoặc cực dương 5V nguồn ngoài) | Cung cấp nguồn 5V cho mạch đo và dây sấy. |
| **GND** | Chân **GND** của ESP32 (nối chung GND nguồn ngoài) | Điểm tham chiếu mass chung. |
| **DO (Digital Out)** | **BỎ TRỐNG (Không dùng)** | Ta sử dụng ngõ Analog AO để đọc nồng độ khói liên tục thay vì mức 0/1. |
| **AO (Analog Out)** | Một đầu của điện trở **$1\,\text{k}\Omega$ (R1)** | Chân tín hiệu thô, đi qua cầu phân áp trước khi vào ESP32. |
| **Điểm giữa 1kΩ và 1kΩ** | Chân **GPIO 34** của ESP32 | Chân đọc tín hiệu ADC1 an toàn sau khi đã hạ áp xuống tối đa $2.5\,\text{V}$. |
| **Đầu còn lại của 1kΩ (R2)** | Chân **GND** của ESP32 | Hoàn thiện mạch cầu phân áp 1k – 1k. |

---

## 5. MÃ NGUỒN TEST NHANH (QUICK TEST CODE)

Nạp đoạn code Arduino sau vào ESP32 để kiểm tra xem cảm biến có đọc được giá trị và phản ứng với khói/khí gas hay không:

```cpp
/*
 * TEST NHANH CẢM BIẾN KHÓI MQ-2 QUA CẦU PHÂN ÁP (GPIO 34)
 * Nhóm 12 - Đồ án IoT
 */

const int PIN_MQ2 = 34; // GPIO 34 thuộc ADC1

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Cấu hình độ phân giải ADC 12-bit (0 - 4095) và suy giảm tín hiệu 11dB (đọc đến ~3.3V)
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  Serial.println("==========================================");
  Serial.println("  BAT DAU TEST CAM BIEN KHOI MQ-2 (GPIO 34)");
  Serial.println("  Luu y: Doi 1-2 phut de cam bien say nong!");
  Serial.println("==========================================");
}

void loop() {
  // Đọc giá trị ADC thô (0 - 4095)
  int rawValue = analogRead(PIN_MQ2);
  
  // Tính điện áp đo được tại chân GPIO 34 (sau phân áp)
  float voltageAtPin = (rawValue / 4095.0) * 3.3;
  
  // Tính ngược lại điện áp thực tế tại chân AO của MQ-2 (trước phân áp 1k - 1k, tỉ lệ 1/2)
  float rawAoVoltage = voltageAtPin * 2.0;

  Serial.print("ADC Raw: ");
  Serial.print(rawValue);
  Serial.print(" | Ap tai GPIO 34: ");
  Serial.print(voltageAtPin, 2);
  Serial.print(" V | Ap AO goc: ");
  Serial.print(rawAoVoltage, 2);
  Serial.print(" V -> ");

  // Đánh giá mức độ khói sơ bộ (phù hợp dải ADC 0 - 3100 của cầu 1k - 1k)
  if (rawValue < 900) {
    Serial.println("KHONG KHI SACH (Binh thuong)");
  } else if (rawValue < 1650) {
    Serial.println("CHU Y: CO KHOI NHE / GAS NHE");
  } else {
    Serial.println("NGUY HIEM: NONG DO KHOI/GAS CAO!!!");
  }

  delay(1000); // Đọc mỗi giây 1 lần
}
```

---

## 6. HƯỚNG DẪN KIỂM TRA THỰC TẾ & KHẮC PHỤC SỰ CỐ

1. **Thử nghiệm:** Sau khi cắm nguồn 2 phút, đưa một que diêm vừa thổi tắt (còn khói) hoặc bật hột quẹt (ấn nút xả gas nhưng không quẹt lửa) cách đầu cảm biến $3 - 5\,\text{cm}$.
2. **Kết quả đạt chuẩn:** Giá trị `ADC Raw` trên Serial Monitor sẽ tăng vọt từ mức bình thường ($300 - 650$) lên trên $1650 - 2800$. Khi quạt hết khói đi, giá trị sẽ giảm dần về mức nền.
3. **Nếu giá trị luôn bằng 0 hoặc kịch trần:**
   * Kiểm tra dây GND đã cắm chặt chưa.
   * Kiểm tra lại 2 điện trở $1\,\text{k}\Omega$ đã nối đúng vào cùng cột điểm giữa tới `GPIO 34` và xuống `GND` chưa.
