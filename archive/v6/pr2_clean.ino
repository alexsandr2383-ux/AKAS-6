// =============================================================
// Antenna Rotator Controller + Yaesu GS-232A Protocol
// Platform: ATmega328P (Arduino Nano / Uno)
// UART: 9600 baud
// Dependencies: EEPROM.h (built-in), TM1637TinyDisplay6.h
// =============================================================

#include <EEPROM.h>
#include <TM1637TinyDisplay6.h>

// ======================== PIN DEFINITIONS =====================
constexpr uint8_t PIN_BTN_DIMMER = 2;   // brightness / hysteresis
constexpr uint8_t PIN_BTN_SET    = 4;   // mode switch
constexpr uint8_t PIN_BTN_EL_DN = 5;    // elevation down
constexpr uint8_t PIN_BTN_EL_UP = 6;    // elevation up
constexpr uint8_t PIN_BTN_AZ_CCW = 7;   // azimuth CCW (left)
constexpr uint8_t PIN_BTN_AZ_CW  = 8;   // azimuth CW (right)

constexpr uint8_t PIN_RLY_EL_DN = 9;    // relay EL down
constexpr uint8_t PIN_RLY_EL_UP = 10;   // relay EL up
constexpr uint8_t PIN_RLY_AZ_CCW = 11;  // relay AZ CCW
constexpr uint8_t PIN_RLY_AZ_CW  = 12;  // relay AZ CW
constexpr uint8_t PIN_LED_UART   = 13;   // UART activity LED

constexpr uint8_t PIN_SENSOR_AZ = A0;   // azimuth potentiometer
constexpr uint8_t PIN_SENSOR_EL = A1;   // elevation potentiometer
constexpr uint8_t PIN_JOY_X     = A2;   // joystick X axis
constexpr uint8_t PIN_JOY_Y     = A3;   // joystick Y axis
constexpr uint8_t PIN_TM_CLK    = A4;   // TM1637 CLK
constexpr uint8_t PIN_TM_DIO    = A5;   // TM1637 DIO

// ======================== TIMING CONSTANTS ===================
constexpr uint16_t DEBOUNCE_MS       = 50;
constexpr uint16_t LONG_PRESS_SET_MS = 7000;  // SET long press -> calibration
constexpr uint16_t LONG_PRESS_DIM_MS = 4000;  // dimmer long press -> hysteresis
constexpr uint16_t CAL_HOLD_MS       = 2000;  // calibration point hold
constexpr uint16_t RELAY_DELAY_MS    = 500;   // relay switch debounce
constexpr uint16_t PRESET_REPEAT_INIT_MS = 250;
constexpr uint16_t PRESET_REPEAT_FAST_MS = 50;
constexpr uint16_t BLINK_PERIOD_MS   = 500;   // display blink period
constexpr uint16_t SENSOR_ANOMALY    = 99;    // max ADC delta per cycle
constexpr uint16_t JOY_DEADZONE      = 100;   // joystick dead zone
constexpr uint16_t UART_LED_ON_MS    = 50;    // LED on time after serial activity
constexpr uint16_t STARTUP_DELAY_MS  = 200;   // initial relay block

// ======================== EEPROM LAYOUT ======================
constexpr uint8_t EE_MAGIC_ADDR       = 0;
constexpr uint8_t EE_AZ_CAL_MIN_ADDR  = 1;   // uint16_t
constexpr uint8_t EE_AZ_CAL_MAX_ADDR  = 3;   // uint16_t
constexpr uint8_t EE_EL_CAL_MIN_ADDR  = 5;   // uint16_t
constexpr uint8_t EE_EL_CAL_MAX_ADDR  = 7;   // uint16_t
constexpr uint8_t EE_HYST_IDX_ADDR    = 9;   // uint8_t
constexpr uint8_t EE_BRIGHT_IDX_ADDR  = 10;  // uint8_t
constexpr uint8_t EE_PRESET_AZ_ADDR   = 11;  // int16_t
constexpr uint8_t EE_PRESET_EL_ADDR   = 13;  // int16_t
constexpr uint8_t EE_MAGIC_VALUE      = 0xA5;

