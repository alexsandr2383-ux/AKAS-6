// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
// Коммерческое использование запрещено без письменного разрешения авторов.

// =============================================================
// АКАС-6 AVR — контроллер антенного поворотного устройства + протокол Yaesu GS-232A
// Авторы: А. Н. Кошевой (UB6A) — конструкция, пайка, испытания на железе;
//         А. М. Скляров (UD6ANF) — программное обеспечение (код с нуля)
// Платформа: ATmega328P (Arduino Nano / Uno)
// UART: 9600 бод
// Зависимости: EEPROM.h (встроенная), avr/wdt.h, TM1637TinyDisplay6.h
//
// ВЕРСИЯ v1.3 — совместимость с платой FlProg 6.3 + исправления v1.2.
//
//  0. Карта выводов переключается: BOARD_63 = 1 (плата 6.3: датчики A4/A5,
//     джойстик A0/A1, дисплей DIO=D2 CLK=D3, Dimmer=A2) или 0 (новая плата).
//     Полярность реле — RELAY_ACTIVE_LOW, кнопки AZ — AZ_BTN_SWAP,
//     формат ответа C2 — C2_SPACE, предел элевации — 45° на плате 6.3.
//
// Ниже — исправления, вошедшие в v1.2:
//   1. Элевация: убрано удвоение. map(...,0,45) уже линейно продолжает
//      прямую за точку калибровки, поэтому 45° на антенне = 045 на дисплее,
//      90° = 090 (при калибровке «максимум» на 45°).
//   2. EEPROM: цель больше не пишется на каждую команду M/W. Запись
//      откладывается на 30 с стабильной цели — ресурс ячейки не тратится
//      при автотрекинге (раньше выгорал за ~55 ч непрерывной работы).
//   3. Сторожевой таймер (WDT, 2 с) — при зависании МК реле отпускают.
//   4. Контроль вращения: если реле включено, а угол не меняется 4 с —
//      это заклинивание/обрыв датчика, вращение останавливается.
//   5. Сторож команд: непрерывное вращение по R/L/U/D дольше 3 минут
//      без новой команды останавливается.
//   6. Азимут идёт коротким путём через север (358° → 2°, а не 358° хода).
//   7. Реле: остановка срабатывает сразу, включение после реверса —
//      с паузой 120 мс, переключение не чаще 400 мс.
//   8. Калибровка: в режиме CALIBRATION антенну можно двигать джойстиком,
//      кнопки записывают точку. Запись — один раз за нажатие (было: каждые
//      2 с удержания), с подтверждением «OK» на дисплее.
//   9. Парсер команд строгий: мусор отвергается с ответом «?», буфер
//      сбрасывается при переполнении (раньше разбор сдвигался).
//  10. Если калибровка вырождена (диапазон датчика < 100 отсчётов) —
//      реле не включаются, на дисплее «Err».
//  11. Светодиод UART: устранено переполнение millis().
//  12. Для новой платы гистерезис по умолчанию 1.5° (было 0.5° — меньше
//      разрешения датчика, приводило к рывкам вокруг цели).
//
// Протокол, распиновка, карта EEPROM и порядок калибровки не изменились,
// сохранённые настройки от v1.0/v1.1 читаются как есть.
// =============================================================

#include <EEPROM.h>
#include <avr/wdt.h>
#include <TM1637TinyDisplay6.h>

// ======================== ВЫБОР ПЛАТЫ =========================
// 1 = плата времён FlProg 6.3 (на ней собраны рабочие устройства):
//     датчики A4/A5, джойстик A0/A1, дисплей DIO=D2 CLK=D3, Dimmer=A2
// 0 = более новая плата первой ИИ-доработки:
//     датчики A0/A1, джойстик A2/A3, дисплей CLK=A4 DIO=A5, Dimmer=D2
// Значения взяты из сгенерированного FlProg кода 6.3 (pr2.ino):
//   pinMode 4,5,6,7,8,16 — кнопки; 9,10,11,12,13 — выходы;
//   analogRead(5) → азимут 0..359, analogRead(4) → элевация 0..45;
//   analogRead(0)/analogRead(1) — джойстик; TM1637D6(3, 2) = CLK, DIO.
#define BOARD_63 1

// Кнопки «влево/вправо» на плате 6.3 исторически на D7/D8. Если при нажатии
// «влево» антенна идёт вправо — поставьте 1 (поменяет местами AZ_CCW и AZ_CW).
#define AZ_BTN_SWAP 0

// Формат ответа на C2: 1 — «AZ=123 EL=045» (как в v1.1+),
//                      0 — «AZ=123EL=045» (как отвечал FlProg 6.3)
#define C2_SPACE 1

// Полярность платы реле: 1 — активный низкий уровень (штатный модуль),
// 0 — активный высокий (если реле «включаются» при HIGH).
#define RELAY_ACTIVE_LOW 1

// Предел элевации. На плате 6.3 механика 0…45°, поэтому и цель режется по 45°;
// на новой плате диапазон 0…90°. Измерение при этом не ограничивается.
#if BOARD_63
constexpr int16_t EL_LIMIT_DEG10 = 450;
#else
constexpr int16_t EL_LIMIT_DEG10 = 900;
#endif

