#include "sensors.h"
#include "config.h"

#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <math.h>

namespace {
    OneWire           oneWire(PIN_DS18B20);
    DallasTemperature ds18b20(&oneWire);
    DHT               dht(PIN_DHT22, DHT22);

    SensorData data_;

    uint32_t lastDsRequest = 0;
    uint8_t  dsFailCount   = 0;
    constexpr uint8_t DS_MAX_FAILS = 3;  // sonde declaree HS apres 3 lectures ratees
    uint32_t lastDhtRead   = 0;
    uint32_t lastLdrRead   = 0;

    struct Debounced {
        uint8_t  pin;
        bool     stable;
        bool     lastRaw;
        uint32_t lastChange;
    };
    Debounced door{PIN_DOOR, false, false, 0};

    constexpr uint32_t ACK_LOCKOUT_MS = 200;  // anti-rebond : un seul front pris par 200 ms
    bool     ackLastRaw  = false;
    uint32_t ackLastEdge = 0;
    bool     ackEdge     = false;

    // Etat retenu seulement s'il est stable pendant DEBOUNCE_MS
    bool updateDebounced(Debounced& in, uint32_t now) {
        bool raw = (digitalRead(in.pin) == LOW);
        if (raw != in.lastRaw) {
            in.lastRaw    = raw;
            in.lastChange = now;
        }
        if ((now - in.lastChange) >= DEBOUNCE_MS && raw != in.stable) {
            in.stable = raw;
            return raw;
        }
        return false;
    }

    // Conversion tension LDR -> lux (modele du capteur Wokwi)
    float adcToLux(int raw) {
        constexpr float GAMMA = 0.7f;
        constexpr float RL10  = 50.0f;
        float voltage = raw / 4095.0f * 3.3f;
        if (voltage >= 3.29f) return 0.0f;
        if (voltage <= 0.01f) return 100000.0f;
        float resistance = 2000.0f * voltage / (1.0f - voltage / 3.3f);
        return powf(RL10 * 1e3f * powf(10.0f, GAMMA) / resistance, 1.0f / GAMMA);
    }
}

namespace Sensors {
void begin() {
    pinMode(PIN_DOOR, INPUT_PULLUP);
    pinMode(PIN_ACK_BTN, INPUT_PULLUP);
    analogReadResolution(12);

    ds18b20.begin();
    ds18b20.setResolution(12);
    ds18b20.setWaitForConversion(false);  // lecture asynchrone : on ne bloque pas 750 ms
    ds18b20.requestTemperatures();
    lastDsRequest = millis();

    dht.begin();

    door.stable = door.lastRaw = (digitalRead(PIN_DOOR) == LOW) ? true : false;
    data_.doorOpen = !door.stable;
}

void update() {
    const uint32_t now = millis();

    if (now - lastDsRequest >= PERIOD_DS18B20_MS) {
        // Lit la conversion lancee au tour precedent
        float t = ds18b20.getTempCByIndex(0);

        // -127 = debranche, 85 = valeur de mise sous tension
        bool ok = (t != DEVICE_DISCONNECTED_C) && t != 85.0f &&
                  t > -55.0f && t < 125.0f;
        if (ok) {
            dsFailCount        = 0;
            data_.storageReady = true;
            data_.storageValid = true;
            data_.storageTempC = t;
        } else if (++dsFailCount >= DS_MAX_FAILS) {  // un echec isole garde la derniere valeur valide
            data_.storageReady = true;
            data_.storageValid = false;
        }
        // Lance la conversion suivante
        ds18b20.requestTemperatures();
        lastDsRequest = now;
    }

    if (now - lastDhtRead >= PERIOD_DHT_MS) {
        float h = dht.readHumidity();
        float t = dht.readTemperature();
        data_.ambientValid = !(isnan(h) || isnan(t));
        if (data_.ambientValid) {
            data_.ambientHum   = h;
            data_.ambientTempC = t;
        }
        lastDhtRead = now;
    }

    if (now - lastLdrRead >= PERIOD_LDR_MS) {
        data_.lux   = adcToLux(analogRead(PIN_LDR));
        lastLdrRead = now;
    }

    updateDebounced(door, now);
    data_.doorOpen = !door.stable;

    // Detection du front d'appui (le bouton est actif a LOW)
    bool ackRaw = (digitalRead(PIN_ACK_BTN) == LOW);
    if (ackRaw && !ackLastRaw && now - ackLastEdge >= ACK_LOCKOUT_MS) {
        ackEdge     = true;
        ackLastEdge = now;
    }
    ackLastRaw = ackRaw;
}

const SensorData& data() { return data_; }

bool consumeAckPress() {
    bool e  = ackEdge;
    ackEdge = false;
    return e;
}

}