// ======================== LOOKUP TABLES (PROGMEM) ============
// Hysteresis values x10 to avoid float: 5,10,12,15,20,25,30 -> 0.5..3.0 deg
const uint8_t HYST_TABLE[] PROGMEM = { 5, 10, 12, 15, 20, 25, 30 };
constexpr uint8_t HYST_COUNT = 7;

// TM1637 brightness levels (0-7)
const uint8_t BRIGHT_TABLE[] PROGMEM = { 1, 3, 5, 7 };
constexpr uint8_t BRIGHT_COUNT = 4;

// ======================== MODE ENUM ==========================
enum class Mode : uint8_t {
  TRACKING,
  PRESET_EDIT,
  CALIBRATION,
  HYSTERESIS_ADJ
};

// ======================== GLOBAL STATE =======================
TM1637TinyDisplay6 display(PIN_TM_CLK, PIN_TM_DIO);

Mode mode = Mode::TRACKING;

// Sensor raw + filtered
int16_t azRaw, elRaw;
int16_t azFiltered, elFiltered;
int16_t azPrevRaw, elPrevRaw;
bool    sensorFirstRead = true;

// Calibration
uint16_t azCalMin = 0, azCalMax = 1023;
uint16_t elCalMin = 0, elCalMax = 1023;

// Computed angles (degrees)
int16_t azDeg, elDeg;

// Target angles
int16_t targetAz = 0, targetEl = 0;

// Hysteresis & brightness
uint8_t hystIdx = 0;
uint8_t brightIdx = 0;

// Relay state: -1 = reverse, 0 = off, 1 = forward
int8_t azRelayState = 0, elRelayState = 0;
uint32_t azRelayChangeMs = 0, elRelayChangeMs = 0;

// Manual override from buttons/joystick/serial
int8_t manualAz = 0, manualEl = 0;  // -1, 0, +1

// Serial command from GS-232A
bool serialManualAz = false, serialManualEl = false;

// Button states
struct Button {
  uint8_t pin;
  bool    pressed;
  bool    prevState;
  uint32_t pressStart;
  bool    longFired;
};

Button btnSet    = { PIN_BTN_SET,     false, true, 0, false };
Button btnDimmer = { PIN_BTN_DIMMER,  false, true, 0, false };
Button btnElDn   = { PIN_BTN_EL_DN,   false, true, 0, false };
Button btnElUp   = { PIN_BTN_EL_UP,   false, true, 0, false };
Button btnAzCCW  = { PIN_BTN_AZ_CCW,  false, true, 0, false };
Button btnAzCW   = { PIN_BTN_AZ_CW,   false, true, 0, false };

// Preset editing with repeat
uint32_t presetRepeatMs = 0;
uint16_t presetRepeatDelay = PRESET_REPEAT_INIT_MS;

// Serial buffer
char serialBuf[17];
uint8_t serialBufLen = 0;

// UART LED
uint32_t uartLedOffMs = 0;

// Display blink
uint32_t blinkMs = 0;
bool     blinkOn = true;

// Startup flag
bool startupDone = false;
uint32_t startupMs = 0;

// Calibration hold timers
uint32_t calHoldStart[4] = {0, 0, 0, 0};
bool     calHoldActive[4] = {false, false, false, false};

// ======================== EEPROM HELPERS =====================
void eepromWriteU16(uint8_t addr, uint16_t val) {
  EEPROM.update(addr,     val & 0xFF);
  EEPROM.update(addr + 1, (val >> 8) & 0xFF);
}

uint16_t eepromReadU16(uint8_t addr) {
  return (uint16_t)EEPROM.read(addr) | ((uint16_t)EEPROM.read(addr + 1) << 8);
}

void eepromWriteI16(uint8_t addr, int16_t val) {
  eepromWriteU16(addr, (uint16_t)val);
}

int16_t eepromReadI16(uint8_t addr) {
  return (int16_t)eepromReadU16(addr);
}

// ======================== EEPROM LOAD/SAVE ===================
void initEEPROMDefaults() {
  EEPROM.update(EE_MAGIC_ADDR, EE_MAGIC_VALUE);
  eepromWriteU16(EE_AZ_CAL_MIN_ADDR, 0);
  eepromWriteU16(EE_AZ_CAL_MAX_ADDR, 1023);
  eepromWriteU16(EE_EL_CAL_MIN_ADDR, 0);
  eepromWriteU16(EE_EL_CAL_MAX_ADDR, 1023);
  EEPROM.update(EE_HYST_IDX_ADDR, 0);
  EEPROM.update(EE_BRIGHT_IDX_ADDR, 2);
  eepromWriteI16(EE_PRESET_AZ_ADDR, 0);
  eepromWriteI16(EE_PRESET_EL_ADDR, 0);
}

