# Danh sách Công việc (Actionable Tasks): Hoàn thiện Trợ lý Giọng nói AI Để bàn DIY ESP32-S3

> **Feature Slug**: `01-diy-ai-voice-assistant` | **Ngày tạo**: 2026-11-27
> **Đầu vào**: `specs/01-diy-ai-voice-assistant/spec.md`, `specs/01-diy-ai-voice-assistant/plan.md`
> **Chú thích nhãn**:
> - `[P]`: Task độc lập trên các file khác nhau, có thể thực hiện song song.
> - `[US1]`: Hội thoại Giọng nói 2 Chiều Độc lập trên ESP32-S3 (P1 - MVP)
> - `[US2]`: Biểu cảm Đôi mắt Chibi Đồng bộ Trạng thái trên OLED 0.96" (P2)
> - `[US3]`: Hồ sơ Thiết kế Carrier PCB EasyEDA & Hộp Mica Trong suốt (P2)
> - `[US4]`: Bộ Công cụ Prototype Python & Tài liệu Mã nguồn mở GitHub (P3)

---

## Phase 1: Khởi tạo Cấu trúc Dự án, Bảo mật & Chốt Pinout (Setup)
*Mục tiêu: Thiết lập nền móng repo an toàn khóa bảo mật và khóa chặt sơ đồ chân GPIO sạch xung đột.*

- [x] T001 [P] Tạo tệp `.gitignore` bảo vệ `secrets.h`, `.env`, `.pio/` và tệp tạm tại `.gitignore`
- [x] T002 [P] Tạo giấy phép mã nguồn mở MIT tại `LICENSE`
- [x] T003 [P] [US3] Lập bảng phân chân GPIO chuẩn ESP32-S3 N16R8 & hướng dẫn cắm Breadboard tại `hardware/pinout_map.md`
- [x] T004 [P] Khởi tạo cấu hình PlatformIO cho ESP32-S3 N16R8 (`qio_opi`, 16MB Flash, 8MB Octal PSRAM) tại `firmware/platformio.ini` và bảng phân vùng `firmware/partitions_16mb.csv`

---

## Phase 2: Tầng Nền tảng Cốt lõi Firmware (Foundational Types & PSRAM Core)
*Mục tiêu: Xây dựng hệ thống hằng số cấu hình, trạng thái dùng chung và bộ đệm vòng trên 8MB Octal PSRAM.*

- [x] T005 Định nghĩa toàn bộ hằng số Pinout GPIO, tham số Audio PCM, kích thước PSRAM và cấu hình Gemini Live tại `firmware/include/config.h` và mẫu bảo mật tại `firmware/include/secrets.example.h`
- [x] T006 [P] Định nghĩa `RobotState`, sự kiện nút chạm và cấu trúc trạng thái chia sẻ an toàn đa luồng tại `firmware/include/app_state.h`
- [x] T007 [P] Xây dựng lớp `PsramRingBuffer` cấp phát trực tiếp trên Octal PSRAM (`MALLOC_CAP_SPIRAM`) kèm đồng bộ spinlock/mutex nhẹ tại `firmware/include/psram_ring_buffer.h`

> **Checkpoint Phase 2**: Đảm bảo toàn bộ cấu hình chân và cấu trúc vùng nhớ PSRAM sẵn sàng cho các module phần cứng và mạng.

---

## Phase 3: User Story 1 - Hội thoại Giọng nói 2 Chiều Độc lập trên ESP32-S3 (Priority: P1 - MVP) 🎯
*Mục tiêu: Hoàn thiện luồng thu/phát I2S kép, cảm biến chạm TTP223B, kết nối Direct WSS Gemini Live API và máy trạng thái Half-Duplex + Barge-in.*

