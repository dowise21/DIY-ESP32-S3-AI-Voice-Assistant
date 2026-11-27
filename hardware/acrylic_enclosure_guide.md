# Bản Vẽ Cắt Hộp Mica Trong Suốt & Hướng Dẫn Lắp Ráp Trụ Đồng M3

Tài liệu này hướng dẫn chi tiết cách tự cắt thủ công (bằng dao rọc Mica chuyên dụng hoặc cưa lọng mini) và ghép hoàn thiện vỏ hộp **Mica trong suốt dày `3.0 mm`** sử dụng kết cấu **kẹp tầng trụ đồng M3 không cần dán keo** — vừa trong veo không bị ố khói keo 502, vừa tháo mở bảo trì chỉ trong 1 phút.

---

## 1. Kích Thước Tổng Thể & Cấu Trúc Phân Tầng Z-Stack

- **Kích thước phủ bì khối Robot trên bàn:** **`82.0 mm (Rộng) x 55.0 mm (Cao) x 53.0 mm (Sâu)`** — khối lập phương bo tròn nhỏ gọn nằm vừa lòng bàn tay.
- **Nguyên lý ghép không keo (Sandwich Standoff Architecture):**
  - **Carrier PCB (`75.0 x 48.0 x 1.6 mm`)** nằm ở chính giữa, bắt cố định bởi **4 cột trụ đồng M3 xuyên suốt** nối từ **Tấm Mặt Trước** ra **Tấm Mặt Lưng**.
  - Hai tấm Mặt Trước và Mặt Lưng rộng hơn khoang trong `3.0 mm` mỗi cạnh (`82.0 x 55.0 mm`), ép giữ 4 tấm vách Hông/Nóc/Đáy vào giữa.

```text
          [ MẶT CẮT HÔNG (SIDE CROSS-SECTION: TỔNG SÂU 53.0 mm) ]

   Mặt Trước (3mm)          Carrier PCB (1.6mm)           Mặt Lưng (3mm)
       │                            │                           │
       ▼                            ▼                           ▼
      ┌──┐      Trụ đồng M3x20     ┌──┐     Trụ đồng M3x25     ┌──┐
      │  ├─────────────────────────┤  ├────────────────────────┤  │
      │  │  [OLED 0.96"]  [ESP32]  │  │ [Loa 2828 ở nửa trên]  │  │ <- Lỗ thoát âm
      │  │                [Sạc 5V] │  │                        │  │    mặt sau
      │  │  [Mic INMP441] [Amp]    │  │ [Pin 18650 ở nửa dưới] │  │
      │  ├─────────────────────────┤  ├────────────────────────┤  │
      └──┘                         └──┘                        └──┘
       3mm  <────── 20.0 mm ──────> 1.6 <────── 25.0 mm ──────> 3mm
            <─────────── Tổng chiều sâu lòng: 46.6..47.0 mm ──────>
```

### Danh Mục Ốc Vít & Trụ Đồng M3 Cần Chuẩn Bị
| Vật tư cơ khí | Số lượng | Quy cách | Vị trí lắp đặt |
| :--- | :---: | :--- | :--- |
| **Trụ đồng cái-cái `M3 x 20mm`** | `4` | Lục giác đồng thau | Chống khoảng cách từ Mặt Trước đến mặt Top của Carrier PCB. |
| **Trụ đồng đực-cái `M3 x 25mm + 6mm ren`** | `4` | Lục giác đồng thau + long đền nhựa `0.4mm` | Xuyên từ mặt Bottom của Carrier PCB qua 4 lỗ góc vào trụ `M3x20mm` phía trước, đầu cái chạm tấm Mặt Lưng. |
| **Ốc lục giác chìm / đầu dù `M3 x 6mm`** | `8` | Inox 304 hoặc đen | 4 con bắt tấm Mặt Trước + 4 con bắt tấm Mặt Lưng. |
| **Ốc + Tán `M2 x 8mm`** | `6` | Kèm long đền nhựa | 2 bộ bắt chéo tai **Loa khoang 2828** lên Mặt Lưng + 4 bộ giữ **OLED 0.96"** lên Mặt Trước. |
| **Mút xốp tiêu âm EVA đen (`3-5mm`)** | `1 miếng nhỏ` | Khoảng `20 x 20 mm` | Bọc vòng quanh lưng và hông **INMP441** chống âm thanh nội hộp dội vào mic. |

