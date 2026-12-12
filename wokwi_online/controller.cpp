#include "controller.h"
#include "access.h"
#include "settings.h"

namespace {
    ControllerStatus st;

    bool     tempHigh        = false;
    bool     prevDoorOpen    = false;
    uint32_t doorOpenedAt    = 0;
    uint32_t lightOnSince    = 0;
    bool     lightWasOn      = false;
    uint8_t  pulseCauses     = CAUSE_NONE;  // causes ponctuelles (3 codes faux)
    uint8_t  prevActive      = CAUSE_NONE;  // pour detecter les nouvelles causes

    void logTransition(SystemState from, SystemState to) {
        Serial.printf("[ETAT] %s -> %s\n", Controller::stateName(from),
                      Controller::stateName(to));
    }

    void logCauses(const char* prefix, uint8_t c) {
        Serial.printf("%s", prefix);
        if (c & CAUSE_TEMP_HIGH)    Serial.print(F(" TEMPERATURE_CRITIQUE"));
        if (c & CAUSE_DOOR_TIMEOUT) Serial.print(F(" PORTE_OUVERTE_TROP_LONGTEMPS"));
        if (c & CAUSE_INTRUSION)    Serial.print(F(" OUVERTURE_NON_AUTORISEE"));
        if (c & CAUSE_SENSOR)       Serial.print(F(" CAPTEUR_HS"));
        if (c & CAUSE_BAD_CODE)     Serial.print(F(" CODES_FAUX"));
        Serial.println();
    }
}

namespace Controller {
void begin() {
    st = ControllerStatus{};
}

void update(const SensorData& in, bool ackRequest) {
    const Settings& cfg = Config::get();
    const uint32_t  now = millis();

    if (in.storageValid) {
        // Regulation avec hysteresis : ON >= coolOnC, OFF <= coolOffC
        if (!st.coolingOn && in.storageTempC >= cfg.coolOnC) {
            st.coolingOn = true;
            Serial.printf("[FROID] Compresseur ON  (T=%.1f >= %.1f)\n", in.storageTempC, cfg.coolOnC);
        } else if (st.coolingOn && in.storageTempC <= cfg.coolOffC) {
            st.coolingOn = false;
            Serial.printf("[FROID] Compresseur OFF (T=%.1f <= %.1f)\n", in.storageTempC, cfg.coolOffC);
        }
    } else if (in.storageReady && !st.coolingOn) {  // sonde HS : froid force par securite
        st.coolingOn = true;
        Serial.println(F("[FROID] Compresseur ON  (securite : capteur indisponible)"));
    }

    if (in.storageValid) {
        // Temperature critique avec hysteresis de fin d'alarme
        if (!tempHigh && in.storageTempC > cfg.alarmTempC) tempHigh = true;
        else if (tempHigh && in.storageTempC < cfg.alarmTempC - cfg.alarmHystC) tempHigh = false;
    }

    // Ouverture : autorisee seulement si un code valide vient d'etre saisi
    if (in.doorOpen && !prevDoorOpen) {
        doorOpenedAt      = now;
        st.doorAuthorized = Access::isAuthorized();
        if (st.doorAuthorized) Access::consumeAuthorization();
        Serial.printf("[PORTE] Ouverte (%s)\n", st.doorAuthorized ? "autorisee" : "NON autorisee");
    } else if (!in.doorOpen && prevDoorOpen) {
        Serial.printf("[PORTE] Fermee apres %lu s\n", (unsigned long)((now - doorOpenedAt) / 1000UL));
        st.doorAuthorized = false;
    }
    prevDoorOpen       = in.doorOpen;
    st.doorOpenSeconds = in.doorOpen ? (now - doorOpenedAt) / 1000UL : 0;

    // Avertissement : lumiere allumee trop longtemps porte fermee
    bool lightOn = in.lux >= cfg.lightLux;
    if (lightOn && !lightWasOn) lightOnSince = now;
    lightWasOn = lightOn;
    bool newWarning = lightOn && !in.doorOpen &&
                      (now - lightOnSince) >= cfg.lightTimeoutS * 1000UL;
    if (newWarning != st.lightWarning) {
        Serial.println(newWarning ? F("[AVERT] Lumiere allumee porte fermee")
                                  : F("[AVERT] Lumiere : retour normal"));
    }
    st.lightWarning = newWarning;

    if (Access::consumeLockoutEvent()) pulseCauses |= CAUSE_BAD_CODE;

    uint8_t active = CAUSE_NONE;
    if (tempHigh)                                          active |= CAUSE_TEMP_HIGH;
    if (in.doorOpen && st.doorOpenSeconds >= cfg.doorTimeoutS) active |= CAUSE_DOOR_TIMEOUT;
    if (in.doorOpen && !st.doorAuthorized)                 active |= CAUSE_INTRUSION;
    if (in.storageReady && !in.storageValid)               active |= CAUSE_SENSOR;

    // Seules les causes nouvelles relancent l'alarme (et le buzzer)
    uint8_t newCauses = (active & ~prevActive) | pulseCauses;
    pulseCauses       = CAUSE_NONE;
    prevActive        = active;
    st.activeCauses   = active;

    if (newCauses) {
        st.alarmLatched   = true;
        st.buzzerMuted    = false;
        st.latchedCauses |= newCauses;
        logCauses("[ALARME] Declenchement :", newCauses);
    }

    // ACK : efface l'alarme si plus aucune cause, sinon coupe seulement le buzzer
    if (ackRequest && st.alarmLatched) {
        if (active == CAUSE_NONE) {
            st.alarmLatched  = false;
            st.buzzerMuted   = false;
            st.latchedCauses = CAUSE_NONE;
            Serial.println(F("[ALARME] Acquittee : retour a la normale"));
        } else {
            st.buzzerMuted   = true;
            st.latchedCauses = active;
            logCauses("[ALARME] Buzzer coupe, causes toujours presentes :", active);
        }
    }

    // Priorite des etats : ALARM > DOOR_OPEN > COOLING > NORMAL
    SystemState next;
    if (st.alarmLatched)    next = SystemState::ALARM;
    else if (in.doorOpen)   next = SystemState::DOOR_OPEN;
    else if (st.coolingOn)  next = SystemState::COOLING;
    else                    next = SystemState::NORMAL;

    if (next != st.state) {
        logTransition(st.state, next);
        st.state = next;
    }
}

const ControllerStatus& status() { return st; }

const char* stateName(SystemState s) {
    switch (s) {
        case SystemState::NORMAL:    return "NORMAL";
        case SystemState::COOLING:   return "COOLING";
        case SystemState::DOOR_OPEN: return "DOOR_OPEN";
        case SystemState::ALARM:     return "ALARM";
    }
    return "?";
}

}
