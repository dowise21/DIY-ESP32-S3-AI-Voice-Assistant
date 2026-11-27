#include "gemini_live_client.h"

#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <mbedtls/base64.h>

namespace {
// Cấp phát bộ nhớ cây JSON trực tiếp trên 8MB Octal PSRAM (ArduinoJson v7)
struct PsramJsonAllocator : ArduinoJson::Allocator {
    void* allocate(size_t size) override {
        void* ptr = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        return ptr ? ptr : heap_caps_malloc(size, MALLOC_CAP_8BIT);
    }

    void deallocate(void* pointer) override {
        heap_caps_free(pointer);
    }

    void* reallocate(void* ptr, size_t newSize) override {
        void* p = heap_caps_realloc(ptr, newSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        return p ? p : heap_caps_realloc(ptr, newSize, MALLOC_CAP_8BIT);
    }
};

PsramJsonAllocator gPsramJsonAllocator;

void* allocPsramPrefer(size_t bytes) {
    void* p = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : heap_caps_malloc(bytes, MALLOC_CAP_8BIT);
}

constexpr uint8_t WS_OP_CONTINUATION = 0x00;
constexpr uint8_t WS_OP_TEXT         = 0x01;
constexpr uint8_t WS_OP_BINARY       = 0x02;
constexpr uint8_t WS_OP_CLOSE        = 0x08;
constexpr uint8_t WS_OP_PING         = 0x09;
constexpr uint8_t WS_OP_PONG         = 0x0A;
} // namespace

bool GeminiLiveClient::init(AppSharedState* sharedState, PsramRingBuffer* speakerBuffer) {
    if (sharedState == nullptr || speakerBuffer == nullptr) return false;
    sharedState_ = sharedState;
    speakerBuffer_ = speakerBuffer;

    if (ioMutex_ == nullptr) {
        ioMutex_ = xSemaphoreCreateMutex();
        if (ioMutex_ == nullptr) return false;
    }

    rxReassemblyBuf_ = static_cast<uint8_t*>(allocPsramPrefer(PSRAM_WS_RX_BUF_SIZE));
    txJsonBuf_       = static_cast<char*>(allocPsramPrefer(PSRAM_WS_TX_BUF_SIZE));
    txFrameBuf_      = static_cast<uint8_t*>(allocPsramPrefer(PSRAM_WS_TX_BUF_SIZE + 32));
    b64WorkBuf_      = static_cast<uint8_t*>(allocPsramPrefer(PSRAM_B64_BUF_SIZE));

    if (!rxReassemblyBuf_ || !txJsonBuf_ || !txFrameBuf_ || !b64WorkBuf_) {
        Serial.println("[GeminiWSS] Loi cap phat bo dem PSRAM!");
        return false;
    }

    // Khởi chạy task nền chuyên nhận khung WebSocket và đẩy PCM vào PSRAM RingBuffer
    if (rxTaskHandle_ == nullptr) {
        xTaskCreatePinnedToCore(
            &GeminiLiveClient::rxTaskTrampoline,
            "GeminiWsRx",
            8192,
            this,
            2,
            &rxTaskHandle_,
            0
        );
    }

    return true;
}

bool GeminiLiveClient::connect() {
    disconnect();

    if (xSemaphoreTake(ioMutex_, pdMS_TO_TICKS(5000)) != pdTRUE) {
        return false;
    }

    rxAccumulatedLen_ = 0;
    rxOverflowed_ = false;
    dropIncomingAudio_ = false;
    sessionReady_ = false;

    // Xác thực chứng chỉ TLS tự động bằng gói Root CA tích hợp sẵn trong ESP32-S3 Flash
    tls_.useBuiltinCACertBundle();
    tls_.setHandshakeTimeout(15);
    tls_.setTimeout(10);

    Serial.printf("[GeminiWSS] Dang bat tay TLS toi %s:%u...\n", GEMINI_WS_HOST, GEMINI_WS_PORT);
    bool tcpOk = (tls_.connect(GEMINI_WS_HOST, GEMINI_WS_PORT) == 1);
    if (!tcpOk) {
        char errBuf[128] = {0};
        tls_.lastError(errBuf, sizeof(errBuf) - 1);
        Serial.printf("[GeminiWSS] Loi ket noi TLS: %s\n", errBuf);
        tls_.stop();
        xSemaphoreGive(ioMutex_);
        sharedState_->setState(RobotState::ERROR, "Loi ket noi TLS");
        return false;
    }

    if (!performWebsocketUpgrade()) {
        Serial.println("[GeminiWSS] Nang cap HTTP 101 WebSocket that bai! (Kiem tra GEMINI_API_KEY)");
        tls_.stop();
        xSemaphoreGive(ioMutex_);
        sharedState_->setState(RobotState::ERROR, "Sai API Key / WSS");
        return false;
    }

    wsConnected_ = true;
    xSemaphoreGive(ioMutex_);

    sharedState_->setStatusLine("Dang dong bo AI...");
    if (!sendSetupHandshake()) {
        disconnect();
        return false;
    }

    return true;
}

void GeminiLiveClient::disconnect() {
    wsConnected_ = false;
    sessionReady_ = false;

    if (ioMutex_ != nullptr && xSemaphoreTake(ioMutex_, pdMS_TO_TICKS(2000)) == pdTRUE) {
        if (tls_.connected()) {
            tls_.stop();
        }
        xSemaphoreGive(ioMutex_);
    }
}

void GeminiLiveClient::notifyBargeIn() {
    dropIncomingAudio_ = true;
}

bool GeminiLiveClient::performWebsocketUpgrade() {
    uint8_t randomNonce[16];
    esp_fill_random(randomNonce, sizeof(randomNonce));

    unsigned char secWsKey[32] = {0};
    size_t keyOutLen = 0;
    mbedtls_base64_encode(secWsKey, sizeof(secWsKey) - 1, &keyOutLen, randomNonce, sizeof(randomNonce));
    secWsKey[keyOutLen] = '\0';

    int reqLen = snprintf(
        txJsonBuf_,
        PSRAM_WS_TX_BUF_SIZE,
        "GET %s%s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: %s\r\n"
        "Sec-WebSocket-Version: 13\r\n"
        "\r\n",
        GEMINI_WS_PATH_PREFIX,
        GEMINI_API_KEY,
        GEMINI_WS_HOST,
        reinterpret_cast<const char*>(secWsKey)
    );

    if (reqLen <= 0 || tls_.write(reinterpret_cast<const uint8_t*>(txJsonBuf_), static_cast<size_t>(reqLen)) != static_cast<size_t>(reqLen)) {
        return false;
    }

    // Đọc phần Header phản hồi HTTP Upgrade cho tới chuỗi kết thúc "\r\n\r\n"
    size_t hdrLen = 0;
    uint32_t startMs = millis();
    bool foundEndOfHeaders = false;

    while ((millis() - startMs) < 10000 && hdrLen < 2040) {
        if (tls_.available() > 0) {
            int ch = tls_.read();
            if (ch < 0) break;
            txJsonBuf_[hdrLen++] = static_cast<char>(ch);
            txJsonBuf_[hdrLen] = '\0';

            if (hdrLen >= 4 &&
                txJsonBuf_[hdrLen - 4] == '\r' &&
                txJsonBuf_[hdrLen - 3] == '\n' &&
                txJsonBuf_[hdrLen - 2] == '\r' &&
                txJsonBuf_[hdrLen - 1] == '\n') {
                foundEndOfHeaders = true;
                break;
            }
        } else {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }

    if (!foundEndOfHeaders) {
        return false;
    }

    return (strstr(txJsonBuf_, " 101 ") != nullptr);
}

bool GeminiLiveClient::sendWsFrame(uint8_t opcode, const uint8_t* payload, size_t len) {
    if (!wsConnected_ || len > PSRAM_WS_TX_BUF_SIZE) return false;

    if (xSemaphoreTake(ioMutex_, pdMS_TO_TICKS(1500)) != pdTRUE) {
        return false;
    }

    if (!tls_.connected()) {
        wsConnected_ = false;
        sessionReady_ = false;
        xSemaphoreGive(ioMutex_);
        return false;
    }

    size_t idx = 0;
    txFrameBuf_[idx++] = static_cast<uint8_t>(0x80 | (opcode & 0x0F)); // FIN = 1

    if (len <= 125) {
        txFrameBuf_[idx++] = static_cast<uint8_t>(0x80 | len); // MASK = 1
    } else if (len <= 65535) {
        txFrameBuf_[idx++] = static_cast<uint8_t>(0x80 | 126);
        txFrameBuf_[idx++] = static_cast<uint8_t>((len >> 8) & 0xFF);
        txFrameBuf_[idx++] = static_cast<uint8_t>(len & 0xFF);
    } else {
        txFrameBuf_[idx++] = static_cast<uint8_t>(0x80 | 127);
        uint64_t len64 = static_cast<uint64_t>(len);
        for (int b = 7; b >= 0; --b) {
            txFrameBuf_[idx++] = static_cast<uint8_t>((len64 >> (b * 8)) & 0xFF);
        }
    }

    uint8_t maskKey[4];
    esp_fill_random(maskKey, sizeof(maskKey));
    memcpy(txFrameBuf_ + idx, maskKey, 4);
    idx += 4;

    for (size_t i = 0; i < len; ++i) {
        txFrameBuf_[idx + i] = payload[i] ^ maskKey[i & 0x03];
    }
    const size_t totalBytes = idx + len;

    size_t sentTotal = 0;
    bool ok = true;
    while (sentTotal < totalBytes) {
        size_t n = tls_.write(txFrameBuf_ + sentTotal, totalBytes - sentTotal);
        if (n == 0) {
            ok = false;
            wsConnected_ = false;
            sessionReady_ = false;
            tls_.stop();
            break;
        }
        sentTotal += n;
    }

    xSemaphoreGive(ioMutex_);
    return ok;
}

bool GeminiLiveClient::readExactLocked(uint8_t* dest, size_t len, uint32_t timeoutMs) {
    size_t got = 0;
    uint32_t startMs = millis();

    while (got < len) {
        if (!tls_.connected()) return false;
        int avail = tls_.available();
        if (avail > 0) {
            size_t want = len - got;
            int n = tls_.read(dest + got, want);
            if (n > 0) {
                got += static_cast<size_t>(n);
                startMs = millis();
                continue;
            }
        }
        if ((millis() - startMs) >= timeoutMs) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    return true;
}

bool GeminiLiveClient::pollOneFrame() {
    bool hasCompleteJson = false;
    size_t completeJsonLen = 0;
    bool gotPing = false;
    uint8_t ctrlBuf[128];
    size_t ctrlLen = 0;
    bool peerClosed = false;

    if (xSemaphoreTake(ioMutex_, pdMS_TO_TICKS(10)) != pdTRUE) {
        return false;
    }

    if (!wsConnected_ || !tls_.connected()) {
        if (wsConnected_) {
            peerClosed = true;
            wsConnected_ = false;
            sessionReady_ = false;
        }
        xSemaphoreGive(ioMutex_);
        if (peerClosed && sharedState_->getState() != RobotState::BOOT) {
            sharedState_->setState(RobotState::ERROR, "Mat ket noi WSS");
        }
        return false;
    }

    int avail = tls_.available();
    if (avail <= 0) {
        xSemaphoreGive(ioMutex_);
        return false;
    }

    uint8_t hdr[2] = {0, 0};
    if (!readExactLocked(hdr, 2, 3000)) {
        wsConnected_ = false;
        sessionReady_ = false;
        tls_.stop();
        xSemaphoreGive(ioMutex_);
        sharedState_->setState(RobotState::ERROR, "Loi doc khung WSS");
        return false;
    }

    const bool fin = (hdr[0] & 0x80) != 0;
    const uint8_t opcode = hdr[0] & 0x0F;
    const bool masked = (hdr[1] & 0x80) != 0;
    uint64_t payloadLen = hdr[1] & 0x7F;

    if (payloadLen == 126) {
        uint8_t ext[2];
        if (!readExactLocked(ext, 2, 3000)) {
            wsConnected_ = false;
            tls_.stop();
            xSemaphoreGive(ioMutex_);
            return false;
        }
        payloadLen = (static_cast<uint64_t>(ext[0]) << 8) | ext[1];
    } else if (payloadLen == 127) {
        uint8_t ext[8];
        if (!readExactLocked(ext, 8, 3000)) {
            wsConnected_ = false;
            tls_.stop();
            xSemaphoreGive(ioMutex_);
            return false;
        }
        payloadLen = 0;
        for (int i = 0; i < 8; ++i) {
            payloadLen = (payloadLen << 8) | ext[i];
        }
    }

    uint8_t maskKey[4] = {0, 0, 0, 0};
    if (masked && !readExactLocked(maskKey, 4, 3000)) {
        wsConnected_ = false;
        tls_.stop();
        xSemaphoreGive(ioMutex_);
        return false;
    }

    if (opcode >= 0x08) {
        // Khung điều khiển (CLOSE / PING / PONG): đọc riêng không ghi đè vùng ghép mảnh dữ liệu
        ctrlLen = (payloadLen <= 125) ? static_cast<size_t>(payloadLen) : 125;
        if (ctrlLen > 0 && !readExactLocked(ctrlBuf, ctrlLen, 2000)) {
            wsConnected_ = false;
            tls_.stop();
            xSemaphoreGive(ioMutex_);
            return false;
        }
        if (masked) {
            for (size_t i = 0; i < ctrlLen; ++i) ctrlBuf[i] ^= maskKey[i & 3];
        }

        if (opcode == WS_OP_PING) {
            gotPing = true;
        } else if (opcode == WS_OP_CLOSE) {
            peerClosed = true;
            wsConnected_ = false;
            sessionReady_ = false;
            tls_.stop();
        }
    } else if (opcode == WS_OP_TEXT || opcode == WS_OP_BINARY || opcode == WS_OP_CONTINUATION) {
        if (opcode == WS_OP_TEXT || opcode == WS_OP_BINARY) {
            rxAccumulatedLen_ = 0;
            rxOverflowed_ = false;
        }

        const size_t chunkLen = static_cast<size_t>(payloadLen);
        if (!rxOverflowed_ && (rxAccumulatedLen_ + chunkLen < PSRAM_WS_RX_BUF_SIZE)) {
            uint8_t* writePtr = rxReassemblyBuf_ + rxAccumulatedLen_;
            if (chunkLen > 0 && !readExactLocked(writePtr, chunkLen, 8000)) {
                wsConnected_ = false;
                sessionReady_ = false;
                tls_.stop();
                xSemaphoreGive(ioMutex_);
                return false;
            }
            if (masked) {
                for (size_t i = 0; i < chunkLen; ++i) {
                    writePtr[i] ^= maskKey[i & 3];
                }
            }
            rxAccumulatedLen_ += chunkLen;

            if (fin) {
                rxReassemblyBuf_[rxAccumulatedLen_] = '\0';
                hasCompleteJson = true;
                completeJsonLen = rxAccumulatedLen_;
                rxAccumulatedLen_ = 0;
            }
        } else {
            rxOverflowed_ = true;
            // Xả bỏ phần payload quá khổ để giữ luồng đồng bộ
            uint8_t discard[256];
            size_t rem = chunkLen;
            while (rem > 0) {
                size_t step = (rem > sizeof(discard)) ? sizeof(discard) : rem;
                if (!readExactLocked(discard, step, 3000)) break;
                rem -= step;
            }
            if (fin) {
                rxAccumulatedLen_ = 0;
                rxOverflowed_ = false;
            }
        }
    }

    xSemaphoreGive(ioMutex_);

    if (gotPing) {
        sendWsFrame(WS_OP_PONG, ctrlBuf, ctrlLen);
    }

    if (peerClosed && sharedState_->getState() != RobotState::BOOT) {
        Serial.println("[GeminiWSS] Server dong phien WebSocket.");
        sharedState_->setState(RobotState::ERROR, "Phien AI da ngat");
    }

    if (hasCompleteJson && completeJsonLen > 0) {
        processCompleteJsonFrame(reinterpret_cast<const char*>(rxReassemblyBuf_), completeJsonLen);
    }

    return true;
}

void GeminiLiveClient::rxTaskTrampoline(void* param) {
    auto* self = static_cast<GeminiLiveClient*>(param);
    if (self != nullptr) {
        self->rxLoop();
    }
    vTaskDelete(nullptr);
}

void GeminiLiveClient::rxLoop() {
    for (;;) {
        if (!wsConnected_) {
            vTaskDelay(pdMS_TO_TICKS(25));
            continue;
        }
        bool readSomething = pollOneFrame();
        if (!readSomething) {
            vTaskDelay(pdMS_TO_TICKS(4));
        }
    }
}

bool GeminiLiveClient::sendSetupHandshake() {
    JsonDocument doc(&gPsramJsonAllocator);
    JsonObject setup = doc["setup"].to<JsonObject>();
    setup["model"] = GEMINI_LIVE_MODEL;

    JsonObject genCfg = setup["generationConfig"].to<JsonObject>();
    JsonArray modalities = genCfg["responseModalities"].to<JsonArray>();
    modalities.add("AUDIO");

    JsonObject prebuilt = genCfg["speechConfig"]["voiceConfig"]["prebuiltVoiceConfig"].to<JsonObject>();
    prebuilt["voiceName"] = GEMINI_VOICE_NAME;

    JsonArray sysParts = setup["systemInstruction"]["parts"].to<JsonArray>();
    JsonObject part0 = sysParts.add<JsonObject>();
    part0["text"] = GEMINI_SYSTEM_INSTRUCTION;

    size_t len = serializeJson(doc, txJsonBuf_, PSRAM_WS_TX_BUF_SIZE - 1);
    txJsonBuf_[len] = '\0';

    bool ok = sendWsFrame(WS_OP_TEXT, reinterpret_cast<const uint8_t*>(txJsonBuf_), len);
    Serial.printf("[GeminiWSS] Da gui goi setup (%u bytes) -> %s\n",
                  static_cast<unsigned>(len),
                  ok ? "OK" : "FAIL");
    return ok;
}

bool GeminiLiveClient::sendRealtimeAudio(const int16_t* pcmSamples, size_t sampleCount) {
    if (!wsConnected_ || !sessionReady_ || pcmSamples == nullptr || sampleCount == 0) {
        return false;
    }

    dropIncomingAudio_ = false;
    const size_t pcmBytes = sampleCount * sizeof(int16_t);
    size_t b64OutLen = 0;

    int rc = mbedtls_base64_encode(
        b64WorkBuf_,
        PSRAM_B64_BUF_SIZE - 1,
        &b64OutLen,
        reinterpret_cast<const unsigned char*>(pcmSamples),
        pcmBytes
    );
    if (rc != 0 || b64OutLen == 0) {
        return false;
    }
    b64WorkBuf_[b64OutLen] = '\0';

    int jsonLen = snprintf(
        txJsonBuf_,
        PSRAM_WS_TX_BUF_SIZE,
        "{\"realtimeInput\":{\"audio\":{\"mimeType\":\"audio/pcm;rate=16000\",\"data\":\"%s\"}}}",
        reinterpret_cast<const char*>(b64WorkBuf_)
    );

    if (jsonLen <= 0 || static_cast<size_t>(jsonLen) >= PSRAM_WS_TX_BUF_SIZE) {
        return false;
    }

    return sendWsFrame(
        WS_OP_TEXT,
        reinterpret_cast<const uint8_t*>(txJsonBuf_),
        static_cast<size_t>(jsonLen)
    );
}

bool GeminiLiveClient::sendAudioStreamEnd() {
    if (!wsConnected_ || !sessionReady_) return false;
    dropIncomingAudio_ = false;

    static const char* kEndMsg = "{\"realtimeInput\":{\"audioStreamEnd\":true}}";
    bool ok = sendWsFrame(
        WS_OP_TEXT,
        reinterpret_cast<const uint8_t*>(kEndMsg),
        strlen(kEndMsg)
    );
    Serial.println("[GeminiWSS] -> Da gui tin hieu audioStreamEnd=true");
    return ok;
}

void GeminiLiveClient::processCompleteJsonFrame(const char* jsonData, size_t jsonLen) {
    JsonDocument doc(&gPsramJsonAllocator);
    DeserializationError err = deserializeJson(doc, jsonData, jsonLen);
    if (err) {
        Serial.printf("[GeminiWSS] Loi parse JSON (%s)\n", err.c_str());
        return;
    }

    if (!doc["setupComplete"].isNull()) {
        sessionReady_ = true;
        sharedState_->setTurnComplete(false);
        sharedState_->setState(RobotState::IDLE, "Cham de tro chuyen");
        Serial.println("[GeminiWSS] Nhan setupComplete -> Robot SAN SANG (IDLE)!");
        return;
    }

    JsonVariantConst serverContent = doc["serverContent"];
    if (serverContent.isNull()) {
        return;
    }

    if (serverContent["interrupted"] == true) {
        speakerBuffer_->clear();
        sharedState_->setTurnComplete(true);
    }

    RobotState curState = sharedState_->getState();
    bool allowAudio = !dropIncomingAudio_ && (curState != RobotState::LISTENING);

    JsonArrayConst parts = serverContent["modelTurn"]["parts"].as<JsonArrayConst>();
    if (!parts.isNull() && allowAudio) {
        for (JsonObjectConst part : parts) {
            const char* b64Audio = part["inlineData"]["data"] | nullptr;
            if (b64Audio != nullptr) {
                size_t b64Len = strlen(b64Audio);
                size_t pcmDecodedBytes = 0;

                int rc = mbedtls_base64_decode(
                    b64WorkBuf_,
                    PSRAM_B64_BUF_SIZE,
                    &pcmDecodedBytes,
                    reinterpret_cast<const unsigned char*>(b64Audio),
                    b64Len
                );

                if (rc == 0 && pcmDecodedBytes > 0) {
                    speakerBuffer_->write(b64WorkBuf_, pcmDecodedBytes);
                    if (sharedState_->getState() == RobotState::PROCESSING ||
                        sharedState_->getState() == RobotState::IDLE) {
                        sharedState_->setTurnComplete(false);
                        sharedState_->setState(RobotState::SPEAKING, "Be dang tra loi...");
                    }
                }
            }
        }
    }

    if (serverContent["turnComplete"] == true) {
        sharedState_->setTurnComplete(true);
        Serial.println("[GeminiWSS] Server bao turnComplete=true");
    }
}
