#include <DHT.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <time.h>

#define DHT_PIN  32
#define DHT_TYPE DHT22
#define IR_PIN 35  // Cảm biến lửa LM393 chân D0 (Active LOW)

// Khai báo cho LM393 
const unsigned long IR_DEBOUNCE_MS = 200;

int irLastRaw = HIGH;              // Mức đọc thô lần trước
int irState = 0;                   // Trạng thái đã lọc: 1 = có lửa, 0 = bình thường
unsigned long irLastChangeMs = 0;  // Mốc thời gian tín hiệu bắt đầu đổi
bool irStateChanged = false;       // Cờ báo trạng thái vừa thay đổi (dùng cho Mũi tên 2)
// Mạng tạm do ESP32 phát để người dùng cấu hình Wi-Fi.
const char* SETUP_AP_NAME     = "FireAlarm-Setup";
const char* SETUP_AP_PASSWORD = "12345678";  // Có thể đổi, tối thiểu 8 ký tự.

// Tài khoản MQTT đã tạo trong EMQX.
const char* MQTT_HOST      = "cd04d911.aka.eu-central-1.emqxsl.com";
const int   MQTT_PORT      = 8883;
const char* MQTT_USER      = "esp32";
const char* MQTT_PASSWORD  = "esp32123";
const char* MQTT_CLIENT_ID = "esp32-dht-nhom12";

const char* MQTT_TOPIC     = "fire/dht";
const char* MQTT_TOPIC_IR = "fire/ir";
const char* MQTT_TOPIC_RGB_CMD = "fire/rgb/cmd";

// Giá trị cảm biến mới nhất & lệnh màu gần nhất từ Node-RED
float lastTempC = NAN;
float lastHumPct = NAN;
bool hasMqttRgbCmd = false;
int mqttRgbR = 0, mqttRgbG = 0, mqttRgbB = 0;

int rgbR = 0, rgbG = 0, rgbB = 0;
const int PIN_RED   = 25;
const int PIN_GREEN = 26;
const int PIN_BLUE  = 27;

const int PWM_FREQ = 5000;  // 5 kHz chống nhấp nháy
const int PWM_RES  = 8;     // Độ phân giải 8-bit (0 - 255)


// Thay dòng bên trong bằng toàn bộ nội dung file emqxsl-ca.crt,
// gồm cả -----BEGIN CERTIFICATE----- và -----END CERTIFICATE-----.
const char ROOT_CA[] = R"PEM(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)PEM";

const unsigned long SEND_INTERVAL_MS = 5000;
const unsigned long MQTT_RETRY_MS = 5000;

DHT dht(DHT_PIN, DHT_TYPE);
WiFiManager wm;
WiFiClientSecure tls;
PubSubClient mqtt(tls);

unsigned long lastRead = 0;
unsigned long lastConnect = 0;
bool wifiWasConnected = false;

int extractJsonInt(const String& json, const char* key) {
  String pattern = String("\"") + key + "\":";
  int idx = json.indexOf(pattern);
  if (idx < 0) return 0;
  return constrain(json.substring(idx + pattern.length()).toInt(), 0, 255);
}

void setRgbColor(uint8_t red, uint8_t green, uint8_t blue) {
  // Nén Gamma 2.0 giúp màu pha trung gian đậm và ít bị bạc trắng trên LED RGB
  red   = (uint16_t)red   * red   / 255;
  green = (uint16_t)green * green / 255;
  blue  = (uint16_t)blue  * blue  / 255;

  // LED Âm chung (Common Cathode): 0 = tắt, 255 = sáng nhất
  // (Nếu LED của bạn là Dương chung thì đổi thành 255 - red, 255 - green, 255 - blue)
  #if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(PIN_RED, red);
    ledcWrite(PIN_GREEN, green);
    ledcWrite(PIN_BLUE, blue);
  #else
    ledcWrite(0, red);
    ledcWrite(1, green);
    ledcWrite(2, blue);
  #endif
}

