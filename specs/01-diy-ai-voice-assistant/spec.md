# Đặc tả Tính năng (Feature Specification): Hoàn thiện Trợ lý Giọng nói AI Để bàn DIY ESP32-S3

> **Feature Slug**: `01-diy-ai-voice-assistant` | **Ngày tạo**: 2026-11-27 | **Trạng thái**: Approved
> **Tài liệu liên quan**: `specs/constitution.md`, `project_context_diy_esp32_s3_ai_voice_assistant.md`

---

## 1. Tổng quan & Giá trị Cốt lõi (Overview & Vibe)
- **Bài toán cần giải quyết (Why)**: Người làm DIY muốn tự chế tạo một trợ lý giọng nói AI tiếng Việt để bàn nhỏ gọn, chạy pin độc lập không phụ thuộc máy tính, có độ trễ hội thoại thấp, không bị lỗi vọng âm loa-vào-mic trong không gian vỏ hộp nhỏ, đồng thời có thiết kế phần cứng sạch đẹp và tài liệu mở dễ làm theo từ A-Z ngay cả khi linh kiện đang trên đường về.
- **Giải pháp đề xuất (What)**: Hoàn thiện trọn gói hệ sinh thái dự án mã nguồn mở gồm:
  1. Bảng phân chân GPIO chuẩn xác, sạch xung đột cho ESP32-S3 N16R8.
  2. Firmware C++ PlatformIO kết nối trực tiếp (`Direct WSS`) tới **Gemini Live API** theo máy trạng thái Half-Duplex Tap-to-Toggle kèm hỗ trợ ngắt lời (Barge-in).
  3. Module đồ họa đôi mắt robot chibi sống động trên màn hình OLED 0.96".
  4. Bộ Python Prototype chuẩn hóa cho Giai đoạn test trên máy tính.
  5. Hồ sơ thiết kế Carrier PCB trên EasyEDA (BOM mã LCSC, Footprint, Netlist, kích thước & hướng dẫn đi dây) và bản vẽ cắt hộp Mica trong suốt ghép trụ đồng M3 kèm tài liệu GitHub hoàn chỉnh.
- **Trải nghiệm / Vibe mong đợi**: Chạm nhẹ cảm biến -> mắt robot mở to chăm chú lắng nghe -> chạm kết thúc câu -> mắt chuyển hiệu ứng suy nghĩ -> giọng tiếng Việt dễ thương vang lên rõ ràng cùng đôi mắt nhấp nháy sinh động theo nhịp nói.
- **Ngoài phạm vi (Out of Scope)**:
  - Không phát triển ứng dụng di động (iOS/Android) đi kèm.
  - Không dùng nhận diện từ khóa đánh thức liên tục (Wake-word DSP tốn pin và dễ nhiễu), giữ cơ chế chạm cảm ứng TTP223B chủ động.
  - Không tích hợp servo xoay đầu, đèn LED ống hay màn hình màu IPS.

---

## 2. User Stories & Kịch bản Nghiệm thu (Prioritized User Scenarios)

### Story 1: Hội thoại Giọng nói 2 Chiều Độc lập trên ESP32-S3 (Priority: P1 - MVP)
- **Mô tả**: Là **người dùng trợ lý để bàn**, tôi muốn **chạm cảm biến TTP223B để nói chuyện trực tiếp với Gemini Live API qua Wi-Fi và nghe phản hồi qua loa 2828** để **hỏi đáp rảnh tay bằng tiếng Việt mà không cần bật laptop**.
- **Tại sao là P1**: Đây là chức năng cốt lõi nhất quyết định giá trị sống còn của sản phẩm trợ lý giọng nói độc lập.
- **Kiểm thử độc lập (Independent Test)**: Biên dịch firmware qua PlatformIO thành công; khi cấp nguồn trên breadboard/PCB và cấu hình Wi-Fi + API Key, thiết bị kết nối thành công WSS `BidiGenerateContent`, thu PCM 16kHz khi chạm lần 1, kết thúc lượt khi chạm lần 2 và phát âm thanh PCM 24kHz rõ ràng không bị vọng âm.
- **Kịch bản Nghiệm thu (Acceptance Scenarios)**:
  1. **Given** thiết bị đã kết nối Wi-Fi, nhận `setupComplete` từ Gemini Live API và đang ở trạng thái `IDLE` (mic khóa), **When** người dùng chạm cảm biến TTP223B lần 1, **Then** thiết bị chuyển sang `LISTENING` và bắt đầu stream các gói Raw PCM `16kHz, 16-bit, Mono` lên Gemini Live API.
  2. **Given** thiết bị đang ở trạng thái `LISTENING`, **When** người dùng nói xong và chạm TTP223B lần 2, **Then** thiết bị ngắt thu mic ngay lập tức, gửi gói `{"realtimeInput": {"audioStreamEnd": true}}` và chuyển sang trạng thái `PROCESSING`.
  3. **Given** thiết bị đang ở `PROCESSING`, **When** server trả về các gói `serverContent.modelTurn` chứa dữ liệu PCM `24kHz`, **Then** thiết bị chuyển sang `SPEAKING`, giải mã Base64 vào bộ đệm PSRAM và phát mượt ra MAX98357A trong khi mic vẫn khóa, rồi tự động về `IDLE` khi nhận `turnComplete: true` và phát hết hàng đợi âm thanh.
  4. **Given** thiết bị đang phát giọng nói AI ở trạng thái `SPEAKING`, **When** người dùng chạm TTP223B để ngắt lời (Barge-in), **Then** thiết bị xóa sạch bộ đệm âm thanh loa trong vòng `< 50ms`, dừng tiếng nói cũ ngay lập tức và chuyển sang `LISTENING` để thu câu hỏi mới.

