#include "display.h"
#include "config.h"
#include "logic.h"
#include "device.h"
#include "settings.h"
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <U8g2lib.h>

// SSD1306 128x32, аппаратный I2C, полный буфер
static U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

#define ALARM_PHASE_MS 700               // Период чередования ALARM / температура

// Шкала сигнала: 4 палочки, level 0..4, yb - нижняя линия
static void drawBars(int x, int yb, int level) {
    for (int i = 0; i < 4; i++) {
        int h = 4 * (i + 1);
        if (i < level) u8g2.drawBox(x + i * 6, yb - h, 4, h);
        else u8g2.drawFrame(x + i * 6, yb - h, 4, h);
    }
}

static int rssiLevel(int r) {
    if (r > -55) return 4;
    if (r > -65) return 3;
    if (r > -75) return 2;
    if (r > -85) return 1;
    return 0;
}

void displayInit() {
    Wire.begin(PIN_SDA, PIN_SCL);        // Пины задаем до u8g2.begin()
    u8g2.begin();
    u8g2.setBusClock(400000);            // Быстрее передача (возможно, уже так по умолчанию)
    u8g2.setContrast(255);
}

// Температура максимально крупно
static void drawTemp(const LogicState &s) {
    u8g2.setFont(u8g2_font_fub30_tn);
    String t = s.valid ? String(s.temp, 2) : String("--.--");
    if (u8g2.getStrWidth(t.c_str()) > 128) t = String(s.temp, 1);   // не влезает: один знак
    u8g2.drawStr(0, 31, t.c_str());
}

// Надпись ALARM самым крупным шрифтом, который влезает по ширине
static void drawAlarm() {
    static const uint8_t *fonts[] = {
        u8g2_font_fub30_tr, u8g2_font_fub25_tr, u8g2_font_fub20_tr
    };
    for (int i = 0; i < 3; i++) {
        u8g2.setFont(fonts[i]);
        int w = u8g2.getStrWidth("ALARM");
        if (w <= 128 || i == 2) {
            int y = (32 + u8g2.getAscent()) / 2;      // по центру по высоте
            u8g2.drawStr((128 - w) / 2, y, "ALARM");
            return;
        }
    }
}

// Основной экран: температура; при тревоге чередуется с ALARM
static void drawMain(const LogicState &s) {
    if (s.alarm && (millis() / ALARM_PHASE_MS) % 2 == 0) drawAlarm();
    else drawTemp(s);
}

// Обрезка строки по ширине (в пикселях) для текущего шрифта
static String fitText(String s, int maxW) {
    while (s.length() > 0 && u8g2.getStrWidth(s.c_str()) > maxW)
        s.remove(s.length() - 1);
    return s;
}

// Экран по кнопке BOOT: SSID, IP, шкала сигнала, под ней dBm
static void drawInfo() {
    String ssid, ip;
    int level = -1;                      // -1 = шкалу не рисуем (режим AP)
    int rssi = 0;

    if (WiFi.getMode() == WIFI_AP_STA) {             // режим AP
        ssid = AP_SSID;
        ip = WiFi.softAPIP().toString();
    } else if (WiFi.status() == WL_CONNECTED) {
        ssid = WiFi.SSID();
        ip = WiFi.localIP().toString();
        rssi = WiFi.RSSI();
        level = rssiLevel(rssi);
    } else {
        ssid = settingsGetWifi().ssid;               // сеть из настроек
        ip = "no WiFi";
        level = 0;
    }

    // Левая колонка: SSID над IP
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 10, fitText(ssid, 100).c_str());
    u8g2.setFont(u8g2_font_7x13B_tf);
    u8g2.drawStr(0, 26, ip.c_str());

    // Правая колонка: шкала, под ней dBm
    if (level >= 0) {
        drawBars(104, 20, level);
        if (rssi != 0) {
            u8g2.setFont(u8g2_font_5x8_tr);
            String r = String(rssi) + "dBm";
            int x = 115 - u8g2.getStrWidth(r.c_str()) / 2;   // по центру под шкалой
            if (x < 0) x = 0;
            u8g2.drawStr(x, 31, r.c_str());
        }
    } else {
        u8g2.setFont(u8g2_font_7x13B_tf);
        u8g2.drawStr(110, 26, "AP");
    }
}

void displayTick() {
    static uint32_t tmr = 0;
    static bool infoOn = false;
    static uint32_t infoStart = 0;

    LogicState s = logicState();

    // Обычный режим: 1 раз в секунду. Тревога и экран BOOT: 4 раза в секунду
    uint32_t period = (s.alarm || infoOn) ? 250 : 1000;
    if (millis() - tmr < period) return;
    tmr = millis();

    // Кнопка BOOT: показываем инфо 5 секунд (пока держат, отсчет продлевается)
    if (deviceBootPressed()) { infoOn = true; infoStart = millis(); }
    if (infoOn && millis() - infoStart >= 5000) infoOn = false;

    uint32_t t0 = millis();

    u8g2.clearBuffer();
    if (infoOn) drawInfo();
    else drawMain(s);
    u8g2.sendBuffer();

    // ВРЕМЕННО: сколько длится отрисовка и отправка
    Serial.print("Экран, мс: ");
    Serial.println(millis() - t0);
}