#pragma once

#include <Arduino.h>

namespace Access {
    enum class Feedback : uint8_t { NONE, GRANTED, DENIED, LOCKOUT };

    void begin();

    void update();

    bool isAuthorized();

    void consumeAuthorization();

    uint8_t entryLength();

    Feedback lastFeedback(uint32_t& atMs);

    bool consumeLockoutEvent();

    uint32_t remainingSeconds();
}