- [x] T008 [P] [US1] Triển khai `TouchButton` xử lý đọc cảm biến chạm TTP223B (chống dội, phát hiện Single Tap & Long Press) tại `firmware/include/touch_button.h` và `firmware/src/touch_button.cpp`
- [x] T009 [P] [US1] Triển khai `AudioManager` quản lý song song `I2S_NUM_1` (INMP441 16kHz) và `I2S_NUM_0` (MAX98357A 24kHz), tính biên độ RMS và xóa tức thì DMA khi Barge-in tại `firmware/include/audio_manager.h` và `firmware/src/audio_manager.cpp`
- [x] T010 [US1] Triển khai `GeminiLiveClient` kết nối TLS WSS trực tiếp (`esp_websocket_client` + `esp_crt_bundle`), ghép mảnh khung lớn trên PSRAM, mã hóa/giải mã Base64 PCM và gửi/nhận JSON `BidiGenerateContent` tại `firmware/include/gemini_live_client.h` và `firmware/src/gemini_live_client.cpp`
- [x] T011 [US1] Xây dựng bộ điều phối trung tâm Dual-Core FreeRTOS và máy trạng thái Half-Duplex (`BOOT`, `IDLE`, `LISTENING`, `PROCESSING`, `SPEAKING`, `ERROR`) tại `firmware/src/main.cpp`

> **Checkpoint MVP (Phase 3)**: Kiểm chứng toàn bộ luồng hội thoại giọng nói và Barge-in liên kết chặt chẽ trong Firmware.

---

## Phase 4: User Story 2 - Biểu cảm Đôi mắt Chibi trên OLED 0.96" (Priority: P2)
*Mục tiêu: Thổi hồn cho robot bằng đồ họa mắt Chibi 60FPS mượt mà đồng bộ trạng thái và nhịp âm thanh.*

- [x] T012 [US2] Thiết kế và triển khai engine đồ họa thủ tục `OledEyes` trên SSD1306 (chớp mắt tự nhiên, liếc mắt, mở to lắng nghe, xoay suy nghĩ, cười nhún theo RMS giọng nói, báo lỗi) tại `firmware/include/oled_eyes.h` và `firmware/src/oled_eyes.cpp`
- [x] T013 [US2] Chạy biên dịch kiểm chứng thực tế dự án PlatformIO (`pio run`) tại `firmware/` và xử lý triệt để mọi lỗi/cảnh báo biên dịch phát sinh

> **Checkpoint Phase 4**: Xác nhận Firmware hoàn chỉnh cả âm thanh AI lẫn đồ họa OLED biên dịch sạch `SUCCESS` ra `firmware.bin`.

---

## Phase 5: User Story 3 - Hồ sơ Thiết kế Carrier PCB EasyEDA & Vỏ Hộp Mica (Priority: P2)
*Mục tiêu: Cung cấp đầy đủ dữ liệu kỹ thuật chính xác tới từng milimet để đặt mạch PCB và gia công lắp ráp hộp Mica.*

- [x] T014 [P] [US3] Lập bảng BOM chuẩn kèm mã linh kiện tham chiếu LCSC, thông số kỹ thuật và tên Footprint chính xác trên EasyEDA tại `hardware/bom_lcsc_easyeda.csv`
- [x] T015 [P] [US3] Biên soạn tài liệu thiết kế Carrier PCB `74x48mm` 2 lớp trên EasyEDA (Schematic Netlist, tọa độ đặt linh kiện mặt Top/Bottom, vùng Keep-out anten, đường mạch nguồn/I2S và kiểm tra DRC) tại `hardware/easyeda_pcb_guide.md`
- [x] T016 [P] [US3] Biên soạn bản vẽ cắt thủ công 6 tấm hộp Mica trong suốt 3mm ghép trụ đồng M3, vị trí khoan lỗ loa 2828, cách âm mic INMP441 và quy trình lắp ráp hoàn thiện tại `hardware/acrylic_enclosure_guide.md`

---

## Phase 6: User Story 4 - Bộ Prototype Python, Tài liệu GitHub & Nghiệm thu Tổng thể (Priority: P3)
*Mục tiêu: Đóng gói hoàn hảo dự án cho cộng đồng mã nguồn mở và kiểm chứng chéo toàn bộ sản phẩm.*

- [x] T017 [P] [US4] Tạo bộ công cụ test nhanh trên máy tính gồm `python_prototype/requirements.txt`, `python_prototype/.env.example` và script chuẩn hóa `python_prototype/live_test.py`
- [x] T018 [US4] Viết tài liệu tổng thể `README.md` chuẩn dự án GitHub Open-Source (giới thiệu, sơ đồ kiến trúc Mermaid, bảng BOM, Pinout, hướng dẫn 4 giai đoạn từ Breadboard tới hoàn thiện) tại `README.md`
- [x] T019 Chạy kiểm tra cú pháp `live_test.py`, chạy lại `pio run` xác nhận bản cuối và đối chiếu nghiệm thu toàn bộ tiêu chí `SC-001..SC-004`
