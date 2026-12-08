#include "settings.h"
#include "config.h"
#include <LittleFS.h>
#include <GyverDBFile.h>

// Ключи базы данных
DB_KEYS(kk, k_low, k_hys, k_ssid, k_pass, k_dhcp, k_ip, k_gw, k_mask, k_dns, k_stop, k_wen, k_wpw);

static GyverDBFile db(&LittleFS, "/settings.db");

float lowLimit = DEF_LOW;
float hysteresis = DEF_HYS;

// Копия из базы в рабочие переменные
static void apply() {
    lowLimit = db.get(kk::k_low).toFloat();
    hysteresis = db.get(kk::k_hys).toFloat();
}

void settingsInit() {
    LittleFS.begin(true);        // true = форматировать при первой загрузке
    db.begin();
    db.init(kk::k_low, DEF_LOW); // создать ключ, если его нет
    db.init(kk::k_hys, DEF_HYS);
    db.init(kk::k_ssid, "");
    db.init(kk::k_pass, "");
    db.init(kk::k_dhcp, 1);
    db.init(kk::k_ip, "");
    db.init(kk::k_gw, "");
    db.init(kk::k_mask, "255.255.255.0");
    db.init(kk::k_dns, "");
    db.init(kk::k_stop, 0);
    db.init(kk::k_wen, 0);
    db.init(kk::k_wpw, "");
    apply();
}

void settingsTick() {
    db.tick();
}

bool settingsSetLow(float v) {
    if (v < 50.0f || v > 100.0f) return false;
    db[kk::k_low] = v;
    db.update();
    apply();
    return true;
}

bool settingsSetHys(float v) {
    if (v < 0.05f || v > 5.0f) return false;
    db[kk::k_hys] = v;
    db.update();
    apply();
    return true;
}

void settingsReset() {
    db[kk::k_low] = DEF_LOW;
    db[kk::k_hys] = DEF_HYS;
    db[kk::k_ssid] = "";
    db[kk::k_pass] = "";
    db[kk::k_dhcp] = 1;
    db[kk::k_ip] = "";
    db[kk::k_gw] = "";
    db[kk::k_mask] = "255.255.255.0";
    db[kk::k_dns] = "";
    db[kk::k_stop] = 0;
    db[kk::k_wen] = 0;
    db[kk::k_wpw] = "";
    db.update();
    apply();
    Serial.println("!!! Сброс на заводские параметры");
    settingsPrint();
}

void settingsPrint() {
    Serial.print("Параметры: нижний порог = ");
    Serial.print(lowLimit);
    Serial.print(", гистерезис = ");
    Serial.print(hysteresis);
    Serial.print(", верхний порог = ");
    Serial.println(lowLimit + hysteresis);
}

bool settingsHasWifi() {
    return db.get(kk::k_ssid).toString().length() > 0;
}

WifiCfg settingsGetWifi() {
    WifiCfg c;
    c.ssid = db.get(kk::k_ssid).toString();
    c.pass = db.get(kk::k_pass).toString();
    c.dhcp = db.get(kk::k_dhcp).toInt() != 0;
    c.ip   = db.get(kk::k_ip).toString();
    c.gw   = db.get(kk::k_gw).toString();
    c.mask = db.get(kk::k_mask).toString();
    c.dns  = db.get(kk::k_dns).toString();
    return c;
}

void settingsSetWifi(const WifiCfg &c) {
    db[kk::k_ssid] = c.ssid;
    db[kk::k_pass] = c.pass;
    db[kk::k_dhcp] = c.dhcp ? 1 : 0;
    db[kk::k_ip]   = c.ip;
    db[kk::k_gw]   = c.gw;
    db[kk::k_mask] = c.mask;
    db[kk::k_dns]  = c.dns;
    db.update();
}

bool settingsGetStop() {
    return db.get(kk::k_stop).toInt() != 0;
}

void settingsSetStop(bool v) {
    db[kk::k_stop] = v ? 1 : 0;
    db.update();
}

bool settingsWebAuth() {
    return db.get(kk::k_wen).toInt() != 0;
}

String settingsWebPass() {
    return db.get(kk::k_wpw).toString();
}

void settingsSetWebAuth(bool en, const String &pass) {
    db[kk::k_wen] = en ? 1 : 0;
    db[kk::k_wpw] = en ? pass : String("");
    db.update();
}
