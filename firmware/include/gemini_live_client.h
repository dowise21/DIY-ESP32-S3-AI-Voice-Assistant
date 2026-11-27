#pragma once

#include <Arduino.h>
#include <NetworkClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include "app_state.h"
#include "config.h"
#include "psram_ring_buffer.h"

// Khách hàng kết nối trực tiếp (Direct WSS RFC 6455 over TLS) tới Gemini Live API
// Tận dụng Built-in X.509 Root CA Bundle của Arduino-ESP32 v3.x và bộ đệm 8MB Octal PSRAM
class GeminiLiveClient {
public:
    bool init(AppSharedState* sharedState, PsramRingBuffer* speakerBuffer);
    bool connect();
    void disconnect();

    bool isSocketConnected() const { return wsConnected_; }
    bool isSessionReady() const { return sessionReady_; }

    // Gửi một khối mẫu âm thanh Raw PCM 16kHz (16-bit Mono) lên Gemini Live API
    bool sendRealtimeAudio(const int16_t* pcmSamples, size_t sampleCount);

    // Báo hiệu người dùng đã nói xong lượt (chuyển LISTENING -> PROCESSING)
    bool sendAudioStreamEnd();

    // Đánh dấu bỏ qua các gói âm thanh thừa của lượt cũ sau khi người dùng ngắt lời (Barge-in)
    void notifyBargeIn();

private:
    static void rxTaskTrampoline(void* param);
    void rxLoop();

    bool performWebsocketUpgrade();
    bool sendWsFrame(uint8_t opcode, const uint8_t* payload, size_t len);
    bool readExactLocked(uint8_t* dest, size_t len, uint32_t timeoutMs);
    bool pollOneFrame();

    bool sendSetupHandshake();
    void processCompleteJsonFrame(const char* jsonData, size_t jsonLen);

    AppSharedState* sharedState_ = nullptr;
    PsramRingBuffer* speakerBuffer_ = nullptr;
    NetworkClientSecure tls_;
    SemaphoreHandle_t ioMutex_ = nullptr;
    TaskHandle_t rxTaskHandle_ = nullptr;

    volatile bool wsConnected_ = false;
    volatile bool sessionReady_ = false;
    volatile bool dropIncomingAudio_ = false;

    uint8_t* rxReassemblyBuf_ = nullptr;
    size_t rxAccumulatedLen_ = 0;
    bool rxOverflowed_ = false;

    char* txJsonBuf_ = nullptr;
    uint8_t* txFrameBuf_ = nullptr;
    uint8_t* b64WorkBuf_ = nullptr;
};
