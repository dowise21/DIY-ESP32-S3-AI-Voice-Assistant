# Bảng Phân Chân GPIO Chuẩn & Sơ Đồ Đấu Nối Breadboard (ESP32-S3 N16R8)

Tài liệu này là **chuẩn tham chiếu duy nhất (Single Source of Truth)** về sơ đồ kết nối điện cho cả **Firmware (`config.h`)**, **thử nghiệm Breadboard (Giai đoạn 1)** và **thiết kế Carrier PCB trên EasyEDA (Giai đoạn 3)**.

---

## 1. Nguyên tắc An toàn Chân trên ESP32-S3 N16R8 (44-Pin `2x22`)

Bo mạch **ESP32-S3-DevKitC-1 N16R8** (hoặc bản tương đương **YD-ESP32-S3 N16R8** 2 cổng Type-C) sử dụng module `ESP32-S3-WROOM-1-N16R8` tích hợp **16MB Quad SPI Flash** và **8MB Octal SPI PSRAM**. Khi thiết kế, các nhóm chân sau **đã được cách ly hoàn toàn**:

| Nhóm chân cấm / hạn chế | Danh sách GPIO | Lý do kỹ thuật bắt buộc tránh |
| :--- | :--- | :--- |
| **Octal PSRAM Bus** | `GPIO 33, 34, 35, 36, 37` | Nối cứng nội bộ với chip PSRAM 8MB chế độ OPI (`qio_opi`). Chạm vào `GPIO 35, 36, 37` trên header `J3` sẽ làm treo hệ thống (`Guru Meditation Error`) ngay khi khởi tạo PSRAM. |
| **SPI Flash Bus** | `GPIO 26..32` | Dành riêng cho Flash 16MB (không đưa ra header). |
| **Boot Strapping Pins** | `GPIO 0, 3, 45, 46` | Quyết định chế độ nạp Bootloader, điện áp `VDD_SPI` và log ROM lúc cấp nguồn. Kéo áp sai từ ngoại vi sẽ khiến ESP32 không boot được khi bật công tắc pin. |
| **USB Native & UART0** | `GPIO 19, 20` & `GPIO 43, 44` | Giữ nguyên vẹn cho 2 cổng Type-C (`USB` và `UART`) để nạp code và đọc Serial Monitor mọi lúc. |
| **Onboard RGB LED** | `GPIO 48` *(hoặc `GPIO 38` tùy lô bo)* | Tránh gán cho cảm biến/I2S để không bị xung đột mạch LED WS2812 gắn sẵn trên bo. |

---

## 2. Bảng Phân Chân GPIO Chính thức (Toàn bộ quy hoạch gọn trên Header `J1`)

> **Ưu điểm vượt trội cho thiết kế PCB:** Cả 10 đường tín hiệu điều khiển đều nằm tuần tự trên **duy nhất hàng Header `J1`** (hàng chân có dải `GPIO 4 -> GPIO 14`), giúp đường mạch trên Carrier PCB đi thẳng hàng xuống các socket ngoại vi bên dưới mà **không cần bất kỳ dây câu hay đường cắt chéo phức tạp nào**.

