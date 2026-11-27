#include "touch_button.h"

void TouchButton::begin(int pin, bool activeHigh) {
    pin_ = pin;
    activeHigh_ = activeHigh;
    pinMode(pin_, activeHigh_ ? INPUT_PULLDOWN : INPUT_PULLUP);

    rawLast_ = false;
    stablePressed_ = false;
    longPressFired_ = false;
    lastBounceMs_ = millis();
    pressStartMs_ = 0;
    lastTapMs_ = 0;
}

TouchEvent TouchButton::poll() {
    uint32_t now = millis();

    // Cho phép bấm phím Enter hoặc Space trong Serial Monitor để giả lập chạm khi test trên bàn
    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        if (c == '\n' || c == ' ') {
            if (now - lastTapMs_ >= TOUCH_COOLDOWN_MS) {
                lastTapMs_ = now;
                return TouchEvent::SINGLE_TAP;
            }
        } else if (c == 'r' || c == 'R') {
            return TouchEvent::LONG_PRESS;
        }
    }

    bool rawNow = (digitalRead(pin_) == (activeHigh_ ? HIGH : LOW));
    if (rawNow != rawLast_) {
        rawLast_ = rawNow;
        lastBounceMs_ = now;
    }

    if ((now - lastBounceMs_) >= TOUCH_DEBOUNCE_MS) {
        if (rawNow != stablePressed_) {
            stablePressed_ = rawNow;

            if (stablePressed_) {
                // Bắt đầu chạm xuống
                pressStartMs_ = now;
                longPressFired_ = false;
            } else {
                // Nhả ngón tay ra: nếu chưa kích hoạt Long Press thì tính là Single Tap
                if (!longPressFired_ && (now - lastTapMs_ >= TOUCH_COOLDOWN_MS)) {
                    lastTapMs_ = now;
                    return TouchEvent::SINGLE_TAP;
                }
            }
        } else if (stablePressed_ && !longPressFired_) {
            if ((now - pressStartMs_) >= TOUCH_LONG_PRESS_MS) {
                longPressFired_ = true;
                lastTapMs_ = now;
                return TouchEvent::LONG_PRESS;
            }
        }
    }

    return TouchEvent::NONE;
}
