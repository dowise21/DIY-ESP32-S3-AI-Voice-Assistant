# PROJECT CONTEXT: DIY ESP32-S3 AI Voice Assistant

## 1. Mục tiêu & Quy trình phát triển
- **Sản phẩm:** Trợ lý giọng nói AI để bàn nhỏ gọn (DIY IoT), giao tiếp 2 chiều độ trễ thấp qua **Gemini Live API**, hiển thị biểu cảm mắt trên màn OLED, đóng gói trong **hộp mica trong suốt cắt thủ công** (ghép trụ đồng M3), thiết kế **Carrier PCB riêng trên EasyEDA**, và dự kiến viết tài liệu mã nguồn mở trên GitHub.
- **Quy trình thực hiện theo giai đoạn (Phased Workflow):**
  1. **Giai đoạn 1 (Breadboard & Prototype):** Test luồng Gemini Live API bằng Python trên laptop; test từng module phần cứng trên breadboard bằng nguồn USB laptop trước khi ghép pin.
  2. **Giai đoạn 2 (Firmware ESP32-S3):** Chuyển logic giao tiếp âm thanh và trạng thái sang C++ (Arduino IDE / PlatformIO) trên ESP32-S3.
  3. **Giai đoạn 3 (Thiết kế PCB - EasyEDA):** Vẽ Carrier PCB 2 lớp gọn gàng, sạch dây.
  4. **Giai đoạn 4 (Hoàn thiện vỏ & GitHub):** Lắp hoàn thiện vào hộp mica trong suốt và đóng gói tài liệu mã nguồn mở.

---

## 2. Phần cứng đã chốt (Finalized BOM & Ràng buộc)

| Hạng mục | Linh kiện đã chốt | Ràng buộc lắp đặt & Ghi chú kỹ thuật |
| :--- | :--- | :--- |
| **Vi điều khiển** | **ESP32-S3 N16R8** (16MB Flash, 8MB Octal PSRAM, 2 cổng Type-C) | **Bắt buộc cắm qua 2 hàng Header cái 2.54mm (1x22)**, không hàn chết lên PCB. |
| **Micro** | **INMP441** (I2S MEMS) | Thu âm chuẩn `16kHz, 16-bit, Mono`. Cần đặt tách xa loa và lót mút cách âm để chống vọng. |
| **Mạch khuếch đại** | **MAX98357A** (I2S Class-D) | Phát chuẩn `24kHz, 16-bit, Mono`. Cắm qua Header cái 1x7 trên PCB. |
| **Loa** | **Loa khoang 2828 4Ω 3W** (`28 x 28 x 9.9 mm`, sẵn đầu jack `MX1.25 2P`) | **Không gắn lên PCB.** Bắt vít trực tiếp lên tấm mica lưng (2 tai chéo), đi dây ngắn cắm vào jack `MX1.25` (hoặc pad hàn) trên PCB. |
| **Màn hình** | **OLED 0.96" I2C** (SSD1306) | Hiển thị biểu cảm mắt chibi theo trạng thái AI. Nối dây qua socket `JST-PH 4P`. |
| **Cảm biến chạm** | **TTP223B Mini** | Dùng làm nút cảm ứng chạm (bật/tắt mic và ngắt lời AI). Nối qua socket `JST-PH 3P`. |
| **Pin** | **18650 2000mAh 3.7V 3C** (kèm mạch bảo vệ & jack `PH2.0 2P`, cỡ `18.5 x 66 mm`) | **Gắn ở mặt sau (Bottom) của PCB** bằng 2 dây rút nhựa luồn qua rãnh trên bo, tránh vùng dưới anten Wi-Fi. |
| **Mạch sạc & Boost** | **Mạch sạc Lithium Type-C 5V 2A** | **Đặt nằm gọn dưới bụng ESP32-S3** (lọt giữa 2 hàng header cái), hàn sát bo PCB, dán băng keo cách điện mặt trên, đặt gần phía cổng Type-C (tránh xa đầu anten). |
| **Công tắc nguồn** | **Công tắc gạt ngang SS-12D06G5** | Đặt sát mép hông PCB để cần gạt chĩa ra ngoài vỏ mica. Ngắt/mở đường `OUT+` (5V) từ mạch sạc ra hệ thống. |
| **Tụ lọc nguồn** | **Tụ hóa 1000uF 6.3V** (`8 x 12.5 mm`, xuyên lỗ) | Đặt sát cụm nguồn `5V-GND` của MAX98357A để chống sụt áp, rè tiếng hoặc reset ESP32 khi loa đánh lớn. Có thể bẻ nằm ngang để hạ chiều cao. |

