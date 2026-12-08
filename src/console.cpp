#include "console.h"
#include "settings.h"
#include <Arduino.h>

void consoleTick() {
    static String buf;
    while (Serial.available()) {
        char c = Serial.read();
        if (c != '\n' && c != '\r') {
            buf += c;
            continue;
        }
        if (buf.length() == 0) continue;
        String s = buf;
        buf = "";
        s.trim();

        if (s.startsWith("low ")) {
            if (settingsSetLow(s.substring(4).toFloat())) settingsPrint();
            else Serial.println("Нижний порог: 50..100");
        } else if (s.startsWith("hys ")) {
            if (settingsSetHys(s.substring(4).toFloat())) settingsPrint();
            else Serial.println("Гистерезис: 0.05..5");
        } else if (s == "show") {
            settingsPrint();
        } else if (s == "reset") {
            settingsReset();
        } else {
            Serial.println("Неизвестная команда. Доступно: low X, hys X, show, reset");
        }
    }
}