---

### Story 2: Biểu cảm Đôi mắt Chibi Đồng bộ Trạng thái trên OLED 0.96" (Priority: P2)
- **Mô tả**: Là **người dùng**, tôi muốn **nhìn thấy đôi mắt robot chibi trên màn hình OLED 0.96" thay đổi biểu cảm mượt mà theo từng trạng thái tương tác và nhịp nói của AI** để **cảm nhận thiết bị như một người bạn nhỏ sống động và biết rõ lúc nào robot đang nghe, đang nghĩ hay đang gặp lỗi**.
- **Kiểm thử độc lập**: Chạy module `OledEyes` qua các trạng thái `BOOT`, `IDLE`, `LISTENING`, `PROCESSING`, `SPEAKING`, `ERROR` và kiểm chứng tốc độ vẽ khung hình mượt, không gây trễ luồng âm thanh I2S.
- **Kịch bản Nghiệm thu (Acceptance Scenarios)**:
  1. **Given** robot ở trạng thái `IDLE`, **When** đặt yên trên bàn, **Then** đôi mắt chibi hiển thị cân đối, tự động chớp mắt ngẫu nhiên mỗi `3 - 6 giây` và liếc nhẹ tự nhiên.
  2. **Given** robot chuyển sang `LISTENING`, `PROCESSING`, hoặc `SPEAKING`, **When** trạng thái thay đổi, **Then** mắt chuyển sang mở to tập trung (`LISTENING`), nhìn lên/chuyển động suy nghĩ (`PROCESSING`), hoặc cười vui nhấp nháy độ mở mắt theo biên độ âm lượng thực tế (`SPEAKING`).
  3. **Given** mất kết nối Wi-Fi hoặc WebSocket lỗi, **When** hệ thống vào trạng thái `ERROR` / đang kết nối lại, **Then** màn hình hiển thị biểu cảm mắt chóng mặt/buồn kèm dòng trạng thái nhỏ gọn ở cạnh dưới để người dùng dễ chẩn đoán.

---

### Story 3: Hồ sơ Thiết kế Carrier PCB EasyEDA & Hộp Mica Trong suốt (Priority: P2)
- **Mô tả**: Là **người chế tạo phần cứng DIY**, tôi muốn có **bảng Pinout chuẩn, BOM kèm mã linh kiện LCSC/Footprint EasyEDA, hướng dẫn vẽ Schematic/Layout Carrier PCB 74x48mm và bản vẽ kích thước cắt 6 mặt vỏ hộp Mica trụ đồng M3** để **đặt mạch JLCPCB/tự cắt vỏ và hàn lắp chính xác ngay lần đầu khi linh kiện về**.
- **Kiểm thử độc lập**: Đối chiếu chéo 100% các chân trên Pinout Map, `config.h` trong Firmware, Netlist PCB EasyEDA và vị trí khoét lỗ trên bản vẽ hộp Mica không có bất kỳ xung đột kích thước hay sai lệch chân nào.
- **Kịch bản Nghiệm thu (Acceptance Scenarios)**:
  1. **Given** danh sách 10 hạng mục linh kiện đã chốt trong BOM, **When** người làm mở file `bom_lcsc_easyeda.csv` và `easyeda_pcb_guide.md`, **Then** tra cứu được ngay Footprint chuẩn trên EasyEDA, mã LCSC tham chiếu, bảng nối mạng (Netlist) từng chân và tọa độ bố trí trên bo `74 x 48 mm` có vùng Keep-out anten rõ ràng.
  2. **Given** kích thước thực tế của bo `74 x 48 mm`, pin 18650 mặt sau, ESP32-S3 cắm header mặt trước và loa 2828 gắn mặt lưng, **When** xem `acrylic_enclosure_guide.md`, **Then** có đủ kích thước dài x rộng của cả 6 tấm mica, đường kính & tọa độ tâm lỗ khoan M3, chiều cao trụ đồng phân tầng và lỗ khoét công tắc/cổng sạc/loa/mic/màn hình.

