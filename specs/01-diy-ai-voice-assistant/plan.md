# Kế hoạch Kỹ thuật (Implementation Plan): Hoàn thiện Trợ lý Giọng nói AI Để bàn DIY ESP32-S3

> **Feature Slug**: `01-diy-ai-voice-assistant` | **Ngày tạo**: 2026-11-27
> **Đặc tả gốc**: `specs/01-diy-ai-voice-assistant/spec.md` | **Hiến pháp**: `specs/constitution.md`

---

## 1. Tóm tắt Kỹ thuật & Constitution Check
- **Giải pháp Kiến trúc**:
  - **Firmware Độc lập Đa nhân trên ESP32-S3 N16R8**: Sử dụng FreeRTOS chia tải lên 2 nhân Xtensa LX7 240MHz. **Core 0** đảm nhiệm kết nối TLS WebSocket RFC 6455 trực tiếp (`NetworkClientSecure` + `useBuiltinCACertBundle()`) tới Gemini Live API cùng tác vụ thu/phát âm thanh I2S Standard Mode (`driver/i2s_std.h`). **Core 1** chạy vòng lặp dựng hình đôi mắt Chibi OLED SSD1306 ở 50-60 FPS (I2C `400kHz`) và quét cảm biến chạm TTP223B.
  - **Quản lý Bộ nhớ Octal PSRAM 8MB**: Cấp phát các vùng nhớ lớn trực tiếp trên SPIRAM gồm: `Mic RingBuffer` (`64 KB`), `Speaker Playback RingBuffer` (`512 KB` ~ 10.9 giây âm thanh 24kHz), và `WebSocket RX Reassembly Buffer` (`256 KB`) để ghép trọn vẹn các khung JSON chứa Base64 PCM từ Gemini.
  - **Thiết kế Cơ-Điện tử Đồng bộ**: Gom toàn bộ 10 chân tín hiệu ngoại vi về dải chân an toàn liên tiếp trên hàng Header `J1` của ESP32-S3, giúp đường mạch trên Carrier PCB `75 x 48 mm` ngắn gọn, không cắt chéo và khớp hoàn toàn với hộp Mica trong suốt ghép trụ đồng M3.
- **Tech Stack áp dụng**:
  - **Firmware**: C++17 trên PlatformIO (`platform = espressif32 @ 8.0.0`, `board = esp32-s3-devkitc-1`, `board_build.arduino.memory_type = qio_opi`), `ArduinoJson@^7.2.0`, `Adafruit SSD1306@^2.5.13`, `Adafruit GFX Library@^1.11.11`, Arduino-ESP32 v3.3.12 `NetworkClientSecure`, ESP-IDF v5 `driver/i2s_std.h`, `mbedtls/base64.h`.
  - **Python Prototype**: Python 3.10+, `google-genai`, `pyaudio`, `python-dotenv`.
  - **Hardware CAD / Docs**: EasyEDA Standard/Pro Netlist & LCSC BOM (`.csv`), Bản vẽ kỹ thuật 2D hộp Mica 3mm cắt thủ công.
- **Kiểm tra Hợp hiến (Constitution Check)**:
  - [x] Tuân thủ tuyệt đối BOM phần cứng đã chốt trong `specs/constitution.md`
  - [x] Tuyệt đối không đụng tới GPIO `33..37` (Octal PSRAM) và Strapping pins `0, 3, 45, 46`
  - [x] Tách mô-đun sạch sẽ theo Single Responsibility, mỗi file gọn gàng dễ bảo trì
  - [x] Bảo mật khóa `GEMINI_API_KEY` qua `secrets.h` / `.env` nằm trong `.gitignore`

---

## 2. Cấu trúc Thư mục & Các File Tác động (File Tree)

