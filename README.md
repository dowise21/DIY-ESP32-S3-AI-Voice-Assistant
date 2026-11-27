# 🤖 DIY ESP32-S3 AI Voice Assistant (Gemini Live API)

Trợ lý giọng nói AI để bàn tí hon mã nguồn mở (**Open-Source DIY IoT**), trò chuyện tiếng Việt 2 chiều độ trễ thấp trực tiếp qua **Gemini Live API (`BidiGenerateContent`)**, chạy pin 18650 độc lập không cần máy tính, biểu cảm đôi mắt **Robot Chibi 50FPS** trên màn hình OLED 0.96", đóng gói tinh gọn trên **Carrier PCB đen mờ (`75 x 48 mm`)** và **vỏ hộp Mica trong suốt ghép trụ đồng M3**.

---

## ✨ Điểm Nổi Bật Của Dự Án

- **Chạy Độc Lập 100% Trên ESP32-S3 N16R8 (`Direct WSS`):** Kết nối TLS bảo mật trực tiếp tới endpoint WebSocket của **Gemini Live API**, tận dụng triệt để **8MB Octal PSRAM** làm bộ đệm âm thanh và ghép khung JSON mà không cần server trung gian.
- **Triệt Tiêu Hoàn Toàn Hồi Âm (`Half-Duplex Tap-to-Toggle` + `Barge-in`):**
  - Tự động khóa đường gửi Mic khi rảnh (`IDLE`) và khi phát loa (`SPEAKING`), giải quyết dứt điểm hiện tượng loa vọng ngược vào mic trong vỏ hộp nhỏ.
  - Hỗ trợ **ngắt lời tức thì (`Barge-in` `< 50ms`)**: Đang nghe AI nói chỉ cần chạm nhẹ cảm biến **TTP223B**, bộ đệm DMA loa được dọn sạch ngay lập tức để nghe câu hỏi mới.
- **Đôi Mắt Chibi Sống Động Đa Nhân (`Dual-Core FreeRTOS`):** Tách riêng **Core 0** cho mạng/âm thanh I2S và **Core 1** cho đồ họa OLED 50FPS — mắt tự chớp ngẫu nhiên, liếc nhìn, mở to khi nghe, đăm chiêu suy nghĩ và cười nhún nhảy theo biên độ giọng nói.
- **Thiết Kế Cơ-Điện Tử Tối Ưu Từng Milimet:**
  - Cắm rút hoàn toàn qua Header cái (không hàn chết ESP32-S3).
  - Mạch sạc Boost Type-C 5V 2A giấu gọn dưới bụng ESP32-S3; Pin 18650 ôm mặt sau PCB; Vỏ Mica trong suốt ghép tầng trụ đồng M3 không cần dán keo.

---

## 🏗️ Kiến Trúc Hệ Thống

```mermaid
flowchart LR
    subgraph User["Người dùng"]
        VoiceIn["Giọng nói Tiếng Việt"]
        Touch["Chạm cảm ứng"]
    end

    subgraph Hardware["Khối Phần Cứng DIY (82 x 55 x 53 mm)"]
        MIC["INMP441 I2S1\n(16kHz 16-bit PCM)"]
        TTP["TTP223B Mini\n(GPIO 10)"]
        subgraph S3["ESP32-S3 N16R8 (16MB Flash / 8MB OPI PSRAM)"]
            C0["Core 0: Audio I2S DMA\n+ Direct TLS WSS"]
            C1["Core 1: Half-Duplex FSM\n+ OLED Chibi 50FPS"]
            PSRAM["8MB Octal PSRAM\n(512KB RingBuf + WS Frame)"]
        end
        OLED["OLED 0.96 SSD1306\n(I2C 400kHz)"]
        AMP["MAX98357A I2S0\n(24kHz 16-bit PCM)"]
        SPK["Loa khoang 2828\n(4Ω 3W)"]
    end

    subgraph Cloud["Google AI Cloud"]
        GEMINI["Gemini Live API\n(BidiGenerateContent WSS)"]
    end

    VoiceIn --> MIC --> C0
    Touch --> TTP --> C1
    C1 <--> C0
    C0 <--> PSRAM
    C1 --> OLED
    C0 <-->|"Raw PCM Base64 over WSS"| GEMINI
    C0 --> AMP --> SPK
```

---

## 🛠️ Danh Mục Linh Kiện Đã Chốt (Finalized BOM)

> Chi tiết mã tham chiếu **LCSC** và tên **Footprint EasyEDA** xem tại [`hardware/bom_lcsc_easyeda.csv`](./hardware/bom_lcsc_easyeda.csv).

