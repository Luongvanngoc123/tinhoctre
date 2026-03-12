# 🛡️ HỆ THỐNG PHÁT HIỆN DẤU HIỆU HÚT THUỐC TRONG TRƯỜNG HỌC

> **Dự án STEM — Lớp 11A10**

## 1. Ý tưởng của sản phẩm

Hiện nay, việc hút thuốc lá trong khuôn viên trường học vẫn còn xảy ra ở một số khu vực như nhà vệ sinh, hành lang, cầu thang… gây ảnh hưởng đến sức khỏe và môi trường học đường. Việc phát hiện chủ yếu dựa vào giáo viên hoặc bảo vệ nên chưa thể giám sát thường xuyên và liên tục.

Xuất phát từ thực tế đó, nhóm chúng em đã xây dựng ý tưởng thiết kế một hệ thống phát hiện khói thuốc tự động sử dụng cảm biến khí và vi điều khiển. Khi nồng độ khói trong không khí vượt ngưỡng cho phép, hệ thống sẽ phát tín hiệu cảnh báo nhằm nhắc nhở và hỗ trợ nhà trường phát hiện kịp thời hành vi hút thuốc.

**Sản phẩm hướng tới mục tiêu:**
- Góp phần xây dựng môi trường học đường không khói thuốc
- Ứng dụng khoa học – công nghệ vào giải quyết vấn đề thực tiễn
- Tạo điều kiện cho học sinh vận dụng kiến thức liên môn STEM vào thực hành

## 2. Quy trình tạo ra sản phẩm

### Bước 1: Nghiên cứu và tìm hiểu kiến thức

Nhóm tìm hiểu nguyên lý hoạt động của các linh kiện điện tử và cảm biến, đặc biệt là:
- Cảm biến khói MQ-2
- Cảm biến nhiệt độ – độ ẩm DHT11
- Vi điều khiển ESP32
- Nguyên lý lập trình và truyền tín hiệu cảnh báo

### Bước 2: Thiết kế mô hình hệ thống

Nhóm xây dựng sơ đồ hoạt động của hệ thống:

```
Cảm biến MQ-2 + DHT11  →  ESP32 (xử lý)  →  Cảnh báo LED + Dashboard Web + Telegram
```

Trong đó:
- Cảm biến MQ-2 phát hiện khói
- Cảm biến DHT11 đo nhiệt độ và độ ẩm môi trường
- ESP32 xử lý dữ liệu và điều khiển cảnh báo

### Bước 3: Lắp ráp phần cứng

#### Sơ đồ nối dây

| Cảm biến | Chân cảm biến | Chân ESP32 |
|---|---|---|
| **DHT11** | VCC (+) | 3.3V |
| | DATA (S) | GPIO18 |
| | GND (-) | GND |
| **MQ-2** | VCC | 5V (VIN) |
| | AO | GPIO34 |
| | DO | GPIO27 |
| | GND | GND |
| **LED** | (có sẵn) | GPIO2 |
| **Nút BOOT** | (có sẵn) | GPIO0 |

### Bước 4: Lập trình hệ thống

Nhóm sử dụng PlatformIO để lập trình ESP32 với các chức năng:
- Đọc dữ liệu từ cảm biến
- Xử lý bằng **4 thuật toán thông minh**
- Gửi dữ liệu lên server qua WiFi
- Kích hoạt cảnh báo khi phát hiện khói

#### Thuật toán xử lý tín hiệu:

**1. Bù độ ẩm cho MQ-2**

Cảm biến MQ-2 bị ảnh hưởng bởi độ ẩm không khí. Hệ thống dùng DHT11 để hiệu chỉnh:

```
S_bù = S_đo / (1 + 0.02 × (H - 65))
```

**2. Trung bình trượt (Moving Average)**

Lấy trung bình 5 mẫu liên tiếp để lọc nhiễu:

```
S̄ = (S₁ + S₂ + S₃ + S₄ + S₅) / 5
```

**3. Tốc độ thay đổi (Rate of Change)**

Đo tốc độ tăng khói để phân biệt "đang hút" với "mùi tồn dư":

```
ΔS/Δt > 300 đơn vị / 10 giây → Đang có hành vi hút thuốc
```

