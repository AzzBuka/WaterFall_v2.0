#pragma once
#include <Arduino.h>

extern float lowLimit;           // Нижний порог, °C
extern float hysteresis;         // Гистерезис, °C

void settingsInit();             // Открыть память, загрузить параметры
void settingsTick();             // Отложенная запись в файл
bool settingsSetLow(float v);    // 50..100, false если вне диапазона
bool settingsSetHys(float v);    // 0.05..5, false если вне диапазона
void settingsReset();            // Сброс на заводские
void settingsPrint();            // Вывод параметров в Serial

// Параметры Wi-Fi клиента
struct WifiCfg {
    String ssid, pass;
    bool dhcp = true;
    String ip, gw, mask, dns;    // для статического IP
};

bool settingsHasWifi();                  // SSID задан?
WifiCfg settingsGetWifi();
void settingsSetWifi(const WifiCfg &c);

bool settingsGetStop();          // Был ли нажат «Стоп»
void settingsSetStop(bool v);

bool settingsWebAuth();                       // Включен ли пароль
String settingsWebPass();
void settingsSetWebAuth(bool en, const String &pass);