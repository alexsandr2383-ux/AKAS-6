// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
// Коммерческое использование запрещено без письменного разрешения авторов.

// ============================================================================
//  АНТЕННЫЙ РОТАТОР — ПРОШИВКА ESP32  (без внешних библиотек)
//  Авторы: А. Н. Кошевой (UB6A) — конструкция, пайка, испытания на железе;
//          А. М. Скляров (UD6ANF) — программное обеспечение (код с нуля)
//
//  Устройство собирается либо на Arduino (см. ../../Прошивки/AVR), либо на ESP32 —
//  одна прошивка другую не требует. Здесь ESP32 работает ВМЕСТО Arduino.
//
//  Две роли одной прошивки:
//    ROLE_CONTROLLER = 1 — АВТОНОМНЫЙ КОНТРОЛЛЕР (по умолчанию): ESP32 сам
//        управляет реле и читает потенциометры, Arduino не нужен.
//    ROLE_CONTROLLER = 0 — МОСТ: ESP32 принимает команды по WiFi/BLE/USB и
//        передаёт их Arduino (Nano/Uno/Pro Mini) по UART2; ответы Arduino
//        возвращаются клиентам.  Прошивка Arduino не меняется.
//
//  Каналы управления работают одновременно:
//    • WiFi : точка доступа Rotator, http://192.168.4.1 (веб-пульт), WS на :81
//    • BLE  : Nordic UART Service — как ждёт приложение RotatorNeroApp
//    • USB  : UART0 115200, команды GS-232A текстом («UART-TTL к ПК»)
//    • UART2 (роль моста): 9600 к Arduino
//
//  Протокол: Yaesu GS-232A — C, C2, M, W, S, SA, SE, R, L, U, D
//  Служебные: V (версия), X1..X5 (калибровка, только ROLE_CONTROLLER=1)
// ============================================================================

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#include "page.h"
#include "ws.h"

// ─────────────────────────── НАСТРОЙКИ ─────────────────────────────────────
#define ROLE_CONTROLLER 1        // 1 = ESP32 вместо Arduino (сам управляет реле); 0 = мост к Arduino
#define USE_BLE 1                // 1 = включить Bluetooth (Nordic UART)
#define AZ_SHORT_PATH 1          // 1 = по азимуту ехать коротким путём
#define AZ_LIMIT_STOP 1          // 1 = не выезжать за 0/359 (механические упоры)
// Предел цели по элевации в десятых градуса: 450 = 45,0° (штатная механика),
// 900 = 90,0° для ротатора с полным ходом. Измерение не ограничивается.
#define EL_LIMIT_DEG10 450

const char* FW_VERSION = "AKAS-6 ESP v1.1";

const char* AP_SSID = "AKAS-6";
const char* AP_PASS = "rotator123";      // WPA2, не короче 8 символов

const char* STA_SSID = "";               // необязательно: домашняя сеть
const char* STA_PASS = "";

constexpr uint16_t HTTP_PORT = 80;
constexpr uint16_t WS_PORT   = 81;       // веб-пульт подставляет этот порт сам
constexpr uint16_t WS_PORT_APP = 3000;   // порт по умолчанию в мобильном приложении

// ─────────────────────── ВЫВОДЫ: режим контроллера ─────────────────────────
#if ROLE_CONTROLLER
constexpr uint8_t PIN_AZ_CW  = 25;
constexpr uint8_t PIN_AZ_CCW = 26;
constexpr uint8_t PIN_EL_UP  = 27;
constexpr uint8_t PIN_EL_DN  = 14;
constexpr uint8_t PIN_POT_AZ = 34;       // ADC1, только вход
constexpr uint8_t PIN_POT_EL = 35;
constexpr bool    RELAY_ACTIVE_LOW = true;
#endif

// ─────────────────────── ВЫВОДЫ: режим моста ───────────────────────────────
constexpr int8_t   UART2_RX = 16;        // к TX Arduino
constexpr int8_t   UART2_TX = 17;        // к RX Arduino
constexpr uint32_t ARDUINO_BAUD = 9600;

