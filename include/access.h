#pragma once

#include <Arduino.h>

namespace Access {
    enum class Feedback : uint8_t { NONE, GRANTED, DENIED, LOCKOUT };

    void begin();

    void update();

    bool isAuthorized();

    // Une autorisation ne sert que pour une seule ouverture
    void consumeAuthorization();

    uint8_t entryLength();

    Feedback lastFeedback(uint32_t& atMs);

    // Vrai une fois apres 3 codes faux consecutifs
    bool consumeLockoutEvent();

    uint32_t remainingSeconds();
}
