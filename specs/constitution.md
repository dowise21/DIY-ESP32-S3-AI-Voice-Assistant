# Hiến pháp Dự án (Project Constitution): DIY ESP32-S3 AI Voice Assistant

> **Version**: 1.0.0 | **Khởi tạo**: 2026-11-27 | **Cập nhật lần cuối**: 2026-11-27
> Tài liệu này là nguồn sự thật tối cao (Single Source of Truth) về kiến trúc phần cứng, firmware, giao thức AI và thẩm mỹ thiết kế của dự án. Mọi bản `spec.md`, `plan.md`, `tasks.md`, mã nguồn và bản vẽ kỹ thuật **BẮT BUỘC** phải tuân thủ các nguyên tắc dưới đây.

---

## 1. Tầm nhìn & "Vibe" Cốt lõi (Product Vibe & Vision)
- **Mục tiêu cốt lõi**: Xây dựng trợ lý giọng nói AI để bàn nhỏ gọn (DIY IoT Open-Source), trò chuyện tiếng Việt 2 chiều độ trễ thấp trực tiếp qua **Gemini Live API**, chạy pin độc lập trên **ESP32-S3 N16R8**, đóng gói thẩm mỹ trong hộp mica trong suốt ghép trụ đồng M3 cùng Carrier PCB đen mờ gọn sạch dây.
- **UI/UX Vibe & Thẩm mỹ Vật lý**:
  - **Nhân cách AI**: Robot chibi thân thiện, lanh lợi, ấm áp, trả lời ngắn gọn súc tích bằng tiếng Việt (xưng *"bé"* hoặc *"em"*), giọng nói tự nhiên (`Leda`, `Zephyr`, `Puck`, `Kore`).
  - **Giao diện Mắt OLED 0.96"**: Đôi mắt chibi biểu cảm mượt mà ($\ge 30$ FPS), phản hồi tức thì từng chuyển đổi trạng thái (`BOOT`, `IDLE`, `LISTENING`, `PROCESSING`, `SPEAKING`, `ERROR`), có chớp mắt tự nhiên và nhấp nháy theo biên độ âm thanh khi nói.
  - **Thẩm mỹ Phần cứng (Cyber-Minimalist DIY)**: Carrier PCB 2 lớp phủ sơn **Matte Black** khoe đường mạch sạch sẽ qua lớp vỏ **Mica trong suốt** cắt thủ công và trụ đồng vàng M3.

---

## 2. Tech Stack & BOM Chính thức (Approved Hardware & Software Stack)

### 2.1. Phần cứng Đã chốt (Immutable BOM)
- **MCU**: **ESP32-S3 N16R8** (44-pin `2x22`, 16MB Flash, 8MB Octal PSRAM, 2 cổng Type-C) — **BẮT BUỘC** cắm qua 2 hàng Header cái `2.54mm (1x22)`, **TUYỆT ĐỐI KHÔNG** hàn chết lên PCB.
- **Thu âm (Audio Input)**: **INMP441** (I2S MEMS, `16kHz, 16-bit, Mono`), đặt tách xa loa và lót mút tiêu âm chống dội âm cơ học.
- **Khuếch đại & Loa (Audio Output)**: **MAX98357A** (I2S Class-D cắm Header cái `1x7`, phát `24kHz, 16-bit, Mono`) kéo **Loa khoang 2828 4Ω 3W** (`28x28x9.9 mm`, jack `MX1.25 2P` bắt vít lên tấm mica lưng).
- **Hiển thị & Tương tác**: **OLED 0.96" I2C (SSD1306)** qua socket `JST-PH 4P` và cảm biến chạm **TTP223B Mini** qua socket `JST-PH 3P`.
- **Hệ thống Nguồn**: Pin **18650 2000mAh 3.7V 3C** (kèm mạch bảo vệ, jack `PH2.0 2P`, gắn mặt Bottom bằng 2 dây rút nhựa) + **Mạch sạc & Boost Type-C 5V 2A** (đặt lọt lòng dưới bụng ESP32-S3) + Công tắc gạt ngang **SS-12D06G5** + Tụ hóa lọc nguồn **1000µF 6.3V** đặt sát MAX98357A.
- **Các hạng mục ĐÃ LOẠI BỎ (TUYỆT ĐỐI KHÔNG đưa lại vào thiết kế)**: Loa tròn 50mm, đèn LED ống 6x30mm, servo pan-tilt, màn hình IPS 240x240.