// ─────────────────────────── ТАЙМИНГИ ──────────────────────────────────────
constexpr uint32_t RELAY_MIN_GAP  = 400;    // мс: пауза между переключениями реле
constexpr uint32_t DEADMAN_MS     = 3000;   // мс без команд → стоп
constexpr uint32_t SENSOR_PERIOD  = 20;     // мс: опрос датчиков
constexpr uint16_t SENSOR_ANOMALY = 400;    // отсчётов АЦП: отбраковка выброса
constexpr int16_t  HYST_DEFAULT   = 10;     // гистерезис 1.0° (в десятых)

// ─────────────────────────── СОСТОЯНИЕ ─────────────────────────────────────
WebServer http(HTTP_PORT);
WsServer  ws(WS_PORT);
WsServer  wsApp(WS_PORT_APP);   // второй WS-порт: приложение ходит на 3000
Preferences prefs;

// Углы и цели — в десятых долях градуса (3590 = 359.0°)
int16_t azDeg = 0, elDeg = 0;
int16_t targetAz = 0, targetEl = 0;
uint8_t hystX10 = HYST_DEFAULT;

int8_t   serialAzDir = 0, serialElDir = 0;
uint32_t lastRotateCmdMs = 0;
bool     rotating = false;

String rxLine;          // приём по USB
String bridgeLine;      // приём от Arduino (роль моста)

#if ROLE_CONTROLLER
int16_t azCalMin = 0, azCalMax = 4095, elCalMin = 0, elCalMax = 4095;
int16_t azFilt = 0, elFilt = 0, azPrev = 0, elPrev = 0;
bool    sensorFirst = true;
int8_t  azWant = 0, azNow = 0, elWant = 0, elNow = 0;
uint32_t azLastChange = 0, elLastChange = 0;
#endif

// ─────────────────────── ПРЕДВАРИТЕЛЬНЫЕ ОБЪЯВЛЕНИЯ ────────────────────────
void handleCommand(const String& cmd, bool fromNet);
void stopAll();
void bleNotify(const String& line);

// ─────────────────────────── УТИЛИТЫ ───────────────────────────────────────
String pad3(long v) {
  String s = String(constrain(v, 0L, 999L));
  while (s.length() < 3) s = "0" + s;
  return s;
}

int16_t parseNum(const String& s, int from, int count) {
  long v = 0;
  for (int i = from; i < from + count && i < (int)s.length(); i++) {
    char c = s[i];
    if (c >= '0' && c <= '9') v = v * 10 + (c - '0');
    else if (c == ' ') continue;
    else return -1;
  }
  return (int16_t)v;
}

// Ответ во все каналы: USB + WebSocket (оба порта) + BLE
void wsBroadcast(const String& s) {
  ws.sendAll(s);
  wsApp.sendAll(s);
}

void reply(const String& line) {
  Serial.println(line);
  wsBroadcast("{\"type\":\"raw\",\"line\":\"" + line + "\"}");
  bleNotify(line);
}

String posJson() {
  return "{\"type\":\"position\",\"az\":" + String(azDeg / 10) +
         ",\"el\":" + String(elDeg / 10) + "}";
}

void broadcastPosition() {
  wsBroadcast(posJson());
  bleNotify("AZ=" + pad3(azDeg / 10) + " EL=" + pad3(elDeg / 10));
}

// ─────────────────────────── BLE (Nordic UART) ─────────────────────────────
#if USE_BLE
BLEServer*         bleSrv = nullptr;
BLECharacteristic* bleTx  = nullptr;   // команды (write)
BLECharacteristic* bleRx  = nullptr;   // ответы (notify)
bool               bleUp  = false;

class BleServerCb : public BLEServerCallbacks {
  void onConnect(BLEServer*) override {
    bleUp = true;
    Serial.println("[BLE] клиент подключён");
  }
  void onDisconnect(BLEServer* s) override {
    bleUp = false;
    Serial.println("[BLE] клиент отключён → стоп");
    stopAll();
    s->startAdvertising();
  }
};

class BleTxCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {
    String s = c->getValue().c_str();
    s.trim();
    if (s.length()) handleCommand(s, true);
  }
};

void bleBegin() {
  BLEDevice::init("AKAS-6");
  bleSrv = BLEDevice::createServer();
  bleSrv->setCallbacks(new BleServerCb());

  BLEService* svc = bleSrv->createService("6e400001-b5a3-f393-e0a9-e50e24dcca9e");

  bleTx = svc->createCharacteristic("6e400002-b5a3-f393-e0a9-e50e24dcca9e",
                                    BLECharacteristic::PROPERTY_WRITE |
                                    BLECharacteristic::PROPERTY_WRITE_NR);
  bleTx->setCallbacks(new BleTxCb());

  bleRx = svc->createCharacteristic("6e400003-b5a3-f393-e0a9-e50e24dcca9e",
                                    BLECharacteristic::PROPERTY_NOTIFY);
  bleRx->addDescriptor(new BLE2902());

  svc->start();
  BLEAdvertising* adv = bleSrv->getAdvertising();
  adv->addServiceUUID(svc->getUUID());
  adv->start();
  Serial.println("[BLE] Nordic UART запущен, имя AKAS-6");
}

void bleNotify(const String& line) {
  if (!bleUp || !bleRx) return;
  bleRx->setValue((uint8_t*)line.c_str(), line.length());
  bleRx->notify();
}
#else
void bleNotify(const String&) {}
#endif

// ─────────────────────────── ДВИЖЕНИЕ ──────────────────────────────────────
#if ROLE_CONTROLLER
inline void relayWrite(uint8_t pin, bool on) {
  digitalWrite(pin, RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW));
}

void relaysOff() {
  relayWrite(PIN_AZ_CW, false);
  relayWrite(PIN_AZ_CCW, false);
  relayWrite(PIN_EL_UP, false);
  relayWrite(PIN_EL_DN, false);
  azNow = elNow = 0;
}

void driveAz(int8_t dir) { azWant = dir; }
void driveEl(int8_t dir) { elWant = dir; }

// Сначала оба реле выключить, через RELAY_MIN_GAP включить нужное:
// получается пауза на реверс и защита контактов.
void updateRelays() {
  uint32_t now = millis();

  if (azWant != azNow) {
    if (azWant == 0) {
      relayWrite(PIN_AZ_CW, false);
      relayWrite(PIN_AZ_CCW, false);
      azNow = 0;
      azLastChange = now;
    } else if (azNow == 0 && now - azLastChange >= RELAY_MIN_GAP) {
      relayWrite(PIN_AZ_CW, azWant > 0);
      relayWrite(PIN_AZ_CCW, azWant < 0);
      azNow = azWant;
      azLastChange = now;
    } else if (azNow != 0 && now - azLastChange >= RELAY_MIN_GAP) {
      relayWrite(PIN_AZ_CW, false);
      relayWrite(PIN_AZ_CCW, false);
      azNow = 0;
      azLastChange = now;
    }
  }

  if (elWant != elNow) {
    if (elWant == 0) {
      relayWrite(PIN_EL_UP, false);
      relayWrite(PIN_EL_DN, false);
      elNow = 0;
      elLastChange = now;
    } else if (elNow == 0 && now - elLastChange >= RELAY_MIN_GAP) {
      relayWrite(PIN_EL_UP, elWant > 0);
      relayWrite(PIN_EL_DN, elWant < 0);
      elNow = elWant;
      elLastChange = now;
    } else if (elNow != 0 && now - elLastChange >= RELAY_MIN_GAP) {
      relayWrite(PIN_EL_UP, false);
      relayWrite(PIN_EL_DN, false);
      elNow = 0;
      elLastChange = now;
    }
  }
}

