# Hướng Dẫn Thiết Kế Carrier PCB 2 Lớp Trên EasyEDA (`75.0 x 48.0 mm`)

Tài liệu này cung cấp **trọn bộ thông số kỹ thuật, bảng nối mạng (Schematic Netlist), tọa độ đặt linh kiện chuẩn milimet và quy tắc đi dây (Routing & DRC)** để bạn vẽ và xuất file Gerber đặt mạch JLCPCB / PCBWay ngay lần đầu không sai sót.

---

## 1. Thông Số Quy Cách Bo Mạch (Board Outline & Manufacturing Specs)

| Thông số | Giá trị chuẩn | Ghi chú đặt mạch (JLCPCB / PCBWay) |
| :--- | :--- | :--- |
| **Kích thước Board Outline** | **`75.0 mm x 48.0 mm`** | Bo góc tròn bán kính `R = 3.0 mm` ở 4 góc cho thẩm mỹ mềm mại. |
| **Số lớp đồng / Độ dày** | **2 Lớp (Top & Bottom)**, dày **`1.6 mm`** | Phủ đồng `1 oz`, vật liệu chuẩn `FR-4`. |
| **Màu phủ sơn (Solder Mask)** | **Đen mờ (`Matte Black`)** + Chữ lụa trắng (`White`) | Cực kỳ nổi bật khi nhìn xuyên qua vỏ hộp Mica trong suốt và trụ đồng vàng M3. |
| **4 Lỗ bắt trụ đồng M3** | Đường kính lỗ khoan **`Ø3.2 mm`** (Vòng pad `Ø6.0 mm`) | Tâm lỗ đặt tại: `(4.0, 4.0)`, `(71.0, 4.0)`, `(4.0, 44.0)`, `(71.0, 44.0)`. |
| **4 Khe luồn dây rút Pin 18650** | Rãnh khoét xuyên bo (`Board Cutout / Slot`) **`2.2 mm x 5.5 mm`** | Cặp khe trên tại `Y = 22.0 mm` (`X = 24.0` & `X = 54.0`); cặp khe dưới tại `Y = 42.5 mm` (`X = 24.0` & `X = 54.0`). Ôm khít thân pin `Ø18.5 mm`! |
| **Độ rộng đường mạch (Track)** | Nguồn `5V_SYS`, `VBAT`, `GND`: **`0.8 - 1.0 mm`**<br>Nguồn `3V3`: **`0.5 mm`**<br>Tín hiệu I2S / I2C / Touch: **`0.254 - 0.30 mm`** | Khoảng cách cách điện (Clearance) tối thiểu `0.254 mm` (`10 mil`). |

---

## 2. Bảng Nối Mạng Nguyên Lý Chi Tiết (Complete Schematic Netlist)

Khi vẽ trang **Schematic** trên EasyEDA, bạn đặt các ký hiệu (Symbols) theo `hardware/bom_lcsc_easyeda.csv` và gắn nhãn mạng (**Net Label**) chính xác theo bảng dưới đây:

