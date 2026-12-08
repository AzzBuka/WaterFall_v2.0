#include "net.h"
#include "config.h"
#include "settings.h"
#include <WiFi.h>
#include <WebServer.h>
#include "web.h"

static WebServer server(80);
static bool staMode = false;        // Работаем как клиент сети
static bool webStarted = false;     // Веб-интерфейс уже запущен
static uint32_t lastAttempt = 0;    // Начало текущей попытки подключения
static uint32_t restartAt = 0;      // Время перезапуска после сохранения (0 = не задано)

// Экранирование текста для HTML
static String esc(const String &s) {
    String r;
    for (char c : s) {
        if (c == '&') r += "&amp;";
        else if (c == '<') r += "&lt;";
        else if (c == '"') r += "&quot;";
        else r += c;
    }
    return r;
}

// Страница настройки Wi-Fi
static String setupPage() {
    WifiCfg c = settingsGetWifi();
    String h = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
                 "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                 "<title>WaterFall: настройка</title>"
                 "<style>body{font-family:sans-serif;max-width:400px;margin:20px auto;padding:0 10px}"
                 "input,select,button{width:100%;padding:10px;margin:4px 0 12px;box-sizing:border-box;font-size:16px}"
                 "button{background:#2a7;color:#fff;border:0}"
                 ".pw{position:relative}.pw input{padding-right:48px}"
                 ".pw button.eye{position:absolute;right:0;top:4px;width:44px;height:44px;"
                 "margin:0;background:none;color:#555;font-size:20px}</style></head><body>"
                 "<h2>Настройка Wi-Fi</h2><form method='POST' action='/save'>"
                 "<p>MAC устройства: <b>");
    h += WiFi.macAddress();
    h += F("</b></p><label>Сеть</label><select name='ssid'>");

    int n = WiFi.scanNetworks();     // Блокирует на несколько секунд
    for (int i = 0; i < n; i++) {
        String s = WiFi.SSID(i);
        h += "<option value='" + esc(s) + "'";
        if (s == c.ssid) h += " selected";
        h += ">" + esc(s) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
    }
    h += F("</select><label>Пароль</label>"
           "<div class='pw'><input type='password' name='pass' id='pw'>"
           "<button type='button' class='eye' onclick='e()'>&#128065;</button></div>"
           "<label><input type='checkbox' name='dhcp' id='d' style='width:auto' "
           "onchange='t()'");
    if (c.dhcp) h += " checked";
    h += F("> Получать адрес автоматически (DHCP)</label>"
           "<div id='s'>"
           "<label>IP</label><input name='ip' value='");
    h += esc(c.ip) + F("'><label>Шлюз</label><input name='gw' value='");
    h += esc(c.gw) + F("'><label>Маска</label><input name='mask' value='");
    h += esc(c.mask) + F("'><label>DNS</label><input name='dns' value='");
    h += esc(c.dns) + F("'></div><button type='submit'>Сохранить</button></form>"
                        "<script>function t(){document.getElementById('s').style.display="
                        "document.getElementById('d').checked?'none':'block'}t();"
                        "function e(){var p=document.getElementById('pw');"
                        "p.type=p.type=='password'?'text':'password'}</script>"
                        "</body></html>");
    return h;
}

// Сохранение настроек
static void handleSave() {
    WifiCfg c;
    c.ssid = server.arg("ssid");
    c.pass = server.arg("pass");
    c.dhcp = server.hasArg("dhcp");
    c.ip = server.arg("ip");
    c.gw = server.arg("gw");
    c.mask = server.arg("mask");
    c.dns = server.arg("dns");

    if (c.ssid.length() == 0) {
        server.send(400, "text/plain; charset=utf-8", "Не выбрана сеть");
        return;
    }
    if (!c.dhcp) {                   // Проверка статического адреса
        IPAddress a;
        if (!a.fromString(c.ip) || !a.fromString(c.gw) || !a.fromString(c.mask)) {
            server.send(400, "text/plain; charset=utf-8", "Неверный IP, шлюз или маска");
            return;
        }
    }
    settingsSetWifi(c);
    server.send(200, "text/html; charset=utf-8",
                "<meta charset='utf-8'><h3>Сохранено. Перезагрузка...</h3>");
    restartAt = millis() + 2000;     // Даем ответу уйти клиенту
}

