#ifndef FAULT_MODULE_H
#define FAULT_MODULE_H

#include "config.h"

bool detectSensorFault(const TelemetryData &data) {
  // Check for disconnected/corrupted DHT22 or out-of-range ADC values
  if (isnan(data.internalTemp)) return true;
  if (data.batVoltage < 0.0f || data.batVoltage > 6.0f) return true;
  return false;
}

bool checkUndervoltage(const TelemetryData &data) {
  return (data.batVoltage < BAT_MIN_V);
}

bool checkOvervoltage(const TelemetryData &data) {
  return (data.batVoltage > BAT_MAX_V);
}

bool checkOvertemperature(const TelemetryData &data) {
  return (data.internalTemp > TEMP_MAX_C || data.internalTemp < TEMP_MIN_C);
}

// Evaluates all fault conditions in priority order (FR-02, FR-05, FR-06)
FaultCode evaluateCriticalFaults(const TelemetryData &data) {
  if (detectSensorFault(data))    return FAULT_SENSOR_READ;
  if (checkUndervoltage(data))    return FAULT_BAT_UNDERVOLT;
  if (checkOvervoltage(data))     return FAULT_BAT_OVERVOLT;
  if (checkOvertemperature(data)) return FAULT_THERMAL;
  return FAULT_NONE;
}

// Checks strict hysteresis band required before leaving SAFE mode (FR-08)
bool isWithinRecoveryLimits(const TelemetryData &data) {
  if (detectSensorFault(data)) return false;

  bool batSafe  = (data.batVoltage >= BAT_REC_MIN_V && data.batVoltage <= BAT_REC_MAX_V);
  bool tempSafe = (data.internalTemp >= TEMP_REC_MIN_C && data.internalTemp <= TEMP_REC_MAX_C);

  return (batSafe && tempSafe);
}

#endif