void applyLocalRiskLed() {
  // Ưu tiên tuyệt đối: IR phát hiện lửa -> ép sang Đỏ NGAY LẬP TỨC (không chờ MQTT)
  if (irState == 1) {
    setRgbColor(255, 0, 0);
    return;
  }

  // Nếu có MQTT và đã nhận lệnh từ Node-RED -> chạy đúng màu Node-RED gửi xuống
  if (mqtt.connected() && hasMqttRgbCmd) {
    setRgbColor(mqttRgbR, mqttRgbG, mqttRgbB);
    return;
  }

  // Dự phòng cục bộ khi mất Wi-Fi / MQTT
  bool isWarning = (!isnan(lastTempC) && lastTempC >= 35.0) ||
                   (!isnan(lastTempC) && !isnan(lastHumPct) && lastTempC >= 32.0 && lastHumPct <= 45.0);
  if (isWarning) {
    setRgbColor(255, 200, 0);  // Vàng: Chú ý
  } else {
    setRgbColor(0, 255, 0);    // Xanh lá: An toàn
  }
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String message;
  message.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.printf("[MQTT IN] %s -> %s\n", topic, message.c_str());

  if (String(topic) == MQTT_TOPIC_RGB_CMD) {
    rgbR = extractJsonInt(message, "r");
    rgbG = extractJsonInt(message, "g");
    rgbB = extractJsonInt(message, "b");
    mqttRgbR = rgbR;
    mqttRgbG = rgbG;
    mqttRgbB = rgbB;
    hasMqttRgbCmd = true;
    Serial.printf("[RGB] Da nhan mau: R=%d, G=%d, B=%d\n", rgbR, rgbG, rgbB);
    applyLocalRiskLed();
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(IR_PIN, INPUT);
  irLastRaw = digitalRead(IR_PIN);
  irState = (irLastRaw == LOW) ? 1 : 0;

  tls.setCACert(ROOT_CA);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);

  mqtt.setCallback(onMqttMessage);

  WiFi.mode(WIFI_STA);
  
  WiFi.setAutoReconnect(true);

  // Thử Wi-Fi đã lưu. Nếu không vào được, mở trang cấu hình.
  wm.setConnectTimeout(10);
  wm.setConfigPortalBlocking(false);
  Serial.println("Dang thu Wi-Fi da luu...");
  //wm.resetSettings();  // Chỉ bật dòng này để xóa Wi-Fi đã lưu
  wm.autoConnect(SETUP_AP_NAME, SETUP_AP_PASSWORD);

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Dung dien thoai ket noi FireAlarm-Setup.");
    Serial.println("Mo http://192.168.4.1 de chon Wi-Fi.");
  }

    #if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(PIN_RED, PWM_FREQ, PWM_RES);
    ledcAttach(PIN_GREEN, PWM_FREQ, PWM_RES);
    ledcAttach(PIN_BLUE, PWM_FREQ, PWM_RES);
  #else
    ledcSetup(0, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_RED, 0);
    ledcSetup(1, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_GREEN, 1);
    ledcSetup(2, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_BLUE, 2);
  #endif
    applyLocalRiskLed();
}

void readIrSensor(unsigned long now) {
  int raw = digitalRead(IR_PIN);

  if (raw != irLastRaw) {
    irLastChangeMs = now;
    irLastRaw = raw;
  }

  if (now - irLastChangeMs >= IR_DEBOUNCE_MS) {
    int stableState = (raw == LOW) ? 1 : 0;
    if (stableState != irState) {
      irState = stableState;
      irStateChanged = true;

      if (irState == 1) {
        Serial.println("[IR] CANH BAO: Phat hien ngon lua! (ir_state = 1)");
      } else {
        Serial.println("[IR] An toan: Khong con lua (ir_state = 0)");
      }
    }
  }
}

void publishIrState(int state) {
  char payload[32];
  snprintf(payload, sizeof(payload), "{\"ir_state\":%d}", state);

  Serial.print("[IR] Payload: ");
  Serial.println(payload);

  if (!mqtt.connected()) {
    Serial.println("[IR] Chua gui duoc vi MQTT chua ket noi.");
  } else if (mqtt.publish(MQTT_TOPIC_IR, payload, true)) {
    Serial.printf("[IR] Da gui len %s\n", MQTT_TOPIC_IR);
  } else {
    Serial.println("[IR] Gui MQTT that bai.");
  }
}

void loop() {
  // Phục vụ trang cấu hình cả khi chưa đến lúc đọc DHT.
  wm.process();

  unsigned long now = millis();
  bool wifiConnected = (WiFi.status() == WL_CONNECTED);

  if (wifiConnected && !wifiWasConnected) {
    Serial.print("Da vao Wi-Fi: ");
    Serial.println(WiFi.SSID());
    Serial.print("IP cua ESP32: ");
    Serial.println(WiFi.localIP());

    // Bắt đầu đồng bộ giờ sau khi ESP32 đã vào được mạng.
    configTime(0, 0, "pool.ntp.org", "time.google.com");
  } else if (!wifiConnected && wifiWasConnected) {
    Serial.println("Mat ket noi Wi-Fi.");
  }
  wifiWasConnected = wifiConnected;

  if (wifiConnected && !mqtt.connected() &&
      now - lastConnect >= MQTT_RETRY_MS) {
    lastConnect = now;

    if (time(nullptr) < 1700000000) {
      Serial.println("Wi-Fi OK. Dang cho dong bo gio de ket noi TLS...");
    } else if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("Da ket noi EMQX.");
      publishIrState(irState);
      mqtt.subscribe(MQTT_TOPIC_RGB_CMD);
      Serial.printf("Da subscribe %s\n", MQTT_TOPIC_RGB_CMD);
    } else {
      Serial.printf("Loi ket noi MQTT: %d\n", mqtt.state());
    }
  }

  if (mqtt.connected()) {
    mqtt.loop();
  }

  readIrSensor(now);

  if (irStateChanged) {
    irStateChanged = false;

    applyLocalRiskLed();
    publishIrState(irState);
  }

  if (now - lastRead < SEND_INTERVAL_MS) return;
  lastRead = now;

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Loi doc DHT. Kiem tra loai cam bien va day DATA.");
    return;

  }
  lastTempC = temperature;
  lastHumPct = humidity;
  applyLocalRiskLed();

  char payload[80];
  snprintf(payload, sizeof(payload),
           "{\"temperature_c\":%.1f,\"humidity_pct\":%.1f}",
           temperature, humidity);

  Serial.println(payload);

  if (!mqtt.connected()) {
    Serial.println("Chua gui ban tin vi MQTT chua ket noi.");
  } else if (mqtt.publish(MQTT_TOPIC, payload)) {
    Serial.printf("Da gui len %s\n", MQTT_TOPIC);
  } else {
    Serial.println("Gui MQTT that bai.");
  }
}