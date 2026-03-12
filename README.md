# 🛡️ HỆ THỐNG PHÁT HIỆN DẤU HIỆU HÚT THUỐC TRONG TRƯỜNG HỌC

> **Dự án STEM — Lớp 11A10**

---

## 🔬 PHẦN 1: TÍNH KHOA HỌC VÀ KỸ THUẬT (35 điểm)

### 1.1. Kiến thức khoa học vận dụng (10đ)

Kính chào Ban Giám Khảo, nhóm chúng em đến từ lớp 11A10. Hôm nay chúng em xin trình bày dự án: Hệ thống phát hiện dấu hiệu hút thuốc trong trường học.

Sản phẩm của chúng em vận dụng kiến thức từ 4 môn học:

Về **Vật lý**: Cảm biến MQ-2 hoạt động giống như một **điện trở thay đổi** — bình thường điện trở cao, khi có khói thuốc thì điện trở giảm xuống. ESP32 đo sự thay đổi này để biết có khói hay không. Đây là ứng dụng của **định luật Ohm** (V = I × R) trong thực tế.

Về **Toán học**: Chúng em sử dụng **trung bình trượt** để lọc nhiễu dữ liệu, **đạo hàm** (tốc độ thay đổi) để phát hiện hành vi hút thuốc, và công thức **bù sai số theo độ ẩm** để tăng độ chính xác.

Về **Tin học**: Lập trình vi điều khiển ESP32 bằng ngôn ngữ C++, xây dựng Dashboard Web theo dõi dữ liệu thời gian thực, và tích hợp cảnh báo qua Telegram.

Về **Công nghệ**: Thiết kế và lắp ráp mạch điện tử, kết nối cảm biến với vi điều khiển, truyền dữ liệu qua WiFi.

### 1.2. Thiết kế sản phẩm (10đ)

Hệ thống gồm 3 phần chính:

**Phần cứng**: Cảm biến khói MQ-2 phát hiện nồng độ khí, cảm biến DHT11 đo nhiệt độ và độ ẩm, vi điều khiển ESP32 xử lý dữ liệu và kết nối WiFi.

**Phần mềm**: ESP32 được lập trình với 4 thuật toán thông minh. Thứ nhất, **trung bình trượt** lấy trung bình 5 mẫu liên tiếp để lọc nhiễu. Thứ hai, **tốc độ thay đổi** — nếu nồng độ khói tăng hơn 300 đơn vị trong 10 giây thì xác định có người đang hút thuốc. Thứ ba, **bù độ ẩm** — vì MQ-2 bị ảnh hưởng bởi độ ẩm, nên chúng em dùng dữ liệu DHT11 để hiệu chỉnh. Thứ tư, **cooldown 5 phút** — sau mỗi cảnh báo, hệ thống chờ 5 phút để không spam thông báo.

**Phần IoT**: Dữ liệu được gửi lên Dashboard Web theo thời gian thực, giáo viên có thể theo dõi từ máy tính hoặc điện thoại. Khi phát hiện khói, hệ thống gửi cảnh báo qua Telegram ngay lập tức.

### 1.3. Quy trình làm ra sản phẩm (5đ)

Quy trình thực hiện gồm 5 bước: Nghiên cứu kiến thức → Thiết kế sơ đồ → Lắp ráp phần cứng → Lập trình phần mềm → Thử nghiệm và điều chỉnh. Chúng em đã thử nghiệm trong nhiều điều kiện khác nhau và thu được kết quả như bảng số liệu trên poster.

### 1.4. Nguyên vật liệu (5đ)

Toàn bộ linh kiện đều phổ biến trên thị trường: ESP32 giá khoảng 90.000đ, MQ-2 khoảng 35.000đ, DHT11 khoảng 25.000đ, cùng các linh kiện phụ. Tổng chi phí chỉ khoảng **250.000 đồng** — rất phù hợp để triển khai trong trường học.

---

## 💡 PHẦN 2: TÍNH SÁNG TẠO VÀ ĐỘC ĐÁO (25 điểm)

### 2.1. Ý tưởng mới lạ (10đ)

Điểm mới của dự án là **không chỉ dùng cảm biến đơn lẻ**, mà kết hợp 2 loại cảm biến MQ-2 và DHT11 cùng 4 thuật toán xử lý tín hiệu. Điều này giúp hệ thống phân biệt được **đang hút thuốc** với **mùi thuốc tồn dư**, và giảm cảnh báo sai từ 15% xuống chỉ còn 2%.

### 2.2. Giải pháp độc đáo (10đ)

Giải pháp độc đáo nhất là thuật toán **tốc độ thay đổi** — ứng dụng khái niệm đạo hàm trong Toán học. Khi có người hút thuốc, nồng độ khói tăng **đột ngột**. Còn mùi thuốc tồn dư thì nồng độ **ổn định**. Bằng cách đo tốc độ tăng, hệ thống phát hiện chính xác hành vi hút thuốc mà không bị nhiễu bởi mùi cũ.

Ngoài ra, hệ thống đã tích hợp **IoT hoàn chỉnh** — không chỉ cảnh báo tại chỗ bằng LED mà còn gửi dữ liệu lên Dashboard Web và cảnh báo qua Telegram đến điện thoại giáo viên.

### 2.3. Thẩm mỹ (5đ)

Về giao diện, Dashboard Web được thiết kế với phong cách hiện đại, dark theme, hiển thị biểu đồ nhiệt độ, độ ẩm, mức khói theo thời gian thực. Giao diện responsive, hoạt động tốt trên cả máy tính và điện thoại.

---

## 🏫 PHẦN 3: TÍNH ỨNG DỤNG VÀ Ý NGHĨA THỰC TIỄN (20 điểm)

### 3.1. Giải quyết vấn đề thực tiễn (10đ)

Hiện nay, tình trạng hút thuốc trong khu vực nhà vệ sinh, cầu thang trong trường học vẫn xảy ra. Việc phát hiện chủ yếu dựa vào con người nên không thể giám sát liên tục.

Hệ thống của chúng em giải quyết vấn đề này bằng cách **tự động phát hiện 24/7**, phản hồi trong **dưới 10 giây**, với **chi phí chỉ 250.000đ** — có thể lắp đặt ở nhiều vị trí trong trường. Ngoài trường học, sản phẩm còn ứng dụng được trong gia đình để phát hiện rò rỉ khí gas, hoặc tại nhà hàng, văn phòng.

### 3.2. Hiệu quả kinh tế - xã hội (10đ)

Về kinh tế, hệ thống giám sát thương mại có giá từ 2 đến 5 triệu đồng. Sản phẩm của chúng em chỉ 250.000đ — **tiết kiệm hơn 90%**.

Về xã hội, sản phẩm góp phần bảo vệ sức khỏe cộng đồng học đường, giảm nguy cơ khói thuốc thụ động, và nâng cao ý thức chấp hành nội quy. Hệ thống có thể mở rộng thành mạng lưới nhiều thiết bị, tích hợp camera AI, và sử dụng pin năng lượng mặt trời để hoạt động độc lập.
