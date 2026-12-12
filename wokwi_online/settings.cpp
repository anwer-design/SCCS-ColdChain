#include "settings.h"
#include "config.h"

namespace {
    Settings current;
}

namespace Config {
Settings& get() { return current; }

void resetDefaults() {
    current.alarmTempC    = DEFAULT_ALARM_TEMP_C;
    current.alarmHystC    = DEFAULT_ALARM_HYST_C;
    current.coolOnC       = DEFAULT_COOL_ON_C;
    current.coolOffC      = DEFAULT_COOL_OFF_C;
    current.doorTimeoutS  = DEFAULT_DOOR_TIMEOUT_S;
    current.accessWindowS = DEFAULT_ACCESS_WINDOW_S;
    current.lightLux      = DEFAULT_LIGHT_LUX;
    current.lightTimeoutS = DEFAULT_LIGHT_TIMEOUT_S;
    strlcpy(current.accessCode, DEFAULT_ACCESS_CODE, sizeof(current.accessCode));
}

bool isConsistent(const Settings& s, String& why) {
    // Les seuils doivent rester ordonnes pour que l'hysteresis fonctionne
    if (!(s.coolOffC < s.coolOnC)) {
        why = "il faut seuil OFF < seuil ON";
        return false;
    }
    if (!(s.coolOnC < s.alarmTempC)) {
        why = "il faut seuil ON < seuil d'alarme";
        return false;
    }
    if (s.alarmHystC < 0.0f || s.alarmHystC > 5.0f) {
        why = "hysteresis entre 0 et 5 C";
        return false;
    }
    if (s.doorTimeoutS < 1 || s.doorTimeoutS > 3600) {
        why = "duree porte entre 1 et 3600 s";
        return false;
    }
    if (s.accessWindowS < 1 || s.accessWindowS > 300) {
        why = "fenetre d'acces entre 1 et 300 s";
        return false;
    }
    if (s.lightTimeoutS < 1 || s.lightTimeoutS > 3600) {
        why = "duree lumiere entre 1 et 3600 s";
        return false;
    }
    return true;
}

}