| Ngoại vi | Giao thức | Chân Module | Chân ESP32-S3 | Vị trí Header (`J1`/`J3`) | Mức nguồn cấp | Vai trò & Ghi chú kỹ thuật |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **INMP441** *(Micro)* | `I2S_NUM_1` (RX) | `SCK` | **`GPIO 4`** | `J1 - Pin 4` | — | Xung nhịp Bit Clock thu âm `16kHz` |
| **INMP441** *(Micro)* | `I2S_NUM_1` (RX) | `WS` | **`GPIO 5`** | `J1 - Pin 5` | — | Xung chọn kênh Word Select (`16kHz`) |
| **INMP441** *(Micro)* | `I2S_NUM_1` (RX) | `SD` | **`GPIO 6`** | `J1 - Pin 6` | — | Dữ liệu âm thanh số từ Mic vào ESP32 |
| **INMP441** *(Micro)* | Nguồn & Kênh | `VDD` / `GND` / `L/R` | `3V3` / `GND` / `GND` | `J1-1` / `J1-22` | **`3.3V` LDO** | **Bắt buộc nối `L/R` xuống `GND`** để cố định kênh Left; tuyệt đối không cấp `5V` vào `VDD`! |
| **MAX98357A** *(Amp)* | Điều khiển | `SD` *(Shutdown)* | **`GPIO 7`** | `J1 - Pin 7` | — | Mức `HIGH` khi phát, `LOW` khi nghỉ chống sôi nền (nếu để hở trên Breadboard mạch vẫn chạy bình thường). |
| **MAX98357A** *(Amp)* | `I2S_NUM_0` (TX) | `BCLK` | **`GPIO 15`** | `J1 - Pin 8` | — | Xung nhịp Bit Clock phát âm `24kHz` |
| **MAX98357A** *(Amp)* | `I2S_NUM_0` (TX) | `LRC` | **`GPIO 16`** | `J1 - Pin 9` | — | Xung chọn kênh Left/Right (`24kHz`) |
| **MAX98357A** *(Amp)* | `I2S_NUM_0` (TX) | `DIN` | **`GPIO 17`** | `J1 - Pin 10` | — | Dữ liệu PCM 24kHz từ ESP32 ra Amp |
| **MAX98357A** *(Amp)* | Nguồn & Gain | `VIN` / `GND` / `GAIN` | `5V_SYS` / `GND` / *Để hở* | `J1-21` / `J1-22` | **`5V` Hệ thống** | Để hở chân `GAIN` cho mức khuếch đại chuẩn `9dB` vừa đẹp với loa `2828 4Ω 3W`; gắn tụ `1000µF 6.3V` sát `VIN-GND`. |
| **OLED 0.96"** *(SSD1306)* | `I2C0` (`400kHz`) | `SDA` | **`GPIO 8`** | `J1 - Pin 12` | — | Đường dữ liệu I2C (chân SDA chuẩn mặc định của ESP32-S3) |
| **OLED 0.96"** *(SSD1306)* | `I2C0` (`400kHz`) | `SCL` | **`GPIO 9`** | `J1 - Pin 15` | — | Đường xung nhịp I2C *(nhảy qua `J1-13=GPIO3` và `J1-14=GPIO46`)* |
| **OLED 0.96"** *(SSD1306)* | Nguồn màn hình | `VCC` / `GND` | `3V3` / `GND` | `J1-2` / `J1-22` | **`3.3V` LDO** | Địa chỉ I2C mặc định `0x3C` (`128x64`). |
| **TTP223B Mini** *(Touch)* | Digital Input | `SIG` (`I/O`) | **`GPIO 10`** | `J1 - Pin 16` | — | Xuất mức `HIGH (3.3V)` khi ngón tay chạm, `LOW (0V)` khi nhả. |
| **TTP223B Mini** *(Touch)* | Nguồn cảm biến | `VCC` / `GND` | `3V3` / `GND` | `J1-2` / `J1-22` | **`3.3V` LDO** | Dòng tiêu thụ siêu thấp (`< 0.1mA`), xuyên tốt qua tấm Mica `2-3mm`. |

---

## 3. Sơ Đồ Chân Đầy Đủ 2 Hàng Header 1x22 (`ESP32-S3-DevKitC-1` / `YD-ESP32-S3`)

*(Nhìn từ mặt trên Top View khi đầu Anten Wi-Fi hướng lên trên, 2 cổng Type-C hướng xuống dưới)*