void loadEEPROM() {
  if (EEPROM.read(EE_MAGIC_ADDR) != EE_MAGIC_VALUE) {
    initEEPROMDefaults();
  }
  azCalMin  = eepromReadU16(EE_AZ_CAL_MIN_ADDR);
  azCalMax  = eepromReadU16(EE_AZ_CAL_MAX_ADDR);
  elCalMin  = eepromReadU16(EE_EL_CAL_MIN_ADDR);
  elCalMax  = eepromReadU16(EE_EL_CAL_MAX_ADDR);
  hystIdx   = EEPROM.read(EE_HYST_IDX_ADDR);
  brightIdx = EEPROM.read(EE_BRIGHT_IDX_ADDR);
  targetAz  = eepromReadI16(EE_PRESET_AZ_ADDR);
  targetEl  = eepromReadI16(EE_PRESET_EL_ADDR);

  if (hystIdx >= HYST_COUNT)   hystIdx = 0;
  if (brightIdx >= BRIGHT_COUNT) brightIdx = 2;
  if (azCalMin >= azCalMax) { azCalMin = 0; azCalMax = 1023; }
  if (elCalMin >= elCalMax) { elCalMin = 0; elCalMax = 1023; }
  targetAz = constrain(targetAz, -20, 379);
  targetEl = constrain(targetEl, -10, 99);
}

// ======================== BUTTON READING =====================
void updateButton(Button &b) {
  bool raw = digitalRead(b.pin);  // INPUT_PULLUP: LOW = pressed
  if (raw == b.prevState) return;
  b.prevState = raw;
  if (!raw) {
    // just pressed
    b.pressed = true;
    b.pressStart = millis();
    b.longFired = false;
  } else {
    // just released
    b.pressed = false;
  }
}

bool isPressed(const Button &b) {
  return b.pressed;
}

bool isShortRelease(Button &b) {
  // returns true once on release if it wasn't a long press
  static bool prevPressed[6];
  uint8_t idx = 0;
  if (b.pin == PIN_BTN_SET)     idx = 0;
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

// ======================== SENSOR READING =====================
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
    // Anomaly filter: reject spikes > 99
    if (abs(rawAz - azPrevRaw) < SENSOR_ANOMALY) {
      azRaw = rawAz;
    } else {
      azRaw = azPrevRaw;
    }
    azPrevRaw = rawAz;

    if (abs(rawEl - elPrevRaw) < SENSOR_ANOMALY) {
      elRaw = rawEl;
    } else {
      elRaw = elPrevRaw;
    }
    elPrevRaw = rawEl;

    // Integer EMA: filtered += (raw - filtered) >> 3
    azFiltered += (azRaw - azFiltered) >> 3;
    elFiltered += (elRaw - elFiltered) >> 3;
  }

  // Map to degrees
  if (azCalMax != azCalMin) {
    azDeg = (int16_t)map((long)azFiltered, (long)azCalMin, (long)azCalMax, 0L, 359L);
  } else {
    azDeg = 0;
  }

  if (elCalMax != elCalMin) {
    // Map to 0-45 from sensor, then extrapolate to 0-90
    int16_t el45 = (int16_t)map((long)elFiltered, (long)elCalMin, (long)elCalMax, 0L, 45L);
    elDeg = el45 * 2;  // linear extrapolation to 90
  } else {
    elDeg = 0;
  }

  azDeg = constrain(azDeg, -20, 379);
  elDeg = constrain(elDeg, -10, 99);
}