| Hạng mục | Linh kiện | Ghi chú lắp đặt quan trọng |
| :--- | :--- | :--- |
| **Vi điều khiển** | **ESP32-S3 N16R8** (`44-pin 2x22`, 2 cổng Type-C) | Cắm qua 2 hàng Header cái `1x22P` (khoảng cách `25.4mm`), **không hàn chết**. |
| **Micro số** | **INMP441** (I2S MEMS) | Thu `16kHz, 16-bit, Mono`. Đặt mặt trước tách xa loa lưng + bọc mút EVA cách âm. |
| **Khuếch đại** | **MAX98357A** (I2S Class-D) | Phát `24kHz, 16-bit, Mono`. Cắm qua Header cái `1x7P`. |
| **Loa phát** | **Loa khoang 2828 4Ω 3W** (`28x28x9.9mm`) | Bắt 2 vít chéo lên tấm Mica lưng, nối dây qua jack `MX1.25 2P`. |
| **Màn hình** | **OLED 0.96" I2C** (`SSD1306 128x64`) | Nối qua socket `JST-PH 4P`, hiển thị xuyên qua mặt trước Mica trong. |
| **Nút cảm ứng** | **TTP223B Mini** | Dán áp mặt dưới tấm Mica nóc, nối qua socket `JST-PH 3P`. |
| **Pin lưu trữ** | **18650 2000mAh 3.7V 3C** (có mạch bảo vệ) | Cố định ở mặt Bottom PCB bằng 2 dây rút nhựa, cắm jack `PH2.0 2P`. |
| **Mạch sạc** | **Sạc & Boost Lithium Type-C 5V 2A** | Hàn sát mặt Top PCB **lọt lòng dưới bụng ESP32-S3** (dán băng keo Kapton cách điện). |
| **Công tắc & Lọc** | **SS-12D06G5** + **Tụ hóa 1000µF 6.3V** | Công tắc gạt ra hông vỏ; tụ `1000µF` đặt sát chân `VIN-GND` của MAX98357A chống sụt áp. |

---

## 📌 Sơ Đồ Chân GPIO Tóm Tắt (Toàn Bộ Trên Header `J1`)

> Bản đồ đầy đủ 44 chân và mẹo cắm Breadboard xem tại [`hardware/pinout_map.md`](./hardware/pinout_map.md).  
> **An toàn tuyệt đối:** Không chạm tới `GPIO 33..37` (Octal PSRAM) và `GPIO 0, 3, 45, 46` (Strapping pins).

| Ngoại vi | Chân Module | ESP32-S3 GPIO | Chân Header `J1` | Nguồn cấp |
| :--- | :--- | :---: | :---: | :---: |
| **INMP441 (Mic I2S1)** | `SCK` / `WS` / `SD` / `L/R` | **`GPIO 4` / `5` / `6`** / `GND` | `J1-04, 05, 06` | `3.3V` |
| **MAX98357A (Loa I2S0)** | `SD` / `BCLK` / `LRC` / `DIN` | **`GPIO 7` / `15` / `16` / `17`** | `J1-07, 08, 09, 10` | `5V_SYS` |
| **OLED 0.96" (I2C0)** | `SDA` / `SCL` | **`GPIO 8` / `GPIO 9`** | `J1-12, J1-15` | `3.3V` |
| **TTP223B (Touch)** | `SIG (I/O)` | **`GPIO 10`** | `J1-16` | `3.3V` |

---

## 📂 Cấu Trúc Kho Mã Nguồn

```text
Robot/
├── firmware/                          # Firmware C++ PlatformIO độc lập cho ESP32-S3 N16R8
│   ├── platformio.ini                 # Cấu hình 16MB QIO Flash + 8MB Octal PSRAM (qio_opi)
│   ├── partitions_16mb.csv            # Bảng phân vùng 16MB rộng rãi cho TLS + Audio
│   ├── include/                       # Header các module (config, PSRAM ringbuf, audio, WSS, OLED)
│   └── src/                           # Mã nguồn thực thi Dual-Core FreeRTOS & hiệu ứng mắt Chibi
├── python_prototype/                  # Script test nhanh Gemini Live API trên Laptop (Giai đoạn 1)
│   ├── live_test.py                   # Mô phỏng TTP223B bằng phím Enter, chống vọng âm
│   ├── requirements.txt
│   └── .env.example
├── hardware/                          # Hồ sơ thiết kế Điện tử & Cơ khí DIY
│   ├── pinout_map.md                  # Sơ đồ chân 44-pin & hướng dẫn đấu nối Breadboard
│   ├── bom_lcsc_easyeda.csv           # Bảng BOM chuẩn kèm mã LCSC & Footprint EasyEDA
│   ├── easyeda_pcb_guide.md           # Netlist, tọa độ đặt linh kiện & hướng dẫn vẽ PCB 75x48mm
│   └── acrylic_enclosure_guide.md     # Bản vẽ cắt 6 tấm hộp Mica 3mm & quy trình lắp trụ đồng M3
└── specs/                             # Tài liệu kiến trúc & đặc tả kỹ thuật chuẩn Spec-Kit
```

