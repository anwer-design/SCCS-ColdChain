#include "console.h"
#include "controller.h"
#include "sensors.h"
#include "settings.h"

#include <Arduino.h>

namespace {
    constexpr size_t CMD_LINE_MAX = 48;
    char   line[CMD_LINE_MAX];
    size_t lineLen    = 0;
    bool   ackRequest = false;

    void printHelp() {
        Serial.println(F(
            "Commandes :\n"
            "  help | status | ack | reset\n"
            "  set alarm <C>   set hyst <C>   set on <C>   set off <C>\n"
            "  set door <s>    set access <s> set lux <lx> set light <s>\n"
            "  set code <4-8 chiffres>"));
    }

    void printSettings() {
        const Settings& s = Config::get();
        Serial.printf("Parametres : alarme>%.1fC (hyst %.1f) | froid ON>=%.1fC OFF<=%.1fC\n",
                      s.alarmTempC, s.alarmHystC, s.coolOnC, s.coolOffC);
        Serial.printf("             porte %lus | acces %lus | lumiere>=%.0flx pendant %lus\n",
                      (unsigned long)s.doorTimeoutS, (unsigned long)s.accessWindowS,
                      s.lightLux, (unsigned long)s.lightTimeoutS);
    }

    bool isDigits(const char* s) {
        size_t n = strlen(s);
        if (n < 4 || n > 8) return false;
        for (size_t i = 0; i < n; i++) if (!isdigit((unsigned char)s[i])) return false;
        return true;
    }

    void handleSet(const char* key, const char* val) {
        // On modifie une copie, appliquee seulement si elle reste coherente
        Settings candidate = Config::get();
        float v = atof(val);

        if      (!strcmp(key, "alarm"))  candidate.alarmTempC    = v;
        else if (!strcmp(key, "hyst"))   candidate.alarmHystC    = v;
        else if (!strcmp(key, "on"))     candidate.coolOnC       = v;
        else if (!strcmp(key, "off"))    candidate.coolOffC      = v;
        else if (!strcmp(key, "door"))   candidate.doorTimeoutS  = (uint32_t)v;
        else if (!strcmp(key, "access")) candidate.accessWindowS = (uint32_t)v;
        else if (!strcmp(key, "lux"))    candidate.lightLux      = v;
        else if (!strcmp(key, "light"))  candidate.lightTimeoutS = (uint32_t)v;
        else if (!strcmp(key, "code")) {
            if (!isDigits(val)) {
                Serial.println(F("Erreur : le code doit contenir 4 a 8 chiffres"));
                return;
            }
            strlcpy(candidate.accessCode, val, sizeof(candidate.accessCode));
            Config::get() = candidate;
            Serial.println(F("OK : code d'acces modifie"));
            return;
        } else {
            Serial.printf("Erreur : parametre inconnu '%s'\n", key);
            return;
        }

        String why;
        if (!Config::isConsistent(candidate, why)) {
            Serial.printf("Erreur : valeur refusee (%s)\n", why.c_str());
            return;
        }
        Config::get() = candidate;
        Serial.print(F("OK. "));
        printSettings();
    }

    void execute(char* cmd) {
        // Decoupe "set door 10" en mots
        char* a = strtok(cmd, " \t");
        char* b = strtok(nullptr, " \t");
        char* c = strtok(nullptr, " \t");
        if (!a) return;
        for (char* p = a; *p; ++p) *p = tolower(*p);

        if (!strcmp(a, "help"))        printHelp();
        else if (!strcmp(a, "status")) Console::printStatus();
        else if (!strcmp(a, "ack"))    ackRequest = true;
        else if (!strcmp(a, "reset")) {
            Config::resetDefaults();
            Serial.print(F("OK : valeurs par defaut. "));
            printSettings();
        } else if (!strcmp(a, "set") && b && c) {
            for (char* p = b; *p; ++p) *p = tolower(*p);
            handleSet(b, c);
        } else {
            Serial.println(F("Commande inconnue (taper 'help')"));
        }
    }
}

namespace Console {
void begin() {
    Serial.println(F("\n=== S.C.C.S. - Surveillance chambre froide ==="));
    printSettings();
    printHelp();
}

void update() {
    // Accumule les caracteres et execute la commande a chaque fin de ligne
    while (Serial.available()) {
        char ch = (char)Serial.read();
        if (ch == '\r') continue;
        if (ch == '\n') {
            line[lineLen] = '\0';
            if (lineLen) execute(line);
            lineLen = 0;
        } else if (lineLen < CMD_LINE_MAX - 1) {
            line[lineLen++] = ch;
        }
    }
}

bool consumeAckRequest() {
    bool r     = ackRequest;
    ackRequest = false;
    return r;
}

void printStatus() {
    const SensorData&       d  = Sensors::data();
    const ControllerStatus& st = Controller::status();
    Serial.printf("[MESURE] Tstock=%s Tamb=%.1fC H=%.0f%% Lum=%.0flx Porte=%s | Etat=%s Comp=%s Alarme=%s\n",
                  d.storageValid ? String(d.storageTempC, 1).c_str() : "---",
                  d.ambientTempC, d.ambientHum, d.lux,
                  d.doorOpen ? "OUVERTE" : "fermee",
                  Controller::stateName(st.state),
                  st.coolingOn ? "ON" : "OFF",
                  st.alarmLatched ? (st.buzzerMuted ? "acquittee" : "OUI") : "non");
}

}