---

### Story 4: Bộ Công cụ Prototype Python & Tài liệu Mã nguồn mở GitHub (Priority: P3)
- **Mô tả**: Là **nhà phát triển cộng đồng tải repo trên GitHub**, tôi muốn có **script Python test nhanh trên laptop và tài liệu README hướng dẫn từng giai đoạn từ Breadboard đến hoàn thiện** để **dễ dàng kiểm chứng API Key trước khi nạp mạch và tái tạo thành công dự án**.
- **Kiểm thử độc lập**: Kiểm tra cú pháp `python_prototype/live_test.py` bằng Python compiler và đối chiếu `README.md` có đầy đủ sơ đồ kiến trúc, hướng dẫn cài đặt, bảng linh kiện và liên kết tới mọi tài liệu con.
- **Kịch bản Nghiệm thu (Acceptance Scenarios)**:
  1. **Given** người dùng mới clone repo về máy, **When** làm theo hướng dẫn trong `README.md`, **Then** có thể thiết lập `.env` chạy thử `live_test.py` trên laptop hoặc tạo `secrets.h` biên dịch nạp ngay firmware lên ESP32-S3 mà không thiếu bước nào.

---

## 3. Yêu cầu Chức năng (Functional Requirements)
- **FR-001**: Hệ thống **BẮT BUỘC** sử dụng bảng phân chân GPIO trên Header `J1` của ESP32-S3 N16R8 không chạm tới GPIO `33..37` (Octal PSRAM), `0, 3, 45, 46` (Strapping), `19, 20` (USB) và `43, 44` (UART0).
- **FR-002**: Firmware **BẮT BUỘC** khởi tạo đồng thời 2 bộ ngoại vi I2S độc lập: `I2S_NUM_1` thu âm từ INMP441 ở `16000 Hz, 16-bit, Mono` và `I2S_NUM_0` phát âm thanh ra MAX98357A ở `24000 Hz, 16-bit, Mono`.
- **FR-003**: Firmware **BẮT BUỘC** kết nối TLS bảo mật (`wss://`) trực tiếp tới Gemini Live API bằng `esp_crt_bundle_attach`, tự động gửi bản tin `setup` (cấu hình model, giọng đọc tiếng Việt, `systemInstruction`) và đợi `setupComplete` trước khi cho phép hội thoại.
- **FR-004**: Bộ xử lý WebSocket trên ESP32-S3 **BẮT BUỘC** ghép nối an toàn các khung dữ liệu phân mảnh (fragmented frames) trên bộ nhớ `PSRAM` và hỗ trợ cả khung Text (`0x01`) lẫn Binary UTF-8 JSON (`0x02`) từ Gemini Live API.
- **FR-005**: Cảm biến chạm TTP223B **BẮT BUỘC** có thuật toán chống dội (debounce `50ms`), hỗ trợ chạm đơn để chuyển trạng thái (`IDLE -> LISTENING -> PROCESSING` và `SPEAKING -> LISTENING` Barge-in) và chạm giữ (`>= 2 giây`) để hủy lượt hiện tại / khởi tạo lại phiên WebSocket khi cần.
- **FR-006**: Firmware **BẮT BUỘC** tự động kết nối lại Wi-Fi và phiên Gemini Live WebSocket (auto-reconnect với backoff hợp lý) nếu mạng chập chờn hoặc phiên hết thời gian chờ (idle timeout ~10-15 phút của server).
- **FR-007**: Module `OledEyes` **BẮT BUỘC** chạy trên task riêng biệt, vẽ đôi mắt bo góc chibi 128x64 mượt mà cho 6 trạng thái (`BOOT`, `IDLE`, `LISTENING`, `PROCESSING`, `SPEAKING`, `ERROR`) và phản ứng theo mức âm lượng RMS của luồng âm thanh phát ra ở trạng thái `SPEAKING`.
- **FR-008**: Thiết kế Carrier PCB **BẮT BUỘC** tuân thủ kích thước `74 mm x 48 mm`, 4 lỗ M3 (`Ø3.2mm`) ở 4 góc, 4 khe luồn dây rút nhựa cố định pin 18650 ở mặt Bottom, vùng cấm đồng dưới anten Wi-Fi và vị trí đặt mạch sạc Type-C 5V 2A nằm lọt giữa 2 hàng header cái 22P dưới bụng ESP32-S3.

