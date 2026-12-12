#pragma once

#include <Arduino.h>

// Broches de l'ESP32 (identiques au circuit Wokwi diagram.json)
constexpr uint8_t PIN_DS18B20   = 4;
constexpr uint8_t PIN_DHT22     = 15;
constexpr uint8_t PIN_LDR       = 34;
constexpr uint8_t PIN_DOOR      = 27;  // contact de porte : LOW = fermee
constexpr uint8_t PIN_ACK_BTN   = 26;

constexpr uint8_t PIN_I2C_SDA   = 21;
constexpr uint8_t PIN_I2C_SCL   = 22;
constexpr uint8_t LCD_I2C_ADDR  = 0x27;

constexpr uint8_t PIN_RELAY     = 23;
constexpr uint8_t PIN_LED_GREEN = 5;
constexpr uint8_t PIN_LED_BLUE  = 2;
constexpr uint8_t PIN_LED_RED   = 18;
constexpr uint8_t PIN_BUZZER    = 19;

constexpr uint8_t KEYPAD_ROWS = 4;
constexpr uint8_t KEYPAD_COLS = 3;
constexpr uint8_t PIN_KEYPAD_ROWS[KEYPAD_ROWS] = {13, 14, 25, 33};
constexpr uint8_t PIN_KEYPAD_COLS[KEYPAD_COLS] = {32, 16, 17};

// Valeurs par defaut du scenario (modifiables par la console serie)
constexpr float    DEFAULT_ALARM_TEMP_C    = 8.0f;
constexpr float    DEFAULT_ALARM_HYST_C    = 0.5f;  // l'alarme cesse sous 8.0 - 0.5 C
constexpr float    DEFAULT_COOL_ON_C       = 5.0f;
constexpr float    DEFAULT_COOL_OFF_C      = 3.0f;
constexpr uint32_t DEFAULT_DOOR_TIMEOUT_S  = 30;
constexpr uint32_t DEFAULT_ACCESS_WINDOW_S = 15;  // delai pour ouvrir apres un code correct
constexpr float    DEFAULT_LIGHT_LUX       = 100.0f;
constexpr uint32_t DEFAULT_LIGHT_TIMEOUT_S = 60;
constexpr const char* DEFAULT_ACCESS_CODE  = "1234";

// Periodes de rafraichissement gerees avec millis()
constexpr uint32_t PERIOD_DS18B20_MS = 1000;
constexpr uint32_t PERIOD_DHT_MS     = 2000;
constexpr uint32_t PERIOD_LDR_MS     = 250;
constexpr uint32_t PERIOD_DISPLAY_MS = 500;
constexpr uint32_t PERIOD_PAGE_MS    = 3000;
constexpr uint32_t PERIOD_LOG_MS     = 5000;
constexpr uint32_t DEBOUNCE_MS       = 50;
