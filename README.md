# 🚦 Traffic Light Control with Vehicle Detection

Hệ thống đèn giao thông tự điều chỉnh thời gian xanh theo lưu lượng xe thực tế mỗi hướng, thay vì dùng chu kỳ cố định. Camera + AI đếm xe ở 4 hướng Bắc/Nam/Đông/Tây, gửi dữ liệu về ESP32 qua UART để tính lại thời gian đèn xanh mỗi chu kỳ.

## Kiến trúc

```mermaid
flowchart LR
    subgraph Cam["4 hướng: Bắc · Nam · Đông · Tây"]
        CN[Camera Bắc] --> AN[AI_North.py]
        CS[Camera Nam] --> AS[AI_South.py]
        CE[Camera Đông] --> AE[AI_East.py]
        CW[Camera Tây] --> AW[AI_West.py]
    end
    AN & AS & AE & AW -->|"số xe MỚI<br/>(YOLO + ByteTrack)"| J[(shared_counts.json)]
    J --> SD[AI_Sender.py]
    SD -->|UART 115200 baud, 10Hz| ESP[ESP32-C3]
    ESP --> TC[TimeCalculator]
    TC --> FSM[FSM 8 trạng thái]
    FSM --> GPIO[Đèn LED 4 hướng]
```

1. Mỗi hướng chạy YOLO (`AI_North/South/East/West.py`) để phát hiện xe (car/truck/bus/motorcycle).
2. Mỗi xe được gán ID bền vững qua tracker BoxMOT (ByteTrack) — xe đứng yên ở đèn đỏ chỉ tính 1 lần, không bị đếm lại mỗi frame.
3. Số xe mới mỗi hướng được ghi vào `shared_counts.json`, `AI_Sender.py` gom cả 4 hướng gửi qua UART.
4. ESP32 cộng dồn số xe trong chu kỳ 200s, chia lại thời gian xanh theo tỷ lệ (`TimeCalculator`), rồi `FSMController` áp dụng qua GPIO.
5. Ban đêm (23h–5h, đồng bộ qua NTP) tự chuyển đèn vàng nhấp nháy, tạm dừng FSM.

## Tính năng

- Đếm xe theo unique vehicle ID (YOLO + BoxMOT ByteTrack), không đếm trùng xe đứng chờ đèn đỏ
- Tự tính lại thời gian đèn xanh mỗi 200s theo tỷ lệ xe thực tế từng hướng (tối thiểu 10s, tối đa 90s/hướng, tổng luôn 180s xanh + 20s vàng)
- Giao thức UART tự thiết kế: header + checksum CRC, tự resync theo byte khi lệch frame
- Cơ chế khóa file để 4 script AI + 1 script sender ghi vào `shared_counts.json` mà không đụng độ
- Tự kết nối lại WiFi và serial khi mất kết nối
- Chế độ đêm tự động dựa trên NTP

## Công nghệ

| Thành phần | Công nghệ |
|---|---|
| Firmware | ESP-IDF (C++), ESP32-C3 |
| Nhận diện xe | Python, [Ultralytics YOLO](https://github.com/ultralytics/ultralytics) |
| Tracking | [BoxMOT](https://github.com/mikel-brostrom/boxmot) — ByteTrack |
| Xử lý ảnh | OpenCV |
| Giao tiếp AI ↔ ESP32 | UART serial, giao thức nhị phân tự thiết kế |
| Đồng bộ thời gian | SNTP |

## Cấu trúc thư mục

```
traffic_light/
├── main/
│   ├── main.cpp                 # Vòng lặp chính, điều phối FSM + nhận UART
│   ├── fsm_controller.cpp/.hpp  # Máy trạng thái 8 pha (xanh/vàng × 4 hướng)
│   ├── time_calculator.cpp/.hpp # Tính lại thời gian xanh theo số xe
│   ├── ai_receiver.cpp/.hpp     # Nhận & xác thực khung UART từ AI
│   ├── gpio_controller.cpp/.hpp # Điều khiển 12 chân GPIO (4 hướng × 3 màu)
│   ├── wifi_manager.cpp/.hpp    # Kết nối WiFi, tự thử lại
│   ├── time_manager.cpp/.hpp    # Đồng bộ NTP, nhận diện chế độ đêm
│   ├── AI_North.py / AI_South.py / AI_East.py / AI_West.py
│   ├── AI_Sender.py             # Gom dữ liệu 4 hướng, gửi UART
│   └── shared_counts.json       # File dùng chung giữa 5 script Python
└── build/                       # Build output ESP-IDF (tự sinh)
```

## Cách chạy

**1. Nạp firmware cho ESP32-C3** (cần [ESP-IDF](https://docs.espressif.com/projects/esp-idf/)):
```bash
idf.py set-target esp32c3
idf.py build flash monitor
```

**2. Cài thư viện AI:**
```bash
pip install ultralytics boxmot opencv-python pyserial
```

**3. Chạy 4 hướng + sender:**
```bash
cd main
start_all.bat
```

> Cần điền `VIDEO_SOURCE` thật vào `AI_South.py`, `AI_East.py`, `AI_West.py`, và SSID/mật khẩu WiFi vào `wifi_manager.hpp` trước khi chạy.

## Việc còn dở dang

- [ ] Thay video test bằng camera IP/RTSP thật cho cả 4 hướng
- [ ] Dashboard giám sát số xe + thời gian đèn xanh thời gian thực
- [ ] Log lịch sử để so sánh hiệu quả với đèn cố định
- [ ] Tối ưu inference để chạy trên phần cứng yếu hơn (Jetson Nano, Raspberry Pi)