// 12 бит, отбраковка выбросов, EMA >>3, перевод в десятые градуса
void readSensors() {
  int16_t ra = (int16_t)analogRead(PIN_POT_AZ);
  int16_t re = (int16_t)analogRead(PIN_POT_EL);

  if (sensorFirst) {
    azFilt = ra; elFilt = re; azPrev = ra; elPrev = re; sensorFirst = false;
  } else {
    if (abs(ra - azPrev) < SENSOR_ANOMALY) azFilt += (ra - azFilt) >> 3;
    if (abs(re - elPrev) < SENSOR_ANOMALY) elFilt += (re - elFilt) >> 3;
    azPrev = ra; elPrev = re;
  }

  if (azCalMax > azCalMin)
    azDeg = (int16_t)map((long)azFilt, azCalMin, azCalMax, 0L, 3590L);
  if (elCalMax > elCalMin)
    elDeg = (int16_t)map((long)elFilt, elCalMin, elCalMax, 0L, 900L);

  azDeg = constrain(azDeg, -200, 3790);
  elDeg = constrain(elDeg, -100, 990);
}

void loadPrefs() {
  prefs.begin("rotator", false);
  azCalMin = prefs.getShort("azMin", 0);
  azCalMax = prefs.getShort("azMax", 4095);
  elCalMin = prefs.getShort("elMin", 0);
  elCalMax = prefs.getShort("elMax", 4095);
  targetAz = prefs.getShort("tAz", 0);
  targetEl = prefs.getShort("tEl", 0);
  hystX10  = prefs.getUChar("hyst", HYST_DEFAULT);
  if (azCalMax <= azCalMin) { azCalMin = 0; azCalMax = 4095; }
  if (elCalMax <= elCalMin) { elCalMin = 0; elCalMax = 4095; }
  if (hystX10 > 30) hystX10 = HYST_DEFAULT;
  targetAz = constrain(targetAz, -200, 3790);
  targetEl = constrain(targetEl, -100, EL_LIMIT_DEG10);
}

// Запись цели в Preferences откладывается: при автотрекинге W приходит каждые
// 2 с, и мгновенная запись выжигала бы флеш так же, как EEPROM на AVR.
bool     targetDirty = false;
uint32_t targetDirtyMs = 0;
constexpr uint32_t PERSIST_DELAY_MS = 30000UL;

void markTargetDirty() {
  targetDirty = true;
  targetDirtyMs = millis();
}

void persistTargets() {
  prefs.putShort("tAz", targetAz);
  prefs.putShort("tEl", targetEl);
  targetDirty = false;
}

// Контроль заклинивания: реле включено, а угол стоит — стоп и сообщение
int8_t   azStallRefDir = 0, elStallRefDir = 0;
int16_t  azStallRef = 0, elStallRef = 0;
uint32_t azStallMs = 0, elStallMs = 0;
bool     stallAz = false, stallEl = false;
constexpr uint32_t STALL_CHECK_MS  = 4000;
constexpr int16_t  STALL_MIN_DEG10 = 15;   // 1.5°

void checkStall() {
  uint32_t now = millis();

  if (azNow != 0) {
    if (azStallRefDir != azNow) { azStallRefDir = azNow; azStallRef = azDeg; azStallMs = now; }
    else if (now - azStallMs > STALL_CHECK_MS) {
      if (abs(azDeg - azStallRef) < STALL_MIN_DEG10) {
        stallAz = true;
        azWant = 0;
        Serial.println("[SAFE] азимут не движется → стоп");
      } else {
        azStallRef = azDeg;
        azStallMs = now;
      }
    }
  } else {
    azStallRefDir = 0;
    azStallMs = 0;
  }

  if (elNow != 0) {
    if (elStallRefDir != elNow) { elStallRefDir = elNow; elStallRef = elDeg; elStallMs = now; }
    else if (now - elStallMs > STALL_CHECK_MS) {
      if (abs(elDeg - elStallRef) < STALL_MIN_DEG10) {
        stallEl = true;
        elWant = 0;
        Serial.println("[SAFE] элевация не движется → стоп");
      } else {
        elStallRef = elDeg;
        elStallMs = now;
      }
    }
  } else {
    elStallRefDir = 0;
    elStallMs = 0;
  }
}

