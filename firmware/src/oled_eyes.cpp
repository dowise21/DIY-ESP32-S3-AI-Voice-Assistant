#include "oled_eyes.h"
#include <math.h>

namespace {
float lerpSmooth(float current, float target, float alpha) {
    return current + (target - current) * alpha;
}
} // namespace

bool OledEyes::begin() {
    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL, OLED_I2C_CLOCK_HZ);

    if (!display_.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println("[OLED] Khong tim thay man hinh SSD1306 tai dia chi 0x3C!");
        ready_ = false;
        return false;
    }

    display_.clearDisplay();
    display_.setTextColor(SSD1306_WHITE);
    display_.setTextSize(1);
    display_.display();

    uint32_t now = millis();
    nextBlinkMs_ = now + 2200;
    nextSaccadeMs_ = now + 3000;
    ready_ = true;

    Serial.println("[OLED] Khoi tao thanh cong SSD1306 128x64 (400kHz I2C)");
    return true;
}

void OledEyes::computeTargetPose(RobotState state, float audioLevel, uint32_t nowMs) {
    // Quản lý chớp mắt tự nhiên ở các trạng thái mở mắt
    if (!isBlinking_ && nowMs >= nextBlinkMs_ &&
        (state == RobotState::IDLE || state == RobotState::LISTENING || state == RobotState::SPEAKING)) {
        isBlinking_ = true;
        blinkEndMs_ = nowMs + 115;
    }
    if (isBlinking_ && nowMs >= blinkEndMs_) {
        isBlinking_ = false;
        // Thỉnh thoảng chớp mắt kép tạo nét lanh lợi tự nhiên
        if ((random(0, 100) < 22)) {
            nextBlinkMs_ = nowMs + 180;
        } else {
            nextBlinkMs_ = nowMs + static_cast<uint32_t>(random(2800, 5800));
        }
    }

    switch (state) {
        case RobotState::BOOT: {
            targetEyeWidth_ = 28.0f;
            targetEyeHeight_ = 12.0f;
            targetOffsetX_ = sinf(static_cast<float>(nowMs) * 0.004f) * 6.0f;
            targetOffsetY_ = 0.0f;
            break;
        }

        case RobotState::IDLE: {
            targetEyeWidth_ = 30.0f;
            targetEyeHeight_ = 28.0f;
            if (nowMs >= nextSaccadeMs_) {
                nextSaccadeMs_ = nowMs + static_cast<uint32_t>(random(1800, 4200));
                int pick = random(0, 5);
                if (pick == 0) {
                    targetOffsetX_ = -6.0f;
                    targetOffsetY_ = -2.0f;
                } else if (pick == 1) {
                    targetOffsetX_ = 6.0f;
                    targetOffsetY_ = -2.0f;
                } else if (pick == 2) {
                    targetOffsetX_ = 0.0f;
                    targetOffsetY_ = 2.0f;
                } else {
                    targetOffsetX_ = 0.0f;
                    targetOffsetY_ = 0.0f;
                }
            }
            break;
        }

        case RobotState::LISTENING: {
            // Mở to tròn chăm chú, hơi nảy nhẹ theo âm lượng giọng người dùng
            float pulse = audioLevel * 6.0f;
            targetEyeWidth_ = 33.0f + pulse * 0.5f;
            targetEyeHeight_ = 33.0f + pulse;
            targetOffsetX_ = 0.0f;
            targetOffsetY_ = -2.0f;
            break;
        }

        case RobotState::PROCESSING: {
            // Hơi nheo mắt nhìn lên đăm chiêu suy nghĩ
            targetEyeWidth_ = 30.0f;
            targetEyeHeight_ = 18.0f;
            targetOffsetX_ = sinf(static_cast<float>(nowMs) * 0.006f) * 7.0f;
            targetOffsetY_ = -5.0f;
            break;
        }

        case RobotState::SPEAKING: {
            // Mắt cười tươi và nhún nhảy sinh động theo biên độ giọng nói AI
            float bounce = audioLevel * 12.0f;
            targetEyeWidth_ = 32.0f + audioLevel * 3.0f;
            targetEyeHeight_ = 24.0f + bounce;
            targetOffsetX_ = sinf(static_cast<float>(nowMs) * 0.005f) * 2.5f;
            targetOffsetY_ = -2.0f - audioLevel * 3.0f;
            break;
        }

        case RobotState::ERROR: {
            targetEyeWidth_ = 28.0f;
            targetEyeHeight_ = 22.0f;
            targetOffsetX_ = 0.0f;
            targetOffsetY_ = 2.0f;
            break;
        }
    }

    if (isBlinking_) {
        targetEyeHeight_ = 3.0f;
    }

    const float alphaPose = isBlinking_ ? 0.65f : 0.30f;
    curEyeWidth_ = lerpSmooth(curEyeWidth_, targetEyeWidth_, alphaPose);
    curEyeHeight_ = lerpSmooth(curEyeHeight_, targetEyeHeight_, alphaPose);
    curOffsetX_ = lerpSmooth(curOffsetX_, targetOffsetX_, 0.22f);
    curOffsetY_ = lerpSmooth(curOffsetY_, targetOffsetY_, 0.22f);
}

