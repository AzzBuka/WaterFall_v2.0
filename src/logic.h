#pragma once
#include <Arduino.h>

// Снимок состояния для веб-интерфейса и API
struct LogicState {
    float temp;          // последняя температура
    bool valid;          // есть ли валидное измерение
    bool valveClosed;    // клапан закрыт
    bool waiting;        // идет ожидание 5 минут
    uint32_t waitLeft;   // осталось, секунд
    bool stopped;        // нажат «Стоп»
    bool sensorErr;      // ошибка датчика
    bool alarm;          // перегрев или ошибка датчика
};

void logicInit();            // после settingsInit() и deviceInit()
void logicOnTemp(float t);   // Новое измерение
void logicOnError();         // Ошибка датчика
void logicTick();            // Таймер задержки открытия
void logicStop();            // Кнопка «Стоп»
void logicStart();           // Кнопка «Старт/Продолжить»
LogicState logicState();