---

## 4. Thực thể Dữ liệu & Trạng thái Khái niệm (Key Conceptual Entities)
- **`RobotState`**: Trạng thái vận hành tức thời của robot (`BOOT`, `IDLE`, `LISTENING`, `PROCESSING`, `SPEAKING`, `ERROR`).
- **`AudioChunk`**: Khối mẫu âm thanh PCM 16-bit thô truyền giữa phần cứng I2S, bộ đệm vòng PSRAM (`PsramRingBuffer`) và tầng mã hóa/giải mã Base64 của WebSocket.
- **`LiveSessionConfig`**: Cấu hình phiên làm việc Gemini Live gồm tên model (`models/gemini-3.8-live`), tên giọng (`Leda`/`Zephyr`/`Puck`/`Kore`) và lời nhắc nhân cách tiếng Việt (`systemInstruction`).
- **`HardwareNetlist`**: Bảng ánh xạ nhất quán giữa chân vật lý ESP32-S3 (`J1`/`J3`), tên tín hiệu logic, chân linh kiện ngoại vi và nhãn mạng (Net Label) trên EasyEDA.

---

## 5. Trường hợp Biên & Xử lý Ngoại lệ (Edge Cases & Error States)
- **Hết thời gian chờ phiên WebSocket (Session Timeout)**: Gemini Live API tự đóng kết nối WSS sau một khoảng thời gian không hoạt động. Khi người dùng chạm TTP223B lúc kết nối đã ngắt, hệ thống **BẮT BUỘC** tự động mở lại kết nối WSS ngầm, đợi `setupComplete` rồi chuyển ngay vào `LISTENING` (hoặc giữ kết nối tự động reconnect nền).
- **Chạm nhầm hai lần quá nhanh (< 300ms)**: Tránh gửi `audioStreamEnd` khi chưa thu được mẫu âm thanh nào; yêu cầu thời gian thu tối thiểu hoặc bỏ qua cú chạm dội sát nhau.
- **Tràn bộ đệm âm thanh khi AI trả lời câu dài**: Bộ đệm phát PCM trên PSRAM được cấp phát rộng rãi (`512 KB`, chứa được ~10.9 giây âm thanh 24kHz 16-bit liên tục) kết hợp kiểm soát luồng đọc để không bao giờ làm treo RAM hay rớt tiếng.
- **Sụt áp nguồn khi loa 3W đánh biên độ cao**: Trên phần cứng có tụ hóa `1000µF 6.3V` sát chân nguồn MAX98357A; trong firmware có hệ số giới hạn âm lượng mềm (`AUDIO_OUTPUT_GAIN` mặc định `0.80`) giúp tiếng trong trẻo, không vỡ tiếng và không sập áp khởi động lại ESP32.

---

## 6. Tiêu chí Thành công (Success Criteria)
- **SC-001**: Firmware biên dịch thành công 100% bằng lệnh `pio run` với `0 errors`, kích thước RAM tĩnh an toàn và nhận diện đúng cấu hình `16MB Flash + 8MB OPI PSRAM`.
- **SC-002**: Script `python_prototype/live_test.py` vượt qua kiểm tra cú pháp Python (`py_compile`) và đồng nhất cấu hình giọng nói, nhân cách với Firmware.
- **SC-003**: Toàn bộ sơ đồ chân GPIO trong `config.h`, `pinout_map.md` và `easyeda_pcb_guide.md` khớp nhau 100% tới từng chân vật lý, không vi phạm bất kỳ chân cấm nào của ESP32-S3 N16R8.
- **SC-004**: Tài liệu PCB EasyEDA, bản vẽ hộp Mica M3 và `README.md` đủ độ chi tiết kỹ thuật (kích thước mm, mã LCSC, quy trình từng bước) để người dùng có thể đặt mạch, cắt vỏ và lắp ráp hoàn chỉnh ngay khi có linh kiện.
