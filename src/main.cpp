#include <Arduino.h>

#include "access.h"
#include "alarm.h"
#include "config.h"
#include "console.h"
#include "controller.h"
#include "display.h"
#include "sensors.h"
#include "settings.h"

namespace {
    uint32_t lastLog = 0;
}

void setup() {
    Serial.begin(115200);

    Config::resetDefaults();
    Alarm::begin();
    Display::begin();
    Sensors::begin();
    Access::begin();
    Controller::begin();
    Console::begin();
}

void loop() {
    Sensors::update();
    Access::update();
    Console::update();

    bool ack = Sensors::consumeAckPress() | Console::consumeAckRequest();
    Controller::update(Sensors::data(), ack);

    const ControllerStatus& st = Controller::status();
    Alarm::update(st);
    Display::update(Sensors::data(), st);

    if (millis() - lastLog >= PERIOD_LOG_MS) {
        lastLog = millis();
        Console::printStatus();
    }
}
