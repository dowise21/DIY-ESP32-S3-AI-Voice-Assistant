#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>
#include "app_state.h"
#include "config.h"

// Engine dựng hình đôi mắt Robot Chibi 60FPS trên màn hình OLED 0.96" SSD1306 (128x64)
// Hỗ trợ nội suy chuyển động mượt (smooth easing), chớp mắt tự nhiên và nhún mắt theo giọng nói
class OledEyes {
public:
    bool begin();

    // Gọi mỗi ~20ms trên Core 1 để cập nhật biểu cảm theo trạng thái và biên độ âm thanh [0..1]
    void updateFrame(RobotState state, float audioLevel, const char* statusText);

private:
    void computeTargetPose(RobotState state, float audioLevel, uint32_t nowMs);
    void renderEyes(RobotState state, uint32_t nowMs, const char* statusText);

    Adafruit_SSD1306 display_{OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1};
    bool ready_ = false;

    // Trạng thái nội suy mượt của 2 mắt
    float curEyeHeight_ = 28.0f;
    float curEyeWidth_ = 30.0f;
    float curOffsetX_ = 0.0f;
    float curOffsetY_ = 0.0f;

    float targetEyeHeight_ = 28.0f;
    float targetEyeWidth_ = 30.0f;
    float targetOffsetX_ = 0.0f;
    float targetOffsetY_ = 0.0f;

    // Quản lý chớp mắt & liếc nhìn ngẫu nhiên khi IDLE
    uint32_t nextBlinkMs_ = 2500;
    uint32_t blinkEndMs_ = 0;
    bool isBlinking_ = false;
    uint32_t nextSaccadeMs_ = 3200;
};
