#include "display.h"
#include "access.h"
#include "config.h"
#include "settings.h"

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

namespace {
    LiquidCrystal_I2C lcd(LCD_I2C_ADDR, 16, 2);

    char shown[2][17] = {{0}, {0}};  // contenu actuel du LCD
    uint32_t lastRefresh = 0;
    uint32_t pageStart   = 0;
    uint8_t  page        = 0;
    uint8_t  causeIndex  = 0;
    constexpr uint32_t FEEDBACK_MS = 2000;

    // N'ecrit sur le LCD que si la ligne a change (evite le scintillement)
    void writeLine(uint8_t row, const char* text) {
        char buf[17];
        snprintf(buf, sizeof(buf), "%-16s", text);
        if (strcmp(buf, shown[row]) == 0) return;
        strcpy(shown[row], buf);
        lcd.setCursor(0, row);
        lcd.print(buf);
    }

    const char* shortState(SystemState s) {
        switch (s) {
            case SystemState::NORMAL:    return "NORMAL";
            case SystemState::COOLING:   return "FROID";
            case SystemState::DOOR_OPEN: return "PORTE";
            case SystemState::ALARM:     return "ALARME";
        }
        return "?";
    }

    // Texte de la n-ieme cause active (les causes defilent si plusieurs)
    bool causeText(uint8_t mask, uint8_t n, char* out, size_t len) {
        static const struct { uint8_t bit; const char* txt; } TABLE[] = {
            {CAUSE_TEMP_HIGH,    "TEMP > %.1fC"},
            {CAUSE_DOOR_TIMEOUT, "PORTE > %lus"},
            {CAUSE_INTRUSION,    "INTRUSION !"},
            {CAUSE_SENSOR,       "CAPTEUR HS"},
            {CAUSE_BAD_CODE,     "3 CODES FAUX"},
        };
        uint8_t count = 0;
        for (auto& e : TABLE) if (mask & e.bit) count++;
        if (count == 0) return false;
        n %= count;
        for (auto& e : TABLE) {
            if (!(mask & e.bit)) continue;
            if (n-- == 0) {
                if (e.bit == CAUSE_TEMP_HIGH)
                    snprintf(out, len, e.txt, Config::get().alarmTempC);
                else if (e.bit == CAUSE_DOOR_TIMEOUT)
                    snprintf(out, len, e.txt, (unsigned long)Config::get().doorTimeoutS);
                else
                    snprintf(out, len, "%s", e.txt);
                return true;
            }
        }
        return false;
    }
}

namespace Display {
void begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    lcd.init();
    lcd.backlight();
    writeLine(0, "S.C.C.S.");
    writeLine(1, "Demarrage...");
}

void update(const SensorData& in, const ControllerStatus& st) {
    const uint32_t now = millis();
    if (now - lastRefresh < PERIOD_DISPLAY_MS) return;
    lastRefresh = now;

    // Changement de page toutes les 3 s
    if (now - pageStart >= PERIOD_PAGE_MS) {
        pageStart = now;
        page++;
        causeIndex++;
    }

    // Ligne 1 : temperature du stock et etat
    char l1[17];
    if (in.storageValid)
        snprintf(l1, sizeof(l1), "T:%5.1fC %s", in.storageTempC, shortState(st.state));
    else
        snprintf(l1, sizeof(l1), "T: ---  %s", shortState(st.state));
    writeLine(0, l1);

    char l2[17];
    uint32_t fbAt;
    Access::Feedback fb = Access::lastFeedback(fbAt);
    uint8_t typed = Access::entryLength();

    // Ligne 2 : message le plus prioritaire, sinon pages tournantes
    if (typed > 0) {
        char stars[9] = {0};
        memset(stars, '*', typed);
        snprintf(l2, sizeof(l2), "Code: %s", stars);
    } else if (fb != Access::Feedback::NONE && now - fbAt < FEEDBACK_MS) {
        snprintf(l2, sizeof(l2), "%s",
                 fb == Access::Feedback::GRANTED ? "Acces autorise" :
                 fb == Access::Feedback::DENIED  ? "Code incorrect" : "3 codes faux");
    } else if (st.alarmLatched) {
        uint8_t mask = st.activeCauses ? st.activeCauses : st.latchedCauses;

        if (st.activeCauses == CAUSE_NONE && (page % 2))
            snprintf(l2, sizeof(l2), "Appuyer ACK");
        else if (!causeText(mask, causeIndex, l2, sizeof(l2)))
            snprintf(l2, sizeof(l2), "Alarme");
    } else if (in.doorOpen) {
        snprintf(l2, sizeof(l2), "Porte ouv. %lus", (unsigned long)st.doorOpenSeconds);
    } else if (Access::isAuthorized()) {
        snprintf(l2, sizeof(l2), "Ouvrir: %lus", (unsigned long)Access::remainingSeconds());
    } else if (st.lightWarning && (page % 2)) {
        snprintf(l2, sizeof(l2), "Lumiere oubliee");
    } else {
        switch (page % 3) {
            case 0:
                if (in.ambientValid)
                    snprintf(l2, sizeof(l2), "Amb%5.1fC %3.0f%%", in.ambientTempC, in.ambientHum);
                else
                    snprintf(l2, sizeof(l2), "Amb: ---");
                break;
            case 1:
                snprintf(l2, sizeof(l2), "Lum: %.0f lx", in.lux);
                break;
            default:
                snprintf(l2, sizeof(l2), "Comp:%s %.0f/%.0fC", st.coolingOn ? "ON " : "OFF",
                         Config::get().coolOnC, Config::get().coolOffC);
                break;
        }
    }
    writeLine(1, l2);
}

}
