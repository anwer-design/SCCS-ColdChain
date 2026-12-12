#include "alarm.h"
#include "config.h"

namespace {
    constexpr uint16_t BUZZER_FREQ_HZ  = 2000;
    constexpr uint16_t BEEP_FREQ_HZ    = 3000;
    constexpr uint32_t FAST_BLINK_MS   = 250;
    constexpr uint32_t SLOW_BLINK_MS   = 1000;
    constexpr uint32_t SIREN_PERIOD_MS = 300;

    bool     buzzerOn  = false;
    uint32_t beepUntil = 0;

    void setBuzzer(bool on, uint16_t freq) {
        if (on == buzzerOn) return;  // evite de relancer tone() a chaque tour
        buzzerOn = on;
        if (on) tone(PIN_BUZZER, freq);
        else    noTone(PIN_BUZZER);
    }

    // Clignotement calcule a partir de millis(), sans attente
    bool blink(uint32_t now, uint32_t period) { return (now / period) % 2 == 0; }
}

namespace Alarm {
void begin() {
    pinMode(PIN_RELAY, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_BLUE, OUTPUT);
    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_RELAY, LOW);
    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_BLUE, LOW);
    digitalWrite(PIN_LED_RED, LOW);
}

void beep(uint16_t durationMs) {
    beepUntil = millis() + durationMs;
}

void update(const ControllerStatus& st) {
    const uint32_t now = millis();

    digitalWrite(PIN_RELAY, st.coolingOn ? HIGH : LOW);
    digitalWrite(PIN_LED_BLUE, st.coolingOn ? HIGH : LOW);

    bool green = false;
    if (st.state == SystemState::NORMAL || st.state == SystemState::COOLING) green = true;
    else if (st.state == SystemState::DOOR_OPEN) green = blink(now, SLOW_BLINK_MS);
    digitalWrite(PIN_LED_GREEN, green ? HIGH : LOW);

    // Rouge : rapide = alarme, fixe = buzzer coupe, lent = attente d'ACK
    bool red = false;
    if (st.alarmLatched) {
        if (st.activeCauses == CAUSE_NONE) red = blink(now, SLOW_BLINK_MS);
        else if (st.buzzerMuted)           red = true;
        else                               red = blink(now, FAST_BLINK_MS);
    }
    digitalWrite(PIN_LED_RED, red ? HIGH : LOW);

    // Sirene tant que l'alarme n'est pas acquittee et qu'une cause persiste
    bool siren = st.alarmLatched && !st.buzzerMuted &&
                 (st.activeCauses != CAUSE_NONE || (st.latchedCauses & CAUSE_BAD_CODE));
    if (siren) {
        setBuzzer(blink(now, SIREN_PERIOD_MS), BUZZER_FREQ_HZ);
    } else if ((int32_t)(beepUntil - now) > 0) {  // comparaison signee : sure meme si millis() deborde
        setBuzzer(true, BEEP_FREQ_HZ);
    } else {
        setBuzzer(false, 0);
    }
}

}
