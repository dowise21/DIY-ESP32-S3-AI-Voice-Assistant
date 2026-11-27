#pragma once

#include <Arduino.h>
#include "app_state.h"
#include "config.h"

// Quản lý cảm biến chạm điện dung TTP223B (kèm hỗ trợ phím Enter qua Serial để test Breadboard)
class TouchButton {
public:
    void begin(int pin = PIN_TOUCH_TTP223, bool activeHigh = TOUCH_ACTIVE_HIGH);
    TouchEvent poll();

private:
    int pin_ = PIN_TOUCH_TTP223;
    bool activeHigh_ = true;

    bool rawLast_ = false;
    bool stablePressed_ = false;
    bool longPressFired_ = false;

    uint32_t lastBounceMs_ = 0;
    uint32_t pressStartMs_ = 0;
    uint32_t lastTapMs_ = 0;
};
