/*
  Intelligent Traffic Management - ESP32 Controller
  ---------------------------------------------------
  - يقرأ 4 سنسورات IR (شمال، شرق، جنوب، غرب) ويعد السيارات
  - يتحكم في 4 إشارات مرور (12 LED)
  - يوزع وقت الأخضر ديناميكيًا حسب الزحمة (Dynamic timing)
  - يبعت بيانات JSON للسيرفر (API) كل فترة عبر HTTP POST
*/

#include <WiFi.h>
#include <HTTPClient.h>

// ---------------- إعدادات الشبكة ----------------
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL    = "http://16.170.255.195:5000/api/traffic-data";

// ---------------- تعريف الاتجاهات ----------------
enum Direction { NORTH = 0, EAST = 1, SOUTH = 2, WEST = 3 };
const char* directionNames[4] = {"north", "east", "south", "west"};

// ---------------- تعريف الأطراف (GPIO Pins) ----------------
// ترتيب: {أحمر, أصفر, أخضر, IR sensor}
int pins[4][4] = {
  {32, 33, 25, 34},  // North (left side of board)
  {23, 22, 21, 19},  // East  (right side)
  {17, 16, 4,  18},  // South (right side)
  {26, 27, 14, 35}   // West  (left side)
};

// ---------------- متغيرات العد ----------------
int carCount[4]        = {0, 0, 0, 0};      // عدد السيارات المتراكم لكل اتجاه
bool lastSensorState[4] = {HIGH, HIGH, HIGH, HIGH};
unsigned long lastDetectionTime[4] = {0, 0, 0, 0};
const unsigned long DEBOUNCE_DELAY = 100; // مللي ثانية

// ---------------- إعدادات التوقيت ----------------
const unsigned long MIN_GREEN_TIME = 8000;   // أقل وقت أخضر (مللي ثانية)
const unsigned long MAX_GREEN_TIME = 25000;  // أقصى وقت أخضر
const unsigned long YELLOW_TIME    = 2000;
const unsigned long SEND_INTERVAL  = 15000;  // إرسال البيانات كل 15 ثانية

int currentGreen = NORTH;
unsigned long lastSendTime = 0;

// ==================================================
void setup() {
  Serial.begin(115200);

  // تجهيز كل الأطراف
  for (int d = 0; d < 4; d++) {
    pinMode(pins[d][0], OUTPUT); // أحمر
    pinMode(pins[d][1], OUTPUT); // أصفر
    pinMode(pins[d][2], OUTPUT); // أخضر
    pinMode(pins[d][3], INPUT);  // IR sensor
    digitalWrite(pins[d][0], HIGH); // ابدأ الكل أحمر
  }

  connectWiFi();
}

// ==================================================
void loop() {
  readAllSensors();
  runTrafficCycle();
  sendDataIfDue();
}

// ---------------- الاتصال بالواي فاي ----------------
void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("جاري الاتصال بالواي فاي");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nتم الاتصال! IP: " + WiFi.localIP().toString());
}

// ---------------- قراءة السنسورات وعد السيارات ----------------
void readAllSensors() {
  for (int d = 0; d < 4; d++) {
    bool currentState = digitalRead(pins[d][3]);

    // السيارة خلصت عبور (الشعاع رجع HIGH بعد ما كان LOW)
    if (currentState == HIGH && lastSensorState[d] == LOW) {
      if (millis() - lastDetectionTime[d] > DEBOUNCE_DELAY) {
        carCount[d]++;
        Serial.println(String(directionNames[d]) + " -> عدد السيارات: " + String(carCount[d]));
        lastDetectionTime[d] = millis();
      }
    }
    lastSensorState[d] = currentState;
  }
}

// ---------------- منطق تشغيل الإشارات (Round-robin + Dynamic timing) ----------------
void runTrafficCycle() {
  static unsigned long phaseStart = millis();
  static bool inYellow = false;

  unsigned long greenDuration = calculateGreenDuration(currentGreen);

  // اضبط كل الإشارات: أحمر للجميع ما عدا الاتجاه الحالي
  for (int d = 0; d < 4; d++) {
    if (d == currentGreen) {
      digitalWrite(pins[d][0], LOW);               // أحمر مطفي
      digitalWrite(pins[d][1], inYellow ? HIGH : LOW); // أصفر لو في مرحلة التحويل
      digitalWrite(pins[d][2], inYellow ? LOW : HIGH); // أخضر
    } else {
      digitalWrite(pins[d][0], HIGH); // أحمر
      digitalWrite(pins[d][1], LOW);
      digitalWrite(pins[d][2], LOW);
    }
  }

  unsigned long elapsed = millis() - phaseStart;

  if (!inYellow && elapsed >= greenDuration) {
    inYellow = true;
    phaseStart = millis();
  } else if (inYellow && elapsed >= YELLOW_TIME) {
    // انتقل للاتجاه التالي وصفّر عداده
    carCount[currentGreen] = 0;
    currentGreen = (currentGreen + 1) % 4;
    inYellow = false;
    phaseStart = millis();
  }
}

// ---------------- حساب مدة الأخضر بناءً على عدد السيارات ----------------
unsigned long calculateGreenDuration(int direction) {
  int count = carCount[direction];
  // كل سيارة تضيف ثانيتين لوقت الأخضر، محصور بين الحد الأدنى والأقصى
  unsigned long duration = MIN_GREEN_TIME + (count * 2000);
  if (duration > MAX_GREEN_TIME) duration = MAX_GREEN_TIME;
  return duration;
}

// ---------------- إرسال البيانات للسيرفر ----------------
void sendDataIfDue() {
  if (millis() - lastSendTime < SEND_INTERVAL) return;
  lastSendTime = millis();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("الواي فاي مش متصل، جاري إعادة المحاولة...");
    connectWiFi();
    return;
  }

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");

  String payload = "{";
  for (int d = 0; d < 4; d++) {
    payload += "\"" + String(directionNames[d]) + "\":" + String(carCount[d]);
    if (d < 3) payload += ",";
  }
  payload += "}";

  int httpCode = http.POST(payload);
  Serial.println("تم الإرسال - كود الاستجابة: " + String(httpCode));
  http.end();
}
