#include "web.h"
#include "settings.h"
#include "logic.h"

static WebServer *srv;

// Единственная страница интерфейса
static const char PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>WaterFall</title>
<style>
body{font-family:sans-serif;max-width:480px;margin:10px auto;padding:0 10px;text-align:center}
#t{font-size:56px;font-weight:bold;margin:10px 0}
#st{font-size:22px;font-weight:bold;margin-bottom:14px;padding:10px;border-radius:8px;background:#eee}
.open{background:#d8f3dc;color:#1b7a2f}
.closed{background:#ffe8cc;color:#b35c00}
.wait{background:#d6e8ff;color:#1a5fb4}
.stop{background:#e0e0e0;color:#555}
.al{background:#d33;color:#fff}
.row{display:flex;gap:10px;margin:10px 0}
.row div{flex:1;text-align:left}
input{width:100%;padding:10px;font-size:18px;box-sizing:border-box}
button{width:100%;padding:14px;font-size:20px;border:0;border-radius:8px;color:#fff;background:#38c;margin:6px 0}
#bs{height:90px;font-size:28px;background:#2a7}
#bp{height:90px;font-size:28px;background:#d33}
button:disabled{opacity:.35}
</style></head><body>
<div id="t">--</div>
<div id="st">...</div>
<div class="row">
<div>Нижний порог, °C<input id="low" type="number" min="50" max="100" step="0.05"></div>
<div>Гистерезис, °C<input id="hys" type="number" min="0.05" max="5" step="0.05"></div>
</div>
<div>Верхний порог: <b id="hi">--</b> °C</div>
<div>Wi-Fi: <b id="rs">--</b></div>
<button onclick="setp()">Применить пороги</button>
<button style="background:#c80" onclick="if(confirm('Принять текущую температуру как нижний порог?'))post('/api/fix')">Фиксировать значение</button>
<div class="row">
<button id="bs" onclick="post('/api/start')">Старт</button>
<button id="bp" onclick="post('/api/stop')">Стоп</button>
</div>
<div>Звук тревоги: <span id="sn">не выбран</span></div>
<input type="file" id="sf" accept="audio/*">
<hr>
<label><input type="checkbox" id="ae" style="width:auto"> Установить пароль (логин: admin)</label>
<input id="ap" type="password" placeholder="Пароль, 4-32 символа">
<button onclick="seta()">Сохранить доступ</button>
<script>
const $=id=>document.getElementById(id);
let aud=null;
let aInit=false;
let lastOk=Date.now(), lost=false, ac=null, beepTmr=null;
const LOST_MS=5000;
// Встроенный сигнал, если файл не выбран
function beep(){
  if(!ac) ac=new (window.AudioContext||window.webkitAudioContext)();
  const o=ac.createOscillator(), g=ac.createGain();
  o.frequency.value=880; g.gain.value=0.3;
  o.connect(g); g.connect(ac.destination);
  o.start(); o.stop(ac.currentTime+0.3);
}
function alarmOn(){
  if(aud){ if(aud.paused) aud.play().catch(()=>{}); }
  else if(!beepTmr){ beep(); beepTmr=setInterval(beep,700); }
}
function alarmOff(){
  if(aud){ aud.pause(); aud.currentTime=0; }
  if(beepTmr){ clearInterval(beepTmr); beepTmr=null; }
}
$('sf').onchange=e=>{
  const f=e.target.files[0]; if(!f) return;
  aud=new Audio(URL.createObjectURL(f)); aud.loop=true;
  $('sn').textContent=f.name;
  if(!ac) ac=new (window.AudioContext||window.webkitAudioContext)();
};
function show(s){
  $('t').textContent=s.valid?s.temp.toFixed(2)+' °C':'нет данных';
  let txt={open:'Клапан ОТКРЫТ',closed:'Клапан ЗАКРЫТ',wait:'Клапан закрыт, ожидание '+s.waitLeft+' с',
           stop:'СТОП: клапан закрыт',error:'ОШИБКА ДАТЧИКА, клапан закрыт'}[s.state];
  $('st').textContent=txt;
  $('st').className=s.alarm?'al':s.state;
  $('hi').textContent=s.high.toFixed(2);
  if(document.activeElement!==$('low')) $('low').value=s.low.toFixed(2);
  if(document.activeElement!==$('hys')) $('hys').value=s.hys.toFixed(2);
  $('bs').textContent=s.stopped?'Продолжить':'Старт';
  $('bs').disabled=!s.stopped;
  $('bp').disabled=s.stopped;
  if(!aInit){ $('ae').checked=s.auth; aInit=true; }
    $('rs').textContent=s.rssi?s.rssi+' дБм ('+(s.rssi>-55?'отлично':s.rssi>-65?'хорошо':s.rssi>-75?'средне':'слабо')+')':'--';
  lastOk=Date.now(); lost=false;
  if(s.alarm) alarmOn(); else alarmOff();
}
async function post(p,body){
  try{
    const r=await fetch(p,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body||''});
    const j=await r.json();
    if(j.error) alert(j.error); else show(j);
  }catch(e){ $('st').textContent='НЕТ СВЯЗИ'; $('st').className='al'; }
}
function setp(){ post('/api/set','low='+$('low').value+'&hys='+$('hys').value); }
async function poll(){
  try{
    const r=await fetch('/api/status',{signal:AbortSignal.timeout(2000)});
    show(await r.json());
  }catch(e){}
}
function seta(){
  post('/api/auth','en='+($('ae').checked?1:0)+'&pass='+encodeURIComponent($('ap').value));
  $('ap').value=''; aInit=false;
}
// Контроль связи: проверка раз в секунду
function watchdog(){
  if(Date.now()-lastOk>LOST_MS){
    lost=true;
    $('st').textContent='НЕТ СВЯЗИ'; $('st').className='al';
    alarmOn();
  }
}
poll(); setInterval(poll,1000); setInterval(watchdog,1000);
</script></body></html>)rawliteral";

// Проверка пароля (если включен). false = ответ 401 уже отправлен
static bool auth() {
    if (!settingsWebAuth()) return true;
    String p = settingsWebPass();
    if (srv->authenticate("admin", p.c_str())) return true;
    srv->requestAuthentication(BASIC_AUTH, "WaterFall");
    return false;
}
// Состояние в JSON
static String statusJson() {
    LogicState s = logicState();
    const char *state = "open";
    if (s.stopped) state = "stop";
    else if (s.sensorErr) state = "error";
    else if (s.valveClosed && s.waiting) state = "wait";
    else if (s.valveClosed) state = "closed";

    String j = "{";
    j += "\"temp\":" + String(s.temp, 2);
    j += ",\"valid\":" + String(s.valid ? "true" : "false");
    j += ",\"valve_closed\":" + String(s.valveClosed ? "true" : "false");
    j += ",\"state\":\"" + String(state) + "\"";
    j += ",\"waitLeft\":" + String(s.waitLeft);
    j += ",\"stopped\":" + String(s.stopped ? "true" : "false");
    j += ",\"alarm\":" + String(s.alarm ? "true" : "false");
    j += ",\"low\":" + String(lowLimit, 2);
    j += ",\"hys\":" + String(hysteresis, 2);
    j += ",\"high\":" + String(lowLimit + hysteresis, 2);
    j += ",\"auth\":" + String(settingsWebAuth() ? "true" : "false");
    j += ",\"rssi\":" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0);
    j += "}";
    return j;
}

static void sendStatus() {
    if (!auth()) return;
    srv->send(200, "application/json", statusJson());
}

static void sendError(const char *msg) {
    srv->send(400, "application/json; charset=utf-8", String("{\"error\":\"") + msg + "\"}");
}

// POST /api/set  low=60&hys=1 (параметры можно передавать по отдельности)
static void handleSet() {
    if (!auth()) return;
    if (srv->hasArg("low") && !settingsSetLow(srv->arg("low").toFloat())) {
        sendError("Нижний порог: 50..100");
        return;
    }
    if (srv->hasArg("hys") && !settingsSetHys(srv->arg("hys").toFloat())) {
        sendError("Гистерезис: 0.05..5");
        return;
    }
    settingsPrint();
    sendStatus();
}

// POST /api/fix: текущая температура становится нижним порогом
static void handleFix() {
    if (!auth()) return;
    LogicState s = logicState();
    if (!s.valid) {
        sendError("Нет данных с датчика");
        return;
    }
    if (!settingsSetLow(s.temp)) {
        sendError("Температура вне диапазона 50..100, зафиксировать нельзя");
        return;
    }
    settingsPrint();
    sendStatus();
}

// POST /api/auth  en=1&pass=... (включить) или en=0 (выключить)
static void handleAuth() {
    if (!auth()) return;
    bool en = srv->arg("en") == "1";
    String p = srv->arg("pass");
    if (en && (p.length() < 4 || p.length() > 32)) {
        sendError("Пароль: 4..32 символа");
        return;
    }
    settingsSetWebAuth(en, p);
    Serial.println(en ? "Пароль веб-интерфейса включен" : "Пароль веб-интерфейса выключен");
    sendStatus();
}

void webAttach(WebServer &s) {
    srv = &s;
    s.on("/", HTTP_GET, []() { if (!auth()) return; srv->send(200, "text/html; charset=utf-8", PAGE); });
    s.on("/api/status", HTTP_GET, sendStatus);
    s.on("/api/set", HTTP_POST, handleSet);
    s.on("/api/start", HTTP_POST, []() { if (!auth()) return; logicStart(); sendStatus(); });
    s.on("/api/stop", HTTP_POST, []() { if (!auth()) return; logicStop(); sendStatus(); });
    s.on("/api/fix", HTTP_POST, handleFix);
    s.on("/api/auth", HTTP_POST, handleAuth);
    s.begin();
}