#ifndef CONFIG_H
#define CONFIG_H

// ===== CẤU HÌNH WIFI =====
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

// ===== CẤU HÌNH SERVER =====
#define SERVER_URL      "http://tranhungdaocfs.site"
#define AUTH_TOKEN       "YOUR_DEVICE_TOKEN"

// ===== CHÂN GPIO =====
#define DHTPIN          18      // DHT11 data pin
#define DHTTYPE         DHT11   // Loại cảm biến DHT
#define MQ2_AO_PIN      34      // MQ2 Analog Output (qua chia áp)
#define MQ2_DO_PIN      27      // MQ2 Digital Output (qua chia áp)

// ===== NGƯỠNG PHÁT HIỆN KHÓI =====
#define SMOKE_THRESHOLD 1000    // Ngưỡng analog (0-4095), tùy chỉnh sau khi test
#define SEND_INTERVAL   5000    // Gửi dữ liệu mỗi 5 giây (ms)

// ===== LED =====
#define LED_PIN         2       // LED onboard ESP32

#endif
