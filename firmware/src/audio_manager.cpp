#include "audio_manager.h"
#include <math.h>

bool AudioManager::begin() {
    pinMode(PIN_AMP_SD_MODE, OUTPUT);
    digitalWrite(PIN_AMP_SD_MODE, LOW);
    ampEnabled_ = false;

    // ------------------------------------------------------------------------
    // 1. Khởi tạo Kênh I2S_NUM_1 (RX) cho Micro MEMS INMP441 (16kHz, 32-bit Left)
    // ------------------------------------------------------------------------
    i2s_chan_config_t rxChanCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    rxChanCfg.dma_desc_num = 8;
    rxChanCfg.dma_frame_num = 256;

    if (i2s_new_channel(&rxChanCfg, nullptr, &rxChan_) != ESP_OK) {
        Serial.println("[Audio] Loi tao kenh RX I2S_NUM_1 (INMP441)");
        return false;
    }

    i2s_std_config_t rxStdCfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(MIC_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED, // Không đụng tới GPIO 0!
            .bclk = static_cast<gpio_num_t>(PIN_I2S_MIC_SCK),
            .ws   = static_cast<gpio_num_t>(PIN_I2S_MIC_WS),
            .dout = I2S_GPIO_UNUSED,
            .din  = static_cast<gpio_num_t>(PIN_I2S_MIC_SD),
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv   = false,
            },
        },
    };
    // Chân L/R của INMP441 nối GND -> bắt buộc khóa đúng khe kênh Trái (LEFT) trên ESP32-S3
    rxStdCfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

    if (i2s_channel_init_std_mode(rxChan_, &rxStdCfg) != ESP_OK ||
        i2s_channel_enable(rxChan_) != ESP_OK) {
        Serial.println("[Audio] Loi kich hoat I2S_NUM_1 (INMP441)");
        return false;
    }

    // ------------------------------------------------------------------------
    // 2. Khởi tạo Kênh I2S_NUM_0 (TX) cho Khuếch đại MAX98357A (24kHz, 16-bit Mono)
    // ------------------------------------------------------------------------
    i2s_chan_config_t txChanCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    txChanCfg.dma_desc_num = 8;
    txChanCfg.dma_frame_num = 512;
    txChanCfg.auto_clear = true; // Tự động xóa 0 DMA khi cạn mẫu tránh ù loa

    if (i2s_new_channel(&txChanCfg, &txChan_, nullptr) != ESP_OK) {
        Serial.println("[Audio] Loi tao kenh TX I2S_NUM_0 (MAX98357A)");
        return false;
    }

    i2s_std_config_t txStdCfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SPK_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED, // Không đụng tới GPIO 0!
            .bclk = static_cast<gpio_num_t>(PIN_I2S_SPK_BCLK),
            .ws   = static_cast<gpio_num_t>(PIN_I2S_SPK_LRC),
            .dout = static_cast<gpio_num_t>(PIN_I2S_SPK_DOUT),
            .din  = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv   = false,
            },
        },
    };
    // Nhân bản mẫu Mono sang cả L+R giúp MAX98357A đạt 100% biên độ âm lượng
    txStdCfg.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;

    if (i2s_channel_init_std_mode(txChan_, &txStdCfg) != ESP_OK ||
        i2s_channel_enable(txChan_) != ESP_OK) {
        Serial.println("[Audio] Loi kich hoat I2S_NUM_0 (MAX98357A)");
        return false;
    }

    initialized_ = true;
    Serial.println("[Audio] Khoi tao thanh cong I2S_STD: Mic 16kHz (I2S1) & Loa 24kHz (I2S0)");
    return true;
}