```text
Robot/
├── .gitignore                                         # [NEW] Loại trừ secrets.h, .env, .pio/, __pycache__/
├── LICENSE                                            # [NEW] Giấy phép mã nguồn mở MIT
├── README.md                                          # [NEW] Tài liệu tổng thể dự án chuẩn GitHub Open-Source
├── project_context_diy_esp32_s3_ai_voice_assistant.md # [KEEP] Tài liệu ngữ cảnh gốc của dự án
├── specs/
│   ├── constitution.md                                # [NEW] Hiến pháp dự án
│   └── 01-diy-ai-voice-assistant/
│       ├── spec.md                                    # [NEW] Đặc tả tính năng & kịch bản nghiệm thu
│       ├── plan.md                                    # [NEW] Bản vẽ kỹ thuật chi tiết
│       ├── tasks.md                                   # [NEW] Danh sách công việc theo Phase
│       └── analysis-report.md                         # [NEW] Báo cáo kiểm toán tính nhất quán
├── firmware/
│   ├── platformio.ini                                 # [NEW] Cấu hình build ESP32-S3 N16R8 (16MB QIO Flash + 8MB OPI PSRAM)
│   ├── partitions_16mb.csv                            # [NEW] Bảng phân vùng 16MB mở rộng vùng App cho TLS + Audio
│   ├── include/
│   │   ├── config.h                                   # [NEW] Hằng số Pinout GPIO, Audio, PSRAM Buffers, Gemini Model & Persona
│   │   ├── secrets.example.h                          # [NEW] File mẫu cấu hình Wi-Fi & GEMINI_API_KEY
│   │   ├── app_state.h                                # [NEW] Định nghĩa enum RobotState và struct chia sẻ trạng thái an toàn luồng
│   │   ├── psram_ring_buffer.h                        # [NEW] Bộ đệm vòng thread-safe cấp phát trên Octal PSRAM
│   │   ├── audio_manager.h                            # [NEW] Giao diện điều khiển I2S Mic INMP441 & I2S Amp MAX98357A
│   │   ├── touch_button.h                             # [NEW] Giao diện xử lý cảm biến chạm TTP223B (Tap / Long Press)
│   │   ├── oled_eyes.h                                # [NEW] Giao diện render biểu cảm mắt Chibi trên SSD1306 128x64
│   │   └── gemini_live_client.h                       # [NEW] Giao diện kết nối Direct WSS tới Gemini Live API
│   └── src/
│       ├── main.cpp                                   # [NEW] Khởi tạo phần cứng, FreeRTOS tasks & điều phối Half-Duplex State Machine
│       ├── audio_manager.cpp                          # [NEW] Driver I2S0/I2S1, đọc PCM 16kHz, phát PCM 24kHz, Barge-in flush & đo RMS
│       ├── touch_button.cpp                           # [NEW] Lọc nhiễu TTP223B và phát sự kiện chạm
│       ├── oled_eyes.cpp                              # [NEW] Thuật toán vẽ mắt Chibi 6 trạng thái + nhún nhảy theo giọng AI
│       └── gemini_live_client.cpp                     # [NEW] WebSocket TLS client, PSRAM frame reassembly, Base64 + ArduinoJson PSRAM allocator
├── python_prototype/
│   ├── requirements.txt                               # [NEW] Danh sách package Python cho Giai đoạn 1
│   ├── .env.example                                   # [NEW] Mẫu biến môi trường GEMINI_API_KEY
│   └── live_test.py                                   # [NEW] Script Python Half-Duplex Tap-to-Toggle (phím Enter) chuẩn hóa
└── hardware/
    ├── pinout_map.md                                  # [NEW] Bảng phân chân chi tiết ESP32-S3 N16R8 & Sơ đồ cắm Breadboard
    ├── bom_lcsc_easyeda.csv                           # [NEW] Danh mục linh kiện kèm Footprint EasyEDA & mã LCSC tham khảo
    ├── easyeda_pcb_guide.md                           # [NEW] Thiết kế Schematic, Netlist & Layout Carrier PCB 74x48mm 2 lớp
    └── acrylic_enclosure_guide.md                     # [NEW] Bản vẽ cắt 6 tấm hộp Mica 3mm, trụ đồng M3 & hướng dẫn lắp ráp hoàn thiện
```

---

## 3. Thiết kế Phần cứng & Bảng Phân chân GPIO Chuẩn (Pinout Architecture)

Toàn bộ tín hiệu ngoại vi được quy hoạch gọn trên **Header trái `J1`** của bo **ESP32-S3-DevKitC-1 / YD-ESP32-S3 N16R8** (44 chân `2x22`, khoảng cách 2 hàng header đúng `25.40 mm / 1000 mil`):