```text
                 [ ĐẦU ANTEN WI-FI PCB (VÙNG CẤM ĐỒNG) ]
            ┌───────────────────────┴───────────────────────┐
   3V3 (OUT)│ J1-01  [3V3]                     [GND]  J3-01 │ GND
   3V3 (OUT)│ J1-02  [3V3]                     [TX0]  J3-02 │ GPIO43 (UART0 TX - Giữ trống)
            │ J1-03  [RST]                     [RX0]  J3-03 │ GPIO44 (UART0 RX - Giữ trống)
  MIC_SCK ──┤ J1-04  [GPIO 4 ]                 [ 1 ]  J3-04 │ GPIO1  (Dự phòng ADC VBAT)
  MIC_WS  ──┤ J1-05  [GPIO 5 ]                 [ 2 ]  J3-05 │ GPIO2  (Dự phòng)
  MIC_SD  ──┤ J1-06  [GPIO 6 ]                 [42 ]  J3-06 │ GPIO42
  AMP_SD  ──┤ J1-07  [GPIO 7 ]                 [41 ]  J3-07 │ GPIO41
 SPK_BCLK ──┤ J1-08  [GPIO 15]                 [40 ]  J3-08 │ GPIO40
 SPK_LRC  ──┤ J1-09  [GPIO 16]                 [39 ]  J3-09 │ GPIO39
 SPK_DIN  ──┤ J1-10  [GPIO 17]                 [38 ]  J3-10 │ GPIO38 (RGB LED trên một số bo)
            │ J1-11  [GPIO 18]                 [37 ]  J3-11 │ ❌ CẤM DÙNG (Octal PSRAM)
 OLED_SDA ──┤ J1-12  [GPIO 8 ]                 [36 ]  J3-12 │ ❌ CẤM DÙNG (Octal PSRAM)
  ❌ STRAP  │ J1-13  [GPIO 3 ]                 [35 ]  J3-13 │ ❌ CẤM DÙNG (Octal PSRAM)
  ❌ STRAP  │ J1-14  [GPIO 46]                 [ 0 ]  J3-14 │ ❌ STRAP (BOOT)
 OLED_SCL ──┤ J1-15  [GPIO 9 ]                 [45 ]  J3-15 │ ❌ STRAP (VDD_SPI)
TOUCH_SIG ──┤ J1-16  [GPIO 10]                 [48 ]  J3-16 │ RGB LED Onboard
            │ J1-17  [GPIO 11]                 [47 ]  J3-17 │ GPIO47
            │ J1-18  [GPIO 12]                 [21 ]  J3-18 │ GPIO21
            │ J1-19  [GPIO 13]                 [20 ]  J3-19 │ USB D+ (Giữ cho cổng Type-C USB)
            │ J1-20  [GPIO 14]                 [19 ]  J3-20 │ USB D- (Giữ cho cổng Type-C USB)
   5V_SYS ──┤ J1-21  [5V / IN]                 [GND]  J3-21 │ GND
      GND ──┤ J1-22  [GND]                     [GND]  J3-22 │ GND
            └───────[Type-C USB]───[Type-C UART]────────────┘
                     <─── Khoảng cách 2 hàng: 25.40 mm ───>
```

---

## 4. Mẹo Vàng Khi Cắm Thử Trên Breadboard (Giai đoạn 1)

1. **Xử lý bề ngang `25.4 mm` (`1000 mil`) của ESP32-S3 44 chân**:
   - Bo ESP32-S3 N16R8 rộng hơn ESP32 thường 1 hàng lỗ, nếu cắm lên 1 tấm Breadboard MB-102 đơn sẽ che kín lỗ cắm một bên.
   - **Cách giải quyết chuẩn nhất**: Ghép **2 tấm Breadboard đặt song song cạnh nhau**, cắm hàng chân `J1` sang nửa phải của Breadboard 1 và hàng chân `J3` sang nửa trái của Breadboard 2. Bạn sẽ có tới 4 lỗ trống mỗi bên cực kỳ rộng rãi để cắm dây!
2. **Tách dòng nguồn `3.3V` (Sạch) và `5V` (Công suất) trên Breadboard**:
   - **Ray nguồn 1 (`3.3V` + `GND`)**: Lấy từ chân `3V3 (J1-01)` của ESP32-S3 cấp cho **INMP441**, **OLED 0.96"** và **TTP223B**. Điều này cách ly hoàn toàn mic MEMS khỏi nhiễu xung của bộ khuếch đại loa.
   - **Ray nguồn 2 (`5V` + `GND`)**: Lấy từ chân `5V (J1-21)` cấp riêng cho `VIN` của **MAX98357A**, và **cắm ngay tụ hóa `1000µF 6.3V`** (chân dài `+` vào `5V`, chân ngắn có vạch trắng `-` vào `GND`) ngay sát chân nguồn của MAX98357A.
3. **Lưu ý đặc biệt về mối hàn `5V IN-OUT` trên bo clone `YD-ESP32-S3`**:
   - Ở Giai đoạn 1 (cấp nguồn bằng cáp USB laptop): Nếu chân `5V (J1-21)` đo bằng đồng hồ chưa ra điện 5V, hãy lật mặt dưới bo `YD-ESP32-S3` sẽ thấy một cặp pad nhỏ ghi **`IN-OUT`** (hoặc `5V`) — chỉ cần chấm một giọt thiếc nối tắt 2 pad này là chân `5V` vừa xuất được 5V từ USB (khi test Breadboard), vừa nhận được 5V từ mạch sạc Pin (khi lắp lên Carrier PCB)!
4. **Chú ý chiều phân cực Loa `2828` và Tụ hóa `1000µF`**:
   - Hai ngõ ra loa `SPK+` và `SPK-` của **MAX98357A** là ngõ ra cầu H (BTL Class-D) — **tuyệt đối không nối nhầm `SPK-` xuống `GND` mạch**! Nối thẳng 2 dây của loa `2828` vào 2 chân đầu ra loa trên MAX98357A.
