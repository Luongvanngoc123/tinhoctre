# Hướng Dẫn Nối Cảm Biến Với ESP32

Tài liệu này ghi sơ đồ đấu nối cho phiên bản nâng cấp dùng:

- ESP32 DevKit
- SHT35/STH35 đo nhiệt độ, độ ẩm
- PMS7003 đo bụi mịn/hạt khói PM1.0, PM2.5, PM10
- MQ135 đo khí/VOC/chất lượng không khí
- LCD1602 5V module I2C
- Quạt hút luồng khói
- Nguồn 5V ngoài và breadboard

> Lưu ý quan trọng: ESP32 dùng mức logic 3.3V. Không đưa tín hiệu 5V trực tiếp vào chân GPIO/ADC của ESP32.

## 1. Nguồn Điện Tổng Thể

Nên dùng nguồn ngoài 5V, tối thiểu 2A. Nếu có quạt, LCD, MQ135 và PMS7003 chạy cùng lúc, nên dùng nguồn 5V 3A để ổn định hơn.

```text
Nguồn 5V 3A
  +5V  -> rail + breadboard
  GND  -> rail - breadboard

Rail + breadboard -> ESP32 VIN/5V
Rail + breadboard -> PMS7003 VCC
Rail + breadboard -> MQ135 VCC
Rail + breadboard -> LCD1602 VCC
Rail + breadboard -> Quạt 5V+

Rail - breadboard -> ESP32 GND
Rail - breadboard -> PMS7003 GND
Rail - breadboard -> MQ135 GND
Rail - breadboard -> LCD1602 GND
Rail - breadboard -> Quạt GND/MOSFET source
```

Bắt buộc nối chung GND giữa nguồn ngoài, ESP32 và tất cả cảm biến. Nếu không chung GND, tín hiệu đọc về sẽ sai hoặc mất kết nối.

## 2. Bảng Chân Đề Xuất

| Thiết bị | Chân thiết bị | Nối vào ESP32/nguồn | Ghi chú |
|---|---:|---:|---|
| SHT35/STH35 | VCC | 3V3 | Nên cấp 3.3V để I2C an toàn |
| SHT35/STH35 | GND | GND | Chung GND |
| SHT35/STH35 | SDA | GPIO21 | Bus I2C |
| SHT35/STH35 | SCL | GPIO22 | Bus I2C |
| LCD1602 I2C 5V | VCC | 5V | LCD cần 5V để sáng rõ |
| LCD1602 I2C 5V | GND | GND | Chung GND |
| LCD1602 I2C 5V | SDA | GPIO21 qua level shifter | Không kéo SDA lên 5V trực tiếp vào ESP32 |
| LCD1602 I2C 5V | SCL | GPIO22 qua level shifter | Không kéo SCL lên 5V trực tiếp vào ESP32 |
| PMS7003 | VCC | 5V | Cảm biến có quạt bên trong |
| PMS7003 | GND | GND | Chung GND |
| PMS7003 | TX | GPIO16 RX2 | PMS gửi dữ liệu về ESP32 |
| PMS7003 | RX | GPIO17 TX2 | ESP32 gửi lệnh cho PMS, có thể dùng hoặc bỏ trống tùy code |
| PMS7003 | SET | 3V3 hoặc GPIO26 | Kéo HIGH để chạy bình thường |
| PMS7003 | RESET | 3V3 hoặc GPIO27 | Kéo HIGH để chạy bình thường |
| MQ135 | VCC | 5V | Heater cần 5V |
| MQ135 | GND | GND | Chung GND |
| MQ135 | AO | GPIO34 qua chia áp | Bắt buộc hạ 5V xuống 3.3V |
| MQ135 | DO | Không dùng | Nếu dùng phải qua level shifter/chia áp |
| Quạt 5V | + | 5V | Không cấp quạt từ GPIO |
| Quạt 5V | - | Drain MOSFET | Điều khiển bằng MOSFET |
| MOSFET | Gate | GPIO25 qua điện trở 100-220 ohm | Thêm điện trở kéo xuống 10k |
| MOSFET | Source | GND | Chung GND |

