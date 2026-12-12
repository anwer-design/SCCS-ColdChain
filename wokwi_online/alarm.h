#pragma once

#include <Arduino.h>
#include "controller.h"

namespace Alarm {
    void begin();

    void update(const ControllerStatus& st);

    // Bip court non bloquant (retour du clavier)
    void beep(uint16_t durationMs);
}