size_t AudioManager::readMicSamples(int16_t* outSamples, size_t sampleCount, float* outNormalizedRms) {
    if (!initialized_ || rxChan_ == nullptr || outSamples == nullptr || sampleCount == 0) {
        return 0;
    }
    if (sampleCount > MIC_CHUNK_SAMPLES) {
        sampleCount = MIC_CHUNK_SAMPLES;
    }

    size_t bytesRead = 0;
    esp_err_t err = i2s_channel_read(
        rxChan_,
        rawMic32_,
        sampleCount * sizeof(int32_t),
        &bytesRead,
        80
    );
    if (err != ESP_OK || bytesRead == 0) {
        if (outNormalizedRms != nullptr) *outNormalizedRms = 0.0f;
        return 0;
    }

    size_t gotSamples = bytesRead / sizeof(int32_t);
    uint64_t sumSquares = 0;

    for (size_t i = 0; i < gotSamples; ++i) {
        int32_t shifted = rawMic32_[i] >> MIC_BIT_SHIFT;
        if (shifted > 32767) shifted = 32767;
        if (shifted < -32768) shifted = -32768;

        int16_t s16 = static_cast<int16_t>(shifted);
        outSamples[i] = s16;
        sumSquares += static_cast<uint64_t>(static_cast<int32_t>(s16) * static_cast<int32_t>(s16));
    }

    if (outNormalizedRms != nullptr && gotSamples > 0) {
        float rms = sqrtf(static_cast<float>(sumSquares) / static_cast<float>(gotSamples));
        float norm = rms / 9000.0f;
        if (norm > 1.0f) norm = 1.0f;
        *outNormalizedRms = norm;
    }

    return gotSamples;
}

void AudioManager::drainMicDma() {
    if (!initialized_ || rxChan_ == nullptr) return;
    size_t bytesRead = 0;
    i2s_channel_read(rxChan_, rawMic32_, 128 * sizeof(int32_t), &bytesRead, 2);
}

size_t AudioManager::writeSpeakerSamples(
    const int16_t* inSamples,
    size_t sampleCount,
    float volumeGain,
    float* outNormalizedRms
) {
    if (!initialized_ || txChan_ == nullptr || inSamples == nullptr || sampleCount == 0) {
        return 0;
    }

    if (!ampEnabled_) {
        setAmplifierEnabled(true);
    }

    size_t totalWrittenSamples = 0;
    uint64_t sumSquares = 0;

    size_t offset = 0;
    while (offset < sampleCount) {
        size_t chunk = sampleCount - offset;
        if (chunk > SPK_WRITE_SAMPLES) chunk = SPK_WRITE_SAMPLES;

        for (size_t i = 0; i < chunk; ++i) {
            int32_t scaled = static_cast<int32_t>(inSamples[offset + i] * volumeGain);
            if (scaled > 32767) scaled = 32767;
            if (scaled < -32768) scaled = -32768;
            scaledSpk16_[i] = static_cast<int16_t>(scaled);
            sumSquares += static_cast<uint64_t>(scaled * scaled);
        }

        size_t bytesWritten = 0;
        i2s_channel_write(
            txChan_,
            scaledSpk16_,
            chunk * sizeof(int16_t),
            &bytesWritten,
            100
        );
        totalWrittenSamples += (bytesWritten / sizeof(int16_t));
        offset += chunk;
    }

    if (outNormalizedRms != nullptr && sampleCount > 0) {
        float rms = sqrtf(static_cast<float>(sumSquares) / static_cast<float>(sampleCount));
        float norm = rms / 8500.0f;
        if (norm > 1.0f) norm = 1.0f;
        *outNormalizedRms = norm;
    }

    return totalWrittenSamples;
}

void AudioManager::setAmplifierEnabled(bool enabled) {
    ampEnabled_ = enabled;
    digitalWrite(PIN_AMP_SD_MODE, enabled ? HIGH : LOW);
}

void AudioManager::flushSpeakerImmediate() {
    if (!initialized_ || txChan_ == nullptr) return;
    setAmplifierEnabled(false);
    // Tắt và bật lại nhanh kênh TX với auto_clear=true để dọn sạch hàng đợi DMA tức khắc
    i2s_channel_disable(txChan_);
    i2s_channel_enable(txChan_);
}