// Цель — в десятых градуса; ручные команды R/L/U/D имеют приоритет
int16_t azErrorX10() {
  int16_t d = targetAz - azDeg;
#if AZ_SHORT_PATH
  if (d > 1800)  d -= 3600;
  if (d < -1800) d += 3600;
#endif
#if AZ_LIMIT_STOP
  if (azDeg <= 5    && d < 0) d = 0;
  if (azDeg >= 3585 && d > 0) d = 0;
#endif
  return d;
}

void controlLoop() {
  if (stallAz) {
    driveAz(0);
  } else if (serialAzDir != 0) {
    driveAz(serialAzDir);
  } else {
    int16_t d = azErrorX10();
    if (d > hystX10)       driveAz(1);
    else if (d < -hystX10) driveAz(-1);
    else                   driveAz(0);
  }

  if (stallEl) {
    driveEl(0);
  } else if (serialElDir != 0) {
    driveEl(serialElDir);
  } else {
    int16_t d = targetEl - elDeg;
    if (d > hystX10)       driveEl(1);
    else if (d < -hystX10) driveEl(-1);
    else                   driveEl(0);
  }

  updateRelays();
  checkStall();
}
#endif  // ROLE_CONTROLLER

// ─────────────────────────── СТОП ──────────────────────────────────────────
void stopAll() {
  serialAzDir = serialElDir = 0;
  rotating = false;
#if ROLE_CONTROLLER
  stallAz = stallEl = false;
  azWant = elWant = 0;
  driveAz(0);
  driveEl(0);
#else
  Serial2.print("S\r");
#endif
}

// ─────────────────────── КОМАНДЫ GS-232A ──────────────────────────────────
#if ROLE_CONTROLLER
void cmdSetAzEl(int16_t az, int16_t el) {
  targetAz = constrain(az, 0, 3590);
  targetEl = constrain(el, 0, EL_LIMIT_DEG10);
  stallAz = stallEl = false;
  markTargetDirty();
}

void cmdStopBoth() {
  serialAzDir = serialElDir = 0;
  rotating = false;
  stallAz = stallEl = false;
  targetAz = azDeg;
  targetEl = elDeg;
  markTargetDirty();
}

// X1 — мин азимута, X2 — макс азимута, X3 — мин элевации,
// X4 — макс элевации, X5 — сброс калибровки
void cmdCalib(char which) {
  switch (which) {
    case '1': azCalMin = azFilt; prefs.putShort("azMin", azCalMin); break;
    case '2': azCalMax = azFilt; prefs.putShort("azMax", azCalMax); break;
    case '3': elCalMin = elFilt; prefs.putShort("elMin", elCalMin); break;
    case '4': elCalMax = elFilt; prefs.putShort("elMax", elCalMax); break;
    default:
      azCalMin = elCalMin = 0;
      azCalMax = elCalMax = 4095;
      prefs.putShort("azMin", azCalMin); prefs.putShort("azMax", azCalMax);
      prefs.putShort("elMin", elCalMin); prefs.putShort("elMax", elCalMax);
      break;
  }
  reply(String("OK CAL ") + which +
        " az=" + String(azCalMin) + ".." + String(azCalMax) +
        " el=" + String(elCalMin) + ".." + String(elCalMax));
}
#endif