// ======================== НАЗНАЧЕНИЕ ВЫВОДОВ =================
#if BOARD_63
constexpr uint8_t PIN_BTN_DIMMER = A2;  // яркость / гистерезис
constexpr uint8_t PIN_SENSOR_AZ  = A4;  // потенциометр азимута (0..359)
constexpr uint8_t PIN_SENSOR_EL  = A5;  // потенциометр элевации (0..45)
constexpr uint8_t PIN_JOY_X      = A0;  // ось X джойстика
constexpr uint8_t PIN_JOY_Y      = A1;  // ось Y джойстика
constexpr uint8_t PIN_TM_CLK     = 3;   // TM1637 CLK
constexpr uint8_t PIN_TM_DIO     = 2;   // TM1637 DIO
#else
constexpr uint8_t PIN_BTN_DIMMER = 2;
constexpr uint8_t PIN_SENSOR_AZ  = A0;
constexpr uint8_t PIN_SENSOR_EL  = A1;
constexpr uint8_t PIN_JOY_X      = A2;
constexpr uint8_t PIN_JOY_Y      = A3;
constexpr uint8_t PIN_TM_CLK     = A4;
constexpr uint8_t PIN_TM_DIO     = A5;
#endif

constexpr uint8_t PIN_BTN_SET    = 4;   // переключение режима
constexpr uint8_t PIN_BTN_EL_DN  = 5;   // элевация вниз
constexpr uint8_t PIN_BTN_EL_UP  = 6;   // элевация вверх
#if AZ_BTN_SWAP
constexpr uint8_t PIN_BTN_AZ_CCW = 8;   // азимут против ч.с. (влево)
constexpr uint8_t PIN_BTN_AZ_CW  = 7;   // азимут по ч.с. (вправо)
#else
constexpr uint8_t PIN_BTN_AZ_CCW = 7;   // азимут против ч.с. (влево)
constexpr uint8_t PIN_BTN_AZ_CW  = 8;   // азимут по ч.с. (вправо)
#endif

constexpr uint8_t PIN_RLY_EL_DN  = 9;   // реле элевации вниз
constexpr uint8_t PIN_RLY_EL_UP  = 10;  // реле элевации вверх
constexpr uint8_t PIN_RLY_AZ_CCW = 11;  // реле азимута против ч.с.
constexpr uint8_t PIN_RLY_AZ_CW  = 12;  // реле азимута по ч.с.
constexpr uint8_t PIN_LED_UART   = 13;  // светодиод активности UART

// ======================== ВРЕМЕННЫЕ КОНСТАНТЫ ================
constexpr uint16_t DEBOUNCE_MS       = 50;
constexpr uint16_t LONG_PRESS_SET_MS = 7000;   // долгое нажатие SET -> калибровка
constexpr uint16_t LONG_PRESS_DIM_MS = 4000;   // долгое нажатие яркости -> гистерезис
constexpr uint16_t CAL_HOLD_MS       = 2000;   // удержание точки калибровки
constexpr uint16_t CAL_CONFIRM_MS    = 600;    // показ «OK» после записи точки
constexpr uint16_t RELAY_MIN_GAP_MS  = 400;    // мин. интервал между переключениями реле
constexpr uint16_t REVERSE_PAUSE_MS  = 120;    // пауза «оба выкл» при реверсе
constexpr uint16_t PRESET_REPEAT_INIT_MS = 250;
constexpr uint16_t PRESET_REPEAT_FAST_MS = 50;
constexpr uint16_t BLINK_PERIOD_MS   = 500;
constexpr uint16_t SENSOR_ANOMALY    = 99;     // макс. отклонение АЦП за цикл
constexpr uint16_t JOY_DEADZONE      = 100;
constexpr uint16_t UART_LED_ON_MS    = 50;
constexpr uint16_t STARTUP_DELAY_MS  = 200;
constexpr uint32_t EEPROM_SAVE_DELAY_MS = 30000UL;  // запись цели после стабилизации
constexpr uint32_t ROTATE_MAX_MS     = 180000UL;    // максимум непрерывного вращения
constexpr uint32_t STALL_CHECK_MS    = 4000;        // контроль заклинивания
constexpr uint16_t STALL_MIN_DEG10   = 15;          // 1.5° — меньше = «не движется»
constexpr uint16_t CAL_MIN_SPAN      = 100;         // минимальный размах калибровки

// Короткий путь по азимуту через север. Если ротатор НЕ может проходить
// через 0/360 (механический упор), поставьте 0.
constexpr uint8_t AZ_SHORT_PATH = 1;

// ======================== КАРТА EEPROM =======================
constexpr uint8_t EE_MAGIC_ADDR       = 0;
constexpr uint8_t EE_AZ_CAL_MIN_ADDR  = 1;
constexpr uint8_t EE_AZ_CAL_MAX_ADDR  = 3;
constexpr uint8_t EE_EL_CAL_MIN_ADDR  = 5;
constexpr uint8_t EE_EL_CAL_MAX_ADDR  = 7;
constexpr uint8_t EE_HYST_IDX_ADDR    = 9;
constexpr uint8_t EE_BRIGHT_IDX_ADDR  = 10;
constexpr uint8_t EE_PRESET_AZ_ADDR   = 11;
constexpr uint8_t EE_PRESET_EL_ADDR   = 13;
constexpr uint8_t EE_MAGIC_VALUE      = 0xA5;

// ======================== ТАБЛИЦЫ В PROGMEM ==================
const uint8_t HYST_TABLE[] PROGMEM = { 5, 10, 12, 15, 20, 25, 30 };  // x10: 0.5..3.0°
constexpr uint8_t HYST_COUNT = 7;
constexpr uint8_t HYST_DEFAULT_IDX = 3;   // 1.5°

const uint8_t BRIGHT_TABLE[] PROGMEM = { 1, 3, 5, 7 };
constexpr uint8_t BRIGHT_COUNT = 4;

// ======================== ПЕРЕЧИСЛЕНИЕ РЕЖИМОВ ===============
enum class Mode : uint8_t {
  TRACKING,
  PRESET_EDIT,
  CALIBRATION,
  HYSTERESIS_ADJ
};

// ======================== ГЛОБАЛЬНОЕ СОСТОЯНИЕ ===============
TM1637TinyDisplay6 display(PIN_TM_CLK, PIN_TM_DIO);