### 2.2. Phần mềm & Firmware Stack
- **Môi trường Firmware**: **PlatformIO** (`espressif32`, framework `arduino` kết hợp ESP-IDF native drivers).
- **Kiến trúc Kết nối AI**: **Direct WSS độc lập trên ESP32-S3** tới endpoint **Gemini Live API (`v1beta` `BidiGenerateContent`)**, model mặc định `models/gemini-3.8-live` (có thể cấu hình linh hoạt trong `config.h`).
- **Thư viện Firmware Chính thức**:
  - ESP-IDF v5 / Arduino-ESP32 v3.x Native: `NetworkClientSecure` (`useBuiltinCACertBundle()` TLS tự động không cần hardcode chứng chỉ hết hạn) + bộ xử lý RFC 6455 WebSocket trên PSRAM, `driver/i2s_std.h`, `mbedtls/base64.h`, FreeRTOS primitives.
  - Thư viện quản lý qua `platformio.ini`: `bblanchon/ArduinoJson` (`^7.2.0`), `adafruit/Adafruit SSD1306` (`^2.5.13`), `adafruit/Adafruit GFX Library` (`^1.11.11`).
- **Prototype trên Máy tính**: Python 3.10+ (`google-genai`, `pyaudio`, `python-dotenv`) lưu tại `python_prototype/` phục vụ kiểm thử nhanh API Key và giọng nói.

---

## 3. Nguyên tắc Kiến trúc & Ràng buộc Kỹ thuật Bất khả xâm phạm
1. **Bảo vệ Chân Octal PSRAM & Strapping Pins**:
   - **TUYỆT ĐỐI KHÔNG** gán bất kỳ ngoại vi nào vào **GPIO 33, 34, 35, 36, 37** (dành riêng cho bus Octal PSRAM 8MB trên N16R8).
   - **TUYỆT ĐỐI KHÔNG** dùng các chân Strapping (**GPIO 0, 3, 45, 46**), chân USB Native (**GPIO 19, 20**) hoặc UART0 (**GPIO 43, 44**) cho I2S/I2C/Touch.
2. **Tận dụng 8MB Octal PSRAM & Phân tách Đa nhân (Dual-Core FreeRTOS)**:
   - Mọi bộ đệm lớn (Audio RingBuffer, WebSocket Payload Reassembly Buffer, JSON Document) **BẮT BUỘC** cấp phát trên `PSRAM` (`heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`), giữ SRAM nội bộ thông thoáng cho Wi-Fi/TLS stack.
   - Tách luồng thời gian thực: **Core 0** xử lý Network/WebSocket/Audio I2S streaming; **Core 1** xử lý UI OLED 60FPS & Touch State Machine để hiệu ứng mắt không bao giờ bị khựng khi đang tải mạng.
3. **Cơ chế Half-Duplex Tap-to-Toggle & Barge-in**:
   - **BẮT BUỘC** khóa đường thu mic (`IDLE` và `SPEAKING` không đẩy gói PCM lên WebSocket) để triệt tiêu hoàn toàn hiện tượng vọng âm (Acoustic Feedback Loop) trong hộp nhỏ.
   - Khi đang ở `SPEAKING` mà người dùng chạm TTP223B: **BẮT BUỘC** thực hiện **Barge-in** — xóa sạch bộ đệm phát loa ngay lập tức (`i2s_zero_dma_buffer` + clear RingBuffer) và chuyển sang `LISTENING`.
4. **Tính Mô-đun (Single Responsibility)**:
   - Mỗi module phần cứng/giao thức tách riêng cặp `.h` / `.cpp` rõ ràng (`audio_manager`, `oled_eyes`, `touch_button`, `gemini_live_client`, `psram_ring_buffer`), không dồn toàn bộ logic vào `main.cpp` quá 300 dòng.
5. **Quy tắc Thiết kế Carrier PCB**:
   - Kích thước bo `74 mm x 48 mm` (nằm trong dải `72-75 x 48 mm`), 2 lớp, phủ đồng GND 2 mặt, đường nguồn `5V/GND` rộng `0.8 - 1.0 mm`, đường tín hiệu `0.25 - 0.3 mm`.
   - **BẮT BUỘC** chừa vùng trống Keep-out (cấm phủ đồng và cấm đi dây cả mặt Top lẫn Bottom) ngay dưới anten PCB của ESP32-S3.

---

## 4. Quy chuẩn Bảo mật (Security Guardrails)
- **TUYỆT ĐỐI KHÔNG** commit `GEMINI_API_KEY`, `WIFI_SSID`, hay `WIFI_PASSWORD` thật vào Git.
- Chỉ cung cấp tệp mẫu `firmware/include/secrets.example.h` và `python_prototype/.env.example`; đưa `firmware/include/secrets.h` và `.env` vào `.gitignore` ngay từ đầu.

---

## 5. Quy trình Làm việc Spec-Kit Vibe
- Mọi hạng mục từ Firmware, Python Prototype đến Thiết kế PCB & Vỏ Mica đều được đối chiếu chặt chẽ với `specs/01-diy-ai-voice-assistant/` (`spec.md` $\rightarrow$ `plan.md` $\rightarrow$ `tasks.md`).
- Mã nguồn C++ phải được kiểm chứng biên dịch thực tế (`pio run`) sạch lỗi trước khi đánh dấu hoàn thành `[x]` trong `tasks.md`.
