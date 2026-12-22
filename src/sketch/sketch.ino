#include <DHT.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <time.h>

#define DHT_PIN  32
#define DHT_TYPE DHT22
#define IR_PIN 35  // Cảm biến lửa LM393 chân D0 (Active LOW)
#define BUTTON_PIN 13  // Nút nhấn cục bộ (Pull-down: nhấn = HIGH; đổi từ G25 vì G25-27 đã dùng cho LED RGB)
#define BUZZER_PIN 14  // Còi Active Buzzer (đổi từ G26 vì G25-27 đã dùng cho LED RGB)
#define RELAY_PIN  33  // Module Relay 5V minh họa phun nước (Active HIGH: HIGH = bật, LOW = tắt)
#define MQ2_PIN    34  // Cảm biến khói/gas MQ-2 chân AO qua cầu phân áp 1k-1k (ADC1)

// Khai báo cho LM393 
const unsigned long IR_DEBOUNCE_MS = 200;

int irLastRaw = HIGH;              // Mức đọc thô lần trước
int irState = 0;                   // Trạng thái đã lọc: 1 = có lửa, 0 = bình thường
unsigned long irLastChangeMs = 0;  // Mốc thời gian tín hiệu bắt đầu đổi
bool irStateChanged = false;       // Cờ báo trạng thái vừa thay đổi (dùng cho Mũi tên 2)

// Khai báo cho nút nhấn cục bộ, ngưỡng cảm biến mặc định & còi (Chức năng 4)
const unsigned long BUTTON_DEBOUNCE_MS = 50;
float tempWarnC     = 35.0;  // Ngưỡng nhiệt độ Chú ý (°C) — đồng bộ từ Settings
float tempAlarmC    = 45.0;  // Ngưỡng nhiệt độ Báo động (°C) — đồng bộ từ Settings
float tempDryWarnC  = 33.0;  // Ngưỡng khô nóng: nhiệt độ (°C) — đồng bộ từ Settings
float humDryWarnPct = 45.0;  // Ngưỡng khô nóng: độ ẩm (%) — đồng bộ từ Settings
const float TEMP_HYST_C = 1.5;   // Vùng trễ nhiệt độ (°C) chống rung ngưỡng
const int BUZZER_ON  = HIGH;          // Active Buzzer: HIGH = kêu, LOW = tắt (đảo nếu module kích mức thấp)
const int BUZZER_OFF = LOW;

int btnLastRaw = LOW;                 // Mức đọc thô lần trước của nút nhấn
int btnStableState = LOW;             // Trạng thái ổn định sau chống dội (LOW = nhả, HIGH = nhấn)
unsigned long btnLastChangeMs = 0;    // Mốc thời gian tín hiệu nút bắt đầu đổi
bool buttonPressed = false;           // Cờ báo sự kiện vừa nhấn nút (cạnh lên LOW -> HIGH)
bool lastSensorAlarm = false;         // Trạng thái quá ngưỡng gần nhất để bắt sự kiện chuyển đổi
bool buzzerState = false;             // Trạng thái hiện tại của còi: true = bật, false = tắt
bool mq2AlarmLatched = false;         // Latch chống rung cho báo động MQ-2
bool tempAlarmLatched = false;        // Latch chống rung cho báo động nhiệt độ
bool smolderingAlarmLatched = false;  // Latch chống rung cho báo động âm ỉ (khói nhẹ + nhiệt tăng)

// Khai báo cho cảm biến khói/gas MQ-2 (cầu phân áp 1k-1k, dải ADC ~0 - 3100)
int mq2WarnAdc  = 900;   // Ngưỡng cảnh báo nhẹ — đồng bộ từ Settings
int mq2AlarmAdc = 1650;  // Ngưỡng nguy hiểm — đồng bộ từ Settings
const int MQ2_HYST_ADC = 100;  // Vùng trễ MQ-2 (ADC) chống rung ngưỡng
const int MQ2_SAMPLES   = 10;    // Số mẫu lấy trung bình lọc nhiễu ADC
int lastMq2Adc = 0;              // Giá trị ADC trung bình gần nhất của MQ-2

