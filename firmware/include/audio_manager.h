#pragma once

#include <Arduino.h>
#include <driver/i2s_std.h>
#include "config.h"

// Quản lý song song 2 kênh I2S độc lập theo chuẩn ESP-IDF v5 `driver/i2s_std.h`:
//   - I2S_NUM_1 (RX): Thu âm từ INMP441 (16kHz, 32-bit Left slot -> 16-bit Signed PCM Mono)
//   - I2S_NUM_0 (TX): Phát âm ra MAX98357A (24kHz, 16-bit Signed PCM Mono)
class AudioManager {
public:
    bool begin();

    // Đọc sampleCount mẫu PCM 16-bit (16kHz) từ INMP441; trả về số mẫu đọc được và mức âm lượng [0..1]
    size_t readMicSamples(int16_t* outSamples, size_t sampleCount, float* outNormalizedRms = nullptr);

    // Đọc xả bỏ mẫu DMA của Mic khi ở trạng thái khóa Mic để không tồn đọng tiếng cũ
    void drainMicDma();

    // Ghi sampleCount mẫu PCM 16-bit (24kHz) ra MAX98357A kèm chuẩn hóa RMS [0..1] cho mắt OLED
    size_t writeSpeakerSamples(
        const int16_t* inSamples,
        size_t sampleCount,
        float volumeGain = SPK_MASTER_VOLUME,
        float* outNormalizedRms = nullptr
    );

    // Bật / tắt chân SD_MODE của MAX98357A để tiết kiệm pin và triệt tiêu tiếng xì nền khi nghỉ
    void setAmplifierEnabled(bool enabled);

    // Xóa tức thì toàn bộ bộ đệm DMA của loa (< 5ms) phục vụ ngắt lời Barge-in
    void flushSpeakerImmediate();

private:
    i2s_chan_handle_t rxChan_ = nullptr;
    i2s_chan_handle_t txChan_ = nullptr;
    bool initialized_ = false;
    bool ampEnabled_ = false;
    int32_t rawMic32_[MIC_CHUNK_SAMPLES];
    int16_t scaledSpk16_[SPK_WRITE_SAMPLES];
};