### 2.1. Khối Nguồn Pin, Sạc Boost 5V 2A, Công Tắc & Lọc Nguồn
| Net Label | Các chân nối với nhau | Giải thích kỹ thuật |
| :--- | :--- | :--- |
| **`VBAT+`** | `CN_BAT.1 (+)` $\leftrightarrow$ `MOD_CHG.BAT+` | Đường dương 3.7V–4.2V từ Pin 18650 vào mạch sạc bảo vệ. |
| **`GND`** | `CN_BAT.2 (-)` $\leftrightarrow$ `MOD_CHG.BAT-` $\leftrightarrow$ `MOD_CHG.OUT-` $\leftrightarrow$ `J1.22` $\leftrightarrow$ `J3.1` $\leftrightarrow$ `J3.21` $\leftrightarrow$ `J3.22` $\leftrightarrow$ `U_AMP_HDR.GND` $\leftrightarrow$ `C_BULK1.(-)` $\leftrightarrow$ `C_DEC1.2` $\leftrightarrow$ `C_DEC2.2` $\leftrightarrow$ `CN_OLED.1` $\leftrightarrow$ `CN_TOUCH.1` $\leftrightarrow$ `CN_MIC.2` $\leftrightarrow$ `CN_MIC.6 (L/R)` | Mặt phẳng Mass chung toàn mạch (đổ phủ đồng `Copper Area -> GND` cả Top & Bottom, trừ vùng Keep-out anten). |
| **`5V_RAW`** | `MOD_CHG.OUT+` $\leftrightarrow$ `SW_PWR.2 (Chân giữa COM)` | Điện áp 5V từ mạch Boost chờ trước công tắc nguồn. |
| **`5V_SYS`** | `SW_PWR.1 (Chân ON)` $\leftrightarrow$ `J1.21 (5V)` $\leftrightarrow$ `U_AMP_HDR.VIN` $\leftrightarrow$ `C_BULK1.(+)` $\leftrightarrow$ `C_DEC1.1` | Nguồn hệ thống 5V sau công tắc cấp cho ESP32-S3 và MAX98357A. *(Chân `SW_PWR.3` để trống).* |
| **`3V3`** | `J1.1 (3V3)` $\leftrightarrow$ `J1.2 (3V3)` $\leftrightarrow$ `C_DEC2.1` $\leftrightarrow$ `CN_OLED.2` $\leftrightarrow$ `CN_TOUCH.2` $\leftrightarrow$ `CN_MIC.1 (VDD)` | Nguồn 3.3V sạch từ LDO trên ESP32-S3 nuôi riêng màn hình, cảm ứng và micro MEMS. |

### 2.2. Khối Tín Hiệu Âm Thanh I2S, Màn Hình I2C & Cảm Ứng Chạm
| Net Label | Từ Header `J1` (ESP32-S3) | Tới Linh kiện / Socket đích | Ghi chú |
| :--- | :--- | :--- | :--- |
| **`MIC_SCK`** | `J1.4` (`GPIO 4`) | `CN_MIC.5` (`SCK`) | Xung BCLK thu âm 16kHz |
| **`MIC_WS`** | `J1.5` (`GPIO 5`) | `CN_MIC.4` (`WS`) | Xung chọn từ 16kHz |
| **`MIC_SD`** | `J1.6` (`GPIO 6`) | `CN_MIC.3` (`SD`) | Luồng mẫu số từ INMP441 *(chân `CN_MIC.6` nối sẵn `GND` trên PCB cho `L/R`!)* |
| **`AMP_SD`** | `J1.7` (`GPIO 7`) | `U_AMP_HDR.SD` | Điều khiển tắt/mở khuếch đại chống ù nền |
| **`SPK_BCLK`** | `J1.8` (`GPIO 15`) | `U_AMP_HDR.BCLK` | Xung BCLK phát âm 24kHz |
| **`SPK_LRC`** | `J1.9` (`GPIO 16`) | `U_AMP_HDR.LRC` | Xung LRC phát âm 24kHz |
| **`SPK_DIN`** | `J1.10` (`GPIO 17`) | `U_AMP_HDR.DIN` | Luồng PCM 24kHz vào MAX98357A *(chân `GAIN` của `U_AMP_HDR` để hở `NC` = 9dB)* |
| **`SPK_OUT+`** | *Từ module MAX98357A* | `CN_SPK.1 (+)` | Nếu dùng bản MAX98357A có lỗ hàn ra header hoặc domino, nối thẳng tới `CN_SPK.1` *(tuyệt đối không chạm GND!)* |
| **`SPK_OUT-`** | *Từ module MAX98357A* | `CN_SPK.2 (-)` | Ngõ ra cầu H âm tới loa 2828 *(tuyệt đối không chạm GND!)* |
| **`OLED_SDA`** | `J1.12` (`GPIO 8`) | `CN_OLED.4` (`SDA`) | I2C Data 400kHz |
| **`OLED_SCL`** | `J1.15` (`GPIO 9`) | `CN_OLED.3` (`SCL`) | I2C Clock 400kHz *(nhớ bỏ trống `J1.13` & `J1.14`)* |
| **`TOUCH_SIG`**| `J1.16` (`GPIO 10`) | `CN_TOUCH.3` (`SIG`) | Tín hiệu chạm TTP223B |