---

## 2. Bảng Kích Thước Cắt 6 Tấm Mica Trong Suốt Dày `3.0 mm`

| Mã tấm | Tên tấm | Kích thước cắt (`Dài x Rộng`) | Chi tiết khoan lỗ & khoét rãnh gia công |
| :---: | :--- | :---: | :--- |
| **P1** | **Tấm Mặt Trước (Front)** | **`82.0 x 55.0 mm`** | - **4 lỗ trụ M3 (`Ø3.2mm`)** cách đều tâm tương ứng PCB: `(7.5, 7.5)`, `(74.5, 7.5)`, `(7.5, 47.5)`, `(74.5, 47.5)`.<br>- **4 lỗ `Ø2.2mm`** tại trung tâm `(X = 41, Y = 25)` để bắt màn hình **OLED 0.96"** nhìn xuyên qua lớp Mica trong veo *(không cần khoét thủng cửa sổ OLED để chống bụi tuyệt đối!)*.<br>- **1 lỗ thu âm nhỏ `Ø2.5mm`** tại góc trên-trái `(X = 16.0, Y = 16.0)` thẳng tâm lỗ thu của **INMP441**. |
| **P2** | **Tấm Mặt Lưng (Rear)** | **`82.0 x 55.0 mm`** | - **4 lỗ trụ M3 (`Ø3.2mm`)** trùng khít tọa độ tấm **P1**.<br>- **Cụm 7 lỗ thoát âm Loa `Ø3.0mm`** xếp hình lục giác hoa thị tại vùng trên-giữa `(tâm X = 35.0, Y = 18.0)` kèm **2 lỗ vít `Ø2.2mm`** theo đường chéo tai bắt của **Loa khoang 2828 (`28x28mm`)**. |
| **P3** | **Tấm Nóc (Top)** | **`76.0 x 47.0 mm`** | - Không cần khoan thủng! Dán áp sát mặt cảm ứng của **TTP223B Mini** vào mặt dưới chính giữa tấm Nóc bằng băng keo 2 mặt mỏng `3M` (cảm ứng điện dung nhận nhạy xuyên qua `3mm` Mica). Có thể khắc nhẹ biểu tượng dấu vân tay/ngôi sao ở mặt trên. |
| **P4** | **Tấm Đáy (Bottom)** | **`76.0 x 47.0 mm`** | - Dán 4 chân đế cao su silicon tròn chống trượt (`Ø8mm`) ở 4 góc mặt ngoài. *(Tùy chọn khoan 4 lỗ thông hơi `Ø3mm`)*. |
| **P5** | **Tấm Hông Trái (Left)** | **`49.0 x 47.0 mm`** | - Để phẳng hoàn toàn (nằm cạnh đầu Anten Wi-Fi ESP32-S3, vật liệu Mica cho sóng Wi-Fi 2.4GHz đi qua 100% không suy hao). |
| **P6** | **Tấm Hông Phải (Right)** | **`49.0 x 47.0 mm`** | - **Khoét cửa sổ chữ nhật `12.0 x 32.0 mm`** để cắm cáp vào cổng **Type-C Sạc Pin 5V 2A** và **2 cổng Type-C nạp code ESP32-S3**.<br>- **Khoét rãnh `4.0 x 9.0 mm`** cho cần gạt công tắc nguồn **SS-12D06G5** thò ra ngoài gạt ON/OFF. |