**4. Cooldown 5 phút**

Sau mỗi cảnh báo, chờ 5 phút trước khi cảnh báo tiếp để tránh spam.

### Bước 5: Thử nghiệm và điều chỉnh

Nhóm tiến hành thử nghiệm trong nhiều điều kiện:

| Điều kiện | Số lần thử | Phát hiện đúng | Cảnh báo sai | Tỉ lệ |
|---|---|---|---|---|
| Phòng kín | 10 | 9 | 1 | 90% |
| Thông gió | 10 | 8 | 0 | 80% |
| Độ ẩm cao | 10 | 9 | 0 | 90% |
| Độ ẩm thấp | 10 | 10 | 0 | 100% |
| **Tổng** | **40** | **36** | **1** | **92%** |

**So sánh hiệu quả thuật toán:**

| Phương pháp | Phát hiện đúng | Cảnh báo sai |
|---|---|---|
| Ngưỡng cố định | 85% | 15% |
| + Bù độ ẩm + Moving Average | 92% | 4% |
| + Rate of Change + Cooldown | **95%** | **2%** |

## 3. Kiến thức các môn học được vận dụng

### Vật lí
- **Điện trở bán dẫn**: MQ-2 thay đổi điện trở khi có khói → thay đổi điện áp đầu ra
- **Định luật Ohm**: V = I × R — tính toán mạch cảm biến
- **Mạch chia áp**: Vout = Vcc × RL/(Rs+RL) — đọc tín hiệu MQ-2
- **Sóng điện từ**: WiFi 2.4GHz, λ ≈ 12.5cm, c = λ × f

### Công nghệ
- Thiết kế và lắp ráp hệ thống điện tử
- Sử dụng vi điều khiển ESP32 kết nối IoT
- Xây dựng Dashboard Web giám sát thời gian thực

### Tin học
- Lập trình vi điều khiển ESP32 bằng C++
- Lập trình server Node.js xử lý dữ liệu
- Thiết kế giao diện web HTML/CSS/JavaScript
- Tích hợp cảnh báo Telegram Bot

### Toán học

**a) Trung bình trượt (Moving Average)**

```
S̄ = (S₁ + S₂ + S₃ + S₄ + S₅) / 5
```
Tính trung bình cộng 5 lần đo liên tiếp để loại bỏ nhiễu.

**b) Tốc độ thay đổi (ứng dụng đạo hàm)**

```
ΔS/Δt = (S_hiện_tại − S_trước_đó) / Δt
```
Nếu ΔS/Δt > 300/10s → xác định đang có hành vi hút thuốc.

**c) Bù sai số theo độ ẩm**

```
S_bù = S_đo / (1 + 0.02 × (H − 65))
```
Hiệu chỉnh giá trị MQ-2 theo độ ẩm từ DHT11, đảm bảo chính xác trong mọi thời tiết.

---

## Cấu trúc dự án

```
gacha/
├── esp32-firmware/          # Firmware ESP32
│   ├── src/
│   │   ├── main.cpp         # Code chính
│   │   └── config.h         # Cấu hình (WiFi, GPIO, ngưỡng)
│   └── platformio.ini       # Cấu hình PlatformIO
│
├── server/                  # Server Node.js
│   ├── server.js            # API + WebSocket
│   ├── database.js          # Kết nối Supabase
│   ├── telegram.js          # Bot Telegram cảnh báo
│   ├── public/              # Dashboard Web
│   │   ├── index.html
│   │   ├── style.css
│   │   └── app.js
│   ├── docker-compose.yml   # Docker deployment
│   ├── nginx.conf           # Reverse proxy
│   └── Dockerfile
│
└── README.md
```

## Công nghệ sử dụng

| Thành phần | Công nghệ |
|---|---|
| Vi điều khiển | ESP32 |
| Cảm biến khói | MQ-2 |
| Cảm biến nhiệt độ/ẩm | DHT11 |
| Backend | Node.js + Express |
| Database | Supabase (PostgreSQL) |
| Frontend | HTML + CSS + JavaScript + Chart.js |
| Realtime | WebSocket |
| Cảnh báo | Telegram Bot |
| Deploy | Docker + Nginx |