// Khai báo cho Relay minh họa phun nước (Chức năng 2)
const int RELAY_ON  = HIGH;           // Relay Active HIGH
const int RELAY_OFF = LOW;
bool relayState = false;              // Trạng thái thực tế của Relay: true = đang bật, false = tắt
bool relayStateChanged = false;       // Cờ báo cần publish phản hồi trạng thái Relay lên MQTT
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
const char* MQTT_TOPIC_MQ2 = "fire/mq2";
const char* MQTT_TOPIC_IR = "fire/ir";
const char* MQTT_TOPIC_RGB_CMD = "fire/rgb/cmd";
const char* MQTT_TOPIC_RELAY_CMD   = "fire/relay/cmd";
const char* MQTT_TOPIC_RELAY_STATE = "fire/relay/state";
const char* MQTT_TOPIC_THRESHOLDS_CMD = "fire/thresholds/cmd";

// Giá trị cảm biến mới nhất & lệnh màu gần nhất từ Node-RED
float lastTempC = NAN;
float lastHumPct = NAN;
bool hasMqttRgbCmd = false;
int mqttRgbR = 0, mqttRgbG = 0, mqttRgbB = 0;
int alarmRgbR = 255, alarmRgbG = 0, alarmRgbB = 0;  // Màu báo động đồng bộ từ Settings (mặc định Đỏ)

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