---

## 🚀 Lộ Trình Chế Tạo 4 Giai Đoạn Từ A–Z

### Giai Đoạn 1: Test Luồng Gemini Live Trên Laptop & Cắm Thử Breadboard
1. Lấy khóa `GEMINI_API_KEY` miễn phí/trả phí tại **Google AI Studio**.
2. Chạy thử ngay trên máy tính (chưa cần có mạch ESP32):
   ```bash
   cd python_prototype
   pip install -r requirements.txt
   copy .env.example .env
   # Mở file .env điền GEMINI_API_KEY, sau đó chạy:
   python live_test.py
   ```
3. Khi có linh kiện về: Ghép 2 tấm Breadboard song song và cắm dây theo đúng [`hardware/pinout_map.md`](./hardware/pinout_map.md) (cấp nguồn bằng cáp USB laptop trước khi ghép pin).

### Giai Đoạn 2: Cấu Hình & Nạp Firmware ESP32-S3 Bằng PlatformIO
1. Tạo file khóa bảo mật riêng từ file mẫu:
   ```bash
   cd firmware
   copy include\secrets.example.h include\secrets.h
   ```
2. Mở `firmware/include/secrets.h`, điền tên **Wi-Fi 2.4GHz**, mật khẩu và `GEMINI_API_KEY`. *(Có thể đổi tên giọng đọc `"Leda"`, `"Zephyr"`, `"Puck"`, `"Kore"` trong `firmware/include/config.h`)*.
3. Biên dịch và nạp xuống cổng Type-C `UART/COM` của ESP32-S3 N16R8:
   ```bash
   pio run -t upload -t monitor
   ```
   *(Mẹo: Khi đang mở Serial Monitor trên bàn test, bạn có thể gõ phím `Enter` để giả lập chạm TTP223B hoặc phím `r` để làm mới phiên!).*

### Giai Đoạn 3: Vẽ & Đặt Mạch Carrier PCB Trên EasyEDA
- Mở EasyEDA, nhập thông số từ [`hardware/bom_lcsc_easyeda.csv`](./hardware/bom_lcsc_easyeda.csv) và làm theo bảng Netlist + bản đồ tọa độ trong [`hardware/easyeda_pcb_guide.md`](./hardware/easyeda_pcb_guide.md).
- Xuất Gerber đặt gia công 2 lớp `1.6mm`, màu sơn **Matte Black** để lộ đường mạch sang trọng dưới lớp vỏ trong suốt.

### Giai Đoạn 4: Cắt Vỏ Hộp Mica Trong Suốt & Lắp Hoàn Thiện
- Cắt 6 tấm Mica trong suốt dày `3.0mm` và ghép cùng bộ trụ đồng `M3x20mm` + `M3x25mm` theo bản vẽ tại [`hardware/acrylic_enclosure_guide.md`](./hardware/acrylic_enclosure_guide.md).
- **Lưu ý an toàn nguồn:** Luôn đo kiểm tra điện áp `5.0V` tại chân `J1-21` sau khi bật công tắc nguồn trước khi cắm chip ESP32-S3 lần đầu!

---

## 🎮 Hướng Dẫn Tương Tác Sử Dụng

| Thao tác trên cảm biến TTP223B | Trạng thái hiện tại | Hành động của Robot |
| :--- | :---: | :--- |
| **Chạm nhẹ 1 lần** | `IDLE` | Mở mắt to chăm chú (`LISTENING`) và bắt đầu thu giọng nói của bạn. |
| **Chạm nhẹ 1 lần** | `LISTENING` | Ngắt Mic, gửi `audioStreamEnd` và chuyển sang suy nghĩ (`PROCESSING`). |
| **Chạm nhẹ 1 lần (Ngắt lời)** | `SPEAKING` / `PROCESSING` | **Barge-in:** Dừng nói ngay lập tức, xóa sạch bộ đệm loa và nghe câu mới! |
| **Chạm giữ `>= 2 giây`** | Bất kỳ | Hủy lượt đang nói dở đưa về `IDLE` (hoặc tự động kết nối lại nếu mất mạng). |

---

## 📜 Giấy Phép (License)

Dự án được phát hành mở dưới giấy phép **[MIT License](./LICENSE)** — thoải mái học tập, tùy biến và chia sẻ lại cho cộng đồng Maker Việt Nam!