void handleCommand(const String& raw, bool fromNet) {
  String s = raw;
  s.trim();
  if (!s.length()) return;
  char c = (char)toupper(s[0]);

  if (c == 'V') { reply(String("FW ") + FW_VERSION); return; }

#if ROLE_CONTROLLER
  if (c == 'X') { cmdCalib(s.length() > 1 ? s[1] : '5'); return; }
#else
  // РОЛЬ МОСТА: всё, кроме V, уходит в Arduino без изменений
  if (c == 'R' || c == 'L' || c == 'U' || c == 'D') {
    rotating = true;
    lastRotateCmdMs = millis();
  } else if (c == 'S' || c == 'M' || c == 'W') {
    rotating = false;
  }
  Serial2.print(s);
  Serial2.print('\r');
  (void)fromNet;
  return;
#endif

#if ROLE_CONTROLLER
  switch (c) {
    case 'C':
      if (s.length() > 1 && s[1] == '2')
        reply("AZ=" + pad3(azDeg / 10) + " EL=" + pad3(elDeg / 10));
      else
        reply("+0" + pad3(azDeg / 10));
      return;

    case 'M': {
      int16_t az = parseNum(s, 1, 3);
      if (az < 0) { reply("?>"); return; }
      cmdSetAzEl(az * 10, targetEl);
      return;
    }
    case 'W': {
      int16_t az = parseNum(s, 1, 3);
      int16_t el = parseNum(s, 5, 3);
      if (az < 0 || el < 0) { reply("?>"); return; }
      cmdSetAzEl(az * 10, el * 10);
      return;
    }
    case 'S':
      if (s.length() > 1 && toupper(s[1]) == 'A') { serialAzDir = 0; targetAz = azDeg; markTargetDirty(); }
      else if (s.length() > 1 && toupper(s[1]) == 'E') { serialElDir = 0; targetEl = elDeg; markTargetDirty(); }
      else cmdStopBoth();
      return;

    case 'R': serialAzDir = 1;  stallAz = false; lastRotateCmdMs = millis(); rotating = true; return;
    case 'L': serialAzDir = -1; stallAz = false; lastRotateCmdMs = millis(); rotating = true; return;
    case 'U': serialElDir = 1;  stallEl = false; lastRotateCmdMs = millis(); rotating = true; return;
    case 'D': serialElDir = -1; stallEl = false; lastRotateCmdMs = millis(); rotating = true; return;

    default: reply("?>"); return;
  }
#endif
}

// ─────────────────────────── WEB / WS ──────────────────────────────────────
void wsText(uint8_t idx, const String& msg) {
  // {"type":"goto","az":123,"el":45} или {"type":"raw","cmd":"W123 045"}
  if (msg.indexOf("\"goto\"") >= 0) {
    int a = msg.indexOf("\"az\"");
    int e = msg.indexOf("\"el\"");
    long az = a >= 0 ? msg.substring(msg.indexOf(':', a) + 1).toInt() : 0;
    long el = e >= 0 ? msg.substring(msg.indexOf(':', e) + 1).toInt() : 0;
    handleCommand("W" + pad3(az) + " " + pad3(el), true);
  } else if (msg.indexOf("\"stop\"") >= 0) {
    handleCommand("S", true);
  } else if (msg.indexOf("\"query\"") >= 0) {
    handleCommand("C2", true);
  } else if (msg.indexOf("\"rotate\"") >= 0) {
    if (msg.indexOf("\"cw\"") >= 0)        handleCommand("R", true);
    else if (msg.indexOf("\"ccw\"") >= 0)  handleCommand("L", true);
    else if (msg.indexOf("\"up\"") >= 0)   handleCommand("U", true);
    else if (msg.indexOf("\"down\"") >= 0) handleCommand("D", true);
  } else {
    int k = msg.indexOf("\"cmd\"");
    if (k >= 0) {
      int q1 = msg.indexOf('"', msg.indexOf(':', k) + 1);
      int q2 = msg.indexOf('"', q1 + 1);
      if (q1 > 0 && q2 > q1) handleCommand(msg.substring(q1 + 1, q2), true);
    }
  }
  (void)idx;
}

void wsEvent(uint8_t idx, bool connected) {
  (void)idx;
  if (connected) wsBroadcast(posJson());
  else           stopAll();          // клиент ушёл — приводы стоп
}

