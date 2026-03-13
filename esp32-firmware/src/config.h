#ifndef CONFIG_H
#define CONFIG_H

// ===== CẤU HÌNH SERVER =====
#define SERVER_URL      "https://stem-production-f633.up.railway.app"

// ===== CẤU HÌNH ACCESS POINT (chế độ cài đặt) =====
#define AP_SSID         "SMOKE_DETECTOR_SETUP"
#define AP_PASSWORD     "12345678"
#define AP_CHANNEL      1

// ===== CHÂN GPIO =====
#define DHTPIN          18      // DHT11 data pin
#define DHTTYPE         DHT11   // Loại cảm biến DHT
#define MQ2_AO_PIN      34      // MQ2 Analog Output
#define MQ2_DO_PIN      27      // MQ2 Digital Output

// ===== NGƯỠNG PHÁT HIỆN KHÓI =====
#define SMOKE_THRESHOLD 1000    // Ngưỡng analog (0-4095)
#define SEND_INTERVAL   5000    // Gửi dữ liệu mỗi 5 giây (ms)

// ===== LED =====
#define LED_PIN         2       // LED onboard ESP32

// ===== NÚT RESET CONFIG =====
#define RESET_BTN_PIN   0       // BOOT button (GPIO0)
#define RESET_HOLD_MS   3000    // Giữ 3 giây để reset config

#endif