// ======================== JOYSTICK ===========================
void readJoystick() {
  int16_t jx = analogRead(PIN_JOY_X);
  int16_t jy = analogRead(PIN_JOY_Y);

  // Center ~512, dead zone
  int8_t joyAz = 0, joyEl = 0;
  if (jx < (512 - JOY_DEADZONE))      joyAz = -1; // CCW
  else if (jx > (512 + JOY_DEADZONE)) joyAz =  1; // CW
  if (jy < (512 - JOY_DEADZONE))      joyEl = -1; // down
  else if (jy > (512 + JOY_DEADZONE)) joyEl =  1; // up

  if (mode == Mode::TRACKING) {
    // Direct relay control
    if (joyAz != 0) manualAz = joyAz;
    if (joyEl != 0) manualEl = joyEl;
  } else if (mode == Mode::PRESET_EDIT) {
    // Adjust target
    if (joyAz != 0 || joyEl != 0) {
      if (millis() - presetRepeatMs >= presetRepeatDelay) {
        presetRepeatMs = millis();
        presetRepeatDelay = PRESET_REPEAT_FAST_MS;
        targetAz = constrain(targetAz + joyAz, -20, 379);
        targetEl = constrain(targetEl + joyEl, -10, 99);
      }
    } else {
      presetRepeatDelay = PRESET_REPEAT_INIT_MS;
    }
  }
}

// ======================== BUTTONS ============================
void readButtons() {
  updateButton(btnSet);
  updateButton(btnDimmer);
  updateButton(btnElDn);
  updateButton(btnElUp);
  updateButton(btnAzCCW);
  updateButton(btnAzCW);

  // --- SET button logic ---
  switch (mode) {
    case Mode::TRACKING:
      if (isLongPress(btnSet, LONG_PRESS_SET_MS)) {
        mode = Mode::CALIBRATION;
        // Reset calibration hold timers
        for (uint8_t i = 0; i < 4; i++) {
          calHoldActive[i] = false;
        }
      } else if (isShortRelease(btnSet)) {
        mode = Mode::PRESET_EDIT;
        presetRepeatDelay = PRESET_REPEAT_INIT_MS;
      }
      break;

    case Mode::PRESET_EDIT:
      if (isShortRelease(btnSet)) {
        // Save presets and return to tracking
        eepromWriteI16(EE_PRESET_AZ_ADDR, targetAz);
        eepromWriteI16(EE_PRESET_EL_ADDR, targetEl);
        mode = Mode::TRACKING;
      }
      break;

    case Mode::CALIBRATION:
      if (isLongPress(btnSet, LONG_PRESS_SET_MS)) {
        mode = Mode::TRACKING;
      }
      break;

    case Mode::HYSTERESIS_ADJ:
      // handled below
      break;
  }

  // --- Dimmer button logic ---
  if (mode == Mode::HYSTERESIS_ADJ) {
    if (isLongPress(btnDimmer, LONG_PRESS_DIM_MS)) {
      // Save and exit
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

  // --- Direction buttons ---
  if (mode == Mode::TRACKING) {
    if (isPressed(btnAzCCW)) manualAz = -1;
    if (isPressed(btnAzCW))  manualAz =  1;
    if (isPressed(btnElDn))  manualEl = -1;
    if (isPressed(btnElUp))  manualEl =  1;
  } else if (mode == Mode::PRESET_EDIT) {
    // Adjust target with auto-repeat
    bool anyDir = isPressed(btnAzCCW) || isPressed(btnAzCW) ||
                  isPressed(btnElDn)  || isPressed(btnElUp);
    if (anyDir && (millis() - presetRepeatMs >= presetRepeatDelay)) {
      presetRepeatMs = millis();
      presetRepeatDelay = PRESET_REPEAT_FAST_MS;
      if (isPressed(btnAzCCW)) targetAz = constrain(targetAz - 1, -20, 379);
      if (isPressed(btnAzCW))  targetAz = constrain(targetAz + 1, -20, 379);
      if (isPressed(btnElDn))  targetEl = constrain(targetEl - 1, -10, 99);
      if (isPressed(btnElUp))  targetEl = constrain(targetEl + 1, -10, 99);
    }
    if (!anyDir) presetRepeatDelay = PRESET_REPEAT_INIT_MS;
  }
}

// ======================== CALIBRATION ========================
void handleCalibration() {
  if (mode != Mode::CALIBRATION) return;

  // btn indices: 0=EL_DN(elCalMin), 1=AZ_CCW(azCalMin),
  //              2=EL_UP(elCalMax), 3=AZ_CW(azCalMax)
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
        calHoldStart[i] = millis();
      } else if (millis() - calHoldStart[i] >= CAL_HOLD_MS) {
        // Save calibration point
        switch (i) {
          case 0: // EL min
            elCalMin = elFiltered;
            eepromWriteU16(EE_EL_CAL_MIN_ADDR, elCalMin);
            break;
          case 1: // AZ min
            azCalMin = azFiltered;
            eepromWriteU16(EE_AZ_CAL_MIN_ADDR, azCalMin);
            break;
          case 2: // EL max
            elCalMax = elFiltered;
            eepromWriteU16(EE_EL_CAL_MAX_ADDR, elCalMax);
            break;
          case 3: // AZ max
            azCalMax = azFiltered;
            eepromWriteU16(EE_AZ_CAL_MAX_ADDR, azCalMax);
            break;
        }
        calHoldActive[i] = false; // reset to allow re-trigger
      }
    } else {
      calHoldActive[i] = false;
    }
  }
}

