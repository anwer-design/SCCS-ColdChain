#pragma once

#include <Arduino.h>

struct SensorData {
    float storageTempC   = NAN;
    bool  storageReady   = false;  // une premiere mesure (ou 3 echecs) a eu lieu
    bool  storageValid   = false;  // derniere mesure DS18B20 exploitable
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

    // Vrai une seule fois par appui sur le bouton ACK
    bool consumeAckPress();
}
