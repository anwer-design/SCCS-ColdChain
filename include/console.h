#pragma once

namespace Console {
    void begin();

    // Lit le moniteur serie sans bloquer
    void update();

    bool consumeAckRequest();

    void printStatus();
}