Mode mode = Mode::TRACKING;

// Сырые + фильтрованные значения датчиков
int16_t azRaw, elRaw;
int16_t azFiltered, elFiltered;
int16_t azPrevRaw, elPrevRaw;
bool    sensorFirstRead = true;

// Калибровка
uint16_t azCalMin = 0, azCalMax = 1023;
uint16_t elCalMin = 0, elCalMax = 1023;
bool     calibInvalid = false;

// Вычисленные углы (десятые доли градуса: 3590 = 359.0°)
int16_t azDeg10 = 0, elDeg10 = 0;

// Целевые углы (десятые доли)
int16_t targetAz10 = 0, targetEl10 = 0;

// Отложенная запись цели в EEPROM
bool     targetDirty = false;
uint32_t targetDirtyMs = 0;

// Гистерезис и яркость
uint8_t hystIdx = HYST_DEFAULT_IDX;
uint8_t brightIdx = 0;

// Реле: «хочет» (want) и «включено» (now), -1/0/+1
int8_t azWant = 0, azNow = 0, elWant = 0, elNow = 0;
uint32_t azLastChangeMs = 0, elLastChangeMs = 0;

// Ручное управление от кнопок/джойстика
int8_t manualAz = 0, manualEl = 0;

// Направления по GS-232A: держатся до S/SA/SE или M/W
int8_t serialAzDir = 0, serialElDir = 0;
uint32_t lastRotateCmdMs = 0;
bool     rotating = false;

// Контроль заклинивания
int16_t azStallRef = 0, elStallRef = 0;
uint32_t azStallMs = 0, elStallMs = 0;
bool     stallAz = false, stallEl = false;

// Состояния кнопок
struct Button {
  uint8_t pin;
  bool    pressed;
  bool    prevState;
  uint32_t pressStart;
  uint32_t lastChangeMs;
  bool    longFired;
};

Button btnSet    = { PIN_BTN_SET,     false, true, 0, 0, false };
Button btnDimmer = { PIN_BTN_DIMMER,  false, true, 0, 0, false };
Button btnElDn   = { PIN_BTN_EL_DN,   false, true, 0, 0, false };
Button btnElUp   = { PIN_BTN_EL_UP,   false, true, 0, 0, false };
Button btnAzCCW  = { PIN_BTN_AZ_CCW,  false, true, 0, 0, false };
Button btnAzCW   = { PIN_BTN_AZ_CW,   false, true, 0, 0, false };

// Автоповтор при редактировании пресета
uint32_t presetRepeatMs = 0;
uint16_t presetRepeatDelay = PRESET_REPEAT_INIT_MS;

// Буфер последовательного порта
char serialBuf[24];
uint8_t serialBufLen = 0;
bool serialOverflow = false;

// Светодиод UART
uint32_t uartLedOnMs = 0;
bool     uartLedActive = false;

// Мигание дисплея
uint32_t blinkMs = 0;
bool     blinkOn = true;

// Временное сообщение на дисплее («OK», «Err», «StALL»)
uint32_t flashUntilMs = 0;
char     flashText[7] = "";

// Запуск
bool     startupDone = false;
uint32_t startupMs = 0;

// Таймеры удержания калибровки
uint32_t calHoldStart[4] = {0, 0, 0, 0};
bool     calHoldActive[4] = {false, false, false, false};
bool     calHoldRecorded[4] = {false, false, false, false};

// ======================== ФУНКЦИИ EEPROM =====================
void eepromWriteU16(uint8_t addr, uint16_t val) {
  EEPROM.update(addr,     val & 0xFF);
  EEPROM.update(addr + 1, (val >> 8) & 0xFF);
}

uint16_t eepromReadU16(uint8_t addr) {
  return (uint16_t)EEPROM.read(addr) | ((uint16_t)EEPROM.read(addr + 1) << 8);
}

void eepromWriteI16(uint8_t addr, int16_t val) { eepromWriteU16(addr, (uint16_t)val); }
int16_t eepromReadI16(uint8_t addr) { return (int16_t)eepromReadU16(addr); }

void initEEPROMDefaults() {
  EEPROM.update(EE_MAGIC_ADDR, EE_MAGIC_VALUE);
  eepromWriteU16(EE_AZ_CAL_MIN_ADDR, 0);
  eepromWriteU16(EE_AZ_CAL_MAX_ADDR, 1023);
  eepromWriteU16(EE_EL_CAL_MIN_ADDR, 0);
  eepromWriteU16(EE_EL_CAL_MAX_ADDR, 1023);
  EEPROM.update(EE_HYST_IDX_ADDR, HYST_DEFAULT_IDX);
  EEPROM.update(EE_BRIGHT_IDX_ADDR, 2);
  eepromWriteI16(EE_PRESET_AZ_ADDR, 0);
  eepromWriteI16(EE_PRESET_EL_ADDR, 0);
}

void loadEEPROM() {
  if (EEPROM.read(EE_MAGIC_ADDR) != EE_MAGIC_VALUE) initEEPROMDefaults();

  azCalMin  = eepromReadU16(EE_AZ_CAL_MIN_ADDR);
  azCalMax  = eepromReadU16(EE_AZ_CAL_MAX_ADDR);
  elCalMin  = eepromReadU16(EE_EL_CAL_MIN_ADDR);
  elCalMax  = eepromReadU16(EE_EL_CAL_MAX_ADDR);
  hystIdx   = EEPROM.read(EE_HYST_IDX_ADDR);
  brightIdx = EEPROM.read(EE_BRIGHT_IDX_ADDR);
  targetAz10 = eepromReadI16(EE_PRESET_AZ_ADDR);
  targetEl10 = eepromReadI16(EE_PRESET_EL_ADDR);

  if (hystIdx >= HYST_COUNT)     hystIdx = HYST_DEFAULT_IDX;
  if (brightIdx >= BRIGHT_COUNT) brightIdx = 2;
  if (azCalMin >= azCalMax) { azCalMin = 0; azCalMax = 1023; }
  if (elCalMin >= elCalMax) { elCalMin = 0; elCalMax = 1023; }

  targetAz10 = constrain(targetAz10, -200, 3790);
  targetEl10 = constrain(targetEl10, -100, EL_LIMIT_DEG10);
}

