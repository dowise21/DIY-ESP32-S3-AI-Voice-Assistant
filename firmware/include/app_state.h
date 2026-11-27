#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <string.h>

// Máy trạng thái tương tác Half-Duplex của trợ lý giọng nói
enum class RobotState : uint8_t {
    BOOT = 0,     // Khởi động, kết nối Wi-Fi, đồng bộ NTP & mở WSS Gemini Live
    IDLE,         // Đang rảnh: mắt chớp tự nhiên, khóa đường gửi Mic
    LISTENING,    // Đang nghe: mở Mic INMP441 stream PCM 16kHz lên Gemini
    PROCESSING,   // Đang xử lý: đã khóa Mic + gửi audioStreamEnd, chờ phản hồi
    SPEAKING,     // Đang nói: phát PCM 24kHz ra MAX98357A (Mic vẫn khóa chống vọng)
    ERROR         // Lỗi kết nối Wi-Fi / API Key / WebSocket, đang chờ thử lại
};

// Sự kiện từ cảm biến chạm TTP223B (hoặc phím Enter qua cổng Serial)
enum class TouchEvent : uint8_t {
    NONE = 0,
    SINGLE_TAP,   // Chạm nhẹ: Chuyển IDLE -> LISTENING -> PROCESSING hoặc Barge-in khi SPEAKING
    LONG_PRESS    // Chạm giữ >= 2 giây: Hủy lượt hiện tại / Kết nối lại phiên Gemini
};

// Cấu trúc chia sẻ trạng thái an toàn giữa Core 0 (Network/Audio) và Core 1 (UI/Control)
class AppSharedState {
public:
    AppSharedState() {
        mutex_ = xSemaphoreCreateMutex();
        memset(statusLine_, 0, sizeof(statusLine_));
        strncpy(statusLine_, "Khoi dong...", sizeof(statusLine_) - 1);
    }

    RobotState getState() const {
        RobotState s = RobotState::BOOT;
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            s = state_;
            xSemaphoreGive(mutex_);
        }
        return s;
    }

    void setState(RobotState newState, const char* optionalStatus = nullptr) {
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            state_ = newState;
            stateEnteredMs_ = millis();
            if (optionalStatus != nullptr) {
                strncpy(statusLine_, optionalStatus, sizeof(statusLine_) - 1);
                statusLine_[sizeof(statusLine_) - 1] = '\0';
            }
            xSemaphoreGive(mutex_);
        }
    }

    uint32_t getStateElapsedMs() const {
        uint32_t elapsed = 0;
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            elapsed = millis() - stateEnteredMs_;
            xSemaphoreGive(mutex_);
        }
        return elapsed;
    }

    void setStatusLine(const char* text) {
        if (text == nullptr) return;
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            strncpy(statusLine_, text, sizeof(statusLine_) - 1);
            statusLine_[sizeof(statusLine_) - 1] = '\0';
            xSemaphoreGive(mutex_);
        }
    }

    void copyStatusLine(char* outBuf, size_t maxLen) const {
        if (outBuf == nullptr || maxLen == 0) return;
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            strncpy(outBuf, statusLine_, maxLen - 1);
            outBuf[maxLen - 1] = '\0';
            xSemaphoreGive(mutex_);
        }
    }

    void setAudioLevel(float level) {
        if (level < 0.0f) level = 0.0f;
        if (level > 1.0f) level = 1.0f;
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(5)) == pdTRUE) {
            audioLevel_ = level;
            xSemaphoreGive(mutex_);
        }
    }

    float getAudioLevel() const {
        float lvl = 0.0f;
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(5)) == pdTRUE) {
            lvl = audioLevel_;
            xSemaphoreGive(mutex_);
        }
        return lvl;
    }

    void setTurnComplete(bool done) {
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            turnComplete_ = done;
            xSemaphoreGive(mutex_);
        }
    }

    bool isTurnComplete() const {
        bool done = false;
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            done = turnComplete_;
            xSemaphoreGive(mutex_);
        }
        return done;
    }

private:
    SemaphoreHandle_t mutex_ = nullptr;
    RobotState state_ = RobotState::BOOT;
    uint32_t stateEnteredMs_ = 0;
    float audioLevel_ = 0.0f;
    bool turnComplete_ = false;
    char statusLine_[28];
};