// ======================== RELAY CONTROL ======================
void setAzRelay(int8_t dir) {
  // dir: -1=CCW, 0=off, 1=CW
  if (dir == azRelayState) return;
  uint32_t now = millis();
  if (now - azRelayChangeMs < RELAY_DELAY_MS) return;

  // Always turn off first
  digitalWrite(PIN_RLY_AZ_CCW, HIGH);  // relay active LOW
  digitalWrite(PIN_RLY_AZ_CW,  HIGH);

  if (dir == -1)     digitalWrite(PIN_RLY_AZ_CCW, LOW);
  else if (dir == 1) digitalWrite(PIN_RLY_AZ_CW,  LOW);

  azRelayState = dir;
  azRelayChangeMs = now;
}

void setElRelay(int8_t dir) {
  // dir: -1=down, 0=off, 1=up
  if (dir == elRelayState) return;
  uint32_t now = millis();
  if (now - elRelayChangeMs < RELAY_DELAY_MS) return;

  digitalWrite(PIN_RLY_EL_DN, HIGH);
  digitalWrite(PIN_RLY_EL_UP, HIGH);

  if (dir == -1)     digitalWrite(PIN_RLY_EL_DN, LOW);
  else if (dir == 1) digitalWrite(PIN_RLY_EL_UP, LOW);

  elRelayState = dir;
  elRelayChangeMs = now;
}

void updateRelays() {
  if (!startupDone) return;
  if (mode == Mode::CALIBRATION || mode == Mode::HYSTERESIS_ADJ) {
    setAzRelay(0);
    setElRelay(0);
    return;
  }
  if (mode == Mode::PRESET_EDIT) {
    setAzRelay(0);
    setElRelay(0);
    return;
  }

  // TRACKING mode
  // Manual override takes priority
  if (manualAz != 0 || serialManualAz) {
    setAzRelay(manualAz);
  } else {
    // Auto-tracking with hysteresis
    uint8_t hystX10 = pgm_read_byte(&HYST_TABLE[hystIdx]);
    // Compare in tenths of degree to avoid float
    int16_t azDegX10 = (int16_t)((int32_t)azDeg * 10);
    int16_t tgtAzX10 = (int16_t)((int32_t)targetAz * 10);
    int16_t hystThresh = (int16_t)hystX10;  // already in tenths

    if (tgtAzX10 > azDegX10 + hystThresh)      setAzRelay(1);
    else if (tgtAzX10 < azDegX10 - hystThresh)  setAzRelay(-1);
    else                                         setAzRelay(0);
  }

  if (manualEl != 0 || serialManualEl) {
    setElRelay(manualEl);
  } else {
    uint8_t hystX10 = pgm_read_byte(&HYST_TABLE[hystIdx]);
    int16_t elDegX10 = (int16_t)((int32_t)elDeg * 10);
    int16_t tgtElX10 = (int16_t)((int32_t)targetEl * 10);
    int16_t hystThresh = (int16_t)hystX10;

    if (tgtElX10 > elDegX10 + hystThresh)      setElRelay(1);
    else if (tgtElX10 < elDegX10 - hystThresh)  setElRelay(-1);
    else                                         setElRelay(0);
  }

  // Reset manual flags (they are set each loop iteration by buttons)
  manualAz = 0;
  manualEl = 0;
}

