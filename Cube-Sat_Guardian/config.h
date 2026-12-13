#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
// 1. HARDWARE PIN MAPPING (Matches your verified Velxio FireBeetle 2 ESP32-E)
// ============================================================================
#define PIN_BAT_ADC       35  // Top Rotation Sensor V2 (Simulated Battery Bus)
#define PIN_SOLAR_ADC     34  // Bottom Rotation Sensor V2 (Simulated Solar Array)
#define PIN_LIGHT_ADC     36  // Gravity Analog Ambient Light Sensor V2.1
#define PIN_DHT           4   // DHT22 Internal Temperature Sensor
#define PIN_LED_STATUS    19  // Green Status LED (Normal / Eclipse / Recovery)
#define PIN_LED_FAULT     13  // Red Alarm LED (Safe Mode Fault Indicator)
#define PIN_LOAD_EN       25  // Blue Payload LED (Non-Essential Load Power)
#define PIN_BUZZER        26  // Piezo Buzzer (Critical Fault Audio Alert)

#define I2C_SDA_PIN       21
#define I2C_SCL_PIN       22
#define OLED_I2C_ADDR     0x3C

// ============================================================================
// 2. SYSTEM OPERATING THRESHOLDS (Section 6 of Specification)
// ============================================================================
// Battery Voltage Limits (Volts)
const float BAT_MIN_V        = 3.30f;  // Below this -> BAT_UNDERVOLT
const float BAT_MAX_V        = 4.10f;  // Above this -> BAT_OVERVOLT
const float BAT_REC_MIN_V    = 3.50f;  // Recovery hysteresis lower bound
const float BAT_REC_MAX_V    = 4.05f;  // Recovery hysteresis upper bound

// Thermal Limits (Celsius)
const float TEMP_MIN_C       = 0.0f;   // Below this -> THERMAL_FAULT
const float TEMP_MAX_C       = 50.0f;  // Above this -> THERMAL_FAULT
const float TEMP_REC_MIN_C   = 2.0f;   // Recovery hysteresis lower bound
const float TEMP_REC_MAX_C   = 45.0f;  // Recovery hysteresis upper bound

// Orbital & Power Thresholds
const int   ECLIPSE_ADC_TH   = 1200;   // Light ADC < 1200 (of 4095) -> Eclipse
const float SOLAR_MIN_V      = 2.00f;  // Minimum nominal solar array generation

// ============================================================================
// 3. NON-BLOCKING SCHEDULER INTERVALS (Milliseconds)
// ============================================================================
const unsigned long SAMPLE_INTERVAL_MS    = 500;   // FR-01: 2 Hz sensor sampling
const unsigned long TELEMETRY_INTERVAL_MS = 1000;  // FR-09: 1 Hz telemetry output
const unsigned long RECOVERY_HOLD_MS      = 5000;  // FR-08: 5 s stability window

// ============================================================================
// 4. SHARED SYSTEM TYPES & TELEMETRY PACKET
// ============================================================================
enum SatState {
  STATE_INIT,
  STATE_NORMAL,
  STATE_ECLIPSE,
  STATE_SAFE,
  STATE_RECOVERY
};

enum FaultCode {
  FAULT_NONE,
  FAULT_BAT_UNDERVOLT,
  FAULT_BAT_OVERVOLT,
  FAULT_THERMAL,
  FAULT_SENSOR_READ
};

struct TelemetryData {
  float     batVoltage;
  float     solarVoltage;
  float     internalTemp;
  int       lightRaw;
  bool      isEclipse;
  bool      solarAvailable;
  bool      payloadActive;
  SatState  currentState;
  FaultCode latchedFault;
  unsigned long recoveryElapsedMs;
};

#endif