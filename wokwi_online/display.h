#pragma once

#include "controller.h"
#include "sensors.h"

namespace Display {
    void begin();

    void update(const SensorData& in, const ControllerStatus& st);
}