// Цель изменилась — запомним и запишем позже, когда перестанет «дёргаться»
void markTargetDirty() {
  targetDirty = true;
  targetDirtyMs = millis();
}

void persistTargets() {
  eepromWriteI16(EE_PRESET_AZ_ADDR, targetAz10);
  eepromWriteI16(EE_PRESET_EL_ADDR, targetEl10);
  targetDirty = false;
}

// ======================== ЧТЕНИЕ КНОПОК ======================
void updateButton(Button &b) {
  bool raw = digitalRead(b.pin);              // INPUT_PULLUP: LOW = нажата
  if (millis() - b.lastChangeMs < DEBOUNCE_MS) return;
  if (raw == b.prevState) return;
  b.prevState = raw;
  b.lastChangeMs = millis();
  if (!raw) {
    b.pressed = true;
    b.pressStart = millis();
    b.longFired = false;
  } else {
    b.pressed = false;
  }
}

bool isPressed(const Button &b) { return b.pressed; }

bool isShortRelease(Button &b) {
  static bool prevPressed[6];
  uint8_t idx = 0;
  if (b.pin == PIN_BTN_SET)         idx = 0;
  else if (b.pin == PIN_BTN_DIMMER) idx = 1;
  else if (b.pin == PIN_BTN_EL_DN)  idx = 2;
  else if (b.pin == PIN_BTN_EL_UP)  idx = 3;
  else if (b.pin == PIN_BTN_AZ_CCW) idx = 4;
  else if (b.pin == PIN_BTN_AZ_CW)  idx = 5;

  bool wasPressed = prevPressed[idx];
  prevPressed[idx] = b.pressed;
  return (wasPressed && !b.pressed && !b.longFired);
}

bool isLongPress(Button &b, uint16_t ms) {
  if (b.pressed && !b.longFired && (millis() - b.pressStart >= ms)) {
    b.longFired = true;
    return true;
  }
  return false;
}

// ======================== ЧТЕНИЕ ДАТЧИКОВ ====================
void readSensors() {
  int16_t rawAz = analogRead(PIN_SENSOR_AZ);
  int16_t rawEl = analogRead(PIN_SENSOR_EL);

  if (sensorFirstRead) {
    azFiltered = rawAz;
    elFiltered = rawEl;
    azPrevRaw = rawAz;
    elPrevRaw = rawEl;
    sensorFirstRead = false;
  } else {
    if (abs(rawAz - azPrevRaw) < SENSOR_ANOMALY) azRaw = rawAz;
    else                                        azRaw = azPrevRaw;
    azPrevRaw = rawAz;

    if (abs(rawEl - elPrevRaw) < SENSOR_ANOMALY) elRaw = rawEl;
    else                                        elRaw = elPrevRaw;
    elPrevRaw = rawEl;

    azFiltered += (azRaw - azFiltered) >> 3;
    elFiltered += (elRaw - elFiltered) >> 3;
  }

  // Калибровка должна быть правдоподобной, иначе реле не включаем
  calibInvalid = ((uint16_t)(azCalMax - azCalMin) < CAL_MIN_SPAN) ||
                 ((uint16_t)(elCalMax - elCalMin) < CAL_MIN_SPAN);

  // map() линейно продолжает прямую за пределами калибровки — это и нужно:
  // 0..45 от датчика дают 0..45°, а ход выше точки калибровки продолжается.
  azDeg10 = (int16_t)map((long)azFiltered, (long)azCalMin, (long)azCalMax, 0L, 3590L);
  elDeg10 = (int16_t)map((long)elFiltered, (long)elCalMin, (long)elCalMax, 0L, 450L);

  azDeg10 = constrain(azDeg10, -200, 3790);
  elDeg10 = constrain(elDeg10, -100, 900);   // измерение не режем по пределу цели
}

// ======================== ДЖОЙСТИК ===========================
void readJoystick() {
  int16_t jx = analogRead(PIN_JOY_X);
  int16_t jy = analogRead(PIN_JOY_Y);

  int8_t joyAz = 0, joyEl = 0;
  const int16_t lo = (int16_t)(512 - JOY_DEADZONE);
  const int16_t hi = (int16_t)(512 + JOY_DEADZONE);
  if (jx < lo)      joyAz = -1;
  else if (jx > hi) joyAz =  1;
  if (jy < lo)      joyEl = -1;
  else if (jy > hi) joyEl =  1;

  if (mode == Mode::TRACKING || mode == Mode::CALIBRATION) {
    // В калибровке джойстик — единственный способ подвести антенну к точке
    if (joyAz != 0) manualAz = joyAz;
    if (joyEl != 0) manualEl = joyEl;
  } else if (mode == Mode::PRESET_EDIT) {
    if (joyAz != 0 || joyEl != 0) {
      if (millis() - presetRepeatMs >= presetRepeatDelay) {
        presetRepeatMs = millis();
        presetRepeatDelay = PRESET_REPEAT_FAST_MS;
        targetAz10 = constrain(targetAz10 + joyAz * 10, -200, 3790);
        targetEl10 = constrain(targetEl10 + joyEl * 10, -100, EL_LIMIT_DEG10);
        markTargetDirty();
      }
    } else {
      presetRepeatDelay = PRESET_REPEAT_INIT_MS;
    }
  }
}

