#include "config.h"
#include "sensor_module.h"
#include "fault_module.h"
#include "state_machine.h"
#include "output_module.h"

TelemetryData satTelemetry;

unsigned long lastSampleMillis    = 0;
unsigned long lastTelemetryMillis = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("=== CUBESAT GUARDIAN BOOTING ===");

  initOutputs();
  initSensors();
  initStateMachine(satTelemetry);

  // Perform immediate initial sensor acquisition & state classification (TC-01)
  acquireAllSensors(satTelemetry);
  updateSatelliteState(satTelemetry);
  updateHardwareIndicators(satTelemetry);
  transmitSerialTelemetry(satTelemetry);
  updateOLEDDisplay(satTelemetry);
}

void loop() {
  unsigned long currentMillis = millis();

  // Task 1: Sensor Acquisition & FSM Evaluation every 500 ms (FR-01, NFR-02)
  if (currentMillis - lastSampleMillis >= SAMPLE_INTERVAL_MS) {
    lastSampleMillis = currentMillis;
    acquireAllSensors(satTelemetry);
    updateSatelliteState(satTelemetry);
  }

  // Task 2: Real-time GPIO/LED/Buzzer updates every loop iteration
  updateHardwareIndicators(satTelemetry);

  // Task 3: OLED & Serial Telemetry update every 1000 ms (FR-09, FR-10)
  if (currentMillis - lastTelemetryMillis >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryMillis = currentMillis;
    transmitSerialTelemetry(satTelemetry);
    updateOLEDDisplay(satTelemetry);
  }
}