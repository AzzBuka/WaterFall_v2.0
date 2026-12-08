#include "logic.h"
#include "config.h"
#include "settings.h"
#include "device.h"

static bool waitReopen = false;
static uint32_t waitStart = 0;
static float lastTemp = 0;
static bool tempValid = false;
static bool sensorErr = false;
static bool stopped = false;

// Восстановление режима «Стоп» после перезагрузки
void logicInit() {
    stopped = settingsGetStop();
    if (stopped) {
        valveSet(true);
        Serial.println("Режим СТОП восстановлен из памяти");
    }
}

void logicOnTemp(float t) {
    lastTemp = t;
    tempValid = true;
    sensorErr = false;
    Serial.print("Температура: ");
    Serial.println(t);

    if (stopped) return;         // В режиме «Стоп» клапан закрыт, решений нет

    float highLimit = lowLimit + hysteresis;
    if (t > highLimit) {
        // Строго выше верхнего порога: закрываем, отсчет отменяем
        waitReopen = false;
        if (!valveIsClosed()) valveSet(true);
    } else if (t <= lowLimit && valveIsClosed() && !waitReopen) {
        // Достигли нижнего порога: отсчет стабилизации пара
        waitReopen = true;
        waitStart = millis();
        Serial.println("Нижний порог достигнут, ждем стабилизации...");
    }
}

void logicOnError() {
    Serial.println("Ошибка датчика, закрываем клапан");
    sensorErr = true;
    tempValid = false;
    waitReopen = false;
    if (!valveIsClosed()) valveSet(true);
}

void logicTick() {
    if (stopped) return;
    if (waitReopen && millis() - waitStart >= REOPEN_DELAY) {
        waitReopen = false;
        if (tempValid && lastTemp <= lowLimit + hysteresis) {
            valveSet(false);
        } else {
            Serial.println("Температура выше верхнего порога, клапан остается закрытым");
        }
    }
}

void logicStop() {
    stopped = true;
    waitReopen = false;
    settingsSetStop(true);
    valveSet(true);
    Serial.println("СТОП нажат");
}

void logicStart() {
    if (!stopped) return;
    stopped = false;
    settingsSetStop(false);
    Serial.println("ПРОДОЛЖИТЬ нажат, проверяем температуру");
    // Клапан открываем только если нет перегрева
    if (tempValid && lastTemp <= lowLimit + hysteresis) {
        valveSet(false);
    } else {
        Serial.println("Перегрев или нет измерения, клапан остается закрытым");
    }
}

LogicState logicState() {
    LogicState s;
    s.temp = lastTemp;
    s.valid = tempValid;
    s.valveClosed = valveIsClosed();
    s.waiting = waitReopen;
    s.waitLeft = 0;
    if (waitReopen) {
        uint32_t el = millis() - waitStart;
        if (el < REOPEN_DELAY) s.waitLeft = (REOPEN_DELAY - el) / 1000;
    }
    s.stopped = stopped;
    s.sensorErr = sensorErr;
    s.alarm = !stopped && (sensorErr || (tempValid && lastTemp > lowLimit + hysteresis));
    return s;
}