// ======================== КНОПКИ =============================
void readButtons() {
  updateButton(btnSet);
  updateButton(btnDimmer);
  updateButton(btnElDn);
  updateButton(btnElUp);
  updateButton(btnAzCCW);
  updateButton(btnAzCW);

  // --- SET ---
  switch (mode) {
    case Mode::TRACKING:
      if (isLongPress(btnSet, LONG_PRESS_SET_MS)) {
        mode = Mode::CALIBRATION;
        for (uint8_t i = 0; i < 4; i++) {
          calHoldActive[i] = false;
          calHoldRecorded[i] = false;
        }
      } else if (isShortRelease(btnSet)) {
        mode = Mode::PRESET_EDIT;
        presetRepeatDelay = PRESET_REPEAT_INIT_MS;
      }
      break;

    case Mode::PRESET_EDIT:
      if (isShortRelease(btnSet)) {
        persistTargets();               // осознанное сохранение
        mode = Mode::TRACKING;
      }
      break;

    case Mode::CALIBRATION:
      if (isLongPress(btnSet, LONG_PRESS_SET_MS)) mode = Mode::TRACKING;
      break;

    case Mode::HYSTERESIS_ADJ:
      break;
  }

  // --- яркость / гистерезис ---
  if (mode == Mode::HYSTERESIS_ADJ) {
    if (isLongPress(btnDimmer, LONG_PRESS_DIM_MS)) {
      EEPROM.update(EE_HYST_IDX_ADDR, hystIdx);
      mode = Mode::TRACKING;
    } else if (isShortRelease(btnDimmer)) {
      hystIdx = (hystIdx + 1) % HYST_COUNT;
    }
  } else {
    if (isLongPress(btnDimmer, LONG_PRESS_DIM_MS)) {
      mode = Mode::HYSTERESIS_ADJ;
    } else if (isShortRelease(btnDimmer)) {
      brightIdx = (brightIdx + 1) % BRIGHT_COUNT;
      EEPROM.update(EE_BRIGHT_IDX_ADDR, brightIdx);
      display.setBrightness(pgm_read_byte(&BRIGHT_TABLE[brightIdx]));
    }
  }

  // --- кнопки направления ---
  if (mode == Mode::TRACKING) {
    if (isPressed(btnAzCCW)) manualAz = -1;
    if (isPressed(btnAzCW))  manualAz =  1;
    if (isPressed(btnElDn))  manualEl = -1;
    if (isPressed(btnElUp))  manualEl =  1;
  } else if (mode == Mode::PRESET_EDIT) {
    bool anyDir = isPressed(btnAzCCW) || isPressed(btnAzCW) ||
                  isPressed(btnElDn)  || isPressed(btnElUp);
    if (anyDir && (millis() - presetRepeatMs >= presetRepeatDelay)) {
      presetRepeatMs = millis();
      presetRepeatDelay = PRESET_REPEAT_FAST_MS;
      if (isPressed(btnAzCCW)) targetAz10 = constrain(targetAz10 - 10, -200, 3790);
      if (isPressed(btnAzCW))  targetAz10 = constrain(targetAz10 + 10, -200, 3790);
      if (isPressed(btnElDn))  targetEl10 = constrain(targetEl10 - 10, -100, EL_LIMIT_DEG10);
      if (isPressed(btnElUp))  targetEl10 = constrain(targetEl10 + 10, -100, EL_LIMIT_DEG10);
      markTargetDirty();
    }
    if (!anyDir) presetRepeatDelay = PRESET_REPEAT_INIT_MS;
  }
}

// ======================== КАЛИБРОВКА =========================
void flash(const char *text, uint16_t ms) {
  strncpy(flashText, text, 6);
  flashText[6] = '\0';
  flashUntilMs = millis() + ms;
}

void handleCalibration() {
  if (mode != Mode::CALIBRATION) return;

  // 0=EL_DN(мин EL), 1=AZ_CCW(мин AZ), 2=EL_UP(макс EL), 3=AZ_CW(макс AZ)
  bool held[4] = {
    isPressed(btnElDn),
    isPressed(btnAzCCW),
    isPressed(btnElUp),
    isPressed(btnAzCW)
  };

  for (uint8_t i = 0; i < 4; i++) {
    if (held[i]) {
      if (!calHoldActive[i]) {
        calHoldActive[i] = true;
        calHoldRecorded[i] = false;
        calHoldStart[i] = millis();
      } else if (!calHoldRecorded[i] &&
                 (millis() - calHoldStart[i] >= CAL_HOLD_MS)) {
        // запись точки — ровно один раз за нажатие
        calHoldRecorded[i] = true;
        switch (i) {
          case 0: elCalMin = elFiltered; eepromWriteU16(EE_EL_CAL_MIN_ADDR, elCalMin); break;
          case 1: azCalMin = azFiltered; eepromWriteU16(EE_AZ_CAL_MIN_ADDR, azCalMin); break;
          case 2: elCalMax = elFiltered; eepromWriteU16(EE_EL_CAL_MAX_ADDR, elCalMax); break;
          case 3: azCalMax = azFiltered; eepromWriteU16(EE_AZ_CAL_MAX_ADDR, azCalMax); break;
        }
        calibInvalid = false;
        flash("  OK  ", CAL_CONFIRM_MS);
      }
    } else {
      calHoldActive[i] = false;
      calHoldRecorded[i] = false;
    }
  }
}

// ======================== УПРАВЛЕНИЕ РЕЛЕ ====================
inline void relayWrite(uint8_t pin, bool on) {
  if (RELAY_ACTIVE_LOW) digitalWrite(pin, on ? LOW : HIGH);
  else                  digitalWrite(pin, on ? HIGH : LOW);
}