void httpSetup() {
  http.on("/", []() {
    http.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });
  http.on("/pos", []() {
    http.send(200, "application/json",
              "{\"az\":" + String(azDeg / 10) + ",\"el\":" + String(elDeg / 10) + "}");
  });
  http.on("/cmd", []() {
    handleCommand(http.arg("c"), true);
    http.send(200, "text/plain", "ok");
  });
  http.onNotFound([]() { http.send(404, "text/plain", "not found"); });
  http.begin();

  ws.onText(wsText);
  ws.onEvent(wsEvent);
  ws.begin();

  wsApp.onText(wsText);
  wsApp.onEvent(wsEvent);
  wsApp.begin();
}

// ─────────────────────────── UART ──────────────────────────────────────────
void readUsbCommands() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (rxLine.length()) { handleCommand(rxLine, false); rxLine = ""; }
    } else if (rxLine.length() < 32) {
      rxLine += c;
    }
  }
}

#if !ROLE_CONTROLLER
void readBridge() {
  while (Serial2.available()) {
    char c = (char)Serial2.read();
    if (c == '\r' || c == '\n') {
      if (bridgeLine.length()) { reply(bridgeLine); bridgeLine = ""; }
    } else if (bridgeLine.length() < 32) {
      bridgeLine += c;
    }
  }
}
#endif

// ─────────────────────────── SETUP / LOOP ─────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(150);
  Serial.println();
  Serial.println("=== AKAS-6 ESP ===");
  Serial.println(FW_VERSION);

#if ROLE_CONTROLLER
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  pinMode(PIN_AZ_CW, OUTPUT);  pinMode(PIN_AZ_CCW, OUTPUT);
  pinMode(PIN_EL_UP, OUTPUT);  pinMode(PIN_EL_DN, OUTPUT);
  relaysOff();
  loadPrefs();
  for (int i = 0; i < 16; i++) readSensors();
  Serial.println("[CTRL] автономный контроллер: реле + потенциометры");
#else
  Serial2.begin(ARDUINO_BAUD, SERIAL_8N1, UART2_RX, UART2_TX);
  Serial.printf("[BRIDGE] UART2 %d/%d @ %u → Arduino\n",
                UART2_RX, UART2_TX, ARDUINO_BAUD);
#endif

  WiFi.mode(strlen(STA_SSID) > 0 ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("[WiFi] AP: "); Serial.print(AP_SSID);
  Serial.print("  http://"); Serial.println(WiFi.softAPIP());

  if (strlen(STA_SSID) > 0) {
    WiFi.begin(STA_SSID, STA_PASS);
    Serial.print("[WiFi] STA: "); Serial.println(STA_SSID);
  }

  if (MDNS.begin("rotator")) Serial.println("[mDNS] http://rotator.local");

  httpSetup();

#if USE_BLE
  bleBegin();
#endif

  Serial.println("[OK] готов");
}

void loop() {
  http.handleClient();
  ws.loop();
  wsApp.loop();
  readUsbCommands();

#if ROLE_CONTROLLER
  static uint32_t lastSensor = 0;
  if (millis() - lastSensor >= SENSOR_PERIOD) {
    lastSensor = millis();
    readSensors();
    controlLoop();
  }
  // Отложенная запись цели: не чаще раза в 30 с стабильной цели
  if (targetDirty && millis() - targetDirtyMs > PERSIST_DELAY_MS) persistTargets();
  static uint32_t lastPos = 0;
  if (millis() - lastPos >= 500) {
    lastPos = millis();
    broadcastPosition();
  }
#else
  readBridge();
  static uint32_t lastPoll = 0;
  if (millis() - lastPoll >= 1000) {
    lastPoll = millis();
    Serial2.print("C2\r");        // положение знает Arduino
  }
#endif

  // Dead-man: команды R/L/U/D держатся до S, поэтому без повторов — стоп
  if (rotating && millis() - lastRotateCmdMs > DEADMAN_MS) {
    Serial.println("[SAFE] нет команд 3 с → стоп");
#if ROLE_CONTROLLER
    cmdStopBoth();
#else
    Serial2.print("S\r");
    rotating = false;
#endif
  }
}