> **Mẹo cắt Mica thủ công phẳng đẹp như cắt Laser:**
> 1. Giữ nguyên lớp giấy/nilon bảo vệ trên tấm Mica trong lúc đo vẽ bằng bút kim và rọc bằng **dao móc cắt Mica (Acrylic Cutter)** dọc theo thước thép (rạch sâu ~1/3 độ dày tấm rồi bẻ gọn cạnh bàn).
> 2. Dùng giấy nhám mịn từ `400 -> 800 -> 1500` đặt trên mặt kính phẳng, chà đều các cạnh cắt với chút nước để cạnh Mica phẳng mịn như pha lê.
> 3. Khi khoan lỗ `Ø2.2mm` và `Ø3.2mm` trên Mica: khoan mồi bằng mũi nhỏ `Ø1.5mm` tốc độ vừa phải, kê tấm gỗ phẳng bên dưới để mặt sau lỗ khoan không bị mẻ rạn!

---

## 3. Kỹ Thuật Cách Âm Cho Micro INMP441 (Bí Quyết Chống Vọng Cơ Học)

Dù Firmware đã có cơ chế **Half-Duplex khóa Mic khi nói**, việc cách âm cơ học vẫn giúp giọng thu vào trong trẻo, không bị lẫn tiếng rung vỏ hộp:
1. Mặt thu âm của module **INMP441** nằm ở **mặt có lỗ tròn nhỏ (Bottom Port)** trên lưng chip kim loại.
2. Dán 1 vòng băng keo xốp 2 mặt mỏng quanh viền lỗ thu âm của INMP441, áp khít lỗ thu âm trùng với lỗ `Ø2.5mm` trên tấm **Mặt Trước (P1)** sao cho hơi nói từ bên ngoài đi thẳng vào lỗ mic.
3. Chụp miếng **mút tiêu âm EVA dày `5mm`** che kín mặt sau (mặt hàn dây) của INMP441 để chặn âm tạp từ bên trong khoang hộp.

---

## 4. Quy Trình Lắp Ráp Hoàn Thiện 6 Bước Chuẩn

1. **Kiểm tra Nguồn Trước Khi Cắm Chip (Bước Sống Còn!):**
   - Hàn xong Carrier PCB, gắn Pin 18650 vào mặt sau bằng 2 dây rút nhựa và cắm dây pin vào `CN_BAT` (**chưa cắm ESP32-S3 và MAX98357A**).
   - Bật công tắc `SS-12D06G5`, dùng đồng hồ VOM đo chân `J1-21 (5V)` và `J1-22 (GND)` xác nhận đúng **`5.0V ± 0.15V`** ổn định rồi tắt công tắc.
2. **Cắm Module Lên Carrier PCB:**
   - Dán băng keo cách điện **Kapton** lên mặt trên mạch sạc 5V 2A.
   - Cắm nhẹ nhàng **ESP32-S3 N16R8** lên 2 hàng `J1/J3` (đúng chiều đầu anten sang trái) và **MAX98357A** lên header `1x7P`.
3. **Gắn Cụm Mặt Trước (`P1`) & Nóc (`P3`):**
   - Bắt **OLED 0.96"** bằng 4 ốc `M2` và dán **INMP441** + mút cách âm lên mặt trong tấm `P1`.
   - Dán cảm biến **TTP223B** vào mặt dưới tấm Nóc `P3`.
4. **Gắn Cụm Mặt Lưng (`P2`):**
   - Bắt **Loa khoang 2828** lên 2 lỗ chéo trên mặt trong tấm `P2` hướng màng loa ra cụm lỗ thoát âm.
5. **Đi Dây Socket & Dựng Khung Trụ Đồng:**
   - Bắt 4 trụ `M3x20mm` + `M3x25mm` kẹp Carrier PCB ở giữa.
   - Cắm gọn 4 đầu dây jack vào `CN_OLED (4P)`, `CN_MIC (6P)`, `CN_TOUCH (3P)` và `CN_SPK (2P)`.
6. **Đóng Vỏ 6 Mặt & Bật Nguồn Trải Nghiệm:**
   - Đặt 4 tấm vách `P3, P4, P5, P6` vào rãnh bậc 3mm của tấm Lưng, úp tấm Mặt Trước lên và siết đều tay 4 con ốc `M3x6mm` theo đường chéo.
   - Gạt công tắc `SS-12D06G5` sang `ON` — đôi mắt Chibi bừng sáng trên lớp vỏ trong suốt!