> **Lưu ý chân Loa trên module MAX98357A tím/đen phổ thông:** Module MAX98357A 7 chân thường có `7 chân tín hiệu/nguồn` ở một cạnh (`VIN, GND, SD, GAIN, DIN, BCLK, LRC`) và **2 lỗ hàn riêng cho Loa (`+` / `-`)** ở cạnh đối diện. Bạn nên đặt thêm **2 pad xuyên lỗ 2.54mm** (hoặc hàn 2 chân đực từ lỗ loa trên MAX98357A cắm thẳng xuống 2 lỗ cái trên Carrier PCB nối sang jack `MX1.25 2P CN_SPK`) — như vậy cả module MAX98357A lẫn dây loa đều rút cắm 100% không vướng víu!

---

## 3. Bản Đồ Tọa Độ Đặt Linh Kiện Trên Bo `75.0 x 48.0 mm`

Gốc tọa độ `(0, 0)` tính tại **góc Trên - Trái** của bo mạch (`X` tăng từ trái sang phải `0 -> 75 mm`, `Y` tăng từ trên xuống dưới `0 -> 48 mm`):

```text
   X=0               X=15                                          X=68.34  X=75
Y=0 ┌──────────────────────────────────────────────────────────────────────────┐
    │ (M3: 4,4)       J3-01 (GND) ································ J3-22 (GND) │ Y=4.5
    │ ┌─────────────┐ [================== HEADER CÁI J3 22P =================] │
    │ │  KEEP-OUT   │                                                          │
    │ │  ANTEN WIFI │          ┌────────────────────────────────────┐          │
    │ │ CẤM ĐỔ ĐỒNG │          │  MẠCH SẠC BOOST TYPE-C 5V 2A       │[Type-C]=>│ Cạnh Phải:
    │ │ CẢ 2 MẶT!   │          │  (Hàn sát PCB dưới bụng ESP32-S3)  │          │ 3 cổng Type-C
    │ │ (0..13 mm,  │          └────────────────────────────────────┘          │ cùng hướng ra!
    │ │  5..29 mm)  │                                                          │
    │ └─────────────┘ [================== HEADER CÁI J1 22P =================] │ Y=29.9
    │                 J1-01(3V3)  4 5 6 7 15 16 17 ·· 8 ·· 9 10 ··· 5V  GND    │
    │                             │ │ │ │  │  │  │    │    │  │     │          │
    │       ┌──────────┐          ▼ ▼ ▼ ▼  ▼  ▼  ▼    ▼    ▼  ▼     ▼          │
    │       │CN_MIC 6P │   [=== U_AMP_HDR 7P ===]  [CN_OLED] [CN_TOUCH] ┌────┐ │
    │       │(INMP441) │   [CN_SPK]  (C_BULK 1000u)  (4P)      (3P)     │SW  │ │<- Cần gạt
    │ (M3: 4,44)                                      [CN_BAT 2P]       │PWR │ │   ra hông!
Y=48└───────────────────────────────────────────────────────────────────┴────┴─┘
```

### Bảng Tọa Độ Chi Tiết Từng Cụm (Giúp Nhập Nhanh Trong EasyEDA Inspector)
1. **Vùng Cấm Đồng Anten (`Solid Region -> Keepout / No Solid` trên cả `TopLayer` & `BottomLayer`)**:
   - Hình chữ nhật từ `(X = 0.0, Y = 5.0)` đến `(X = 13.5, Y = 29.5)`.