## 3. I2C Cho SHT35 Và LCD1602

SHT35 và LCD1602 I2C có thể dùng chung bus I2C:

```text
ESP32 GPIO21 SDA ----+---- SHT35 SDA
                     |
                     +---- Level shifter LV SDA
                           Level shifter HV SDA ---- LCD SDA

ESP32 GPIO22 SCL ----+---- SHT35 SCL
                     |
                     +---- Level shifter LV SCL
                           Level shifter HV SCL ---- LCD SCL
```

Nếu LCD1602 I2C module đang kéo SDA/SCL lên 5V, phải dùng level shifter I2C. Nếu không, chân GPIO21/GPIO22 của ESP32 có thể bị hỏng.

Địa chỉ I2C thường gặp:

```text
SHT35:       0x44 hoặc 0x45
LCD1602 I2C: 0x27 hoặc 0x3F
```

## 4. Chia Áp Cho MQ135 AO

MQ135 module cấp 5V thì chân AO có thể lên gần 5V. ADC của ESP32 chỉ nên nhận tối đa khoảng 3.3V, nên cần chia áp.

Sơ đồ:

```text
MQ135 AO ---- R1 10k ----+---- GPIO34 ESP32
                         |
                       R2 20k
                         |
                        GND
```

Công thức chia áp:

```text
Vout = Vin * R2 / (R1 + R2)
```

Với R1 = 10k, R2 = 20k:

```text
Vout = Vin * 20k / (10k + 20k)
Vout = Vin * 0.667
```

Nếu MQ135 AO = 5V:

```text
Vout = 5V * 0.667 = 3.33V
```

Đây là mức phù hợp để đưa vào ADC ESP32.

Nên dùng GPIO34 hoặc GPIO35 cho analog vì đây là chân input-only, hợp với cảm biến analog.

## 5. Nối PMS7003 UART

PMS7003 gửi dữ liệu bằng UART. Để tránh trùng với USB Serial của ESP32, dùng UART2:

```text
PMS7003 TX -> ESP32 GPIO16 RX2
PMS7003 RX -> ESP32 GPIO17 TX2
PMS7003 VCC -> 5V
PMS7003 GND -> GND
```

Trong code Arduino/ESP32 có thể khai báo:

```cpp
HardwareSerial pmsSerial(2);
pmsSerial.begin(9600, SERIAL_8N1, 16, 17);
```

Nếu chỉ đọc dữ liệu thụ động từ PMS7003, bắt buộc cần `PMS7003 TX -> ESP32 RX2`. Chân `PMS7003 RX` có thể nối sau khi cần gửi lệnh sleep/wakeup.

## 6. Điều Khiển Quạt Bằng MOSFET

Không nối quạt trực tiếp vào GPIO ESP32. GPIO không đủ dòng và có thể cháy chip. Dùng MOSFET logic-level, ví dụ IRLZ44N, AO3400, IRLZ34N hoặc module MOSFET 3.3V.

Sơ đồ low-side switch:

```text
5V + -------- Quạt +
Quạt - ------- Drain MOSFET
Source ------- GND
Gate --------- GPIO25 qua R 100-220 ohm
Gate --------- GND qua R kéo xuống 10k
```

Nếu quạt là động cơ DC có cuộn dây, nên thêm diode bảo vệ ngược song song với quạt:

```text
Diode 1N4007/1N5819
Cathode vạch trắng -> 5V+
Anode              -> Quạt-/Drain MOSFET
```

Logic điều khiển:

```cpp
const int FAN_PIN = 25;

pinMode(FAN_PIN, OUTPUT);
digitalWrite(FAN_PIN, HIGH); // bật quạt
digitalWrite(FAN_PIN, LOW);  // tắt quạt
```