bool extractJsonFloat(const String& json, const char* key, float& outVal) {
  String pattern = String("\"") + key + "\":";
  int idx = json.indexOf(pattern);
  if (idx < 0) return false;
  int start = idx + pattern.length();
  while (start < (int)json.length() && (json[start] == ' ' || json[start] == '\t')) start++;
  if (start >= (int)json.length()) return false;
  char c = json[start];
  if (!((c >= '0' && c <= '9') || c == '-' || c == '.')) return false;
  outVal = json.substring(start).toFloat();
  return true;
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

bool isSensorOverThreshold();

void applyLocalRiskLed() {
  // Tầng 1 (Ưu tiên tuyệt đối): Báo động từ cảm biến hoặc còi/nút nhấn thủ công -> bật màu Báo động (đồng bộ từ Settings) NGAY LẬP TỨC
  if (isSensorOverThreshold() || buzzerState) {
    setRgbColor(alarmRgbR, alarmRgbG, alarmRgbB);
    return;
  }

  // Tầng 2/3: Nếu có MQTT và đã nhận lệnh từ Node-RED -> chạy đúng màu Node-RED gửi xuống
  if (mqtt.connected() && hasMqttRgbCmd) {
    setRgbColor(mqttRgbR, mqttRgbG, mqttRgbB);
    return;
  }

  // Dự phòng cục bộ khi mất Wi-Fi / MQTT
  bool isWarning = (!isnan(lastTempC) && lastTempC >= tempWarnC) ||
                   (!isnan(lastTempC) && !isnan(lastHumPct) && lastTempC >= tempDryWarnC && lastHumPct <= humDryWarnPct) ||
                   (lastMq2Adc >= mq2WarnAdc);
  if (isWarning) {
    setRgbColor(255, 200, 0);  // Vàng: Chú ý
  } else {
    setRgbColor(0, 255, 0);    // Xanh lá: An toàn
  }
}

void setRelayState(bool state) {
  relayState = state;
  digitalWrite(RELAY_PIN, relayState ? RELAY_ON : RELAY_OFF);
  relayStateChanged = true;
  Serial.printf("[RELAY] Da %s relay (G%d = %s)\n",
                relayState ? "BAT" : "TAT",
                RELAY_PIN,
                (relayState ? RELAY_ON : RELAY_OFF) == HIGH ? "HIGH" : "LOW");
}

void publishRelayState(bool state) {
  char payload[40];
  snprintf(payload, sizeof(payload), "{\"fire_spray_state\":%d}", state ? 1 : 0);

  Serial.print("[RELAY] Feedback payload: ");
  Serial.println(payload);

  if (!mqtt.connected()) {
    Serial.println("[RELAY] Chua gui phan hoi duoc vi MQTT chua ket noi.");
  } else if (mqtt.publish(MQTT_TOPIC_RELAY_STATE, payload, true)) {
    Serial.printf("[RELAY] Da gui trang thai len %s\n", MQTT_TOPIC_RELAY_STATE);
  } else {
    Serial.println("[RELAY] Gui phan hoi MQTT that bai.");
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
    if (message.indexOf("\"alarm_r\"") >= 0) {
      alarmRgbR = extractJsonInt(message, "alarm_r");
      alarmRgbG = extractJsonInt(message, "alarm_g");
      alarmRgbB = extractJsonInt(message, "alarm_b");
    }
    hasMqttRgbCmd = true;
    Serial.printf("[RGB] Da nhan mau: R=%d, G=%d, B=%d | Alarm=(%d,%d,%d)\n",
                  rgbR, rgbG, rgbB, alarmRgbR, alarmRgbG, alarmRgbB);
    applyLocalRiskLed();
  } else if (String(topic) == MQTT_TOPIC_RELAY_CMD) {
    bool newState = false;
    if (message.indexOf("\"state\"") >= 0) {
      newState = (extractJsonInt(message, "state") == 1) || (message.indexOf("true") >= 0);
    } else {
      String trimmed = message;
      trimmed.trim();
      trimmed.toUpperCase();
      newState = (trimmed == "1" || trimmed == "ON" || trimmed == "TRUE");
    }
    setRelayState(newState);
  } else if (String(topic) == MQTT_TOPIC_THRESHOLDS_CMD) {
    float v = 0;
    float newTempWarn = tempWarnC;
    float newTempAlarm = tempAlarmC;
    float newTempDry = tempDryWarnC;
    float newHumDry = humDryWarnPct;
    int newMq2Warn = mq2WarnAdc;
    int newMq2Alarm = mq2AlarmAdc;

    if (extractJsonFloat(message, "temp_warning", v) && v >= 0.0 && v <= 100.0) newTempWarn = v;
    if (extractJsonFloat(message, "temp_alarm", v) && v >= 0.0 && v <= 100.0) newTempAlarm = v;
    if (extractJsonFloat(message, "temp_dry_warning", v) && v >= 0.0 && v <= 100.0) newTempDry = v;
    if (extractJsonFloat(message, "hum_dry_warning", v) && v >= 0.0 && v <= 100.0) newHumDry = v;
    if (extractJsonFloat(message, "mq2_warning", v) && v >= 0.0 && v <= 4095.0) newMq2Warn = (int)v;
    if (extractJsonFloat(message, "mq2_alarm", v) && v >= 0.0 && v <= 4095.0) newMq2Alarm = (int)v;

    if (newTempAlarm >= newTempWarn && newMq2Alarm >= newMq2Warn) {
      tempWarnC = newTempWarn;
      tempAlarmC = newTempAlarm;
      tempDryWarnC = newTempDry;
      humDryWarnPct = newHumDry;
      mq2WarnAdc = newMq2Warn;
      mq2AlarmAdc = newMq2Alarm;
      Serial.printf("[CFG] Dong bo nguong: T=%.1f/%.1f C, Dry=%.1f C/%.1f%%, MQ2=%d/%d\n",
                    tempWarnC, tempAlarmC, tempDryWarnC, humDryWarnPct, mq2WarnAdc, mq2AlarmAdc);
      applyLocalRiskLed();
    } else {
      Serial.println("[CFG] Bo qua nguong khong hop le (alarm < warning).");
    }
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(IR_PIN, INPUT);
  irLastRaw = digitalRead(IR_PIN);
  irState = (irLastRaw == LOW) ? 1 : 0;

  pinMode(BUTTON_PIN, INPUT_PULLDOWN);
  btnLastRaw = digitalRead(BUTTON_PIN);
  btnStableState = btnLastRaw;

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_OFF);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  lastMq2Adc = analogRead(MQ2_PIN);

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

int readMq2Adc() {
  long sum = 0;
  for (int i = 0; i < MQ2_SAMPLES; i++) {
    sum += analogRead(MQ2_PIN);
  }
  return (int)(sum / MQ2_SAMPLES);
}

void publishMq2Value(int adcValue) {
  char payload[32];
  snprintf(payload, sizeof(payload), "{\"mq2\":%d}", adcValue);

  Serial.print("[MQ2] Payload: ");
  Serial.println(payload);

  if (!mqtt.connected()) {
    Serial.println("[MQ2] Chua gui duoc vi MQTT chua ket noi.");
  } else if (mqtt.publish(MQTT_TOPIC_MQ2, payload)) {
    Serial.printf("[MQ2] Da gui len %s\n", MQTT_TOPIC_MQ2);
  } else {
    Serial.println("[MQ2] Gui MQTT that bai.");
  }
}

void readButton(unsigned long now) {
  int raw = digitalRead(BUTTON_PIN);

  if (raw != btnLastRaw) {
    btnLastChangeMs = now;
    btnLastRaw = raw;
  }

  if (now - btnLastChangeMs >= BUTTON_DEBOUNCE_MS && raw != btnStableState) {
    btnStableState = raw;
    if (btnStableState == HIGH) {
      buttonPressed = true;
      Serial.printf("[BTN] Da nhan nut! (G%d: LOW -> HIGH)\n", BUTTON_PIN);
    }
  }
}

void refreshSensorAlarmLatches() {
  if (mq2AlarmLatched) {
    if (lastMq2Adc <= mq2AlarmAdc - MQ2_HYST_ADC) mq2AlarmLatched = false;
  } else if (lastMq2Adc >= mq2AlarmAdc) {
    mq2AlarmLatched = true;
  }

  if (isnan(lastTempC)) {
    tempAlarmLatched = false;
    smolderingAlarmLatched = false;
  } else {
    if (tempAlarmLatched) {
      if (lastTempC <= tempAlarmC - TEMP_HYST_C) tempAlarmLatched = false;
    } else if (lastTempC >= tempAlarmC) {
      tempAlarmLatched = true;
    }

    if (smolderingAlarmLatched) {
      if (lastMq2Adc <= mq2WarnAdc - MQ2_HYST_ADC || lastTempC <= tempWarnC - TEMP_HYST_C) {
        smolderingAlarmLatched = false;
      }
    } else if (lastMq2Adc >= mq2WarnAdc && lastTempC >= tempWarnC) {
      smolderingAlarmLatched = true;
    }
  }
}

bool isSensorOverThreshold() {
  return (irState == 1) || mq2AlarmLatched || tempAlarmLatched || smolderingAlarmLatched;
}

void updateBuzzer() {
  refreshSensorAlarmLatches();
  bool sensorAlarm = isSensorOverThreshold();
  bool changed = false;

  // 1. Tự động theo cảm biến (bắt cạnh chuyển đổi để không ghi đè nút toggle)
  if (sensorAlarm && !lastSensorAlarm) {
    buzzerState = true;
    changed = true;
    Serial.println("[BUZZER] Cam bien QUA NGUONG -> TU DONG BAT");
  } else if (!sensorAlarm && lastSensorAlarm) {
    buzzerState = false;
    changed = true;
    Serial.println("[BUZZER] Cam bien AN TOAN tro lai -> TU DONG TAT");
  }
  lastSensorAlarm = sensorAlarm;

  // 2. Nút nhấn toggle (bật/tắt bất kể đang quá ngưỡng hay bình thường)
  if (buttonPressed) {
    buttonPressed = false;
    buzzerState = !buzzerState;
    changed = true;
    Serial.printf("[BUZZER] Nut nhan toggle -> %s\n", buzzerState ? "BAT" : "TAT");
  }

  // 3. Xuất tín hiệu ra chân Buzzer và đồng bộ LED RGB ngay lập tức
  if (changed) {
    digitalWrite(BUZZER_PIN, buzzerState ? BUZZER_ON : BUZZER_OFF);
    applyLocalRiskLed();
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
      publishRelayState(relayState);
      publishMq2Value(lastMq2Adc);
      mqtt.subscribe(MQTT_TOPIC_RGB_CMD);
      Serial.printf("Da subscribe %s\n", MQTT_TOPIC_RGB_CMD);
      mqtt.subscribe(MQTT_TOPIC_RELAY_CMD);
      Serial.printf("Da subscribe %s\n", MQTT_TOPIC_RELAY_CMD);
      mqtt.subscribe(MQTT_TOPIC_THRESHOLDS_CMD);
      Serial.printf("Da subscribe %s\n", MQTT_TOPIC_THRESHOLDS_CMD);
    } else {
      Serial.printf("Loi ket noi MQTT: %d\n", mqtt.state());
    }
  }

  if (mqtt.connected()) {
    mqtt.loop();
  }

  readIrSensor(now);
  readButton(now);
  updateBuzzer();

  if (irStateChanged) {
    irStateChanged = false;

    applyLocalRiskLed();
    publishIrState(irState);
  }

  if (relayStateChanged) {
    relayStateChanged = false;
    publishRelayState(relayState);
  }

  if (now - lastRead < SEND_INTERVAL_MS) return;
  lastRead = now;

  // Đọc và gửi MQ-2 độc lập để lỗi DHT không làm gián đoạn MQ-2
  lastMq2Adc = readMq2Adc();
  publishMq2Value(lastMq2Adc);

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Loi doc DHT. Kiem tra loai cam bien va day DATA.");
    applyLocalRiskLed();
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