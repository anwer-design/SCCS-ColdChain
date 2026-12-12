#include "access.h"
#include "alarm.h"
#include "config.h"
#include "settings.h"

#include <Keypad.h>

namespace {
    const char KEYMAP[KEYPAD_ROWS][KEYPAD_COLS] = {
        {'1', '2', '3'},
        {'4', '5', '6'},
        {'7', '8', '9'},
        {'*', '0', '#'},
    };
    byte rowPins[KEYPAD_ROWS] = {PIN_KEYPAD_ROWS[0], PIN_KEYPAD_ROWS[1],
                                 PIN_KEYPAD_ROWS[2], PIN_KEYPAD_ROWS[3]};
    byte colPins[KEYPAD_COLS] = {PIN_KEYPAD_COLS[0], PIN_KEYPAD_COLS[1],
                                 PIN_KEYPAD_COLS[2]};

    Keypad keypad(makeKeymap(KEYMAP), rowPins, colPins, KEYPAD_ROWS, KEYPAD_COLS);

    constexpr uint8_t  MAX_DIGITS       = 8;
    constexpr uint8_t  MAX_FAILS        = 3;
    constexpr uint32_t ENTRY_TIMEOUT_MS = 10000;  // saisie effacee apres 10 s d'inactivite

    char     entry[MAX_DIGITS + 1] = {0};
    uint8_t  entryLen      = 0;
    uint32_t lastKeyAt     = 0;
    uint8_t  failCount     = 0;
    bool     authorized    = false;
    uint32_t authorizedAt  = 0;
    bool     lockoutEvent  = false;

    Access::Feedback feedback   = Access::Feedback::NONE;
    uint32_t         feedbackAt = 0;

    void clearEntry() {
        entryLen = 0;
        entry[0] = '\0';
    }

    void setFeedback(Access::Feedback f) {
        feedback   = f;
        feedbackAt = millis();
    }

    // Appele sur '#' : compare la saisie au code configure
    void validate() {
        if (entryLen > 0 && strcmp(entry, Config::get().accessCode) == 0) {
            authorized   = true;
            authorizedAt = millis();
            failCount    = 0;
            setFeedback(Access::Feedback::GRANTED);
            Alarm::beep(80);
            Serial.println(F("[ACCES] Code correct : ouverture autorisee"));
        } else {
            failCount++;
            Alarm::beep(400);
            Serial.printf("[ACCES] Code incorrect (%u/%u)\n", failCount, MAX_FAILS);
            if (failCount >= MAX_FAILS) {
                // 3 echecs : evenement transmis au controleur (alarme)
                failCount    = 0;
                lockoutEvent = true;
                setFeedback(Access::Feedback::LOCKOUT);
            } else {
                setFeedback(Access::Feedback::DENIED);
            }
        }
        clearEntry();
    }
}

namespace Access {
void begin() {
    keypad.setDebounceTime(30);
    clearEntry();
}

void update() {
    const uint32_t now = millis();

    // La fenetre d'ouverture expire apres accessWindowS
    if (authorized && now - authorizedAt >= Config::get().accessWindowS * 1000UL) {
        authorized = false;
        Serial.println(F("[ACCES] Fenetre d'autorisation expiree"));
    }

    if (entryLen > 0 && now - lastKeyAt >= ENTRY_TIMEOUT_MS) clearEntry();

    char key = keypad.getKey();
    if (!key) return;
    lastKeyAt = now;

    if (key >= '0' && key <= '9') {
        if (entryLen < MAX_DIGITS) {
            entry[entryLen++] = key;
            entry[entryLen]   = '\0';
            Alarm::beep(30);
        }
    } else if (key == '*') {  // '*' efface, '#' valide
        clearEntry();
        Alarm::beep(30);
    } else if (key == '#') {
        validate();
    }
}

bool isAuthorized() { return authorized; }

void consumeAuthorization() { authorized = false; }

uint8_t entryLength() { return entryLen; }

Feedback lastFeedback(uint32_t& atMs) {
    atMs = feedbackAt;
    return feedback;
}

bool consumeLockoutEvent() {
    bool e       = lockoutEvent;
    lockoutEvent = false;
    return e;
}

uint32_t remainingSeconds() {
    if (!authorized) return 0;
    uint32_t elapsed = (millis() - authorizedAt) / 1000UL;
    uint32_t window  = Config::get().accessWindowS;
    return elapsed >= window ? 0 : window - elapsed;
}

}