- **Các phương án ĐÃ LOẠI BỎ (không đưa lại vào thiết kế):**
  - Không dùng loa tròn 50mm (quá dày cho hộp mica).
  - Không dùng 2 đèn LED ống 6x30mm.
  - Không dùng servo pan-tilt hay màn IPS 240x240 (giữ nguyên hộp mica tĩnh và OLED 0.96").

---

## 3. Thiết kế Carrier PCB hiện tại (EasyEDA)
- **Kích thước mục tiêu:** ~`72-75 mm x 48 mm` (đủ ôm pin 18650 dài 66 mm ở mặt sau và 4 lỗ bắt trụ đồng M3 đường kính 3.2mm ở 4 góc).
- **Quy cách mạch:** 2 lớp, sơn phủ đen mờ (Matte Black), phủ đồng GND 2 mặt, **chừa vùng trống (Keep-out) hoàn toàn dưới anten Wi-Fi ESP32-S3**.
- **Độ rộng đường mạch:** Nguồn `5V` và `GND` rộng `0.8-1.0 mm`; tín hiệu I2S/I2C rộng `0.25-0.3 mm`.

### Mặt trên (Top)

    ┌────────────────────────── ~72-75 mm ───────────────────────────┐
    │ (O)  [ VÙNG TRỐNG ANTEN WI-FI - KHÔNG ĐỔ ĐỒNG / ĐI DÂY ]   (O) │
    │      ┌──────────────────────────────────────────────────┐      │
    │      │            ESP32-S3 N16R8 (Header 22P)           │      │
    │      │  ┌────────────────────────────────────────────┐  │      │
    │ ~48  │  │  Mạch sạc Type-C 5V 2A (nằm dưới bụng)     │  │      │
    │ mm   │  └─────────────────────────[Cổng sạc Type-C]──┘  │      │
    │      │ ─[Header cái 22P trái]    [Header cái 22P phải]─ │      │
    │      └────────────────────────────[2x Type-C]───────────┘      │
    │                                                                │
    │  ┌────────────┐  ┌──────────┐  [Tụ 1000uF 6.3V]   ┌─────────┐  │
    │  │ MAX98357A  │  │ Jack Loa │  (8x12.5mm, +/-)    │SS-12D06 │  │ <- Gạt ra hông
    │  │(Header 7P) │  │(1.25/2.0)│  (có thể bẻ ngang)  │G5 ON/OFF│  │
    │  └────────────┘  └──────────┘                     └─────────┘  │
    │                                                                │
    │ (O)  [PH-3P Sạc]    [PH-3P Touch]    [PH-4P OLED 0.96"]    (O) │
    └────────────────────────────────────────────────────────────────┘

### Mặt sau (Bottom)

    ┌────────────────────────── ~72-75 mm ───────────────────────────┐
    │ (O)  [ Vùng trống dưới anten - tránh đặt pin kim loại ]    (O) │
    │                                                                │
    │      ┌──────────────────────────────────────────────────┐      │
    │ ~48  │ [Rãnh]    Pin 18650 (18.5 x 66 mm, 3.7V)  [Rãnh] │      │
    │ mm   │ [Rãnh]    (cố định bằng 2 dây rút nhựa)   [Rãnh] │      │
    │      └──────────────────────────────────────────────────┘      │
    │                ^                                               │
    │                └─ Dây pin PH-2P cắm vào socket ngay cạnh       │
    │                                                                │
    │ (O)  [PH-2P Pin]  [GND chung + 5V qua công tắc SS-12D06]   (O) │
    └────────────────────────────────────────────────────────────────┘

---

## 4. Kiến trúc Phần mềm & Gemini Live API
- **API & Model:** **Gemini Live API** (`v1beta`, WebSocket 2 chiều `BidiGenerateContent`), model `gemini-3.8-live`.
- **Chuẩn âm thanh (không dùng header WAV):**
  - **Đầu vào (Mic -> AI):** Raw PCM `16000 Hz`, `16-bit`, `Mono` (`audio/pcm;rate=16000`).
  - **Đầu ra (AI -> Loa):** Raw PCM `24000 Hz`, `16-bit`, `Mono`.
- **Tính cách & Giọng nói:** Trợ lý robot chibi thân thiện, lanh lợi, trả lời ngắn gọn bằng tiếng Việt (xưng "bé"/"em"). Các giọng đã thử và phù hợp: `Leda`, `Zephyr`, `Puck`, `Kore`.
- **Máy trạng thái tương tác (Half-Duplex Tap-to-Toggle - tránh hồi âm loa vào mic):**
  1. `IDLE`: Khóa mic (không gửi audio lên server).
  2. `LISTENING` (Chạm TTP223B lần 1 / Bấm Enter): Mở mic stream PCM 16kHz. Nếu AI đang nói dở -> xóa hàng đợi loa ngay lập tức (Barge-in) để nghe lượt mới.
  3. `PROCESSING` (Chạm TTP223B lần 2 / Bấm Enter): Ngắt mic, gửi tín hiệu kết thúc lượt (`audio_stream_end=True`).
  4. `SPEAKING`: Nhận luồng PCM 24kHz và phát ra MAX98357A (mic vẫn khóa trong lúc phát). Khi nhận `turn_complete` -> quay về `IDLE`.
- **Bảo mật:** `GEMINI_API_KEY` quản lý qua biến môi trường / file `.env` (Python) hoặc `secrets.h` (ESP32), bắt buộc đưa vào `.gitignore`.

---

## 5. Tiến độ hiện tại (Đã hoàn thành)
- Đã chốt toàn bộ linh kiện phần cứng, kiến trúc nguồn, kích thước và bố cục sơ bộ cho Carrier PCB.
- Đã tạo API Key trên Google AI Studio và viết + chạy thành công script test Python (`live_test.py` dùng SDK `google-genai` + `pyaudio`) trên laptop:
  - Mô phỏng cảm biến chạm TTP223B bằng phím `Enter`.
  - Đã xử lý dứt điểm lỗi vòng lặp hồi âm (acoustic feedback) và đổi giọng/ngắt quãng bằng cơ chế khóa mic khi AI đang nói.
  - Đã tinh chỉnh giọng nói và `system_instruction` theo phong cách robot dễ thương.

---

## 6. Lưu ý kỹ thuật quan trọng cho AI Agent khi code / thiết kế
1. **Ràng buộc chân ESP32-S3 N16R8 (Octal PSRAM):** Tuyệt đối **KHÔNG** gán ngoại vi vào **GPIO 35, 36, 37** (dùng cho Octal PSRAM) và hạn chế dùng các chân strapping (`GPIO 0, 3, 45, 46`) cho I2S/I2C để tránh lỗi boot.
2. **Tối ưu RAM trên ESP32-S3:** Tận dụng **8MB PSRAM** cho bộ đệm âm thanh WebSocket, Base64 và `ArduinoJson` (v7+) khi kết nối trực tiếp `WSS` (hoặc tùy chọn dùng chính Python làm WebSocket Bridge nội bộ truyền raw PCM để nhẹ tải cho ESP32).
3. **Thư viện đề xuất cho Firmware:** `esp_websocket_client` (hoặc `ArduinoWebsockets`), `ArduinoJson` v7, `mbedtls/base64.h`, `driver/i2s.h` (hoặc `ESP_I2S`), `Adafruit_SSD1306` / `U8g2`.
4. **Không tự ý thay đổi danh sách phần cứng đã chốt** trừ khi phát hiện xung đột kỹ thuật thực sự.

---

## 7. Nhiệm vụ tiếp theo (Next Steps)
1. **Chốt bảng phân chân GPIO (Pinout Map)** sạch xung đột cho ESP32-S3 N16R8 (I2S0 MAX98357A, I2S1 INMP441, I2C OLED 0.96", Digital Input TTP223B).
2. **Xây dựng Firmware C++ (PlatformIO/Arduino)** cho Giai đoạn 1 (Breadboard) và chọn giữa kiến trúc ESP32 gọi trực tiếp Gemini Live API hay đi qua Python Bridge Server.
3. **Viết module hiệu ứng mắt OLED 0.96"** đồng bộ với 4 trạng thái (`IDLE`, `LISTENING`, `PROCESSING`, `SPEAKING`).
4. **Lập bảng mã linh kiện / Footprint EasyEDA (LCSC)** để tiến hành vẽ Schematic và Layout PCB.