// Выключение — немедленно; включение — только после паузы и не чаще RELAY_MIN_GAP
void updateRelays() {
  if (!startupDone) return;

  // Битые точки калибровки блокируют приводы, НО в режиме калибровки движение
  // разрешено: иначе из состояния «Err» нельзя выйти — антенну не подвести,
  // чтобы записать новые крайние точки.
  if (calibInvalid && mode != Mode::CALIBRATION) {
    azWant = elWant = 0;
    relayWrite(PIN_RLY_AZ_CCW, false);
    relayWrite(PIN_RLY_AZ_CW,  false);
    relayWrite(PIN_RLY_EL_DN,  false);
    relayWrite(PIN_RLY_EL_UP,  false);
    azNow = elNow = 0;
    return;
  }

  uint32_t now = millis();

  // --- азимут ---
  if (azWant != azNow) {
    if (azWant == 0) {                        // стоп — сразу
      relayWrite(PIN_RLY_AZ_CCW, false);
      relayWrite(PIN_RLY_AZ_CW,  false);
      azNow = 0;
      azLastChangeMs = now;
    } else if (azNow != 0) {                  // реверс — сначала оба выкл
      if (now - azLastChangeMs >= RELAY_MIN_GAP_MS) {
        relayWrite(PIN_RLY_AZ_CCW, false);
        relayWrite(PIN_RLY_AZ_CW,  false);
        azNow = 0;
        azLastChangeMs = now;
      }
    } else if (now - azLastChangeMs >= REVERSE_PAUSE_MS) {  // включение
      relayWrite(PIN_RLY_AZ_CW,  azWant > 0);
      relayWrite(PIN_RLY_AZ_CCW, azWant < 0);
      azNow = azWant;
      azLastChangeMs = now;
    }
  }

  // --- элевация ---
  if (elWant != elNow) {
    if (elWant == 0) {
      relayWrite(PIN_RLY_EL_DN, false);
      relayWrite(PIN_RLY_EL_UP, false);
      elNow = 0;
      elLastChangeMs = now;
    } else if (elNow != 0) {
      if (now - elLastChangeMs >= RELAY_MIN_GAP_MS) {
        relayWrite(PIN_RLY_EL_DN, false);
        relayWrite(PIN_RLY_EL_UP, false);
        elNow = 0;
        elLastChangeMs = now;
      }
    } else if (now - elLastChangeMs >= REVERSE_PAUSE_MS) {
      relayWrite(PIN_RLY_EL_UP, elWant > 0);
      relayWrite(PIN_RLY_EL_DN, elWant < 0);
      elNow = elWant;
      elLastChangeMs = now;
    }
  }
}

// Что должно быть включено в текущем состоянии
void computeRelayWants() {
  if (mode != Mode::TRACKING) {
    // В калибровке реле разрешены только для джойстика (подвести антенну),
    // в остальных не-TRACKING режимах — выключены.
    if (mode == Mode::CALIBRATION) {
      azWant = manualAz;
      elWant = manualEl;
    } else {
      azWant = elWant = 0;
    }
    return;
  }

  if (stallAz) azWant = 0;
  else if (manualAz != 0)                      azWant = manualAz;
  else if (serialAzDir != 0)                   azWant = serialAzDir;
  else {
    uint8_t hystX10 = pgm_read_byte(&HYST_TABLE[hystIdx]);
    int16_t d = targetAz10 - azDeg10;
    if (AZ_SHORT_PATH) {
      if (d >  1800) d -= 3600;
      if (d < -1800) d += 3600;
    }
    if      (d >  hystX10) azWant =  1;
    else if (d < -hystX10) azWant = -1;
    else                   azWant =  0;
  }

  if (stallEl) elWant = 0;
  else if (manualEl != 0)                      elWant = manualEl;
  else if (serialElDir != 0)                   elWant = serialElDir;
  else {
    uint8_t hystX10 = pgm_read_byte(&HYST_TABLE[hystIdx]);
    int16_t d = targetEl10 - elDeg10;
    if      (d >  hystX10) elWant =  1;
    else if (d < -hystX10) elWant = -1;
    else                   elWant =  0;
  }
}

// Контроль заклинивания и обрыва датчика: реле включено, а угол стоит
void checkStall() {
  uint32_t now = millis();

  if (azNow != 0) {
    if (azStallMs == 0) { azStallMs = now; azStallRef = azDeg10; }
    else if (now - azStallMs > STALL_CHECK_MS) {
      if (abs(azDeg10 - azStallRef) < (int16_t)STALL_MIN_DEG10) {
        stallAz = true;
        azWant = 0;
        flash("StALL", 1500);
      } else {
        azStallMs = now;
        azStallRef = azDeg10;
      }
    }
  } else {
    azStallMs = 0;
  }

  if (elNow != 0) {
    if (elStallMs == 0) { elStallMs = now; elStallRef = elDeg10; }
    else if (now - elStallMs > STALL_CHECK_MS) {
      if (abs(elDeg10 - elStallRef) < (int16_t)STALL_MIN_DEG10) {
        stallEl = true;
        elWant = 0;
        flash("StALL", 1500);
      } else {
        elStallMs = now;
        elStallRef = elDeg10;
      }
    }
  } else {
    elStallMs = 0;
  }
}

