#pragma once

#include "controller.h"
#include "sensors.h"

namespace Display {
    void begin();

    // Rafraichit le LCD toutes les 500 ms ; appele a chaque tour de loop()
    void update(const SensorData& in, const ControllerStatus& st);
}
