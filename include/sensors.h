#pragma once

#include <Arduino.h>

struct SensorData {
    float storageTempC   = NAN;
    bool  storageReady   = false;
    bool  storageValid   = false;
    float ambientTempC   = NAN;
    float ambientHum     = NAN;
    bool  ambientValid   = false;
    float lux            = 0.0f;
    bool  doorOpen       = false;
};

namespace Sensors {
    void begin();

    void update();

    const SensorData& data();

    bool consumeAckPress();
}