// ======================== ДИСПЛЕЙ ============================
void updateDisplay() {
  uint32_t now = millis();
  if (now - blinkMs >= BLINK_PERIOD_MS) {
    blinkMs = now;
    blinkOn = !blinkOn;
  }

  // Временное сообщение важнее режима
  if (flashText[0] != '\0' && (int32_t)(flashUntilMs - now) > 0) {
    display.showString(flashText);
    return;
  }
  if (flashText[0] != '\0' && (int32_t)(flashUntilMs - now) <= 0) flashText[0] = '\0';

  if (calibInvalid) {
    display.showString(blinkOn ? "  Err " : "      ");
    return;
  }

  switch (mode) {
    case Mode::TRACKING:
    case Mode::PRESET_EDIT: {
      int16_t dispEl, dispAz;
      if (mode == Mode::PRESET_EDIT) {
        if (!blinkOn) { display.clear(); return; }
        dispEl = constrain(targetEl10 / 10, 0, 999);
        dispAz = constrain(targetAz10 / 10, 0, 999);
      } else {
        dispEl = constrain(elDeg10 / 10, 0, 999);
        dispAz = constrain(azDeg10 / 10, 0, 999);
      }
      int32_t val = (int32_t)dispEl * 1000L + (int32_t)dispAz;
      display.showNumber(val, 0b00000100);   // точка между EL и AZ
      break;
    }

    case Mode::CALIBRATION: {
      if (blinkOn) {
        const uint8_t calSeg[] = { 0x39, 0x77, 0x38, 0x06, 0x7C, 0x00 };  // CALIb
        display.setSegments(calSeg);
      } else {
        display.clear();
      }
      break;
    }

    case Mode::HYSTERESIS_ADJ: {
      uint8_t hx10 = pgm_read_byte(&HYST_TABLE[hystIdx]);
      char buf[7];
      buf[0] = ' ';
      buf[1] = ' ';
      buf[2] = (hx10 / 10) + '0';
      buf[3] = '.';
      buf[4] = (hx10 % 10) + '0';
      buf[5] = ' ';
      buf[6] = '\0';
      display.showString(buf);
      break;
    }
  }
}

// ======================== ПОСЛЕДОВАТЕЛЬНЫЙ ПОРТ GS-232A ======
void printPaddedDeg(int16_t deg10) {
  int16_t d = constrain(deg10 / 10, 0, 999);
  if (d < 100) Serial.print('0');
  if (d < 10)  Serial.print('0');
  Serial.print(d);
}

void cmdQueryAz() {
  Serial.print(F("+0"));
  printPaddedDeg(azDeg10);
  Serial.print(F("\r\n"));
}

void cmdQueryAzEl() {
  Serial.print(F("AZ="));
  printPaddedDeg(azDeg10);
  Serial.print(C2_SPACE ? F(" EL=") : F("EL="));
  printPaddedDeg(elDeg10);
  Serial.print(F("\r\n"));
}

bool cmdSetAzChecked(int16_t azDeg) {          // значения в градусах
  if (azDeg < 0 || azDeg > 359) return false;
  targetAz10 = azDeg * 10;
  serialAzDir = 0;
  serialElDir = 0;
  stallAz = stallEl = false;
  markTargetDirty();
  return true;
}

bool cmdSetAzElChecked(int16_t azDeg, int16_t elDeg) {
  if (azDeg < 0 || azDeg > 359 || elDeg < 0 || elDeg > 90) return false;
  targetAz10 = azDeg * 10;
  targetEl10 = (int16_t)min((int32_t)elDeg * 10, (int32_t)EL_LIMIT_DEG10);
  serialAzDir = 0;
  serialElDir = 0;
  stallAz = stallEl = false;
  markTargetDirty();
  return true;
}

void cmdStop() {
  serialAzDir = 0;
  serialElDir = 0;
  manualAz = 0;
  manualEl = 0;
  rotating = false;
  stallAz = stallEl = false;
  targetAz10 = azDeg10;
  targetEl10 = constrain(elDeg10, 0, EL_LIMIT_DEG10);
  markTargetDirty();
}

void cmdStopAz() {
  serialAzDir = 0;
  manualAz = 0;
  stallAz = false;
  rotating = false;
  targetAz10 = azDeg10;
  markTargetDirty();
}

void cmdStopEl() {
  serialElDir = 0;
  manualEl = 0;
  stallEl = false;
  rotating = false;
  targetEl10 = constrain(elDeg10, 0, EL_LIMIT_DEG10);
  markTargetDirty();
}

void cmdRotate(int8_t azDir, int8_t elDir) {
  if (azDir != 0) { serialAzDir = azDir; stallAz = false; }
  if (elDir != 0) { serialElDir = elDir; stallEl = false; }
  lastRotateCmdMs = millis();
  rotating = true;
}

// Строгий разбор: «M###», «W### ###» (и «W######» без пробела). Всё прочее — «?»
bool allDigits(const char *s, uint8_t count) {
  for (uint8_t i = 0; i < count; i++)
    if (s[i] < '0' || s[i] > '9') return false;
  return true;
}

int16_t digitsToInt(const char *s, uint8_t count) {
  int16_t v = 0;
  for (uint8_t i = 0; i < count; i++) v = v * 10 + (s[i] - '0');
  return v;
}

