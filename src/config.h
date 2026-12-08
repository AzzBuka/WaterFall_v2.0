#pragma once

#define PIN_DS18B20 7            // Линия данных датчика
#define PIN_RELAY   3            // Выход на SSR
#define PIN_BOOT    9            // Кнопка BOOT (LOW = нажата)
#define RELAY_ON    HIGH         // Высокий уровень = клапан закрыт

#define MEASURE_PERIOD 3000      // Период измерения, мс
#define RESET_HOLD_MS  30000     // Удержание BOOT для сброса, мс
#define REOPEN_DELAY   300000    // Задержка открытия, мс (боевое: 300000)

#define DEF_LOW 60.0f            // Заводской нижний порог
#define DEF_HYS 1.0f             // Заводской гистерезис

#define AP_SSID     "WaterFall-Setup"   // Имя точки доступа
#define AP_PASS     "12345678"          // Пароль AP (мин. 8 символов, "" = открытая)
#define STA_TIMEOUT 30000               // Ожидание подключения к сети, мс

#define WIFI_TX_POWER_AP  WIFI_POWER_8_5dBm    // Режим AP (оставляем как было)
#define WIFI_TX_POWER_STA WIFI_POWER_19_5dBm   // Режим STA: максимум

#define PIN_SDA 5                // I2C OLED
#define PIN_SCL 6