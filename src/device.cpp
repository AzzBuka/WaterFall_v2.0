#include "device.h"
#include "config.h"
#include <GyverDS18.h>

static GyverDS18Single ds(PIN_DS18B20);

static uint32_t tmr = 0;
static bool valveClosed = false;

// Флаги событий (сбрасываются при чтении)
static bool tempFlag = false, errFlag = false, resetFlag = false;
static float tempVal = 0;

// Кнопка BOOT
static uint32_t btnStart = 0;
static bool btnDone = false;

void deviceInit() {
    pinMode(PIN_RELAY, OUTPUT);
    pinMode(PIN_BOOT, INPUT_PULLUP);
    valveSet(false);                // Старт: клапан открыт
    ds.requestTemp();
}

// Нормально открытый клапан: реле включено = закрыт
void valveSet(bool close) {
    valveClosed = close;
    digitalWrite(PIN_RELAY, close ? RELAY_ON : !RELAY_ON);
    Serial.println(close ? ">>> Клапан ЗАКРЫТ" : ">>> Клапан ОТКРЫТ");
}

bool valveIsClosed() { return valveClosed; }

void deviceTick() {
    // Результат измерения
    if (ds.ready()) {
        if (ds.readTemp()) {
            tempVal = ds.getTemp();
            tempFlag = true;
        } else {
            errFlag = true;
        }
    }

    // Новый запрос каждые 3 секунды
    if (millis() - tmr >= MEASURE_PERIOD) {
        tmr = millis();
        ds.requestTemp();
    }

    // Удержание BOOT
    if (digitalRead(PIN_BOOT) == LOW) {
        if (btnStart == 0) btnStart = millis();
        if (!btnDone && millis() - btnStart >= RESET_HOLD_MS) {
            btnDone = true;
            resetFlag = true;
        }
    } else {
        btnStart = 0;
        btnDone = false;
    }
}

bool deviceTempNew(float &t) {
    if (!tempFlag) return false;
    tempFlag = false;
    t = tempVal;
    return true;
}

bool deviceSensorFailed() {
    bool f = errFlag;
    errFlag = false;
    return f;
}

bool deviceResetRequested() {
    bool f = resetFlag;
    resetFlag = false;
    return f;
}

bool deviceBootPressed() {
    return digitalRead(PIN_BOOT) == LOW;
}