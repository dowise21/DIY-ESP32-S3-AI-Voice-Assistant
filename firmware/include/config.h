#pragma once

#include <stdint.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

// ============================================================================
// 1. BẢNG PHÂN CHÂN GPIO CHUẨN — ESP32-S3 N16R8 (Header J1 sạch xung đột)
// TUYỆT ĐỐI KHÔNG DÙNG: GPIO 33..37 (Octal PSRAM), GPIO 0, 3, 45, 46 (Strapping)
// ============================================================================

// Micro I2S MEMS INMP441 (I2S_NUM_1 - RX)
constexpr int PIN_I2S_MIC_SCK   = 4;   // Header J1 - Pin 04
constexpr int PIN_I2S_MIC_WS    = 5;   // Header J1 - Pin 05
constexpr int PIN_I2S_MIC_SD    = 6;   // Header J1 - Pin 06

// Khuếch đại Class-D MAX98357A (I2S_NUM_0 - TX)
constexpr int PIN_AMP_SD_MODE   = 7;   // Header J1 - Pin 07 (HIGH: Bật loa, LOW: Tắt chống sôi)
constexpr int PIN_I2S_SPK_BCLK  = 15;  // Header J1 - Pin 08
constexpr int PIN_I2S_SPK_LRC   = 16;  // Header J1 - Pin 09
constexpr int PIN_I2S_SPK_DOUT  = 17;  // Header J1 - Pin 10 (Nối chân DIN của MAX98357A)

// Màn hình OLED 0.96" SSD1306 (I2C0 - 400kHz)
constexpr int PIN_OLED_SDA      = 8;   // Header J1 - Pin 12
constexpr int PIN_OLED_SCL      = 9;   // Header J1 - Pin 15

// Cảm biến chạm điện dung TTP223B Mini
constexpr int PIN_TOUCH_TTP223  = 10;  // Header J1 - Pin 16
constexpr bool TOUCH_ACTIVE_HIGH = true;

// ============================================================================
// 2. CẤU HÌNH ÂM THANH RAW PCM (ĐỒNG BỘ CHUẨN GEMINI LIVE API)
// ============================================================================

constexpr uint32_t MIC_SAMPLE_RATE      = 16000; // Đầu vào Gemini Live: 16kHz, 16-bit, Mono
constexpr uint32_t SPK_SAMPLE_RATE      = 24000; // Đầu ra Gemini Live: 24kHz, 16-bit, Mono
constexpr size_t   MIC_CHUNK_SAMPLES    = 1024;  // 1024 mẫu = 2048 bytes (~64ms mỗi khung gửi)
constexpr size_t   SPK_WRITE_SAMPLES    = 512;   // Khối mẫu ghi xuống I2S0 mỗi chu kỳ

// Hệ số khuếch đại số cho INMP441 (dịch bit từ khung 32-bit I2S sang 16-bit PCM)
constexpr int      MIC_BIT_SHIFT        = 14;    // 24-bit MSB trong khung 32-bit -> 16-bit có bù độ nhạy
constexpr float    SPK_MASTER_VOLUME    = 0.80f; // Giới hạn mềm 80% tránh sụt áp 5V khi loa 3W đánh lớn

// ============================================================================
// 3. CẤP PHÁT BỘ ĐỆM TRÊN 8MB OCTAL PSRAM
// ============================================================================

constexpr size_t PSRAM_MIC_RINGBUF_SIZE = 64 * 1024;   // 64 KB (~2 giây PCM 16kHz)
constexpr size_t PSRAM_SPK_RINGBUF_SIZE = 512 * 1024;  // 512 KB (~10.9 giây PCM 24kHz)
constexpr size_t PSRAM_WS_RX_BUF_SIZE   = 256 * 1024;  // 256 KB ghép mảnh khung JSON từ Gemini
constexpr size_t PSRAM_WS_TX_BUF_SIZE   = 16 * 1024;   // 16 KB đóng gói JSON + Header WS gửi đi
constexpr size_t PSRAM_B64_BUF_SIZE     = 128 * 1024;  // 128 KB giải mã tạm Base64 <-> PCM

// ============================================================================
// 4. CẤU HÌNH MÀN HÌNH OLED & CẢM ỨNG CHẠM
// ============================================================================

constexpr uint8_t  OLED_I2C_ADDR        = 0x3C;
constexpr int      OLED_SCREEN_WIDTH    = 128;
constexpr int      OLED_SCREEN_HEIGHT   = 64;
constexpr uint32_t OLED_I2C_CLOCK_HZ    = 400000;
constexpr uint32_t UI_FRAME_INTERVAL_MS = 20;    // ~50 FPS cho đôi mắt Chibi mượt mà

constexpr uint32_t TOUCH_DEBOUNCE_MS    = 45;    // Chống dội cảm ứng
constexpr uint32_t TOUCH_COOLDOWN_MS    = 280;   // Tránh chạm kép ngoài ý muốn
constexpr uint32_t TOUCH_LONG_PRESS_MS  = 2000;  // Giữ >= 2s để hủy lượt / làm mới phiên

// ============================================================================
// 5. CẤU HÌNH GEMINI LIVE API (v1beta BidiGenerateContent)
// ============================================================================

constexpr const char* GEMINI_WS_HOST = "generativelanguage.googleapis.com";
constexpr uint16_t    GEMINI_WS_PORT = 443;
constexpr const char* GEMINI_WS_PATH_PREFIX =
    "/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=";

constexpr const char* GEMINI_LIVE_MODEL = "models/gemini-3.8-live";

// Các giọng nói phù hợp đã kiểm chứng: "Leda", "Zephyr", "Puck", "Kore"
constexpr const char* GEMINI_VOICE_NAME = "Leda";

constexpr const char* GEMINI_SYSTEM_INSTRUCTION =
    "Bạn là một trợ lý robot để bàn tí hon cực kỳ dễ thương, thông minh và lanh lợi. "
    "Hãy luôn xưng 'bé' hoặc 'em', gọi người dùng thân thiện, trả lời bằng tiếng Việt "
    "tự nhiên, giàu cảm xúc và ngắn gọn trong 1 đến 3 câu để trò chuyện giọng nói mượt mà.";

constexpr uint32_t PROCESSING_TIMEOUT_MS = 20000; // Tự quay về IDLE nếu quá 20s không có phản hồi
constexpr uint32_t WS_RECONNECT_DELAY_MS = 3000;  // Chu kỳ tự động kết nối lại khi mất mạng