void parseCommand() {
  if (serialBufLen == 0) return;

  // отбросить завершающие пробелы/переводы строк
  while (serialBufLen > 0) {
    char c = serialBuf[serialBufLen - 1];
    if (c == ' ' || c == '\r' || c == '\n') serialBufLen--;
    else break;
  }
  serialBuf[serialBufLen] = '\0';
  if (serialBufLen == 0) return;

  char cmd = (char)toupper(serialBuf[0]);

  switch (cmd) {
    case 'C':
      if (serialBufLen >= 2 && serialBuf[1] == '2') cmdQueryAzEl();
      else                                         cmdQueryAz();
      return;

    case 'M': {
      // «M###» или «M0###» — не больше 359°
      bool ok = false;
      if (serialBufLen == 4 && allDigits(serialBuf + 1, 3))
        ok = cmdSetAzChecked(digitsToInt(serialBuf + 1, 3));
      else if (serialBufLen == 5 && serialBuf[1] == '0' && allDigits(serialBuf + 2, 3))
        ok = cmdSetAzChecked(digitsToInt(serialBuf + 2, 3));
      if (!ok) Serial.print(F("?>\r\n"));
      return;
    }

    case 'W': {
      // «W### ###», «W0### 0###», «W######» (старый формат без пробела)
      bool ok = false;
      if (serialBufLen == 8 && serialBuf[4] == ' ' &&
          allDigits(serialBuf + 1, 3) && allDigits(serialBuf + 5, 3)) {
        ok = cmdSetAzElChecked(digitsToInt(serialBuf + 1, 3),
                               digitsToInt(serialBuf + 5, 3));
      } else if (serialBufLen == 10 && serialBuf[1] == '0' && serialBuf[5] == '0' &&
                 serialBuf[6] == ' ' &&
                 allDigits(serialBuf + 2, 3) && allDigits(serialBuf + 7, 3)) {
        ok = cmdSetAzElChecked(digitsToInt(serialBuf + 2, 3),
                               digitsToInt(serialBuf + 7, 3));
      } else if (serialBufLen == 7 && allDigits(serialBuf + 1, 6)) {
        ok = cmdSetAzElChecked(digitsToInt(serialBuf + 1, 3),
                               digitsToInt(serialBuf + 4, 3));
      }
      if (!ok) Serial.print(F("?>\r\n"));
      return;
    }

    case 'S':
      if (serialBufLen >= 2 && (char)toupper(serialBuf[1]) == 'A')      cmdStopAz();
      else if (serialBufLen >= 2 && (char)toupper(serialBuf[1]) == 'E') cmdStopEl();
      else                                                              cmdStop();
      return;

    case 'R': cmdRotate( 1, 0); return;
    case 'L': cmdRotate(-1, 0); return;
    case 'U': cmdRotate(0,  1); return;
    case 'D': cmdRotate(0, -1); return;

    default:
      Serial.print(F("?>\r\n"));
      return;
  }
}

void processSerial() {
  while (Serial.available()) {
    char c = Serial.read();

    digitalWrite(PIN_LED_UART, HIGH);
    uartLedOnMs = millis();
    uartLedActive = true;

    if (c == '\r' || c == '\n') {
      if (serialOverflow) {          // буфер был переполнен — команда битая
        serialBufLen = 0;
        serialOverflow = false;
        Serial.print(F("?>\r\n"));
      } else if (serialBufLen > 0) {
        parseCommand();
        serialBufLen = 0;
      }
    } else if (serialBufLen < sizeof(serialBuf) - 1) {
      serialBuf[serialBufLen++] = c;
    } else {
      serialOverflow = true;         // дальше не принимаем до конца строки
    }
  }
}

// ======================== НАСТРОЙКА ==========================
void setup() {
  // После сторожевого сброса — выключить WDT и снять флаг
  MCUSR = 0;
  wdt_disable();

  pinMode(PIN_BTN_DIMMER, INPUT_PULLUP);
  pinMode(PIN_BTN_SET,    INPUT_PULLUP);
  pinMode(PIN_BTN_EL_DN,  INPUT_PULLUP);
  pinMode(PIN_BTN_EL_UP,  INPUT_PULLUP);
  pinMode(PIN_BTN_AZ_CCW, INPUT_PULLUP);
  pinMode(PIN_BTN_AZ_CW,  INPUT_PULLUP);

  pinMode(PIN_RLY_EL_DN,  OUTPUT);
  pinMode(PIN_RLY_EL_UP,  OUTPUT);
  pinMode(PIN_RLY_AZ_CCW, OUTPUT);
  pinMode(PIN_RLY_AZ_CW,  OUTPUT);
  pinMode(PIN_LED_UART,   OUTPUT);

  relayWrite(PIN_RLY_EL_DN,  false);
  relayWrite(PIN_RLY_EL_UP,  false);
  relayWrite(PIN_RLY_AZ_CCW, false);
  relayWrite(PIN_RLY_AZ_CW,  false);
  digitalWrite(PIN_LED_UART, LOW);

  Serial.begin(9600);

  loadEEPROM();

  display.begin();
  display.setBrightness(pgm_read_byte(&BRIGHT_TABLE[brightIdx]));
  display.clear();

  for (uint8_t i = 0; i < 16; i++) readSensors();

  startupMs = millis();

  // Сторожевой таймер: 2 с. Если loop() завис — МК перезагрузится,
  // реле при этом отпустят (после сброса выводы — входы).
  wdt_enable(WDTO_2S);
}

// ======================== ОСНОВНОЙ ЦИКЛ ======================
void loop() {
  wdt_reset();

  uint32_t now = millis();

  if (!startupDone && (now - startupMs >= STARTUP_DELAY_MS)) startupDone = true;

  readButtons();
  readJoystick();
  processSerial();
  readSensors();
  handleCalibration();

  // Сторож команд: вращение по R/L/U/D дольше ROTATE_MAX_MS без обновления
  if (rotating && (now - lastRotateCmdMs > ROTATE_MAX_MS)) {
    serialAzDir = 0;
    serialElDir = 0;
    rotating = false;
  }

  computeRelayWants();
  updateRelays();
  checkStall();

  // Ручные флаги живут один цикл: кнопки/джойстик выставляют их заново,
  // пока удерживаются. Без сброса привод ехал бы до упора после отпускания.
  manualAz = 0;
  manualEl = 0;

  // Отложенная запись цели в EEPROM (не чаще раза в 30 с стабильной цели)
  if (targetDirty && (now - targetDirtyMs > EEPROM_SAVE_DELAY_MS)) persistTargets();

  updateDisplay();

  if (uartLedActive && (now - uartLedOnMs >= UART_LED_ON_MS)) {
    digitalWrite(PIN_LED_UART, LOW);
    uartLedActive = false;
  }
}