| Nhóm ngoại vi | Linh kiện | Chân Linh kiện | Chân ESP32-S3 | Vị trí Header vật lý | Đường nguồn & Ghi chú kỹ thuật |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **I2S1 RX (Mic)** | **INMP441** | `SCK` | **`GPIO 4`** | `J1 - Pin 4` | Cấp `VDD = 3.3V` (`J1-1`), `GND`, chân `L/R` nối `GND` (kênh Left). Qua socket `JST-PH 6P`. |
| **I2S1 RX (Mic)** | **INMP441** | `WS` | **`GPIO 5`** | `J1 - Pin 5` | Đặt liền kề `GPIO 4` giúp đi dây song song cực ngắn. |
| **I2S1 RX (Mic)** | **INMP441** | `SD` | **`GPIO 6`** | `J1 - Pin 6` | Dữ liệu PCM 16kHz vào ESP32-S3. |
| **Amp Control** | **MAX98357A** | `SD` *(Tùy chọn)* | **`GPIO 7`** | `J1 - Pin 7` | Điều khiển Shutdown/Mute phần cứng (HIGH khi phát, LOW khi nghỉ chống sôi loa; để hở trên breadboard vẫn chạy nhờ trở kéo lên sẵn trên module). |
| **I2S0 TX (Loa)** | **MAX98357A** | `BCLK` | **`GPIO 15`** | `J1 - Pin 8` | Cấp `VIN = 5V_SYS` (sau công tắc `SS-12D06G5`), lọc bằng tụ `1000µF 6.3V` sát chân. |
| **I2S0 TX (Loa)** | **MAX98357A** | `LRC` | **`GPIO 16`** | `J1 - Pin 9` | Liền kề `GPIO 15`. |
| **I2S0 TX (Loa)** | **MAX98357A** | `DIN` | **`GPIO 17`** | `J1 - Pin 10` | Dữ liệu PCM 24kHz xuất ra khuếch đại Class-D. |
| **I2C0 (Màn hình)**| **OLED 0.96"** | `SDA` | **`GPIO 8`** | `J1 - Pin 12` | Chân I2C mặc định của core ESP32-S3; cấp `VCC = 3.3V`, qua socket `JST-PH 4P`. |
| **I2C0 (Màn hình)**| **OLED 0.96"** | `SCL` | **`GPIO 9`** | `J1 - Pin 15` | Bỏ qua `J1-13 (GPIO 3)` và `J1-14 (GPIO 46)` là chân Strapping! |
| **Touch Input** | **TTP223B** | `SIG (I/O)` | **`GPIO 10`** | `J1 - Pin 16` | Active-HIGH mặc định; cấp `VCC = 3.3V`, qua socket `JST-PH 3P`. |
| **Nguồn Hệ thống**| **5V Boost** | `5V_SYS` | **`5V / VIN`** | `J1 - Pin 21` | Nguồn 5V từ mạch sạc/boost qua công tắc `SS-12D06G5` cấp chung cho ESP32-S3 & MAX98357A. |

---

## 4. Thiết kế Mô hình Dữ liệu & Máy Trạng thái (Data Model & State Schema)

### 4.1. Máy Trạng thái Tương tác Half-Duplex (`RobotState`)
```mermaid
stateDiagram-v2
    [*] --> BOOT: Cấp nguồn / Bật công tắc SS-12D06G5
    BOOT --> IDLE: Wi-Fi Connected & Gemini WSS setupComplete
    BOOT --> ERROR: Lỗi Wi-Fi / Sai API Key
    ERROR --> BOOT: Tự động thử lại (Auto-reconnect)
    IDLE --> LISTENING: Chạm TTP223B (Mở thu Mic 16kHz)
    LISTENING --> PROCESSING: Chạm TTP223B (Khóa Mic + gửi audioStreamEnd=true)
    LISTENING --> IDLE: Chạm giữ >= 2s (Hủy lượt nói)
    PROCESSING --> SPEAKING: Nhận gói PCM 24kHz đầu tiên từ serverContent
    PROCESSING --> IDLE: Nhận turnComplete mà không có audio / Timeout 15s
    SPEAKING --> IDLE: Nhận turnComplete & Phát cạn Speaker RingBuffer
    SPEAKING --> LISTENING: Chạm TTP223B (Barge-in: Xóa sạch buffer loa ngay lập tức + Mở Mic)
```

### 4.2. Cấu trúc Dữ liệu Cốt lõi trong Firmware (`app_state.h`)
```cpp
enum class RobotState : uint8_t {
    BOOT = 0,       // Đang kết nối Wi-Fi & thiết lập phiên WSS Gemini Live
    IDLE,           // Nghỉ ngơi, chớp mắt tự nhiên, khóa đường gửi Mic
    LISTENING,      // Mở mắt chăm chú, stream PCM 16kHz lên Gemini
    PROCESSING,     // Đã gửi audioStreamEnd, mắt suy nghĩ chờ phản hồi
    SPEAKING,       // Đang phát PCM 24kHz ra loa, mắt nhấp nháy theo biên độ RMS
    ERROR           // Mất mạng / lỗi WSS, hiển thị trạng thái kết nối lại
};
```

