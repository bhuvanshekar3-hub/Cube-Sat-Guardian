#ifndef OUTPUT_MODULE_H
#define OUTPUT_MODULE_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
static bool oledReady = false;

const char* getStateName(SatState state) {
  switch (state) {
    case STATE_INIT:     return "INIT";
    case STATE_NORMAL:   return "NORMAL";
    case STATE_ECLIPSE:  return "ECLIPSE";
    case STATE_SAFE:     return "SAFE";
    case STATE_RECOVERY: return "RECOVERY";
    default:             return "UNKNOWN";
  }
}

const char* getFaultName(FaultCode fault) {
  switch (fault) {
    case FAULT_NONE:          return "NONE";
    case FAULT_BAT_UNDERVOLT: return "BAT_UNDERVOLT";
    case FAULT_BAT_OVERVOLT:  return "BAT_OVERVOLT";
    case FAULT_THERMAL:       return "THERMAL_FAULT";
    case FAULT_SENSOR_READ:   return "SENSOR_ERR";
    default:                  return "UNKNOWN";
  }
}

void initOutputs() {
  pinMode(PIN_LED_STATUS, OUTPUT);
  pinMode(PIN_LED_FAULT,  OUTPUT);
  pinMode(PIN_LOAD_EN,    OUTPUT);
  pinMode(PIN_BUZZER,     OUTPUT);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    oledReady = true;
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 24);
    oled.println("CUBESAT GUARDIAN INIT");
    oled.display();
  } else {
    // FR-10 fallback: continue gracefully with Serial telemetry if OLED fails
    Serial.println("[WARN] OLED not detected; falling back to Serial telemetry.");
  }
}

void updateHardwareIndicators(const TelemetryData &data) {
  bool slowBlink = (millis() / 500) % 2; // 1 Hz blink
  bool fastBlink = (millis() / 150) % 2; // ~3.3 Hz blink

  // Payload MOSFET/LED control (FR-07)
  digitalWrite(PIN_LOAD_EN, data.payloadActive ? HIGH : LOW);

  switch (data.currentState) {
    case STATE_NORMAL:
      digitalWrite(PIN_LED_STATUS, HIGH);
      digitalWrite(PIN_LED_FAULT,  LOW);
      digitalWrite(PIN_BUZZER,     LOW);
      break;

    case STATE_ECLIPSE:
      digitalWrite(PIN_LED_STATUS, slowBlink); // Green blinks in shadow
      digitalWrite(PIN_LED_FAULT,  LOW);
      digitalWrite(PIN_BUZZER,     LOW);
      break;

    case STATE_SAFE:
      digitalWrite(PIN_LED_STATUS, LOW);
      digitalWrite(PIN_LED_FAULT,  HIGH);      // Solid Red fault indicator
      digitalWrite(PIN_BUZZER,     slowBlink); // Audible fault pulse
      break;

    case STATE_RECOVERY:
      digitalWrite(PIN_LED_STATUS, fastBlink); // Fast green blink during 5s check
      digitalWrite(PIN_LED_FAULT,  HIGH);      // Fault still latched until timer ends
      digitalWrite(PIN_BUZZER,     LOW);       // Silence buzzer while recovering
      break;

    default:
      break;
  }
}

void transmitSerialTelemetry(const TelemetryData &data) {
  Serial.print("[TELEM] STATE:");
  Serial.print(getStateName(data.currentState));
  Serial.print(" | Vbat:");
  Serial.print(data.batVoltage, 2);
  Serial.print("V | Vsol:");
  Serial.print(data.solarVoltage, 2);
  Serial.print("V | Temp:");
  Serial.print(data.internalTemp, 1);
  Serial.print("C | Light:");
  Serial.print(data.lightRaw);
  Serial.print(data.isEclipse ? " (ECLIPSE)" : " (SUNLIGHT)");
  Serial.print(" | Load:");
  Serial.print(data.payloadActive ? "ON" : "SHED");
  Serial.print(" | Fault:");
  Serial.print(getFaultName(data.latchedFault));

  if (data.currentState == STATE_RECOVERY) {
    Serial.print(" | RecTimer:");
    Serial.print(data.recoveryElapsedMs / 1000.0f, 1);
    Serial.print("s/5.0s");
  }
  Serial.println();
}

void updateOLEDDisplay(const TelemetryData &data) {
  if (!oledReady) return;

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);

  // Header: Operating Mode
  oled.setCursor(0, 0);
  oled.print("MODE: ");
  oled.println(getStateName(data.currentState));
  oled.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  // Row 1: Power Bus
  oled.setCursor(0, 14);
  oled.print("BAT:");
  oled.print(data.batVoltage, 2);
  oled.print("V SOL:");
  oled.print(data.solarVoltage, 1);
  oled.println("V");

  // Row 2: Thermal & Orbit Illumination
  oled.setCursor(0, 26);
  oled.print("TMP:");
  oled.print(data.internalTemp, 1);
  oled.print("C ORB:");
  oled.println(data.isEclipse ? "ECL" : "SUN");

  // Row 3: Payload Load Status & Recovery Countdown
  oled.setCursor(0, 38);
  oled.print("LOAD:");
  oled.print(data.payloadActive ? "ACTIVE" : "SHED  ");
  if (data.currentState == STATE_RECOVERY) {
    oled.print(" ");
    oled.print((RECOVERY_HOLD_MS - data.recoveryElapsedMs) / 1000 + 1);
    oled.print("s");
  }
  oled.println();

  // Row 4: Active / Latched Fault
  oled.setCursor(0, 52);
  oled.print("FLT:");
  oled.println(getFaultName(data.latchedFault));

  oled.display();
}

#endif