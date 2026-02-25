/*
 * HỆ THỐNG PHÁT HIỆN HÚT THUỐC TRONG TRƯỜNG HỌC
 * ESP32 + DHT11 + MQ2
 * 
 * Đọc dữ liệu cảm biến → Gửi HTTP POST lên server
 * Xác thực bằng token
 */

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include "config.h"

// ===== KHỞI TẠO CẢM BIẾN =====
DHT dht(DHTPIN, DHTTYPE);

// ===== BIẾN TOÀN CỤC =====
unsigned long lastSendTime = 0;
bool isAuthenticated = false;
bool smokeDetectedPrev = false;

// ===== KẾT NỐI WIFI =====
void connectWiFi() {
  Serial.print("🔌 Đang kết nối WiFi: ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
    // Nhấp nháy LED khi đang kết nối
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("✅ Đã kết nối! IP: ");
    Serial.println(WiFi.localIP());
    digitalWrite(LED_PIN, HIGH);
  } else {
    Serial.println();
    Serial.println("❌ Không thể kết nối WiFi!");
    digitalWrite(LED_PIN, LOW);
  }
}

// ===== XÁC THỰC VỚI SERVER =====
bool authenticateWithServer() {
  if (WiFi.status() != WL_CONNECTED) return false;
  
  HTTPClient http;
  String url = String(SERVER_URL) + "/api/auth";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  JsonDocument doc;
  doc["token"] = AUTH_TOKEN;
  
  String payload;
  serializeJson(doc, payload);
  
  Serial.print("🔑 Đang xác thực với server... ");
  int httpCode = http.POST(payload);
  
  if (httpCode == 200) {
    Serial.println("✅ Xác thực thành công!");
    http.end();
    return true;
  } else {
    Serial.print("❌ Lỗi xác thực: ");
    Serial.println(httpCode);
    
    String response = http.getString();
    Serial.println(response);
    http.end();
    return false;
  }
}

// ===== GỬI DỮ LIỆU CẢM BIẾN =====
void sendSensorData(float temperature, float humidity, int smokeLevel, bool smokeDetected) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ Mất kết nối WiFi, thử kết nối lại...");
    connectWiFi();
    return;
  }
  
  HTTPClient http;
  String url = String(SERVER_URL) + "/api/data";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", "Bearer " + String(AUTH_TOKEN));
  
  JsonDocument doc;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["smoke_level"] = smokeLevel;
  doc["smoke_detected"] = smokeDetected;
  
  String payload;
  serializeJson(doc, payload);
  
  int httpCode = http.POST(payload);
  
  if (httpCode == 200 || httpCode == 201) {
    Serial.println("📤 Đã gửi dữ liệu thành công");
  } else {
    Serial.print("❌ Lỗi gửi dữ liệu: ");
    Serial.println(httpCode);
    
    // Nếu lỗi 401, thử xác thực lại
    if (httpCode == 401) {
      Serial.println("🔄 Token hết hạn, thử xác thực lại...");
      isAuthenticated = authenticateWithServer();
    }
  }
  
  http.end();
}

// ===== ĐỌC CẢM BIẾN =====
void readAndSendSensors() {
  // Đọc DHT11
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  // Đọc MQ2
  int smokeLevel = analogRead(MQ2_AO_PIN);     // 0 - 4095
  bool smokeDetected = !digitalRead(MQ2_DO_PIN); // DO thường là LOW khi có khói
  
  // Kiểm tra lỗi đọc DHT
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("⚠️ Lỗi đọc DHT11!");
    humidity = -1;
    temperature = -1;
  }
  
  // Kiểm tra ngưỡng khói từ analog
  if (smokeLevel > SMOKE_THRESHOLD) {
    smokeDetected = true;
  }
  
  // In ra Serial Monitor
  Serial.println("──────────────────────────");
  Serial.print("🌡️ Nhiệt độ: ");
  Serial.print(temperature);
  Serial.println(" °C");
  
  Serial.print("💧 Độ ẩm: ");
  Serial.print(humidity);
  Serial.println(" %");
  
  Serial.print("💨 Mức khói (analog): ");
  Serial.print(smokeLevel);
  Serial.print(" / 4095");
  Serial.println(smokeLevel > SMOKE_THRESHOLD ? " ⚠️ VƯỢT NGƯỠNG!" : " ✅ Bình thường");
  
  Serial.print("🚨 Phát hiện khói (digital): ");
  Serial.println(smokeDetected ? "CÓ ⚠️" : "KHÔNG ✅");
  
  // Cảnh báo LED khi có khói
  if (smokeDetected) {
    // Nhấp nháy LED nhanh khi có khói
    for (int i = 0; i < 5; i++) {
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
    }
  }
  
  // Gửi dữ liệu lên server
  sendSensorData(temperature, humidity, smokeLevel, smokeDetected);
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println();
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║  HỆ THỐNG PHÁT HIỆN HÚT THUỐC      ║");
  Serial.println("║  ESP32 + DHT11 + MQ2                 ║");
  Serial.println("╚══════════════════════════════════════╝");
  Serial.println();
  
  // Cấu hình chân
  pinMode(LED_PIN, OUTPUT);
  pinMode(MQ2_DO_PIN, INPUT);
  
  // Khởi động DHT
  dht.begin();
  Serial.println("✅ DHT11 đã khởi động (GPIO" + String(DHTPIN) + ")");
  
  // Khởi động MQ2
  Serial.println("✅ MQ2 AO đã khởi động (GPIO" + String(MQ2_AO_PIN) + ")");
  Serial.println("✅ MQ2 DO đã khởi động (GPIO" + String(MQ2_DO_PIN) + ")");
  
  // Đợi MQ2 khởi động (cần khoảng 20 giây để ổn định)
  Serial.println("⏳ Đợi MQ2 khởi động (20 giây)...");
  for (int i = 20; i > 0; i--) {
    Serial.print(i);
    Serial.print("... ");
    delay(1000);
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  }
  Serial.println();
  
  // Kết nối WiFi
  connectWiFi();
  
  // Xác thực với server
  if (WiFi.status() == WL_CONNECTED) {
    isAuthenticated = authenticateWithServer();
  }
}

// ===== LOOP =====
void loop() {
  // Kiểm tra kết nối WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ Mất kết nối WiFi, thử lại...");
    connectWiFi();
    if (WiFi.status() == WL_CONNECTED) {
      isAuthenticated = authenticateWithServer();
    }
    delay(5000);
    return;
  }
  
  // Xác thực lại nếu cần
  if (!isAuthenticated) {
    isAuthenticated = authenticateWithServer();
    if (!isAuthenticated) {
      Serial.println("⚠️ Chưa xác thực, thử lại sau 10 giây...");
      delay(10000);
      return;
    }
  }
  
  // Gửi dữ liệu theo chu kỳ
  unsigned long currentTime = millis();
  if (currentTime - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = currentTime;
    readAndSendSensors();
  }
  
  delay(100);
}