// Режим точки доступа + страница настройки
static void startAP() {
    staMode = false;
    WiFi.disconnect();
    WiFi.mode(WIFI_AP_STA);          // STA нужен для сканирования сетей
    WiFi.softAP(AP_SSID, AP_PASS);
    WiFi.setTxPower(WIFI_TX_POWER_AP);
    server.on("/", HTTP_GET, []() {
        server.send(200, "text/html; charset=utf-8", setupPage());
    });
    server.on("/save", HTTP_POST, handleSave);
    server.begin();
    Serial.print("Режим AP: ");
    Serial.print(AP_SSID);
    Serial.print(", адрес ");
    Serial.println(WiFi.softAPIP());
}

// Подключение к сети как клиент
static void startSTA() {
    WifiCfg c = settingsGetWifi();
    WiFi.persistent(false);                // Не писать параметры Wi-Fi во флеш
    WiFi.setAutoReconnect(true);           // Автопереподключение при обрыве
    WiFi.mode(WIFI_STA);
    if (!c.dhcp) {
        IPAddress ip, gw, mask, dns;
        ip.fromString(c.ip);
        gw.fromString(c.gw);
        mask.fromString(c.mask);
        if (!dns.fromString(c.dns)) dns = gw;   // DNS не задан: берем шлюз
        WiFi.config(ip, gw, mask, dns);
    }
    WiFi.begin(c.ssid.c_str(), c.pass.c_str());
    WiFi.setSleep(false);                  // Без энергосбережения модема
    WiFi.setTxPower(WIFI_TX_POWER_STA);    // Максимальная мощность
    Serial.print("Мощность (x0.25 dBm): ");
    Serial.println((int)WiFi.getTxPower()); // Ожидается 78 = 19.5 dBm
    staMode = true;
    lastAttempt = millis();
    Serial.print("Подключение к сети ");
    Serial.println(c.ssid);
    Serial.print("DHCP: ");
    Serial.print(c.dhcp ? "да" : "нет");
    Serial.print(", IP: ");  Serial.print(c.ip);
    Serial.print(", шлюз: "); Serial.print(c.gw);
    Serial.print(", маска: "); Serial.print(c.mask);
    Serial.print(", DNS: "); Serial.println(c.dns);
    Serial.print("MAC: ");
    Serial.println(WiFi.macAddress());
}

// Повторная попытка подключения с сохраненными параметрами
// (статический IP, если он был задан, сохраняется в WiFi.config)
static void retrySTA() {
    if (!settingsHasWifi()) return;  // Без SSID повтор не выполняем
    WifiCfg c = settingsGetWifi();
    Serial.print("Повторное подключение к сети ");
    Serial.println(c.ssid);
    WiFi.disconnect();
    WiFi.begin(c.ssid.c_str(), c.pass.c_str());
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_TX_POWER_STA);
    lastAttempt = millis();
}

void wifiInit() {
    setCpuFrequencyMhz(160);               // Максимум для ESP32-C3 (160 МГц)
    if (settingsHasWifi()) startSTA();
    else startAP();
}

void wifiTick() {
    server.handleClient();

    if (restartAt && millis() >= restartAt) {
        Serial.println("РЕСТАРТ: сработал restartAt");
        Serial.flush();
        ESP.restart();
    }

    if (!staMode) return;            // В режиме AP больше ничего не делаем

    // Настройки стерты, а мы в режиме клиента: перезапуск для старта AP
    if (!settingsHasWifi()) {
        Serial.println("Настройки Wi-Fi стерты, перезапуск");
        Serial.flush();
        delay(200);
        ESP.restart();
    }

    if (WiFi.status() == WL_CONNECTED) {
        lastAttempt = millis();      // Пока связь есть, отсчет таймаута сброшен
        if (!webStarted) {           // Веб запускаем один раз
            webStarted = true;
            Serial.print("Подключено, IP: ");
            Serial.println(WiFi.localIP());
            webAttach(server);
        }
    } else if (millis() - lastAttempt >= STA_TIMEOUT) {
        // Связи нет дольше таймаута: пробуем снова, в AP не уходим
        Serial.print("Статус Wi-Fi: ");
        Serial.println((int)WiFi.status());
        retrySTA();
    }
}