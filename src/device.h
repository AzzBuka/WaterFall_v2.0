#pragma once
#include <Arduino.h>

void deviceInit();
void deviceTick();                  // Опрос датчика и кнопки

bool deviceTempNew(float &t);       // true, если есть новое измерение
bool deviceSensorFailed();          // true, если была ошибка датчика
bool deviceResetRequested();        // true, если BOOT удержана 30 с

void valveSet(bool close);          // true = закрыть клапан
bool valveIsClosed();

bool deviceBootPressed();           // Кнопка BOOT сейчас нажата