// ======================== DISPLAY ============================
void updateDisplay() {
  uint32_t now = millis();
  if (now - blinkMs >= BLINK_PERIOD_MS) {
    blinkMs = now;
    blinkOn = !blinkOn;
  }

  switch (mode) {
    case Mode::TRACKING:
    case Mode::PRESET_EDIT: {
      // Format: EEE.AAA
      int16_t dispEl, dispAz;
      if (mode == Mode::PRESET_EDIT) {
        // Show target angles, blink to indicate edit mode
        if (!blinkOn) {
          display.clear();
          return;
        }
        dispEl = constrain(targetEl, 0, 999);
        dispAz = constrain(targetAz, 0, 999);
      } else {
        dispEl = constrain(elDeg, 0, 999);
        dispAz = constrain(azDeg, 0, 999);
      }
      // Compose 6-digit number: EEE * 1000 + AAA
      int32_t val = (int32_t)dispEl * 1000L + (int32_t)dispAz;
      // Show with dot after 3rd digit (between EL and AZ)
      display.showNumber(val, 0b00000100);  // dot on segment 3
      break;
    }

    case Mode::CALIBRATION: {
      // Blink "CALIb" / blank
      if (blinkOn) {
        // Show "CALIb " using raw segments
        const uint8_t calSeg[] = {
          0x39, // C
          0x77, // A
          0x38, // L
          0x06, // I
          0x7C, // b
          0x00  // blank
        };
        display.setSegments(calSeg);
      } else {
        display.clear();
      }
      break;
    }

    case Mode::HYSTERESIS_ADJ: {
      // Show hysteresis value, e.g. "  1.5 " or " 0.5  "
      uint8_t hx10 = pgm_read_byte(&HYST_TABLE[hystIdx]);
      // Display as X.Y using showNumber with dot
      // For value like 15 (=1.5), show "  1.5  "
      // Use showString for simplicity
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

// ======================== GS-232A SERIAL =====================
void printPaddedDeg(int16_t deg) {
  deg = constrain(deg, 0, 999);
  if (deg < 100) Serial.print('0');
  if (deg < 10)  Serial.print('0');
  Serial.print(deg);
}

void cmdQueryAz() {
  // Response: +0xxx\r\n
  Serial.print(F("+0"));
  printPaddedDeg(azDeg);
  Serial.print(F("\r\n"));
}

void cmdQueryAzEl() {
  // Response: AZ=xxx EL=yyy\r\n
  Serial.print(F("AZ="));
  printPaddedDeg(azDeg);
  Serial.print(F(" EL="));
  printPaddedDeg(elDeg);
  Serial.print(F("\r\n"));
}

void cmdSetAz(int16_t az) {
  targetAz = constrain(az, 0, 359);
  targetEl = targetEl;  // keep current target
  serialManualAz = false;
  serialManualEl = false;
  eepromWriteI16(EE_PRESET_AZ_ADDR, targetAz);
}

void cmdSetAzEl(int16_t az, int16_t el) {
  targetAz = constrain(az, 0, 359);
  targetEl = constrain(el, 0, 90);
  serialManualAz = false;
  serialManualEl = false;
  eepromWriteI16(EE_PRESET_AZ_ADDR, targetAz);
  eepromWriteI16(EE_PRESET_EL_ADDR, targetEl);
}

void cmdStop() {
  serialManualAz = false;
  serialManualEl = false;
  manualAz = 0;
  manualEl = 0;
  // Set target to current position to stop auto-tracking
  targetAz = azDeg;
  targetEl = elDeg;
}

void cmdStopAz() {
  serialManualAz = false;
  manualAz = 0;
  targetAz = azDeg;
}

void cmdStopEl() {
  serialManualEl = false;
  manualEl = 0;
  targetEl = elDeg;
}

void cmdRotateCW() {
  serialManualAz = true;
  manualAz = 1;
}

void cmdRotateCCW() {
  serialManualAz = true;
  manualAz = -1;
}

void cmdRotateUp() {
  serialManualEl = true;
  manualEl = 1;
}

void cmdRotateDown() {
  serialManualEl = true;
  manualEl = -1;
}

int16_t parseNumber(const char *s, uint8_t len) {
  int16_t val = 0;
  for (uint8_t i = 0; i < len; i++) {
    if (s[i] >= '0' && s[i] <= '9') {
      val = val * 10 + (s[i] - '0');
    }
  }
  return val;
}

void parseCommand() {
  if (serialBufLen == 0) return;

  // Trim trailing whitespace
  while (serialBufLen > 0 && (serialBuf[serialBufLen - 1] == ' ' ||
         serialBuf[serialBufLen - 1] == '\r' ||
         serialBuf[serialBufLen - 1] == '\n')) {
    serialBufLen--;
  }
  serialBuf[serialBufLen] = '\0';

  if (serialBufLen == 0) return;

  char cmd = serialBuf[0];

  if (cmd == 'C' || cmd == 'c') {
    if (serialBufLen >= 2 && (serialBuf[1] == '2')) {
      cmdQueryAzEl();
    } else {
      cmdQueryAz();
    }
  }
  else if (cmd == 'M' || cmd == 'm') {
    // Mxxx
    if (serialBufLen >= 4) {
      int16_t az = parseNumber(serialBuf + 1, 3);
      cmdSetAz(az);
    }
  }
  else if (cmd == 'W' || cmd == 'w') {
    // Wxxx yyy
    if (serialBufLen >= 8) {
      int16_t az = parseNumber(serialBuf + 1, 3);
      // Find space after azimuth
      uint8_t spaceIdx = 4;
      while (spaceIdx < serialBufLen && serialBuf[spaceIdx] == ' ') spaceIdx++;
      int16_t el = parseNumber(serialBuf + spaceIdx, serialBufLen - spaceIdx);
      cmdSetAzEl(az, el);
    }
  }
  else if (cmd == 'S' || cmd == 's') {
    if (serialBufLen >= 2 && (serialBuf[1] == 'A' || serialBuf[1] == 'a')) {
      cmdStopAz();
    } else if (serialBufLen >= 2 && (serialBuf[1] == 'E' || serialBuf[1] == 'e')) {
      cmdStopEl();
    } else {
      cmdStop();
    }
  }
  else if (cmd == 'R' || cmd == 'r') {
    cmdRotateCW();
  }
  else if (cmd == 'L' || cmd == 'l') {
    cmdRotateCCW();
  }
  else if (cmd == 'U' || cmd == 'u') {
    cmdRotateUp();
  }
  else if (cmd == 'D' || cmd == 'd') {
    cmdRotateDown();
  }
  else {
    Serial.print(F("?>\r\n"));
  }
}

void processSerial() {
  while (Serial.available()) {
    char c = Serial.read();

    // UART LED activity
    digitalWrite(PIN_LED_UART, HIGH);
    uartLedOffMs = millis() + UART_LED_ON_MS;

    if (c == '\r' || c == '\n') {
      if (serialBufLen > 0) {
        parseCommand();
        serialBufLen = 0;
      }
    } else {
      if (serialBufLen < sizeof(serialBuf) - 1) {
        serialBuf[serialBufLen++] = c;
      }
    }
  }
}

// ======================== SETUP ==============================
void setup() {
  // Configure pins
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

  // Relays off (active LOW)
  digitalWrite(PIN_RLY_EL_DN,  HIGH);
  digitalWrite(PIN_RLY_EL_UP,  HIGH);
  digitalWrite(PIN_RLY_AZ_CCW, HIGH);
  digitalWrite(PIN_RLY_AZ_CW,  HIGH);
  digitalWrite(PIN_LED_UART,   LOW);

  Serial.begin(9600);

  loadEEPROM();

  display.begin();
  display.setBrightness(pgm_read_byte(&BRIGHT_TABLE[brightIdx]));
  display.clear();

  // Initial sensor readings to prime filters
  for (uint8_t i = 0; i < 16; i++) {
    readSensors();
  }

  startupMs = millis();
}

// ======================== MAIN LOOP ==========================
void loop() {
  uint32_t now = millis();

  // Startup delay to prevent relay chatter
  if (!startupDone && (now - startupMs >= STARTUP_DELAY_MS)) {
    startupDone = true;
  }

  // Read inputs
  readButtons();
  readJoystick();
  processSerial();

  // Read sensors
  readSensors();

  // Calibration logic
  handleCalibration();

  // Relay control
  updateRelays();

  // Display update
  updateDisplay();

  // UART LED off timer
  if (uartLedOffMs != 0 && now >= uartLedOffMs) {
    digitalWrite(PIN_LED_UART, LOW);
    uartLedOffMs = 0;
  }
}