---

## 5. Hợp đồng Giao tiếp Gemini Live API (`BidiGenerateContent` WSS Contract)

- **Endpoint**:
  `wss://generativelanguage.googleapis.com/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=<GEMINI_API_KEY>`
- **1. Gói khởi tạo phiên (`Client -> Server` ngay khi mở WebSocket)**:
  ```json
  {
    "setup": {
      "model": "models/gemini-3.8-live",
      "generationConfig": {
        "responseModalities": ["AUDIO"],
        "speechConfig": {
          "voiceConfig": {
            "prebuiltVoiceConfig": {
              "voiceName": "Leda"
            }
          }
        }
      },
      "systemInstruction": {
        "parts": [
          {
            "text": "Bạn là một trợ lý robot để bàn tí hon cực kỳ dễ thương, thông minh và lanh lợi. Hãy luôn xưng 'em' hoặc 'bé', trả lời bằng tiếng Việt tự nhiên, ấm áp, ngắn gọn trong 1 đến 3 câu để phù hợp giao tiếp giọng nói."
          }
        ]
      }
    }
  }
  ```
- **2. Gói xác nhận sẵn sàng (`Server -> Client`)**:
  `{"setupComplete": {}}` $\rightarrow$ Chuyển trạng thái từ `BOOT` sang `IDLE`.
- **3. Luồng gửi giọng nói khi ở `LISTENING` (`Client -> Server`)**:
  Đọc mỗi khung `1024 mẫu` (`2048 bytes` ~ `64ms` ở `16kHz`), mã hóa Base64 và gửi:
  ```json
  {
    "realtimeInput": {
      "audio": {
        "mimeType": "audio/pcm;rate=16000",
        "data": "<BASE64_PCM_16KHZ>"
      }
    }
  }
  ```
- **4. Tín hiệu kết thúc câu nói khi sang `PROCESSING` (`Client -> Server`)**:
  ```json
  {
    "realtimeInput": {
      "audioStreamEnd": true
    }
  }
  ```
- **5. Nhận luồng âm thanh phản hồi (`Server -> Client`)**:
  Trích xuất mảng `serverContent.modelTurn.parts[*].inlineData.data` (Base64 PCM `24000 Hz`), giải mã trực tiếp bằng `mbedtls_base64_decode` đẩy vào `Speaker RingBuffer` trên PSRAM; theo dõi cờ `serverContent.turnComplete == true` để kết thúc lượt nói sau khi loa phát hết mẫu tồn đọng.

---

## 6. Điểm Lưu ý Kỹ thuật & Kế hoạch Kiểm chứng (Verification Plan)
- **Điểm cần lưu ý (Technical Gotchas)**:
  1. **Ghép mảnh khung WebSocket (Frame Fragmentation)**: Các gói JSON chứa âm thanh từ Gemini Live API thường nặng `12 KB - 48 KB` và gửi dưới dạng **Binary WebSocket Frame (`opcode = 2`)** chứa chuỗi UTF-8 JSON. Trong `esp_websocket_client`, bắt buộc dùng `data->payload_offset` và `data->payload_len` để ghép đủ toàn bộ gói vào vùng đệm PSRAM trước khi gọi `deserializeJson()`.
  2. **ArduinoJson PSRAM Allocator**: Cung cấp custom `SpiRamAllocator` cho `JsonDocument` (ArduinoJson v7) để việc phân tích cú pháp JSON lớn không chạm vào Heap nội bộ của ESP32-S3.
  3. **Jumper `5V IN-OUT` trên bo YD-ESP32-S3**: Một số bo clone YD-ESP32-S3 N16R8 tách chân `5V` khỏi đường nguồn USB bằng mối hàn `IN-OUT` ở mặt dưới; tài liệu phần cứng sẽ ghi chú rõ điểm này để khi cấp nguồn từ pin qua chân `J1-21 (5V)` bo khởi động 100%.
- **Cách kiểm chứng tự động ngay trên máy**:
  1. Chạy `C:\Users\VNJ\.platformio\penv\Scripts\pio.exe run` tại thư mục `firmware/` để tải đầy đủ toolchain/libraries và biên dịch ra file nhị phân `firmware.bin` thành công với `0 errors`.
  2. Chạy `python -m py_compile python_prototype/live_test.py` kiểm chứng cú pháp script Python.
  3. Chạy kiểm toán chéo (`speckit-analyze`) xác nhận toàn bộ yêu cầu, mã chân và tài liệu khớp nhau 100%.