Nên để quạt hút nhẹ, ổn định. Không thổi trực tiếp quá mạnh vào PMS7003 vì PMS7003 đã có luồng khí nội bộ riêng.

## 7. Bố Trí Breadboard

Gợi ý bố trí:

```text
[Nguồn 5V] -> rail + đỏ trên breadboard
[GND]      -> rail - xanh/đen trên breadboard

ESP32 cắm ở giữa breadboard.
SHT35 đặt xa MQ135 và quạt để đo nhiệt/độ ẩm không bị nhiễu nhiệt.
MQ135 đặt trong đường khí hút, nhưng tránh sát quạt.
PMS7003 đặt theo đúng chiều của cổng hút/thoát khí.
LCD1602 đặt riêng phía trước để hiển thị.
Quạt đặt ở cuối đường khí để hút khói qua buồng đo.
```

Nên chia thành 3 cụm:

```text
Cụm nguồn:    adapter 5V, công tắc, rail 5V/GND, tụ lọc.
Cụm cảm biến: SHT35, PMS7003, MQ135, buồng khí.
Cụm hiển thị: LCD1602, nút bấm nếu có, LED cảnh báo.
```

Nên gắn thêm tụ lọc gần rail nguồn:

```text
470uF - 1000uF giữa 5V và GND gần PMS7003/quạt
100nF giữa 5V và GND gần từng module nếu có thể
```

## 8. Luồng Khí Để Đo Khói

Thiết kế luồng khí nên như sau:

```text
Cửa hút khói -> buồng trộn/mixing chamber -> MQ135 + đầu vào PMS7003 -> quạt hút -> cửa thoát
```

Nguyên tắc:

- Quạt nên hút, không nên thổi trực tiếp vào cảm biến.
- Có lưới chắn tàn/bụi to trước cửa hút.
- Không để khói nóng đi thẳng vào cảm biến.
- PMS7003 cần đường khí thông thoáng, không bị bịt đầu hút/thoát.
- MQ135 cần thời gian làm nóng và ổn định trước khi lấy số liệu nghiêm túc.

## 9. Logic Kết Luận Đề Xuất

Nên dùng PMS7003 làm bằng chứng chính về hạt khói, MQ135 làm bằng chứng phụ về khí/VOC, SHT35 để bù môi trường.

```text
PM2.5 tăng nhanh + MQ135 tăng + camera thấy cigarette
=> nghi hút thuốc cao

PM2.5 tăng nhanh + camera thấy incense_stick
=> khói hương

PM2.5 tăng nhanh + camera thấy paper
=> khói giấy cháy

PM2.5 tăng nhanh + MQ135 tăng + camera không thấy nguồn
=> khói không rõ nguồn

MQ135 tăng nhưng PM2.5 không tăng
=> có mùi/khí lạ, chưa kết luận là khói
```

## 10. Checklist Trước Khi Cấp Điện

- [ ] Nguồn 5V đủ dòng, nên 5V 3A.
- [ ] Tất cả GND đã nối chung.
- [ ] MQ135 AO đã qua chia áp trước khi vào GPIO34.
- [ ] LCD1602 5V I2C đã qua level shifter nếu bus bị kéo lên 5V.
- [ ] Quạt điều khiển qua MOSFET, không nối trực tiếp vào GPIO.
- [ ] PMS7003 dùng 5V và UART2 GPIO16/GPIO17.
- [ ] SHT35 cấp 3.3V và dùng I2C GPIO21/GPIO22.
- [ ] Không dùng các chân boot nhạy cảm cho tín hiệu ngoài nếu không cần thiết: GPIO0, GPIO2, GPIO12, GPIO15.
- [ ] Kiểm tra điện áp tại chân ADC ESP32 không vượt 3.3V bằng đồng hồ trước khi cắm vào ESP32.