2. **Cặp Header Cái `1x22P` cho ESP32-S3 N16R8**:
   - **`J3` (Hàng trên)**: Chân số 1 tại `(X = 15.00, Y = 4.50)`, xoay ngang (`Pin 1` bên trái $\rightarrow$ `Pin 22` tại `X = 68.34, Y = 4.50`).
   - **`J1` (Hàng dưới)**: Chân số 1 tại `(X = 15.00, Y = 29.90)`, xoay ngang (`Pin 1` bên trái $\rightarrow$ `Pin 22` tại `X = 68.34, Y = 29.90`).
   - *Kiểm tra khoảng cách 2 hàng*: `29.90 - 4.50 = 25.40 mm` (`1000 mil` chuẩn tuyệt đối!). Khi cắm ESP32-S3 lên, 2 cổng Type-C của ESP32-S3 nằm sát mép phải `X = 74..75 mm` để cắm cáp dễ dàng từ cạnh bên hộp Mica.
3. **Mạch Sạc & Boost Type-C 5V 2A (`MOD_CHG`)**:
   - Đặt trong khoang `(X = 45.0..69.0, Y = 9.5..25.5)` ngay giữa 2 hàng `J3` và `J1`, cổng sạc Type-C quay về mép phải `X = 74.5 mm`.
   - **Quan trọng**: Dán 1 lớp băng keo cách điện chịu nhiệt **Kapton** lên lưng cuộn cảm của mạch sạc để không bao giờ chạm bụng module ESP32-S3 phía trên.
4. **Dải Ngoại Vi Phía Dưới (`Y = 35..45 mm`)**:
   - `CN_MIC` (`JST-PH 6P`): `(X = 16.0, Y = 39.0)` — ngay dưới chân `GPIO 4, 5, 6`!
   - `U_AMP_HDR` (`1x7P` MAX98357A): `(X = 28.0..43.2, Y = 36.5)` — ngay dưới chân `GPIO 7, 15, 16, 17`!
   - `CN_SPK` (`MX1.25 2P`) & `C_BULK1` (`1000µF 6.3V` bẻ nằm ngang): `(X = 28.0..46.0, Y = 43.0)`.
   - `CN_OLED` (`JST-PH 4P`): `(X = 50.0, Y = 39.0)` — thẳng dưới `GPIO 8, 9`!
   - `CN_TOUCH` (`JST-PH 3P`): `(X = 59.0, Y = 39.0)` — thẳng dưới `GPIO 10`!
   - `SW_PWR` (`SS-12D06G5`): Đặt tại góc dưới phải `(X = 66.0, Y = 45.5)` hướng cần gạt thò ra mép dưới (hoặc mép phải tại `X = 73.5, Y = 39.0` tùy hướng tay thuận).
5. **Mặt Sau (`BottomLayer`) — Pin 18650**:
   - Viên pin 18650 (`18.5 x 66 mm`) nằm ngang từ `X = 8.0 mm` đến `X = 74.0 mm`, tâm theo trục Y tại `Y = 32.2 mm` (`Y = 23.0 .. 41.5 mm`), cố định chắc chắn bằng 2 sợi dây rút nhựa luồn qua 4 khe slot `2.2 x 5.5 mm`. Dây pin cắm gọn vào `CN_BAT (PH2.0 2P)`.

---

## 4. Checklist Kiểm Tra DRC Trước Khi Xuất Gerber
- [ ] Chạy `Design -> Check DRC` trên EasyEDA đạt **0 Errors**.
- [ ] Kiểm tra 3D View (`View -> 3D View`): Xác nhận vùng dưới đầu anten ESP32-S3 hoàn toàn trong suốt (không có lớp đồng đen/vàng nào che khuất).
- [ ] Kiểm tra cực tính `+ / -` trên Silkscreen của `CN_BAT` (Pin 18650) và `C_BULK1` (`1000µF`) đã in ký hiệu dấu `+` to, rõ ràng.
- [ ] Xuất file Gerber (`Fabrication -> PCB Fabrication File (Gerber)`), chọn `2 Layers`, `1.6mm`, `Matte Black`!
