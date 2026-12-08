#include <Arduino.h>
#include "config.h"
#include "settings.h"
#include "device.h"
#include "logic.h"
#include "console.h"
#include "net.h"
#include "display.h"

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("Старт");
    Serial.print("Причина сброса: ");
    Serial.println((int)esp_reset_reason());   // 3 = ESP.restart(), 4 = авария (panic), 5-7 = сторожевой таймер
    displayInit();
    settingsInit();
    settingsPrint();
    deviceInit();      // Периферия и реле
    logicInit();       // Восстановление «Стоп» (клапан закрывается сразу)

    wifiInit();        // Сеть запускаем последней
}

void loop() {
    settingsTick();
    deviceTick();
    consoleTick();
    logicTick();
    wifiTick();
    displayTick();

    float t;
    if (deviceTempNew(t)) logicOnTemp(t);
    if (deviceSensorFailed()) logicOnError();

    if (deviceResetRequested()) {
        settingsReset();
        Serial.println("РЕСТАРТ: сброс по BOOT");
        Serial.flush();
        delay(500);
        ESP.restart();
    }
}