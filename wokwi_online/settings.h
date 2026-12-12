#pragma once

#include <Arduino.h>

struct Settings {
    float    alarmTempC;
    float    alarmHystC;
    float    coolOnC;
    float    coolOffC;
    uint32_t doorTimeoutS;
    uint32_t accessWindowS;
    float    lightLux;
    uint32_t lightTimeoutS;
    char     accessCode[9];
};

namespace Config {
    Settings& get();

    void resetDefaults();

    bool isConsistent(const Settings& s, String& why);
}
