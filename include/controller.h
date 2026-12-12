#pragma once

#include <Arduino.h>
#include "sensors.h"

enum class SystemState : uint8_t { NORMAL, COOLING, DOOR_OPEN, ALARM };

// Causes d'alarme codees en bits (plusieurs peuvent etre actives)
enum AlarmCause : uint8_t {
    CAUSE_NONE         = 0,
    CAUSE_TEMP_HIGH    = 1 << 0,
    CAUSE_DOOR_TIMEOUT = 1 << 1,
    CAUSE_INTRUSION    = 1 << 2,
    CAUSE_SENSOR       = 1 << 3,
    CAUSE_BAD_CODE     = 1 << 4,
};

struct ControllerStatus {
    SystemState state        = SystemState::NORMAL;
    bool     coolingOn       = false;
    uint8_t  activeCauses    = CAUSE_NONE;  // causes presentes maintenant
    uint8_t  latchedCauses   = CAUSE_NONE;  // causes memorisees jusqu'a l'acquittement
    bool     alarmLatched    = false;  // alarme memorisee (reste jusqu'a ACK)
    bool     buzzerMuted     = false;
    bool     doorAuthorized  = false;
    uint32_t doorOpenSeconds = 0;
    bool     lightWarning    = false;
};

namespace Controller {
    void begin();

    void update(const SensorData& in, bool ackRequest);
    const ControllerStatus& status();
    const char* stateName(SystemState s);
}