void OledEyes::renderEyes(RobotState state, uint32_t nowMs, const char* statusText) {
    display_.clearDisplay();

    const int w = static_cast<int>(curEyeWidth_);
    const int h = (curEyeHeight_ < 3.0f) ? 3 : static_cast<int>(curEyeHeight_);
    const int radius = (h < 14) ? (h / 2) : 8;

    const int leftCenterX = 37 + static_cast<int>(curOffsetX_);
    const int rightCenterX = 91 + static_cast<int>(curOffsetX_);
    const int centerY = 26 + static_cast<int>(curOffsetY_);

    const int leftX = leftCenterX - w / 2;
    const int rightX = rightCenterX - w / 2;
    const int topY = centerY - h / 2;

    // 1. Vẽ khối 2 con mắt bo tròn đặc trưng phong cách Robot Chibi
    display_.fillRoundRect(leftX, topY, w, h, radius, SSD1306_WHITE);
    display_.fillRoundRect(rightX, topY, w, h, radius, SSD1306_WHITE);

    // 2. Tạo chi tiết biểu cảm đặc trưng cho từng trạng thái
    if (!isBlinking_ && h >= 12) {
        if (state == RobotState::LISTENING) {
            // Đốm sáng long lanh chăm chú lắng nghe
            display_.fillCircle(leftX + w - 9, topY + 9, 4, SSD1306_BLACK);
            display_.fillCircle(rightX + w - 9, topY + 9, 4, SSD1306_BLACK);
            display_.fillCircle(leftX + w - 10, topY + 8, 1, SSD1306_WHITE);
            display_.fillCircle(rightX + w - 10, topY + 8, 1, SSD1306_WHITE);
        } else if (state == RobotState::SPEAKING) {
            // Cắt cung tròn phía dưới tạo đôi mắt cười hạnh phúc (^ ^) nhún theo lời nói
            int smileCutY = topY + h + 5;
            int smileRadius = (w * 3) / 5;
            display_.fillCircle(leftCenterX, smileCutY, smileRadius, SSD1306_BLACK);
            display_.fillCircle(rightCenterX, smileCutY, smileRadius, SSD1306_BLACK);
        } else if (state == RobotState::PROCESSING) {
            // Ba chấm suy nghĩ lượn sóng phía trên trán
            for (int i = 0; i < 3; ++i) {
                float phase = static_cast<float>(nowMs) * 0.010f - static_cast<float>(i) * 0.9f;
                int dotY = 6 + static_cast<int>(sinf(phase) * 3.0f);
                display_.fillCircle(54 + i * 10, dotY, 2, SSD1306_WHITE);
            }
        } else if (state == RobotState::ERROR) {
            // Cắt mí chéo tạo ánh mắt buồn / bối rối dễ thương khi mất kết nối
            display_.fillTriangle(leftX - 2, topY - 2, leftX + w + 2, topY - 2, leftX - 2, topY + 10, SSD1306_BLACK);
            display_.fillTriangle(rightX - 2, topY - 2, rightX + w + 2, topY - 2, rightX + w + 2, topY + 10, SSD1306_BLACK);
        }
    }

    // 3. Thanh trạng thái nhỏ gọn ở cạnh đáy (Y = 55..63) hỗ trợ chẩn đoán trực quan
    if (statusText != nullptr && statusText[0] != '\0') {
        size_t textLen = strlen(statusText);
        int textPixelWidth = static_cast<int>(textLen) * 6;
        int cursorX = (OLED_SCREEN_WIDTH - textPixelWidth) / 2;
        if (cursorX < 0) cursorX = 0;

        display_.setCursor(cursorX, 55);
        display_.print(statusText);
    }

    display_.display();
}

void OledEyes::updateFrame(RobotState state, float audioLevel, const char* statusText) {
    if (!ready_) return;
    uint32_t nowMs = millis();
    computeTargetPose(state, audioLevel, nowMs);
    renderEyes(state, nowMs, statusText);
}
